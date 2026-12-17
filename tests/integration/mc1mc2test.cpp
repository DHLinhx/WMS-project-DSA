#include <iostream>
#include <stdexcept>
#include <string>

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

namespace {

struct TestFailure : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

#define REQUIRE(expr)                                                  \
    do {                                                               \
        if (!(expr)) {                                                 \
            throw TestFailure(std::string("Line ") +                   \
                              std::to_string(__LINE__) +               \
                              ": FAILED -> " #expr);                   \
        }                                                              \
    } while (false)

// Mang ket qua nho dung cho callback allocateItem cua OrderDispatchService
struct AllocatedSlice {
    AllocatedBatch data[16];
    int count = 0;
    const AllocatedBatch* begin() const { return data; }
    const AllocatedBatch* end() const { return data + count; }
};

// Mo hinh kho tich hop truc tiep cac thanh phan that cua nhom:
//   HashTable (Linh) + MinHeap/FefoDispatcher/Sorting (Huy) +
//   ExpiryIndex (Dieu) + OrderDispatchService (Hao)
struct MiniWarehouse {
    HashTable<int, Item> items;
    HashTable<int, Batch> batches;
    HashTable<int, BatchMinHeap> fefoHeaps;
    ExpiryIndex expiryIndex;
    OrderDispatchService orderService;

    void addItem(const Item& item) {
        items.insert(item.itemid, item);
    }

    void addBatch(const Batch& batch) {
        batches.insert(batch.batchid, batch);
        Batch* stored = batches.find(batch.batchid);
        REQUIRE(stored != nullptr);

        BatchMinHeap* heap = fefoHeaps.find(batch.itemid);
        if (heap == nullptr) {
            fefoHeaps.insert(batch.itemid, BatchMinHeap());
            heap = fefoHeaps.find(batch.itemid);
        }
        heap->push(stored);
        expiryIndex.insert(*stored);

        Item* item = items.find(batch.itemid);
        if (item != nullptr) {
            item->totalcount += batch.allowcount;
        }
    }

    DispatchResult dispatchNext(int today) {
        auto canFulfill = [&](int itemId, int qty, int date) {
            BatchMinHeap* heap = fefoHeaps.find(itemId);
            if (heap == nullptr) return false;
            return FefoDispatcher::availableQuantity(*heap, date) >= qty;
        };

        auto allocateItem = [&](int itemId, int qty, int date) {
            AllocatedSlice slice;
            BatchMinHeap* heap = fefoHeaps.find(itemId);
            REQUIRE(heap != nullptr);

            FefoResult res = FefoDispatcher::dispatch(*heap, qty, date);
            REQUIRE(res.success);

            Item* item = items.find(itemId);
            if (item != nullptr) {
                item->totalcount -= res.allocatedTotal;
            }

            for (std::size_t i = 0; i < res.allocationCount; ++i) {
                Batch* b = batches.find(res.allocations[i].batchid);
                REQUIRE(b != nullptr);
                // Dong bo lai allowcount sang ExpiryIndex (Dieu)
                expiryIndex.updateAllowCount(b->expirydate, b->batchid, b->allowcount);
                slice.data[slice.count++] = AllocatedBatch{
                    b->batchid, b->itemid, b->slot, b->expirydate, res.allocations[i].quantity
                };
            }
            return slice;
        };

        return orderService.dispatchNextOrder(today, canFulfill, allocateItem);
    }
};

void seedSampleWarehouse(MiniWarehouse& w) {
    w.addItem(Item{1, "Paracetamol 500mg", "Thuoc", "Hop", 15000, 0, 50});
    w.addItem(Item{2, "Khau trang N95", "VatTu", "Hop", 45000, 0, 100});
    w.addItem(Item{3, "Nuoc muoi sinh ly", "Thuoc", "Chai", 8000, 0, 30});

    // Item 1: tong 200 (B101: 100, B102: 40, B103: 60)
    w.addBatch(Batch{101, 1, "A1", 20270301, 100, 100});
    w.addBatch(Batch{102, 1, "A2", 20270115, 40, 40});
    w.addBatch(Batch{103, 1, "A3", 20270210, 60, 60});

    // Item 2: tong 200
    w.addBatch(Batch{201, 2, "B1", 20270630, 200, 200});

    // Item 3: B301 da qua han so voi 20261217, B302 con han (15)
    w.addBatch(Batch{301, 3, "C1", 20261201, 30, 30});
    w.addBatch(Batch{302, 3, "C2", 20270115, 15, 15});
}

// 1. MC1: Tra cuu chinh xac theo itemid tren HashTable (Linh)
void testMc1ExactLookupAndUpdate() {
    MiniWarehouse w;
    seedSampleWarehouse(w);

    Item* it1 = w.items.find(1);
    REQUIRE(it1 != nullptr);
    REQUIRE(it1->itemname == "Paracetamol 500mg");
    REQUIRE(it1->totalcount == 200);

    REQUIRE(w.items.find(999) == nullptr);

    // Them vat tu moi va cap nhat
    w.addItem(Item{4, "Bong gon", "VatTu", "Goi", 12000, 10, 5});
    Item* it4 = w.items.find(4);
    REQUIRE(it4 != nullptr && it4->totalcount == 10);
}

// 2. End-to-end: OrderDispatchService (Hao) + FefoDispatcher/MinHeap (Huy)
//    Xuat FEFO trai nhieu lo + huy don O(1) + tu choi don vuot ton
void testEndToEndFefoAndOrderCancelAndReject() {
    MiniWarehouse w;
    seedSampleWarehouse(w);

    ApplyOrder o1{1, "NV01", ApplyOrderStatus::pending, {{1, 130}}, "2026-12-17"};
    ApplyOrder o2{2, "NV02", ApplyOrderStatus::pending, {{2, 50}}, "2026-12-17"};
    ApplyOrder o3{3, "NV03", ApplyOrderStatus::pending, {{1, 100}}, "2026-12-17"};

    REQUIRE(w.orderService.submitOrder(o1));
    REQUIRE(w.orderService.submitOrder(o2));
    REQUIRE(w.orderService.submitOrder(o3));

    // Huy don o2 trong O(1) truoc khi duyet
    REQUIRE(w.orderService.cancelOrder(2));
    REQUIRE(w.orderService.pendingCount() == 2);

    // Duyet don o1: xuat 130 cua Item 1 -> 40 (B102) + 60 (B103) + 30 (B101)
    DispatchResult r1 = w.dispatchNext(20261217);
    REQUIRE(r1.success);
    REQUIRE(r1.applyOrder.applyid == 1);
    REQUIRE(r1.outOrder.allocatedbatches.size() == 3);
    REQUIRE(r1.outOrder.allocatedbatches[0].batchid == 102 && r1.outOrder.allocatedbatches[0].allocatedcount == 40);
    REQUIRE(r1.outOrder.allocatedbatches[1].batchid == 103 && r1.outOrder.allocatedbatches[1].allocatedcount == 60);
    REQUIRE(r1.outOrder.allocatedbatches[2].batchid == 101 && r1.outOrder.allocatedbatches[2].allocatedcount == 30);

    REQUIRE(w.batches.find(102)->allowcount == 0);
    REQUIRE(w.batches.find(103)->allowcount == 0);
    REQUIRE(w.batches.find(101)->allowcount == 70);
    REQUIRE(w.items.find(1)->totalcount == 70);

    // Duyet don o3 (bo qua o2 da huy): xin 100 nhung Item 1 chi con 70 -> rejected, khong tru gi
    DispatchResult r3 = w.dispatchNext(20261217);
    REQUIRE(!r3.success);
    REQUIRE(r3.applyOrder.applyid == 3);
    REQUIRE(r3.applyOrder.status == ApplyOrderStatus::rejected);
    REQUIRE(w.batches.find(101)->allowcount == 70);
    REQUIRE(w.items.find(1)->totalcount == 70);
}

// 3. Lo qua han khong duoc xuat kho
void testExpiredBatchSkippedInDispatch() {
    MiniWarehouse w;
    seedSampleWarehouse(w);

    // Item 3 co B301 (30, qua han 20261201) va B302 (15, con han)
    ApplyOrder tooMuch{10, "NV01", ApplyOrderStatus::pending, {{3, 20}}, "2026-12-17"};
    ApplyOrder okOrder{11, "NV01", ApplyOrderStatus::pending, {{3, 15}}, "2026-12-17"};
    REQUIRE(w.orderService.submitOrder(tooMuch));
    REQUIRE(w.orderService.submitOrder(okOrder));

    DispatchResult rFail = w.dispatchNext(20261217);
    REQUIRE(!rFail.success);
    REQUIRE(w.batches.find(301)->allowcount == 30);

    DispatchResult rOk = w.dispatchNext(20261217);
    REQUIRE(rOk.success);
    REQUIRE(rOk.outOrder.allocatedbatches.size() == 1);
    REQUIRE(rOk.outOrder.allocatedbatches[0].batchid == 302);
    REQUIRE(w.batches.find(302)->allowcount == 0);
    REQUIRE(w.batches.find(301)->allowcount == 30);  // Lo qua han giu nguyen
}

// 4. MC2 khoang (ExpiryIndex cua Dieu) & dong bo sau khi xuat FEFO
void testMc2RangeQueryAndSyncAfterDispatch() {
    MiniWarehouse w;
    seedSampleWarehouse(w);

    // Truoc khi xuat: trong [20270101, 20270228] co B102 (20270115), B302 (20270115), B103 (20270210)
    auto before = w.expiryIndex.queryRange(20270101, 20270228, true);
    REQUIRE(before.size() == 3);
    REQUIRE(before[0].batchid == 102);
    REQUIRE(before[1].batchid == 302);
    REQUIRE(before[2].batchid == 103);

    // Xuat 100 cua Item 1 -> het sach B102 va B103
    ApplyOrder o{20, "NV01", ApplyOrderStatus::pending, {{1, 100}}, "2026-12-17"};
    REQUIRE(w.orderService.submitOrder(o));
    REQUIRE(w.dispatchNext(20261217).success);

    // Sau khi xuat: loc onlyAvailable=true chi con B302
    auto after = w.expiryIndex.queryRange(20270101, 20270228, true);
    REQUIRE(after.size() == 1);
    REQUIRE(after[0].batchid == 302);

    // Kiem tra bien: from == to va khoang nguoc from > to
    auto exact = w.expiryIndex.queryRange(20270115, 20270115, true);
    REQUIRE(exact.size() == 1 && exact[0].batchid == 302);
    REQUIRE(w.expiryIndex.queryRange(20271231, 20270101, true).empty());
}

// 5. Canh bao ton thap (MinHeap + ItemLowStockLess) & Bao cao sap xep (Sorting)
void testLowStockAlertAndSortedBatchReport() {
    MiniWarehouse w;
    seedSampleWarehouse(w);

    // Item 1: slack = 200-50=150; Item 2: 200-100=100; Item 3: 45-30=15 -> Item 3 uu tien nhat
    MinHeap<Item, ItemLowStockLess> alertHeap;
    alertHeap.push(*w.items.find(1));
    alertHeap.push(*w.items.find(2));
    alertHeap.push(*w.items.find(3));
    REQUIRE(alertHeap.pop().itemid == 3);
    REQUIRE(alertHeap.pop().itemid == 2);
    REQUIRE(alertHeap.pop().itemid == 1);

    // Bao cao sap xep cac lo bang mergeSort (Huy) + BatchFefoLess (Linh)
    Batch report[] = {
        *w.batches.find(101),
        *w.batches.find(102),
        *w.batches.find(103),
        *w.batches.find(301),
    };
    mergeSort(report, 4, BatchFefoLess());
    REQUIRE(report[0].batchid == 301);
    REQUIRE(report[1].batchid == 102);
    REQUIRE(report[2].batchid == 103);
    REQUIRE(report[3].batchid == 101);
}

struct TestCase {
    const char* name;
    void (*fn)();
};

}  // namespace

int main() {
    const TestCase tests[] = {
        {"Mc1ExactLookupAndUpdate", testMc1ExactLookupAndUpdate},
        {"EndToEndFefoAndOrderCancelAndReject", testEndToEndFefoAndOrderCancelAndReject},
        {"ExpiredBatchSkippedInDispatch", testExpiredBatchSkippedInDispatch},
        {"Mc2RangeQueryAndSyncAfterDispatch", testMc2RangeQueryAndSyncAfterDispatch},
        {"LowStockAlertAndSortedBatchReport", testLowStockAlertAndSortedBatchReport},
    };
    const int totalTests = static_cast<int>(sizeof(tests) / sizeof(tests[0]));

    int passed = 0;
    int failed = 0;
    for (int i = 0; i < totalTests; ++i) {
        try {
            tests[i].fn();
            std::cout << "[ PASS ] " << tests[i].name << '\n';
            ++passed;
        } catch (const TestFailure& e) {
            std::cout << "[ FAIL ] " << tests[i].name << " -> " << e.what() << '\n';
            ++failed;
        } catch (const std::exception& e) {
            std::cout << "[ FAIL ] " << tests[i].name << " -> unexpected exception: " << e.what() << '\n';
            ++failed;
        }
    }

    std::cout << "\nSummary: " << passed << "/" << totalTests
              << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
