#ifndef BATCH_HPP
#define BATCH_HPP

#include <string>

struct Batch {
    int batchid = 0;      
    int itemid = 0;        
    std::string slot;      
    int expirydate = 0;    //YYYYMMDD
    int initialcount = 0; 
    int allowcount = 0;   
};

//So sanh cho MinHeap & Sorting: lô hết hạn sớm nhất đứng đầu
struct BatchFefoLess {
    bool operator()(const Batch& a, const Batch& b) const {
        if (a.expirydate != b.expirydate) return a.expirydate < b.expirydate;
        return a.batchid < b.batchid;
    }
};

#endif