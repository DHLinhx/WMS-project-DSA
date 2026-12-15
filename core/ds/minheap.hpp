#ifndef MIN_HEAP_HPP
#define MIN_HEAP_HPP

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

template <typename T, typename Compare = std::less<T>>
class MinHeap {
private:
    static constexpr std::size_t kDefaultCapacity = 16;

    T* data_;
    std::size_t size_;
    std::size_t capacity_;
    Compare cmp_;

    static std::size_t parent(std::size_t i) { return (i - 1) / 2; }
    static std::size_t left(std::size_t i) { return 2 * i + 1; }
    static std::size_t right(std::size_t i) { return 2 * i + 2; }

    void ensureCapacityForOneMore() {
        if (size_ == capacity_) {
            reserve(capacity_ * 2);
        }
    }

    void reserve(std::size_t newCapacity) {
        if (newCapacity <= capacity_) return;
        T* newData = new T[newCapacity];
        for (std::size_t i = 0; i < size_; ++i) {
            newData[i] = std::move(data_[i]);
        }
        delete[] data_;
        data_ = newData;
        capacity_ = newCapacity;
    }

    void siftUp(std::size_t i) {
        T value = std::move(data_[i]);
        while (i > 0) {
            std::size_t p = parent(i);
            if (!cmp_(value, data_[p])) break;
            data_[i] = std::move(data_[p]);
            i = p;
        }
        data_[i] = std::move(value);
    }

    void siftDown(std::size_t i) {
        T value = std::move(data_[i]);
        while (true) {
            std::size_t l = left(i);
            if (l >= size_) break;
            std::size_t best = l;
            std::size_t r = right(i);
            if (r < size_ && cmp_(data_[r], data_[l])) {
                best = r;
            }
            if (!cmp_(data_[best], value)) break;
            data_[i] = std::move(data_[best]);
            i = best;
        }
        data_[i] = std::move(value);
    }

    void heapify() {
        if (size_ < 2) return;
        for (std::size_t i = parent(size_ - 1) + 1; i-- > 0;) {
            siftDown(i);
        }
    }

public:
    explicit MinHeap(Compare cmp = Compare(), std::size_t initialCapacity = kDefaultCapacity)
        : data_(nullptr), size_(0), capacity_(0), cmp_(cmp) {
        reserve(initialCapacity == 0 ? 1 : initialCapacity);
    }

    MinHeap(const MinHeap& other)
        : data_(nullptr), size_(0), capacity_(0), cmp_(other.cmp_) {
        reserve(other.capacity_);
        for (std::size_t i = 0; i < other.size_; ++i) {
            data_[i] = other.data_[i];
        }
        size_ = other.size_;
    }

    MinHeap(MinHeap&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_),
          cmp_(std::move(other.cmp_)) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    MinHeap& operator=(MinHeap other) noexcept {
        swap(other);
        return *this;
    }

    ~MinHeap() {
        delete[] data_;
    }

    void swap(MinHeap& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
        std::swap(cmp_, other.cmp_);
    }

    void push(const T& value) {
        ensureCapacityForOneMore();
        data_[size_] = value;
        siftUp(size_);
        ++size_;
    }

    void push(T&& value) {
        ensureCapacityForOneMore();
        data_[size_] = std::move(value);
        siftUp(size_);
        ++size_;
    }

    T pop() {
        if (size_ == 0) {
            throw std::out_of_range("MinHeap::pop on empty heap");
        }
        T top = std::move(data_[0]);
        --size_;
        if (size_ > 0) {
            data_[0] = std::move(data_[size_]);
            siftDown(0);
        }
        return top;
    }

    const T& peek() const {
        if (size_ == 0) {
            throw std::out_of_range("MinHeap::peek on empty heap");
        }
        return data_[0];
    }

    T& peek() {
        if (size_ == 0) {
            throw std::out_of_range("MinHeap::peek on empty heap");
        }
        return data_[0];
    }

    std::size_t size() const noexcept { return size_; }
    bool isEmpty() const noexcept { return size_ == 0; }
    bool empty() const noexcept { return size_ == 0; }
    std::size_t capacity() const noexcept { return capacity_; }

    void clear() noexcept { size_ = 0; }

    // Build-heap O(n)
    template <typename InputIt>
    void assign(InputIt first, InputIt last) {
        clear();
        for (; first != last; ++first) {
            ensureCapacityForOneMore();
            data_[size_++] = *first;
        }
        heapify();
    }

    template <typename Pred>
    std::size_t removeIf(Pred pred) {
        std::size_t write = 0;
        for (std::size_t read = 0; read < size_; ++read) {
            if (!pred(data_[read])) {
                if (write != read) {
                    data_[write] = std::move(data_[read]);
                }
                ++write;
            }
        }
        std::size_t removed = size_ - write;
        size_ = write;
        if (removed > 0) {
            heapify();
        }
        return removed;
    }

    const T& at(std::size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("MinHeap::at index out of range");
        }
        return data_[index];
    }

    std::vector<T> toVector() const {
        return std::vector<T>(data_, data_ + size_);
    }

    bool isValidHeap() const {
        for (std::size_t i = 1; i < size_; ++i) {
            if (cmp_(data_[i], data_[parent(i)])) return false;
        }
        return true;
    }
};

#endif
