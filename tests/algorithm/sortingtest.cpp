#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>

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

long long sumArray(const int* arr, int n) {
    long long s = 0;
    for (int i = 0; i < n; ++i) s += arr[i];
    return s;
}

void checkBothSorts(const int* input, int n) {
    long long expectedSum = sumArray(input, n);
    int* a = (n > 0) ? new int[n] : nullptr;
    int* b = (n > 0) ? new int[n] : nullptr;
    for (int i = 0; i < n; ++i) {
        a[i] = input[i];
        b[i] = input[i];
    }

    mergeSort(a, n);
    quickSort(b, n);

    REQUIRE(isSorted(a, n));
    REQUIRE(isSorted(b, n));
    REQUIRE(sumArray(a, n) == expectedSum);
    REQUIRE(sumArray(b, n) == expectedSum);
    for (int i = 0; i < n; ++i) {
        REQUIRE(a[i] == b[i]);
    }

    delete[] a;
    delete[] b;
}

void testEmptySingleAndTwoElements() {
    checkBothSorts(nullptr, 0);
    int one[] = {42};
    checkBothSorts(one, 1);
    int twoDesc[] = {2, 1};
    checkBothSorts(twoDesc, 2);
    int twoAsc[] = {1, 2};
    checkBothSorts(twoAsc, 2);
}

void testAlreadySortedAndReversed() {
    const int n = 2000;
    int* asc = new int[n];
    int* desc = new int[n];
    for (int i = 0; i < n; ++i) {
        asc[i] = i;
        desc[i] = n - 1 - i;
    }
    checkBothSorts(asc, n);
    checkBothSorts(desc, n);
    delete[] asc;
    delete[] desc;
}

void testAllEqualAndManyDuplicates() {
    const int n = 1000;
    int* eq = new int[n];
    int* dup = new int[n];
    for (int i = 0; i < n; ++i) {
        eq[i] = 7;
        dup[i] = (i * 37) % 5;
    }
    checkBothSorts(eq, n);
    checkBothSorts(dup, n);
    delete[] eq;
    delete[] dup;
}

void testPseudoRandomArray() {
    const int n = 5000;
    int* arr = new int[n];
    unsigned int seed = 2026;
    for (int i = 0; i < n; ++i) {
        seed = seed * 1103515245u + 12345u;
        arr[i] = static_cast<int>((seed >> 16) % 20000) - 10000;
    }
    checkBothSorts(arr, n);
    delete[] arr;
}

void testCustomComparatorDescending() {
    int a[] = {3, 9, 1, 7, 5, 9, 2};
    int b[] = {3, 9, 1, 7, 5, 9, 2};
    const int n = 7;

    mergeSort(a, n, std::greater<int>());
    quickSort(b, n, std::greater<int>());

    REQUIRE(isSorted(a, n, std::greater<int>()));
    REQUIRE(isSorted(b, n, std::greater<int>()));
    REQUIRE(a[0] == 9 && a[1] == 9 && a[6] == 1);
    for (int i = 0; i < n; ++i) REQUIRE(a[i] == b[i]);
}

struct StableRow {
    int key;
    int originalIndex;
};

void testMergeSortIsStable() {
    const int n = 200;
    StableRow* rows = new StableRow[n];
    for (int i = 0; i < n; ++i) {
        rows[i] = StableRow{i % 5, i};
    }

    auto byKey = [](const StableRow& a, const StableRow& b) { return a.key < b.key; };
    mergeSort(rows, n, byKey);

    REQUIRE(isSorted(rows, n, byKey));
    for (int i = 1; i < n; ++i) {
        if (rows[i].key == rows[i - 1].key) {
            REQUIRE(rows[i].originalIndex > rows[i - 1].originalIndex);
        }
    }
    delete[] rows;
}

void testSortRealBatchModelsWithBatchFefoLess() {
    Batch a[] = {
        {5, 1, "A1", 20270301, 20, 20},
        {2, 1, "A2", 20270110, 10, 10},
        {9, 1, "A3", 20261225, 15, 15},
        {1, 1, "A4", 20270110, 30, 30},
        {4, 1, "A5", 20270215, 25, 25},
    };
    Batch b[] = {a[0], a[1], a[2], a[3], a[4]};

    mergeSort(a, 5, BatchFefoLess());
    quickSort(b, 5, BatchFefoLess());

    int expectedIds[] = {9, 1, 2, 4, 5};
    for (int i = 0; i < 5; ++i) {
        REQUIRE(a[i].batchid == expectedIds[i]);
        REQUIRE(b[i].batchid == expectedIds[i]);
    }
}

void testLarge100kSorted() {
    const int n = 100000;
    int* arr = new int[n];
    for (int i = 0; i < n; ++i) arr[i] = i;

    quickSort(arr, n);
    REQUIRE(isSorted(arr, n));
    REQUIRE(arr[0] == 0 && arr[n - 1] == n - 1);
    delete[] arr;
}

struct TestCase {
    const char* name;
    void (*fn)();
};

}  // namespace

int main() {
    const TestCase tests[] = {
        {"EmptySingleAndTwoElements", testEmptySingleAndTwoElements},
        {"AlreadySortedAndReversed", testAlreadySortedAndReversed},
        {"AllEqualAndManyDuplicates", testAllEqualAndManyDuplicates},
        {"PseudoRandomArray", testPseudoRandomArray},
        {"CustomComparatorDescending", testCustomComparatorDescending},
        {"MergeSortIsStable", testMergeSortIsStable},
        {"SortRealBatchModelsWithBatchFefoLess", testSortRealBatchModelsWithBatchFefoLess},
        {"Large100kSorted", testLarge100kSorted},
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
