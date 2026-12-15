#include <cassert>
#include <iostream>

#include "../../core/ds/hashtable.hpp"
#include "../../core/service/OrderDispatchService.hpp"
#include "../../presentation/api/JsonSerializer.hpp"

struct BatchSlice {
    AllocatedBatch data[4];
    int count = 0;
    const AllocatedBatch* begin() const { return data; }
    const AllocatedBatch* end() const { return data + count; }
};

int main() {
    OrderDispatchService service;

    ApplyOrder badOrder;
    badOrder.applyid = 0;
    assert(!service.submitOrder(badOrder));

    ApplyOrder o1{101, "NV01", ApplyOrderStatus::pending, {{1, 10}}, "2026-12-14"};
    ApplyOrder o2{102, "NV02", ApplyOrderStatus::pending, {{1, 5}}, "2026-12-14"};
    ApplyOrder o3{103, "NV03", ApplyOrderStatus::pending, {{1, 5}, {2, 99}}, "2026-12-14"};

    assert(service.submitOrder(o1));
    assert(service.submitOrder(o2));
    assert(service.submitOrder(o3));
    assert(!service.submitOrder(o1)); 
    assert(service.pendingCount() == 3);

    assert(service.cancelOrder(102));
    assert(!service.cancelOrder(102)); 
    assert(service.pendingCount() == 2);
    assert(service.findPendingOrder(102) == nullptr);

    HashTable<int, int> stock;
    stock.insert(1, 20);
    stock.insert(2, 10);

    auto canFulfill = [&](int itemId, int qty, int /*today*/) {
        int* cur = stock.find(itemId);
        return cur != nullptr && *cur >= qty;
    };
    auto allocateItem = [&](int itemId, int qty, int /*today*/) {
        int* cur = stock.find(itemId);
        assert(cur != nullptr);
        *cur -= qty;
        BatchSlice slice;
        slice.data[0] = AllocatedBatch{1000 + itemId, itemId, "A-01", 20261231, qty};
        slice.count = 1;
        return slice;
    };

    DispatchResult r1 = service.dispatchNextOrder(20261214, canFulfill, allocateItem);
    assert(r1.success);
    assert(r1.applyOrder.applyid == 101);
    assert(r1.applyOrder.status == ApplyOrderStatus::dispatched);
    assert(r1.outOrder.outid == 1);
    assert(r1.outOrder.allocatedbatches.size() == 1);
    assert(*stock.find(1) == 10);

    DispatchResult r2 = service.dispatchNextOrder(20261214, canFulfill, allocateItem);
    assert(!r2.success);
    assert(r2.applyOrder.applyid == 103);
    assert(r2.applyOrder.status == ApplyOrderStatus::rejected);
    assert(*stock.find(1) == 10); // Vẫn giữ nguyên 10 (atomic!)
    assert(service.pendingCount() == 0);
    std::string outJson = JsonSerializer::toJson(r1.outOrder);
    assert(outJson.find("\"applyid\":101") != std::string::npos);

    std::string outListJson = JsonSerializer::toJson(service.getOutOrders());
    assert(outListJson.find("\"outid\":1") != std::string::npos);

    std::cout << "[PASS] All OrderDispatchService tests passed!" << std::endl;
    return 0;
}