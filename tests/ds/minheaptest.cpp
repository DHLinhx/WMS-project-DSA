#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

#include "../../core/algorithm/fefodispatcher.hpp"
#include "../../core/ds/minheap.hpp"
#include "../../core/model/batch.hpp"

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

#define REQUIRE_THROWS(expr, ExType)                                   \
    do {                                                               \
        bool thrown_ = false;                                          \
        try {                                                          \
            (void)(expr);                                              \
        } catch (const ExType&) {                                      \
            thrown_ = true;                                            \
        }                                                              \
        REQUIRE(thrown_);                                              \
    } while (false)

struct SampleStockItem {
    std::string itemCode;
    int totalCount = 0;
};

struct TotalCountLess {
    bool operator()(const SampleStockItem& a, const SampleStockItem& b) const {
        if (a.totalCount != b.totalCount) return a.totalCount < b.totalCount;
        return a.itemCode < b.itemCode;
    }
};

// --- Test MinHeap ---

void testEmptyHeapThrowsOnPeekAndPop() {
    MinHeap<int> h;
    REQUIRE(h.isEmpty());
    REQUIRE(h.size() == 0);
    REQUIRE(h.isValidHeap());
    REQUIRE_THROWS(h.peek(), std::out_of_range);
    REQUIRE_THROWS(h.pop(), std::out_of_range);
}

void testSingleElementPushPeekPop() {
    MinHeap<int> h;
    h.push(42);
    REQUIRE(!h.isEmpty());
    REQUIRE(h.size() == 1);
    REQUIRE(h.peek() == 42);
    REQUIRE(h.pop() == 42);
    REQUIRE(h.isEmpty());
    REQUIRE_THROWS(h.pop(), std::out_of_range);
}

void testManyValuesPopInAscendingOrder() {
    MinHeap<int> h;
    long long expectedSum = 0;
    const int n = 1000;
    // Sinh day gia ngau nhien don gian (LCG) khong can thu vien ngoai
    unsigned int seed = 12345;
    for (int i = 0; i < n; ++i) {
        seed = seed * 1103515245u + 12345u;
        int v = static_cast<int>((seed >> 16) % 10000) - 5000;
        expectedSum += v;
        h.push(v);
        if (i % 50 == 0) REQUIRE(h.isValidHeap());
    }

    int prev = std::numeric_limits<int>::min();
    long long actualSum = 0;
    int popped = 0;
    while (!h.isEmpty()) {
        int cur = h.pop();
        REQUIRE(cur >= prev);
        prev = cur;
        actualSum += cur;
        ++popped;
    }
    REQUIRE(popped == n);
    REQUIRE(actualSum == expectedSum);
}

void testDuplicateExpiryDatesTieBreakByBatchId() {
    MinHeap<Batch, BatchFefoLess> h;
    h.push(Batch{5, 1, "A1", 20270110, 10, 10});
    h.push(Batch{2, 1, "A2", 20270110, 10, 10});
    h.push(Batch{9, 1, "A3", 20261231, 10, 10});
    h.push(Batch{1, 1, "A4", 20270110, 10, 10});
    h.push(Batch{3, 1, "A5", 20270301, 10, 10});

    REQUIRE(h.isValidHeap());
    REQUIRE(h.pop().batchid == 9);
    REQUIRE(h.pop().batchid == 1);
    REQUIRE(h.pop().batchid == 2);
    REQUIRE(h.pop().batchid == 5);
    REQUIRE(h.pop().batchid == 3);
    REQUIRE(h.isEmpty());
}

void testCompareByTotalCountForLowStockAlert() {
    MinHeap<SampleStockItem, TotalCountLess> h;
    h.push({"IT-A", 50});
    h.push({"IT-B", 3});
    h.push({"IT-C", 12});
    h.push({"IT-D", 3});
    h.push({"IT-E", 0});

    REQUIRE(h.isValidHeap());
    REQUIRE(h.pop().itemCode == "IT-E");
    REQUIRE(h.pop().itemCode == "IT-B");
    REQUIRE(h.pop().itemCode == "IT-D");
    REQUIRE(h.pop().itemCode == "IT-C");
    REQUIRE(h.pop().itemCode == "IT-A");
}

void testDynamicResizeBeyondInitialCapacity() {
    MinHeap<int> h(std::less<int>(), 2);
    REQUIRE(h.capacity() == 2);
    for (int i = 100; i >= 1; --i) {
        h.push(i);
    }
    REQUIRE(h.size() == 100);
    REQUIRE(h.capacity() >= 100);
    REQUIRE(h.peek() == 1);
    REQUIRE(h.isValidHeap());
    for (int i = 1; i <= 100; ++i) {
        REQUIRE(h.pop() == i);
    }
}

void testBuildHeapAssignAndRemoveIf() {
    int arr[] = {9, 4, 7, 1, 8, 2, 6, 3, 5};
    MinHeap<int> h;
    h.assign(arr, 9);
    REQUIRE(h.size() == 9);
    REQUIRE(h.isValidHeap());

    std::size_t removed = h.removeIf([](int x) { return x % 2 == 0; });
    REQUIRE(removed == 4);
    REQUIRE(h.size() == 5);
    REQUIRE(h.isValidHeap());
    int expected[] = {1, 3, 5, 7, 9};
    for (int i = 0; i < 5; ++i) {
        REQUIRE(h.pop() == expected[i]);
    }
}

void testCopyAndMoveIndependence() {
    MinHeap<int> a;
    a.push(5);
    a.push(1);
    a.push(3);

    MinHeap<int> b = a;
    REQUIRE(b.pop() == 1);
    REQUIRE(a.size() == 3);
    REQUIRE(a.peek() == 1);

    MinHeap<int> c = std::move(a);
    REQUIRE(c.size() == 3);
    REQUIRE(c.pop() == 1);
}

// --- Test FefoDispatcher ---

void testFefoDispatchAcrossMultipleBatches() {
    Batch batches[] = {
        {1, 10, "A1", 20270301, 30, 30},
        {2, 10, "A2", 20270115, 10, 10},
        {3, 10, "A3", 20270220, 20, 20},
    };
    BatchMinHeap h;
    for (int i = 0; i < 3; ++i) h.push(&batches[i]);

    FefoResult r = FefoDispatcher::dispatch(h, 35, 20261213);
    REQUIRE(r.success);
    REQUIRE(r.status == FefoStatus::Success);
    REQUIRE(r.allocatedTotal == 35);
    REQUIRE(r.allocationCount == 3);
    REQUIRE(r.allocations[0].batchid == 2 && r.allocations[0].quantity == 10);
    REQUIRE(r.allocations[1].batchid == 3 && r.allocations[1].quantity == 20);
    REQUIRE(r.allocations[2].batchid == 1 && r.allocations[2].quantity == 5);
    REQUIRE(batches[1].allowcount == 0);
    REQUIRE(batches[2].allowcount == 0);
    REQUIRE(batches[0].allowcount == 25);
    REQUIRE(h.size() == 1);
    REQUIRE(h.peek()->batchid == 1);
}

void testFefoInsufficientStockRollsBack() {
    Batch batches[] = {
        {1, 10, "A1", 20270101, 5, 5},
        {2, 10, "A2", 20270201, 7, 7},
    };
    BatchMinHeap h;
    for (int i = 0; i < 2; ++i) h.push(&batches[i]);

    FefoResult r = FefoDispatcher::dispatch(h, 13, 20261213);
    REQUIRE(!r.success);
    REQUIRE(r.status == FefoStatus::InsufficientStock);
    REQUIRE(r.allocatedTotal == 0);
    REQUIRE(r.availableTotal == 12);
    REQUIRE(r.allocationCount == 0);
    REQUIRE(batches[0].allowcount == 5);
    REQUIRE(batches[1].allowcount == 7);
    REQUIRE(h.size() == 2);
    REQUIRE(h.peek()->batchid == 1);
}

void testFefoSkipsExpiredAndZeroBatches() {
    Batch batches[] = {
        {1, 10, "A1", 20261201, 10, 10},
        {2, 10, "A2", 20261220, 10, 0},
        {3, 10, "A3", 20270101, 10, 10},
    };
    BatchMinHeap h;
    for (int i = 0; i < 3; ++i) h.push(&batches[i]);

    FefoResult r = FefoDispatcher::dispatch(h, 6, 20261213);
    REQUIRE(r.success);
    REQUIRE(r.discardedBatches == 2);
    REQUIRE(r.allocationCount == 1);
    REQUIRE(r.allocations[0].batchid == 3 && r.allocations[0].quantity == 6);
    REQUIRE(batches[0].allowcount == 10);
    REQUIRE(batches[2].allowcount == 4);
}

void testFefoInvalidQuantityRejected() {
    Batch b{1, 10, "A1", 20270101, 5, 5};
    BatchMinHeap h;
    h.push(&b);

    REQUIRE(FefoDispatcher::dispatch(h, 0).status == FefoStatus::InvalidQuantity);
    REQUIRE(FefoDispatcher::dispatch(h, -4).status == FefoStatus::InvalidQuantity);
    REQUIRE(b.allowcount == 5);
    REQUIRE(h.size() == 1);
}

struct TestCase {
    const char* name;
    void (*fn)();
};

}  // namespace

int main() {
    const TestCase tests[] = {
        {"EmptyHeapThrowsOnPeekAndPop", testEmptyHeapThrowsOnPeekAndPop},
        {"SingleElementPushPeekPop", testSingleElementPushPeekPop},
        {"ManyValuesPopInAscendingOrder", testManyValuesPopInAscendingOrder},
        {"DuplicateExpiryDatesTieBreakByBatchId", testDuplicateExpiryDatesTieBreakByBatchId},
        {"CompareByTotalCountForLowStockAlert", testCompareByTotalCountForLowStockAlert},
        {"DynamicResizeBeyondInitialCapacity", testDynamicResizeBeyondInitialCapacity},
        {"BuildHeapAssignAndRemoveIf", testBuildHeapAssignAndRemoveIf},
        {"CopyAndMoveIndependence", testCopyAndMoveIndependence},
        {"FefoDispatchAcrossMultipleBatches", testFefoDispatchAcrossMultipleBatches},
        {"FefoInsufficientStockRollsBack", testFefoInsufficientStockRollsBack},
        {"FefoSkipsExpiredAndZeroBatches", testFefoSkipsExpiredAndZeroBatches},
        {"FefoInvalidQuantityRejected", testFefoInvalidQuantityRejected},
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
