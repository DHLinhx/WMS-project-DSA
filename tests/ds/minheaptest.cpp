#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

#include "../../core/algorithm/fefodispatcher.hpp"
#include "../../core/ds/minheap.hpp"
#include "../../core/model/batch.hpp"
#include "../../core/model/item.hpp"

int main() {
    // 1. Test heap rong: peek va pop phai bao loi
    MinHeap<int> h;
    assert(h.isEmpty());
    assert(h.size() == 0);
    bool threw = false;
    try {
        h.pop();
    } catch (const std::out_of_range&) {
        threw = true;
    }
    assert(threw);

    // 2. Test heap 1 phan tu
    h.push(42);
    assert(h.size() == 1);
    assert(h.peek() == 42);
    assert(h.pop() == 42);
    assert(h.isEmpty());

    // 3. Test push nhieu so va pop ra tang dan
    int nums[] = {30, 10, 50, 20, 40, 5, 25};
    for (int i = 0; i < 7; i++) {
        h.push(nums[i]);
    }
    assert(h.isValidHeap());
    int expected[] = {5, 10, 20, 25, 30, 40, 50};
    for (int i = 0; i < 7; i++) {
        assert(h.pop() == expected[i]);
    }

    // 4. Test gian mang khi vuot dung luong ban dau
    MinHeap<int> small(std::less<int>(), 2);
    for (int i = 20; i >= 1; i--) {
        small.push(i);
    }
    assert(small.size() == 20);
    assert(small.isValidHeap());
    assert(small.peek() == 1);

    // 5. Test nhieu lo trung ngay het han (uu tien batchid nho hon)
    MinHeap<Batch, BatchFefoLess> batchHeap;
    batchHeap.push(Batch{5, 1, "A1", 20270110, 10, 10});
    batchHeap.push(Batch{2, 1, "A2", 20270110, 10, 10});
    batchHeap.push(Batch{9, 1, "A3", 20261231, 10, 10});
    batchHeap.push(Batch{1, 1, "A4", 20270110, 10, 10});

    assert(batchHeap.pop().batchid == 9);
    assert(batchHeap.pop().batchid == 1);
    assert(batchHeap.pop().batchid == 2);
    assert(batchHeap.pop().batchid == 5);

    // 6. Test comparator canh bao ton thap (ItemLowStockLess)
    MinHeap<Item, ItemLowStockLess> alertHeap;
    alertHeap.push(Item{1, "Thuoc A", "Thuoc", "Hop", 1000, 50, 10});  // du 40
    alertHeap.push(Item{2, "Thuoc B", "Thuoc", "Hop", 1000, 5, 20});   // thieu 15
    alertHeap.push(Item{3, "Thuoc C", "Thuoc", "Hop", 1000, 12, 10});  // du 2
    assert(alertHeap.pop().itemid == 2);
    assert(alertHeap.pop().itemid == 3);
    assert(alertHeap.pop().itemid == 1);

    // 7. Test removeIf va assign
    int arr[] = {9, 4, 7, 1, 8, 2};
    MinHeap<int> h2;
    h2.assign(arr, 6);
    assert(h2.isValidHeap());
    assert(h2.peek() == 1);
    h2.removeIf([](int x) { return x % 2 == 0; });
    assert(h2.size() == 3);
    assert(h2.pop() == 1);
    assert(h2.pop() == 7);
    assert(h2.pop() == 9);
    h2.assign(nullptr, 5);
    assert(h2.isEmpty());
    h2.assign(arr, -1);
    assert(h2.isEmpty());

    // 8. Test FefoDispatcher: xuat qua nhieu lo
    Batch batches[] = {
        {1, 10, "A1", 20270301, 30, 30},
        {2, 10, "A2", 20270115, 10, 10},
        {3, 10, "A3", 20270220, 20, 20},
    };
    BatchMinHeap fefoHeap;
    for (int i = 0; i < 3; i++) fefoHeap.push(&batches[i]);

    FefoResult r1 = FefoDispatcher::dispatch(fefoHeap, 35, 20261213);
    assert(r1.success);
    assert(r1.allocatedTotal == 35);
    assert(r1.allocationCount == 3);
    assert(r1.allocations[0].batchid == 2 && r1.allocations[0].quantity == 10);
    assert(r1.allocations[1].batchid == 3 && r1.allocations[1].quantity == 20);
    assert(r1.allocations[2].batchid == 1 && r1.allocations[2].quantity == 5);
    assert(batches[0].allowcount == 25);

    // 9. Test FefoDispatcher: khong du ton -> khong tru gi
    FefoResult rFail = FefoDispatcher::dispatch(fefoHeap, 100, 20261213);
    assert(!rFail.success);
    assert(rFail.status == FefoStatus::InsufficientStock);
    assert(batches[0].allowcount == 25);

    // 10. Test FefoDispatcher: bo qua lo qua han va so luong <= 0
    Batch mixed[] = {
        {11, 20, "B1", 20261201, 10, 10},  // qua han
        {12, 20, "B2", 20270101, 10, 0},   // het hang
        {13, 20, "B3", 20270201, 10, 10},  // hop le
    };
    BatchMinHeap fefoHeap2;
    for (int i = 0; i < 3; i++) fefoHeap2.push(&mixed[i]);

    FefoResult r2 = FefoDispatcher::dispatch(fefoHeap2, 6, 20261213);
    assert(r2.success);
    assert(r2.allocations[0].batchid == 13);
    assert(mixed[0].allowcount == 10);
    assert(mixed[2].allowcount == 4);

    assert(FefoDispatcher::dispatch(fefoHeap2, 0).status == FefoStatus::InvalidQuantity);

    std::cout << "[PASS] All MinHeap and FefoDispatcher tests passed!" << std::endl;
    return 0;
}
