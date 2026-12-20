#ifndef CORE2_ORDERBOOK
#define CORE2_ORDERBOOK 

#include "Order.hpp"
#include <map>
#include <algorithm> 
#include <mutex> 
#include <unordered_map> 
#include <vector> 

class Orderbook { 
   public:  
   Orderbook(); 
   void insertOrder(Order& order); 
   void deleteOrder(IdType orderId); 
   private:   
   void matchOrder(IdType sellerId, IdType buyerId); 
   void processOrder(IdType orderId); 
   bool canMatch(IdType orderId); 
   
   mutable std::mutex mutex_; 
   std::unordered_map<IdType, Order> orders_; 
   std::vector<IdType> buySide_; 
   std::vector<IdType> sellSide_; 
};   

Orderbook::Orderbook() {}

bool Orderbook::canMatch(IdType orderId) { 
   std::lock_guard<std::mutex> lock(mutex_); 

   auto orderIt = orders_.find(orderId); 
   if (orderIt == orders_.end()) return false; 

   Order& myOrder = orderIt->second; 
   const auto& otherSide = myOrder.Side() == SideType::BUY ? sellSide_ : buySide_; 

   for (IdType otherId : otherSide) { 
      auto otherIt = orders_.find(otherId); 
      if (otherIt == orders_.end()) continue; 

      Order& other = otherIt->second; 
      if (other.Symbol() == myOrder.Symbol() &&
          other.Quantity() == myOrder.Quantity() &&
          other.Price() == myOrder.Price()) return true; 
   }
   return false; 
}

void Orderbook::processOrder(IdType orderId) { 
   std::printf("processOrder() NOT implemented!\n"); 
}

void Orderbook::matchOrder(IdType sellerId, IdType buyerId) { 
   std::lock_guard<std::mutex> lock(mutex_); 

   auto sellerIt = std::find(sellSide_.begin(), sellSide_.end(), sellerId); 
   auto buyerIt = std::find(buySide_.begin(), buySide_.end(), buyerId); 

   if (sellerIt == sellSide_.end() || buyerIt == buySide_.end()) return; 

   processOrder(sellerId); 
   processOrder(buyerId); 

   sellSide_.erase(sellerIt); 
   buySide_.erase(buyerIt); 
}

#endif