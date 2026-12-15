#include <algorithm>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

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

void testRandomInsertAndPopReturnsAscendingOrder() {
    std::mt19937 rng(20261213);
    std::uniform_int_distribution<int> dist(-5000, 5000);
    std::vector<int> input;
    MinHeap<int> h;

    for (int i = 0; i < 1000; ++i) {
        int v = dist(rng);
        input.push_back(v);
        h.push(v);
        if (i % 50 == 0) REQUIRE(h.isValidHeap());
    }

    std::vector<int> expected = input;
    std::sort(expected.begin(), expected.end());

    std::vector<int> actual;
    while (!h.isEmpty()) {
        actual.push_back(h.pop());
    }
    REQUIRE(actual == expected);
}

void testDuplicateExpiryDatesTieBreakByBatchId() {
    MinHeap<Batch, BatchFefoLess> h;
    h.push(Batch{5, 1, "A1", 20270110, 10, 10});
    h.push(Batch{2, 1, "A2", 20270110, 10, 10});
    h.push(Batch{9, 1, "A3", 20261231, 10, 10});
    h.push(Batch{1, 1, "A4", 20270110, 10, 10});
    h.push(Batch{3, 1, "A5", 20270301, 10, 10});

    REQUIRE(h.isValidHeap());
    REQUIRE(h.pop().batchid == 9);  // 20261231 sớm nhất
    REQUIRE(h.pop().batchid == 1);  // 3 lô trùng 20270110 -> theo batchid tăng dần
    REQUIRE(h.pop().batchid == 2);
    REQUIRE(h.pop().batchid == 5);
    REQUIRE(h.pop().batchid == 3);  // 20270301 muộn nhất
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
    REQUIRE(h.pop().itemCode == "IT-B");  // trùng totalCount=3 -> theo itemCode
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
    std::vector<int> v = {9, 4, 7, 1, 8, 2, 6, 3, 5};
    MinHeap<int> h;
    h.assign(v.begin(), v.end());
    REQUIRE(h.size() == 9);
    REQUIRE(h.isValidHeap());

    std::size_t removed = h.removeIf([](int x) { return x % 2 == 0; });
    REQUIRE(removed == 4);
    REQUIRE(h.size() == 5);
    REQUIRE(h.isValidHeap());
    for (int expected : {1, 3, 5, 7, 9}) {
        REQUIRE(h.pop() == expected);
    }
}

void testCopyAndMoveIndependence() {
    MinHeap<int> a;
    for (int v : {5, 1, 3}) a.push(v);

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
    std::vector<Batch> batches = {
        {1, 10, "A1", 20270301, 30, 30},
        {2, 10, "A2", 20270115, 10, 10},
        {3, 10, "A3", 20270220, 20, 20},
    };
    BatchMinHeap h;
    for (auto& b : batches) h.push(&b);

    FefoResult r = FefoDispatcher::dispatch(h, 35, 20261213);
    REQUIRE(r.success);
    REQUIRE(r.status == FefoStatus::Success);
    REQUIRE(r.allocatedTotal == 35);
    REQUIRE(r.allocations.size() == 3);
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
    std::vector<Batch> batches = {
        {1, 10, "A1", 20270101, 5, 5},
        {2, 10, "A2", 20270201, 7, 7},
    };
    BatchMinHeap h;
    for (auto& b : batches) h.push(&b);

    FefoResult r = FefoDispatcher::dispatch(h, 13, 20261213);
    REQUIRE(!r.success);
    REQUIRE(r.status == FefoStatus::InsufficientStock);
    REQUIRE(r.allocatedTotal == 0);
    REQUIRE(r.availableTotal == 12);
    REQUIRE(batches[0].allowcount == 5);
    REQUIRE(batches[1].allowcount == 7);
    REQUIRE(h.size() == 2);
    REQUIRE(h.peek()->batchid == 1);
}

void testFefoSkipsExpiredAndZeroBatches() {
    std::vector<Batch> batches = {
        {1, 10, "A1", 20261201, 10, 10},  // quá hạn (< 20261213)
        {2, 10, "A2", 20261220, 10, 0},   // allowcount == 0
        {3, 10, "A3", 20270101, 10, 10},  // hợp lệ
    };
    BatchMinHeap h;
    for (auto& b : batches) h.push(&b);

    FefoResult r = FefoDispatcher::dispatch(h, 6, 20261213);
    REQUIRE(r.success);
    REQUIRE(r.discardedBatches == 2);
    REQUIRE(r.allocations.size() == 1);
    REQUIRE(r.allocations[0].batchid == 3 && r.allocations[0].quantity == 6);
    REQUIRE(batches[0].allowcount == 10);  // lô quá hạn không bị trừ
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
    const std::vector<TestCase> tests = {
        {"EmptyHeapThrowsOnPeekAndPop", testEmptyHeapThrowsOnPeekAndPop},
        {"SingleElementPushPeekPop", testSingleElementPushPeekPop},
        {"RandomInsertAndPopReturnsAscendingOrder", testRandomInsertAndPopReturnsAscendingOrder},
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

    int passed = 0;
    int failed = 0;
    for (const auto& tc : tests) {
        try {
            tc.fn();
            std::cout << "[ PASS ] " << tc.name << '\n';
            ++passed;
        } catch (const TestFailure& e) {
            std::cout << "[ FAIL ] " << tc.name << " -> " << e.what() << '\n';
            ++failed;
        } catch (const std::exception& e) {
            std::cout << "[ FAIL ] " << tc.name << " -> unexpected exception: " << e.what() << '\n';
            ++failed;
        }
    }

    std::cout << "\nSummary: " << passed << "/" << tests.size()
              << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
