#include <cassert>
#include <iostream>
#include <unordered_map>
#include <vector>

#include "../../core/service/OrderDispatchService.hpp"
#include "../../presentation/api/JsonSerializer.hpp"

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

    std::unordered_map<int, int> stock = {{1, 20}, {2, 10}};
    auto canFulfill = [&](int itemId, int qty, int /*today*/) {
        return stock[itemId] >= qty;
    };
    auto allocateItem = [&](int itemId, int qty, int /*today*/) {
        stock[itemId] -= qty;
        return std::vector<AllocatedBatch>{AllocatedBatch{1000 + itemId, itemId, "A-01", 20261231, qty}};
    };

    DispatchResult r1 = service.dispatchNextOrder(20261214, canFulfill, allocateItem);
    assert(r1.success);
    assert(r1.applyOrder.applyid == 101);
    assert(r1.applyOrder.status == ApplyOrderStatus::dispatched);
    assert(r1.outOrder.outid == 1);
    assert(r1.outOrder.allocatedbatches.size() == 1);
    assert(stock[1] == 10);

    DispatchResult r2 = service.dispatchNextOrder(20261214, canFulfill, allocateItem);
    assert(!r2.success);
    assert(r2.applyOrder.applyid == 103);
    assert(r2.applyOrder.status == ApplyOrderStatus::rejected);
    assert(stock[1] == 10); // Vẫn giữ nguyên 10 (atomic!)
    assert(service.pendingCount() == 0);
    std::string outJson = JsonSerializer::toJson(r1.outOrder);
    assert(outJson.find("\"applyid\":101") != std::string::npos);

    std::cout << "[PASS] All OrderDispatchService tests passed!" << std::endl;
    return 0;
}