#include <cassert>
#include <functional>
#include <iostream>

#include "../../core/algorithm/sorting.hpp"
#include "../../core/model/batch.hpp"

struct ItemRow {
    int key;
    int order;
};

int main() {
    // 1. Mang rong va 1 phan tu
    int emptyArr[] = {0};
    mergeSort(emptyArr, 0);
    quickSort(emptyArr, 0);
    int one[] = {42};
    mergeSort(one, 1);
    quickSort(one, 1);
    assert(one[0] == 42);

    // 2. Mang binh thuong & trung gia tri
    int a[] = {5, 2, 9, 1, 5, 6, 3, 1};
    int b[] = {5, 2, 9, 1, 5, 6, 3, 1};
    mergeSort(a, 8);
    quickSort(b, 8);
    assert(isSorted(a, 8));
    assert(isSorted(b, 8));
    int expected[] = {1, 1, 2, 3, 5, 5, 6, 9};
    for (int i = 0; i < 8; i++) {
        assert(a[i] == expected[i]);
        assert(b[i] == expected[i]);
    }

    // 3. Mang da sap san va sap nguoc
    int asc[] = {1, 2, 3, 4, 5, 6};
    int desc[] = {6, 5, 4, 3, 2, 1};
    quickSort(asc, 6);
    quickSort(desc, 6);
    assert(isSorted(asc, 6));
    assert(isSorted(desc, 6));

    // 4. Sap giam dan voi std::greater
    int descInput[] = {3, 9, 1, 7, 5};
    mergeSort(descInput, 5, std::greater<int>());
    assert(descInput[0] == 9 && descInput[4] == 1);

    // 5. Kiem tra mergeSort giu thu tu goc khi trung khoa (stable)
    ItemRow rows[] = {{2, 1}, {1, 2}, {2, 3}, {1, 4}, {2, 5}};
    mergeSort(rows, 5, [](const ItemRow& x, const ItemRow& y) { return x.key < y.key; });
    assert(rows[0].order == 2 && rows[1].order == 4);
    assert(rows[2].order == 1 && rows[3].order == 3 && rows[4].order == 5);

    // 6. Sap xep lo hang theo han dung (BatchFefoLess)
    Batch batches[] = {
        {5, 1, "A1", 20270301, 20, 20},
        {2, 1, "A2", 20270110, 10, 10},
        {9, 1, "A3", 20261225, 15, 15},
        {1, 1, "A4", 20270110, 30, 30},
    };
    mergeSort(batches, 4, BatchFefoLess());
    assert(batches[0].batchid == 9);
    assert(batches[1].batchid == 1);
    assert(batches[2].batchid == 2);
    assert(batches[3].batchid == 5);

    std::cout << "[PASS] All Sorting tests passed!" << std::endl;
    return 0;
}
