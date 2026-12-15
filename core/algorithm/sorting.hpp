#ifndef SORTING_HPP
#define SORTING_HPP

#include <functional>
#include <utility>

// --- MergeSort (on dinh, O(n log n) moi truong hop) ---

template <typename T, typename Cmp>
void mergeRange(T* arr, int left, int mid, int right, T* temp, Cmp& cmp) {
    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        // Chi lay ben phai khi nho hon han ben trai de giu tinh on dinh
        if (cmp(arr[j], arr[i])) {
            temp[k++] = std::move(arr[j++]);
        } else {
            temp[k++] = std::move(arr[i++]);
        }
    }
    while (i <= mid) temp[k++] = std::move(arr[i++]);
    while (j <= right) temp[k++] = std::move(arr[j++]);

    for (int idx = left; idx <= right; ++idx) {
        arr[idx] = std::move(temp[idx]);
    }
}

template <typename T, typename Cmp>
void mergeSortRec(T* arr, int left, int right, T* temp, Cmp& cmp) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortRec(arr, left, mid, temp, cmp);
    mergeSortRec(arr, mid + 1, right, temp, cmp);
    mergeRange(arr, left, mid, right, temp, cmp);
}

template <typename T, typename Cmp = std::less<T>>
void mergeSort(T* arr, int n, Cmp cmp = Cmp()) {
    if (arr == nullptr || n < 2) return;
    T* temp = new T[n];
    mergeSortRec(arr, 0, n - 1, temp, cmp);
    delete[] temp;
}

// --- QuickSort (tai cho, O(n log n) trung binh, khong on dinh) ---

template <typename T, typename Cmp>
void quickSortRec(T* arr, int left, int right, Cmp& cmp) {
    if (left >= right) return;

    // Chon pivot o giua de tranh O(n^2) khi mang da sap san
    T pivot = arr[left + (right - left) / 2];
    int i = left;
    int j = right;

    while (i <= j) {
        while (cmp(arr[i], pivot)) ++i;
        while (cmp(pivot, arr[j])) --j;
        if (i <= j) {
            std::swap(arr[i], arr[j]);
            ++i;
            --j;
        }
    }

    if (left < j) quickSortRec(arr, left, j, cmp);
    if (i < right) quickSortRec(arr, i, right, cmp);
}

template <typename T, typename Cmp = std::less<T>>
void quickSort(T* arr, int n, Cmp cmp = Cmp()) {
    if (arr == nullptr || n < 2) return;
    quickSortRec(arr, 0, n - 1, cmp);
}

// --- Kiem tra mang da sap xep ---

template <typename T, typename Cmp = std::less<T>>
bool isSorted(const T* arr, int n, Cmp cmp = Cmp()) {
    if (arr == nullptr || n < 2) return true;
    for (int i = 1; i < n; ++i) {
        if (cmp(arr[i], arr[i - 1])) return false;
    }
    return true;
}

#endif
