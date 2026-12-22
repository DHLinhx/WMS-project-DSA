#ifndef MIN_HEAP_HPP
#define MIN_HEAP_HPP

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>

template <typename T, typename Compare = std::less<T>>
class MinHeap {
private:
    T* data_;
    int size_;
    int capacity_;
    Compare cmp_;

    int parent(int i) const { return (i - 1) / 2; }
    int left(int i) const { return 2 * i + 1; }
    int right(int i) const { return 2 * i + 2; }

    void resize(int newCap) {
        T* newData = new T[newCap];
        for (int i = 0; i < size_; i++) {
            newData[i] = data_[i];
        }
        delete[] data_;
        data_ = newData;
        capacity_ = newCap;
    }

    // Day phan tu o vi tri i len tren cho den khi dung luat heap
    void siftUp(int i) {
        while (i > 0) {
            int p = parent(i);
            if (cmp_(data_[i], data_[p])) {
                std::swap(data_[i], data_[p]);
                i = p;
            } else {
                break;
            }
        }
    }

    // Day phan tu o vi tri i xuong duoi, doi cho voi con nho hon
    void siftDown(int i) {
        while (true) {
            int l = left(i);
            int r = right(i);
            int smallest = i;

            if (l < size_ && cmp_(data_[l], data_[smallest])) {
                smallest = l;
            }
            if (r < size_ && cmp_(data_[r], data_[smallest])) {
                smallest = r;
            }
            if (smallest == i) {
                break;
            }
            std::swap(data_[i], data_[smallest]);
            i = smallest;
        }
    }

    void heapify() {
        for (int i = size_ / 2 - 1; i >= 0; i--) {
            siftDown(i);
        }
    }

public:
    MinHeap(Compare cmp = Compare(), int initialCap = 16)
        : cmp_(cmp) {
        if (initialCap <= 0) initialCap = 16;
        size_ = 0;
        capacity_ = initialCap;
        data_ = new T[capacity_];
    }

    MinHeap(const MinHeap& other)
        : size_(other.size_), capacity_(other.capacity_), cmp_(other.cmp_) {
        data_ = new T[capacity_];
        for (int i = 0; i < size_; i++) {
            data_[i] = other.data_[i];
        }
    }

    MinHeap& operator=(const MinHeap& other) {
        if (this == &other) {
            return *this;
        }
        delete[] data_;
        size_ = other.size_;
        capacity_ = other.capacity_;
        cmp_ = other.cmp_;
        data_ = new T[capacity_];
        for (int i = 0; i < size_; i++) {
            data_[i] = other.data_[i];
        }
        return *this;
    }

    ~MinHeap() {
        delete[] data_;
    }

    void push(const T& value) {
        if (size_ == capacity_) {
            resize(capacity_ * 2);
        }
        data_[size_] = value;
        siftUp(size_);
        size_++;
    }

    T pop() {
        if (size_ == 0) {
            throw std::out_of_range("MinHeap rong");
        }
        T top = data_[0];
        data_[0] = data_[size_ - 1];
        size_--;
        if (size_ > 0) {
            siftDown(0);
        }
        return top;
    }

    const T& peek() const {
        if (size_ == 0) {
            throw std::out_of_range("MinHeap rong");
        }
        return data_[0];
    }

    T& peek() {
        if (size_ == 0) {
            throw std::out_of_range("MinHeap rong");
        }
        return data_[0];
    }

    std::size_t size() const { return static_cast<std::size_t>(size_); }
    std::size_t capacity() const { return static_cast<std::size_t>(capacity_); }
    bool isEmpty() const { return size_ == 0; }
    bool empty() const { return size_ == 0; }
    void clear() { size_ = 0; }

    // Nap tu mang thuong va xay lai heap trong O(n)
    void assign(const T* arr, int n) {
        clear();
        if (arr == nullptr || n <= 0) {
            return;
        }
        if (n > capacity_) {
            resize(n);
        }
        for (int i = 0; i < n; i++) {
            data_[i] = arr[i];
        }
        size_ = n;
        heapify();
    }

    template <typename Pred>
    int removeIf(Pred pred) {
        int write = 0;
        for (int i = 0; i < size_; i++) {
            if (!pred(data_[i])) {
                data_[write] = data_[i];
                write++;
            }
        }
        int removed = size_ - write;
        size_ = write;
        if (removed > 0) {
            heapify();
        }
        return removed;
    }

    const T& at(std::size_t index) const {
        if (index >= static_cast<std::size_t>(size_)) {
            throw std::out_of_range("Vi tri khong hop le");
        }
        return data_[index];
    }

    bool isValidHeap() const {
        for (int i = 1; i < size_; i++) {
            if (cmp_(data_[i], data_[parent(i)])) {
                return false;
            }
        }
        return true;
    }
};

#endif
