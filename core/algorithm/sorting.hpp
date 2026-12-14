#ifndef SORTING_HPP
#define SORTING_HPP

#include <cstddef>
#include <functional>
#include <iterator>
#include <utility>
#include <vector>

namespace sorting_detail {

constexpr std::ptrdiff_t kInsertionCutoff = 16;

template <typename It, typename Cmp>
void insertionSort(It first, It last, Cmp& cmp) {
    if (last - first < 2) return;
    for (It i = first + 1; i != last; ++i) {
        auto value = std::move(*i);
        It j = i;
        while (j != first && cmp(value, *(j - 1))) {
            *j = std::move(*(j - 1));
            --j;
        }
        *j = std::move(value);
    }
}

template <typename It, typename T, typename Cmp>
void mergeRange(It first, It mid, It last, std::vector<T>& buffer, Cmp& cmp) {
    buffer.clear();
    It i = first;
    It j = mid;
    while (i != mid && j != last) {
        // Chi lay ben phai khi nho hon han ben trai de giu tinh on dinh (stable)
        if (cmp(*j, *i)) {
            buffer.push_back(std::move(*j));
            ++j;
        } else {
            buffer.push_back(std::move(*i));
            ++i;
        }
    }
    for (; i != mid; ++i) buffer.push_back(std::move(*i));
    for (; j != last; ++j) buffer.push_back(std::move(*j));

    It out = first;
    for (auto& v : buffer) {
        *out++ = std::move(v);
    }
}

template <typename It, typename T, typename Cmp>
void mergeSortRec(It first, It last, std::vector<T>& buffer, Cmp& cmp) {
    std::ptrdiff_t n = last - first;
    if (n <= kInsertionCutoff) {
        insertionSort(first, last, cmp);
        return;
    }
    It mid = first + n / 2;
    mergeSortRec(first, mid, buffer, cmp);
    mergeSortRec(mid, last, buffer, cmp);
    if (!cmp(*mid, *(mid - 1))) return;
    mergeRange(first, mid, last, buffer, cmp);
}

// Chon pivot bang median-of-three va dua ve *first
template <typename It, typename Cmp>
void medianOfThreeToFront(It first, It last, Cmp& cmp) {
    using std::swap;
    It mid = first + (last - first) / 2;
    It back = last - 1;
    if (cmp(*mid, *first)) swap(*mid, *first);
    if (cmp(*back, *first)) swap(*back, *first);
    if (cmp(*back, *mid)) swap(*back, *mid);
    swap(*first, *mid);
}

template <typename It, typename Cmp>
void quickSortRec(It first, It last, Cmp& cmp) {
    using std::swap;
    while (last - first > kInsertionCutoff) {
        medianOfThreeToFront(first, last, cmp);
        auto pivot = *first;

        // Phan hoach 3 nhanh: [first, lt) < pivot | [lt, gt) == pivot | [gt, last) > pivot
        It lt = first;
        It i = first;
        It gt = last;
        while (i != gt) {
            if (cmp(*i, pivot)) {
                swap(*lt, *i);
                ++lt;
                ++i;
            } else if (cmp(pivot, *i)) {
                --gt;
                swap(*i, *gt);
            } else {
                ++i;
            }
        }

        if (lt - first < last - gt) {
            quickSortRec(first, lt, cmp);
            first = gt;
        } else {
            quickSortRec(gt, last, cmp);
            last = lt;
        }
    }
    insertionSort(first, last, cmp);
}

}  // namespace sorting_detail

// MergeSort: O(n log n) moi truong hop, on dinh (stable), ton O(n) bo nho phu
template <typename RandomIt, typename Cmp>
void mergeSort(RandomIt first, RandomIt last, Cmp cmp) {
    using T = typename std::iterator_traits<RandomIt>::value_type;
    if (last - first < 2) return;
    std::vector<T> buffer;
    buffer.reserve(static_cast<std::size_t>(last - first));
    sorting_detail::mergeSortRec(first, last, buffer, cmp);
}

template <typename RandomIt>
void mergeSort(RandomIt first, RandomIt last) {
    using T = typename std::iterator_traits<RandomIt>::value_type;
    mergeSort(first, last, std::less<T>());
}

template <typename T, typename Cmp = std::less<T>>
void mergeSort(std::vector<T>& v, Cmp cmp = Cmp()) {
    mergeSort(v.begin(), v.end(), cmp);
}

// QuickSort: O(n log n) trung binh, tai cho, khong on dinh
template <typename RandomIt, typename Cmp>
void quickSort(RandomIt first, RandomIt last, Cmp cmp) {
    if (last - first < 2) return;
    sorting_detail::quickSortRec(first, last, cmp);
}

template <typename RandomIt>
void quickSort(RandomIt first, RandomIt last) {
    using T = typename std::iterator_traits<RandomIt>::value_type;
    quickSort(first, last, std::less<T>());
}

template <typename T, typename Cmp = std::less<T>>
void quickSort(std::vector<T>& v, Cmp cmp = Cmp()) {
    quickSort(v.begin(), v.end(), cmp);
}

template <typename RandomIt, typename Cmp>
bool isSorted(RandomIt first, RandomIt last, Cmp cmp) {
    if (last - first < 2) return true;
    for (RandomIt i = first + 1; i != last; ++i) {
        if (cmp(*i, *(i - 1))) return false;
    }
    return true;
}

template <typename T, typename Cmp = std::less<T>>
bool isSorted(const std::vector<T>& v, Cmp cmp = Cmp()) {
    return isSorted(v.begin(), v.end(), cmp);
}

#endif
