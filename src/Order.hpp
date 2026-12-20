#ifndef CORE2_ORDER
#define CORE2_ORDER

#include <cstdint>

/** 
 * @todo: These are ideally implemented as strong-types. 
 * */
using IdType = int32_t; 
using PriceType = uint64_t; 
using QuantityType = uint64_t; 
enum class SideType { BUY, SELL }; 

class Order {
   public: 
   Order(); 
   Order(IdType id, IdType symbol, SideType side, PriceType price, QuantityType quantity); 
   IdType Id(); 
   IdType Symbol();
   SideType Side(); 
   PriceType Price(); 
   QuantityType Quantity(); 

   private:   
   IdType id_;  
   IdType symbol_; 
   SideType side_;
   PriceType price_; 
   QuantityType quantity_; 
};    

Order::Order() {}

Order::Order(IdType id, IdType symbol, SideType side, PriceType price, QuantityType quantity) : 
   id_ { id }, 
   symbol_ { symbol }, 
   side_ { side }, 
   price_ { price }, 
   quantity_ { quantity } {}

IdType Order::Id() { return id_; }
IdType Order::Symbol() { return symbol_; }
SideType Order::Side() { return side_; }
PriceType Order::Price() { return price_; }
QuantityType Order::Quantity() { return quantity_; }

#endif