#ifndef APPLY_ORDER_HPP
#define APPLY_ORDER_HPP

#include <string>
#include "../ds/DynamicArray.hpp"

enum class ApplyOrderStatus {
    pending,    
    dispatched, 
    cancelled,
    rejected   
};

struct ApplyOrderItem {
    int itemid = 0;          // FK -> Item::itemid
    int requestedcount = 0;  // Số lượng yêu cầu xuất
};

struct ApplyOrder {
    int applyid = 0; 
    std::string requesterid;
    ApplyOrderStatus status = ApplyOrderStatus::pending;
    DynamicArray<ApplyOrderItem> items;
    std::string createdat;  //vd:2026-12-09
};

#endif