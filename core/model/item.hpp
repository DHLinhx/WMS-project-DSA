#ifndef ITEM_HPP
#define ITEM_HPP

#include <string>

class ITEM{
    public:
    Item()=default;
    Item(std::string id,
         std::string name,
         std::string unit,
         std::string category="",
         int min_stock=0);
}