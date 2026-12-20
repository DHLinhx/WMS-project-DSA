#ifndef INVENTORY_SERVICE_HPP
#define INVENTORY_SERVICE_HPP

#include <string>

#include "../ds/DynamicArray.hpp"
#include "../model/Item.hpp"
#include "WarehouseEngine.hpp"

class InventoryService {
private:
    WarehouseEngine& engine_;

public:
    InventoryService(WarehouseEngine& engine) : engine_(engine) {}

    const Item* findById(int itemId) const {
        if (itemId <= 0) return nullptr;
        return engine_.findItem(itemId);
    }

    bool addItem(const Item& item) {
        if (item.itemid <= 0 || item.itemname.empty() || item.price < 0 || item.remindthreshold < 0) {
            return false;
        }
        Item newItem = item;
        newItem.totalcount = 0;  
        return engine_.addItem(newItem);
    }

    // 3. Sửa thông tin vật tư (tồn kho giữ nguyên theo các lô)
    bool updateItem(const Item& item) {
        if (item.itemid <= 0 || item.itemname.empty() || item.price < 0 || item.remindthreshold < 0) {
            return false;
        }
        return engine_.updateItem(item);
    }

    // 4. Tìm vật tư theo tiền tố tên (gọi Trie của DIỆU qua WarehouseEngine)
    DynamicArray<Item> searchByPrefix(const std::string& prefix) const {
        DynamicArray<Item> result;
        if (prefix.empty()) return result;

        DynamicArray<int> ids = engine_.searchItemIdsByPrefix(prefix);
        for (int i = 0; i < ids.size(); i++) {
            const Item* item = engine_.findItem(ids[i]);
            if (item != nullptr) {
                result.push_back(*item);
            }
        }
        return result;
    }
};

#endif