#ifndef ITEM_HPP
#define ITEM_HPP

#include <string>

struct Item {
    int itemid = 0;           
    std::string itemname;     
    std::string category;
    std::string unit;         
    long long price = 0;      
    int totalcount = 0;      
    int remindthreshold = 0;  

    bool isLowStock() const {
        return totalcount <= remindthreshold;
    }
};

// So sanhs cho MinHeap cảnh báo tồn kho thấp: vật tư thiếu nhiều nhất đứng đầu
struct ItemLowStockLess {
    bool operator()(const Item& a, const Item& b) const {
        int slackA = a.totalcount - a.remindthreshold;
        int slackB = b.totalcount - b.remindthreshold;
        if (slackA != slackB) return slackA < slackB;
        if (a.totalcount != b.totalcount) return a.totalcount < b.totalcount;
        return a.itemid < b.itemid;
    }
};

#endif