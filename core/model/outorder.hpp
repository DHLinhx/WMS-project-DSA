#ifndef OUT_ORDER_HPP
#define OUT_ORDER_HPP

#include <string>
#include "../ds/DynamicArray.hpp"

enum class OutOrderStatus {
    completed, 
    cancelled   
};

struct AllocatedBatch {
    int batchid = 0;       
    int itemid = 0;         
    std::string slot;        
    int expirydate = 0;      
    int allocatedcount = 0; 
};

struct OutOrder {
    int outid = 0;    // PK: mã phiếu xuất kho
    int applyid = 0;  // FK -> ApplyOrder::applyid
    int outdate = 0;  // Ngày xuất dạng YYYYMMDD
    OutOrderStatus status = OutOrderStatus::completed;
    DynamicArray<AllocatedBatch> allocatedbatches;
};

#endif