#include <gtest/gtest.h>
#include <algorithm>
#include <latch>
#include <limits>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

#include "Orderbook.hpp"

// Private members are reached through explicit template instantiation, which
// the language exempts from access checks. src/ stays unmodified.
namespace {

template <class Tag, auto Member>
struct Expose {
    friend constexpr auto get(Tag) { return Member; }
};

struct OrdersTag { friend constexpr auto get(OrdersTag); };
struct BuyTag { friend constexpr auto get(BuyTag); };
struct SellTag { friend constexpr auto get(SellTag); };
struct CanMatchTag { friend constexpr auto get(CanMatchTag); };
struct MatchTag { friend constexpr auto get(MatchTag); };
struct ProcessTag { friend constexpr auto get(ProcessTag); };

template struct Expose<OrdersTag, &Orderbook::orders_>;
template struct Expose<BuyTag, &Orderbook::buySide_>;
template struct Expose<SellTag, &Orderbook::sellSide_>;
template struct Expose<CanMatchTag, &Orderbook::canMatch>;
template struct Expose<MatchTag, &Orderbook::matchOrder>;
template struct Expose<ProcessTag, &Orderbook::processOrder>;

using Ids = std::vector<IdType>;
constexpr IdType kSymbol = 7;

class OrderbookTest : public ::testing::Test {
protected:
    Orderbook book;

    auto& Orders() { return book.*get(OrdersTag{}); }
    Ids& Buys() { return book.*get(BuyTag{}); }
    Ids& Sells() { return book.*get(SellTag{}); }
    bool CanMatch(IdType id) { return (book.*get(CanMatchTag{}))(id); }
    void Match(IdType seller, IdType buyer) { (book.*get(MatchTag{}))(seller, buyer); }
    void Process(IdType id) { (book.*get(ProcessTag{}))(id); }

    // Seeds the book directly because insertOrder has no definition yet.
    void Add(IdType id, SideType side, PriceType price, QuantityType quantity,
             IdType symbol = kSymbol) {
        Orders().insert_or_assign(id, Order(id, symbol, side, price, quantity));
        (side == SideType::BUY ? Buys() : Sells()).push_back(id);
    }
};

// Public interface

TEST(OrderbookInterface, DeclaresInsertAndDelete) {
    static_assert(std::is_same_v<decltype(&Orderbook::insertOrder),
                                 void (Orderbook::*)(Order&)>);
    static_assert(std::is_same_v<decltype(&Orderbook::deleteOrder),
                                 void (Orderbook::*)(IdType)>);
}

TEST_F(OrderbookTest, StartsEmpty) {
    EXPECT_TRUE(Orders().empty());
    EXPECT_TRUE(Buys().empty());
    EXPECT_TRUE(Sells().empty());
}

// canMatch

TEST_F(OrderbookTest, BuyWithNoSellersDoesNotMatch) {
    Add(1, SideType::BUY, 100, 10);
    EXPECT_FALSE(CanMatch(1));
}

TEST_F(OrderbookTest, SellWithNoBuyersDoesNotMatch) {
    Add(1, SideType::SELL, 100, 10);
    EXPECT_FALSE(CanMatch(1));
}

TEST_F(OrderbookTest, BuyMatchesEqualSell) {
    Add(1, SideType::SELL, 100, 10);
    Add(2, SideType::BUY, 100, 10);
    EXPECT_TRUE(CanMatch(2));
}

TEST_F(OrderbookTest, SellMatchesEqualBuy) {
    Add(1, SideType::BUY, 100, 10);
    Add(2, SideType::SELL, 100, 10);
    EXPECT_TRUE(CanMatch(2));
}

TEST_F(OrderbookTest, SameSideOrdersDoNotMatch) {
    Add(1, SideType::BUY, 100, 10);
    Add(2, SideType::BUY, 100, 10);
    Add(3, SideType::SELL, 200, 20);
    Add(4, SideType::SELL, 200, 20);
    EXPECT_FALSE(CanMatch(2));
    EXPECT_FALSE(CanMatch(4));
}

// The next three record the current exact-match rule. The README does not say
// whether crossing prices or partial fills should match.
TEST_F(OrderbookTest, DifferentPriceDoesNotMatch) {
    Add(1, SideType::SELL, 99, 10);
    Add(2, SideType::SELL, 101, 10);
    Add(3, SideType::BUY, 100, 10);
    EXPECT_FALSE(CanMatch(3));
}

TEST_F(OrderbookTest, SmallerQuantityOnBookDoesNotMatch) {
    Add(1, SideType::SELL, 100, 9);
    Add(2, SideType::BUY, 100, 10);
    EXPECT_FALSE(CanMatch(2));
}

TEST_F(OrderbookTest, LargerQuantityOnBookDoesNotMatch) {
    Add(1, SideType::SELL, 100, 11);
    Add(2, SideType::BUY, 100, 10);
    EXPECT_FALSE(CanMatch(2));
}

TEST_F(OrderbookTest, FindsMatchBehindNonMatchingOrders) {
    Add(1, SideType::SELL, 101, 10);
    Add(2, SideType::SELL, 100, 9);
    Add(3, SideType::SELL, 100, 10);
    Add(4, SideType::BUY, 100, 10);
    EXPECT_TRUE(CanMatch(4));
}

TEST_F(OrderbookTest, MatchesAtNumericLimits) {
    const auto price = std::numeric_limits<PriceType>::max();
    const auto quantity = std::numeric_limits<QuantityType>::max();
    Add(1, SideType::SELL, price, quantity);
    Add(2, SideType::BUY, price, quantity);
    EXPECT_TRUE(CanMatch(2));
}

TEST_F(OrderbookTest, CanMatchDoesNotChangeTheBook) {
    Add(1, SideType::SELL, 100, 10);
    Add(2, SideType::BUY, 100, 10);
    CanMatch(2);
    EXPECT_EQ(Orders().size(), 2u);
    EXPECT_EQ(Buys(), Ids{2});
    EXPECT_EQ(Sells(), Ids{1});
}

TEST_F(OrderbookTest, DifferentSymbolsDoNotMatch) {
    Add(1, SideType::SELL, 100, 10, /*symbol=*/1);
    Add(2, SideType::BUY, 100, 10, /*symbol=*/2);
    EXPECT_FALSE(CanMatch(2));
}

TEST_F(OrderbookTest, CanMatchOnUnknownIdDoesNotAddAnOrder) {
    CanMatch(42);
    EXPECT_TRUE(Orders().empty());
}

// matchOrder

TEST_F(OrderbookTest, MatchRemovesBothIdsFromTheirSides) {
    Add(1, SideType::SELL, 100, 10);
    Add(2, SideType::BUY, 100, 10);
    Match(1, 2);
    EXPECT_TRUE(Sells().empty());
    EXPECT_TRUE(Buys().empty());
}

TEST_F(OrderbookTest, MatchKeepsOtherIdsInOrder) {
    for (IdType id : {1, 2, 3}) Add(id, SideType::SELL, 100, 10);
    for (IdType id : {4, 5, 6}) Add(id, SideType::BUY, 100, 10);
    Match(2, 5);
    EXPECT_EQ(Sells(), (Ids{1, 3}));
    EXPECT_EQ(Buys(), (Ids{4, 6}));
}

TEST_F(OrderbookTest, MatchWithUnknownIdsLeavesSidesUnchanged) {
    Add(1, SideType::SELL, 100, 10);
    Add(2, SideType::BUY, 100, 10);
    Match(98, 99);
    EXPECT_EQ(Sells(), Ids{1});
    EXPECT_EQ(Buys(), Ids{2});
}

TEST_F(OrderbookTest, MatchWithOneUnknownIdLeavesSidesUnchanged) {
    Add(1, SideType::SELL, 100, 10);
    Add(2, SideType::BUY, 100, 10);
    Match(1, 99);
    Match(98, 2);
    EXPECT_EQ(Sells(), Ids{1});
    EXPECT_EQ(Buys(), Ids{2});
}

// processOrder (stub)

TEST_F(OrderbookTest, ProcessOrderStubLeavesBookUnchanged) {
    Add(1, SideType::BUY, 100, 10);
    Process(1);
    EXPECT_EQ(Orders().size(), 1u);
    EXPECT_EQ(Buys(), Ids{1});
    EXPECT_TRUE(Sells().empty());
}

// Concurrency. Build with -fsanitize=thread to have data races reported.

constexpr int kThreads = 8;
constexpr IdType kPairs = 400;

// Runs work(threadIndex) on kThreads threads that all start together.
template <class Work>
void RunConcurrently(Work work) {
    std::latch start(kThreads);
    std::vector<std::jthread> threads;
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&, t] {
            start.arrive_and_wait();
            work(t);
        }); 
    }
}

class OrderbookConcurrencyTest : public OrderbookTest {
protected:
    // Pair i is sell 2i and buy 2i+1, priced so that it matches only itself.
    void SetUp() override {
        for (IdType i = 0; i < kPairs; ++i) {
            Add(2 * i, SideType::SELL, 100 + i, 10);
            Add(2 * i + 1, SideType::BUY, 100 + i, 10);
        }
    }
};

TEST_F(OrderbookConcurrencyTest, MatchingDifferentPairsEmptiesTheBook) {
    ::testing::internal::CaptureStdout();
    RunConcurrently([&](int t) {
        for (IdType i = t; i < kPairs; i += kThreads) Match(2 * i, 2 * i + 1);
    });
    ::testing::internal::GetCapturedStdout();
    EXPECT_TRUE(Sells().empty());
    EXPECT_TRUE(Buys().empty());
}

TEST_F(OrderbookConcurrencyTest, EachPairExecutesOnlyOnce) {
    ::testing::internal::CaptureStdout();
    RunConcurrently([&](int) {
        for (IdType i = 0; i < kPairs; ++i) Match(2 * i, 2 * i + 1);
    });
    const std::string out = ::testing::internal::GetCapturedStdout();
    // The processOrder stub prints one line per executed order.
    EXPECT_EQ(std::count(out.begin(), out.end(), '\n'), 2 * kPairs);
    EXPECT_TRUE(Sells().empty());
    EXPECT_TRUE(Buys().empty());
}

TEST_F(OrderbookConcurrencyTest, CanMatchIsSafeWhileMatching) {
    ::testing::internal::CaptureStdout();
    RunConcurrently([&](int t) {
        for (IdType i = 0; i < kPairs; ++i) {
            if (t % 2 == 0) Match(2 * i, 2 * i + 1);
            else CanMatch(2 * i);
        }
    });
    ::testing::internal::GetCapturedStdout();
    EXPECT_TRUE(Sells().empty());
    EXPECT_TRUE(Buys().empty());
}

}  // namespace
