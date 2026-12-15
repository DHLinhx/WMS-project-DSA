#include <algorithm>
#include <chrono>
#include <functional>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../core/algorithm/sorting.hpp"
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

std::vector<int> randomInts(std::size_t n, int lo, int hi, unsigned seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> dist(lo, hi);
    std::vector<int> v(n);
    for (auto& x : v) x = dist(rng);
    return v;
}

void checkBothEqualReference(const std::vector<int>& input) {
    std::vector<int> expected = input;
    std::sort(expected.begin(), expected.end());

    std::vector<int> a = input;
    mergeSort(a);
    REQUIRE(a == expected);
    REQUIRE(isSorted(a));

    std::vector<int> b = input;
    quickSort(b);
    REQUIRE(b == expected);
    REQUIRE(isSorted(b));
}

void testEmptySingleAndTwoElements() {
    checkBothEqualReference({});
    checkBothEqualReference({42});
    checkBothEqualReference({2, 1});
    checkBothEqualReference({1, 2});
}

void testAlreadySortedAndReversed() {
    std::vector<int> asc(5000);
    for (int i = 0; i < 5000; ++i) asc[i] = i;
    std::vector<int> desc(asc.rbegin(), asc.rend());

    checkBothEqualReference(asc);
    checkBothEqualReference(desc);
}

void testAllEqualAndManyDuplicates() {
    checkBothEqualReference(std::vector<int>(3000, 7));
    checkBothEqualReference(randomInts(5000, 0, 4, 11));
}

void testRandomSizesAroundCutoff() {
    unsigned seed = 100;
    for (std::size_t n : {3u, 15u, 16u, 17u, 31u, 100u, 1000u, 15000u}) {
        checkBothEqualReference(randomInts(n, -50000, 50000, seed++));
    }
}

void testCustomComparatorDescending() {
    auto v = randomInts(2000, -1000, 1000, 77);
    auto expected = v;
    std::sort(expected.begin(), expected.end(), std::greater<int>());

    auto a = v;
    mergeSort(a, std::greater<int>());
    REQUIRE(a == expected);

    auto b = v;
    quickSort(b, std::greater<int>());
    REQUIRE(b == expected);
}

struct StableRow {
    int key;
    int originalIndex;
};

void testMergeSortIsStable() {
    std::vector<StableRow> rows;
    for (int i = 0; i < 300; ++i) {
        rows.push_back({i % 5, i});
    }
    auto byKey = [](const StableRow& a, const StableRow& b) { return a.key < b.key; };
    mergeSort(rows, byKey);

    REQUIRE(isSorted(rows, byKey));
    for (std::size_t i = 1; i < rows.size(); ++i) {
        if (rows[i].key == rows[i - 1].key) {
            REQUIRE(rows[i].originalIndex > rows[i - 1].originalIndex);
        }
    }
}

void testSortRealBatchModelsWithBatchFefoLess() {
    std::vector<Batch> batches = {
        {5, 1, "A1", 20270301, 20, 20},
        {2, 1, "A2", 20270110, 10, 10},
        {9, 1, "A3", 20261225, 15, 15},
        {1, 1, "A4", 20270110, 30, 30},
        {4, 1, "A5", 20270215, 25, 25},
    };

    auto a = batches;
    mergeSort(a, BatchFefoLess());
    REQUIRE(a[0].batchid == 9);
    REQUIRE(a[1].batchid == 1);
    REQUIRE(a[2].batchid == 2);
    REQUIRE(a[3].batchid == 4);
    REQUIRE(a[4].batchid == 5);

    auto b = batches;
    quickSort(b, BatchFefoLess());
    REQUIRE(b[0].batchid == 9);
    REQUIRE(b[1].batchid == 1);
    REQUIRE(b[2].batchid == 2);
    REQUIRE(b[3].batchid == 4);
    REQUIRE(b[4].batchid == 5);
}

void testLarge100kSortedNoQuadraticBlowup() {
    std::vector<int> v(100000);
    for (int i = 0; i < 100000; ++i) v[i] = i;

    auto t0 = std::chrono::steady_clock::now();
    quickSort(v);
    auto t1 = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();

    REQUIRE(isSorted(v));
    REQUIRE(ms < 2000);
}

struct TestCase {
    const char* name;
    void (*fn)();
};

}  // namespace

int main() {
    const std::vector<TestCase> tests = {
        {"EmptySingleAndTwoElements", testEmptySingleAndTwoElements},
        {"AlreadySortedAndReversed", testAlreadySortedAndReversed},
        {"AllEqualAndManyDuplicates", testAllEqualAndManyDuplicates},
        {"RandomSizesAroundCutoff", testRandomSizesAroundCutoff},
        {"CustomComparatorDescending", testCustomComparatorDescending},
        {"MergeSortIsStable", testMergeSortIsStable},
        {"SortRealBatchModelsWithBatchFefoLess", testSortRealBatchModelsWithBatchFefoLess},
        {"Large100kSortedNoQuadraticBlowup", testLarge100kSortedNoQuadraticBlowup},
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
