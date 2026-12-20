#include <cassert>
#include <iostream>

#include "../../core/algorithm/fefodispatcher.hpp"
#include "../../core/algorithm/sorting.hpp"
#include "../../core/ds/ExpiryIndex.hpp"
#include "../../core/ds/hashtable.hpp"
#include "../../core/ds/minheap.hpp"
#include "../../core/model/applyorder.hpp"
#include "../../core/model/batch.hpp"
#include "../../core/model/item.hpp"
#include "../../core/model/outorder.hpp"
#include "../../core/service/OrderDispatchService.hpp"

struct AllocatedSlice {
    AllocatedBatch data[16];
    int count = 0;
    const AllocatedBatch* begin() const { return data; }
    const AllocatedBatch* end() const { return data + count; }
};

void addBatchToWarehouse(HashTable<int, Item>& items,
                         HashTable<int, Batch>& batches,
                         HashTable<int, BatchMinHeap>& heaps,
                         ExpiryIndex& expiryIndex,
                         const Batch& b) {
    batches.insert(b.batchid, b);
    Batch* stored = batches.find(b.batchid);

    BatchMinHeap* heap = heaps.find(b.itemid);
    if (heap == nullptr) {
        heaps.insert(b.itemid, BatchMinHeap());
        heap = heaps.find(b.itemid);
    }
    heap->push(stored);
    expiryIndex.insert(*stored);

    Item* it = items.find(b.itemid);
    if (it != nullptr) {
        it->totalcount += b.allowcount;
    }
}

int main() {
    HashTable<int, Item> items;
    HashTable<int, Batch> batches;
    HashTable<int, BatchMinHeap> heaps;
    ExpiryIndex expiryIndex;
    OrderDispatchService orderService;

    // Nap du lieu mau
    items.insert(1, Item{1, "Paracetamol 500mg", "Thuoc", "Hop", 15000, 0, 50});
    items.insert(2, Item{2, "Khau trang N95", "VatTu", "Hop", 45000, 0, 100});
    items.insert(3, Item{3, "Nuoc muoi sinh ly", "Thuoc", "Chai", 8000, 0, 30});

    addBatchToWarehouse(items, batches, heaps, expiryIndex, Batch{101, 1, "A1", 20270301, 100, 100});
    addBatchToWarehouse(items, batches, heaps, expiryIndex, Batch{102, 1, "A2", 20270115, 40, 40});
    addBatchToWarehouse(items, batches, heaps, expiryIndex, Batch{103, 1, "A3", 20270210, 60, 60});
    addBatchToWarehouse(items, batches, heaps, expiryIndex, Batch{201, 2, "B1", 20270630, 200, 200});
    addBatchToWarehouse(items, batches, heaps, expiryIndex, Batch{301, 3, "C1", 20261201, 30, 30});
    addBatchToWarehouse(items, batches, heaps, expiryIndex, Batch{302, 3, "C2", 20270115, 15, 15});

    // 1. MC1: Tra cuu vat tu theo ma
    Item* found = items.find(1);
    assert(found != nullptr);
    assert(found->totalcount == 200);
    assert(items.find(999) == nullptr);

    // 2. Gui don, huy don O(1), va xuat FEFO qua nhieu lo
    ApplyOrder o1{1, "NV01", ApplyOrderStatus::pending, {{1, 130}}, "2026-12-17"};
    ApplyOrder o2{2, "NV02", ApplyOrderStatus::pending, {{2, 50}}, "2026-12-17"};
    ApplyOrder o3{3, "NV03", ApplyOrderStatus::pending, {{1, 100}}, "2026-12-17"};
    assert(orderService.submitOrder(o1));
    assert(orderService.submitOrder(o2));
    assert(orderService.submitOrder(o3));
    assert(orderService.cancelOrder(2));

    auto canFulfill = [&](int itemId, int qty, int today) {
        BatchMinHeap* hp = heaps.find(itemId);
        if (hp == nullptr) return false;
        return FefoDispatcher::availableQuantity(*hp, today) >= qty;
    };

    auto allocateItem = [&](int itemId, int qty, int today) {
        AllocatedSlice slice;
        BatchMinHeap* hp = heaps.find(itemId);
        FefoResult res = FefoDispatcher::dispatch(*hp, qty, today);
        assert(res.success);

        Item* it = items.find(itemId);
        if (it != nullptr) it->totalcount -= res.allocatedTotal;

        for (std::size_t i = 0; i < res.allocationCount; i++) {
            Batch* b = batches.find(res.allocations[i].batchid);
            expiryIndex.updateAllowCount(b->expirydate, b->batchid, b->allowcount);
            slice.data[slice.count++] = AllocatedBatch{
                b->batchid, b->itemid, b->slot, b->expirydate, res.allocations[i].quantity
            };
        }
        return slice;
    };

    // Duyet don 1 (xuat 130 -> lay 40 o B102, 60 o B103, 30 o B101)
    DispatchResult r1 = orderService.dispatchNextOrder(20261217, canFulfill, allocateItem);
    assert(r1.success);
    assert(r1.outOrder.allocatedbatches.size() == 3);
    assert(r1.outOrder.allocatedbatches[0].batchid == 102);
    assert(r1.outOrder.allocatedbatches[1].batchid == 103);
    assert(r1.outOrder.allocatedbatches[2].batchid == 101);
    assert(items.find(1)->totalcount == 70);

    // Duyet don 3 (xin 100 nhung chi con 70 -> tu choi, khong tru gi)
    DispatchResult r3 = orderService.dispatchNextOrder(20261217, canFulfill, allocateItem);
    assert(!r3.success);
    assert(r3.applyOrder.status == ApplyOrderStatus::rejected);
    assert(items.find(1)->totalcount == 70);

    // 3. MC2 khoang: sau khi xuat het B102 va B103, chi con B302 trong [20270101, 20270228]
    auto inRange = expiryIndex.queryRange(20270101, 20270228, true);
    assert(inRange.size() == 1);
    assert(inRange[0].batchid == 302);
    assert(expiryIndex.queryRange(20271231, 20270101, true).empty());

    // 4. Lo qua han (B301 han 20261201) khong duoc xuat
    ApplyOrder o4{4, "NV01", ApplyOrderStatus::pending, {{3, 20}}, "2026-12-17"};
    assert(orderService.submitOrder(o4));
    assert(!orderService.dispatchNextOrder(20261217, canFulfill, allocateItem).success);

    // 5. Canh bao ton thap (MinHeap) va sap xep bao cao (mergeSort)
    MinHeap<Item, ItemLowStockLess> alertHeap;
    alertHeap.push(*items.find(1));  // 70 - 50 = 20
    alertHeap.push(*items.find(2));  // 200 - 100 = 100
    alertHeap.push(*items.find(3));  // 45 - 30 = 15 (uu tien nhat)
    assert(alertHeap.pop().itemid == 3);

    Batch report[] = {*batches.find(101), *batches.find(102), *batches.find(301)};
    mergeSort(report, 3, BatchFefoLess());
    assert(report[0].batchid == 301);
    assert(report[1].batchid == 102);
    assert(report[2].batchid == 101);

    std::cout << "[PASS] All MC1/MC2 integration tests passed!" << std::endl;
    return 0;
}
