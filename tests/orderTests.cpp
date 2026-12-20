#include <gtest/gtest.h>

#include <limits>
#include <type_traits>

#include "Order.hpp"

namespace {

constexpr auto kIdMin = std::numeric_limits<IdType>::min();
constexpr auto kIdMax = std::numeric_limits<IdType>::max();
constexpr auto kPriceMax = std::numeric_limits<PriceType>::max();
constexpr auto kQuantityMax = std::numeric_limits<QuantityType>::max();

void ExpectOrder(Order order, IdType id, IdType symbol, SideType side,
                 PriceType price, QuantityType quantity) {
    EXPECT_EQ(order.Id(), id);
    EXPECT_EQ(order.Symbol(), symbol);
    EXPECT_EQ(order.Side(), side);
    EXPECT_EQ(order.Price(), price);
    EXPECT_EQ(order.Quantity(), quantity);
}

TEST(OrderTypes, HaveExpectedWidthsAndSignedness) {
    static_assert(std::is_same_v<IdType, std::int32_t>);
    static_assert(std::is_same_v<PriceType, std::uint64_t>);
    static_assert(std::is_same_v<QuantityType, std::uint64_t>);
}

TEST(OrderTypes, SidesAreDistinctScopedValues) {
    static_assert(!std::is_convertible_v<SideType, int>);
    EXPECT_NE(SideType::BUY, SideType::SELL);
}

TEST(Order, StoresBuyOrderFields) {
    // Distinct values catch swapped constructor arguments.
    ExpectOrder(Order(1, 2, SideType::BUY, 300, 400), 1, 2, SideType::BUY, 300, 400);
}

TEST(Order, StoresSellOrderFields) {
    ExpectOrder(Order(5, 6, SideType::SELL, 700, 800), 5, 6, SideType::SELL, 700, 800);
}

TEST(Order, StoresZeroValues) {
    ExpectOrder(Order(0, 0, SideType::BUY, 0, 0), 0, 0, SideType::BUY, 0, 0);
}

TEST(Order, StoresMaximumValues) {
    ExpectOrder(Order(kIdMax, kIdMax, SideType::SELL, kPriceMax, kQuantityMax),
                kIdMax, kIdMax, SideType::SELL, kPriceMax, kQuantityMax);
}

TEST(Order, StoresMinimumIds) {
    ExpectOrder(Order(kIdMin, kIdMin, SideType::BUY, 1, 1),
                kIdMin, kIdMin, SideType::BUY, 1, 1);
}

TEST(Order, CopyConstructionPreservesFields) {
    Order original(1, 2, SideType::SELL, 3, 4);
    Order copy(original);
    ExpectOrder(copy, 1, 2, SideType::SELL, 3, 4);
}

TEST(Order, AssignmentReplacesFieldsAndLeavesSourceIntact) {
    Order source(1, 2, SideType::SELL, 3, 4);
    Order target(5, 6, SideType::BUY, 7, 8);
    target = source;
    ExpectOrder(target, 1, 2, SideType::SELL, 3, 4);
    ExpectOrder(source, 1, 2, SideType::SELL, 3, 4);
}

TEST(Order, DefaultConstructedOrderCanBeAssigned) {
    // Default fields are indeterminate, so they are not read before assignment.
    Order order;
    order = Order(1, 2, SideType::BUY, 3, 4);
    ExpectOrder(order, 1, 2, SideType::BUY, 3, 4);
}

}  // namespace
