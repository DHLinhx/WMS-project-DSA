#ifndef DYNAMIC_ARRAY_HPP
#define DYNAMIC_ARRAY_HPP

#include <stdexcept>
#include <utility>

template <typename T> class DynamicArray {
private:
  T *data_;
  int size_;
  int cap_;

  void resize(int newCap) {
    T *newData = new T[newCap];
    for (int i = 0; i < size_; i++) {
      newData[i] = std::move(data_[i]);
    }
    delete[] data_;
    data_ = newData;
    cap_ = newCap;
  }

public:
  explicit DynamicArray(int initialCap = 4)
      : size_(0), cap_(initialCap > 0 ? initialCap : 4) {
    data_ = new T[cap_];
  }

  DynamicArray(const DynamicArray &other)
      : size_(other.size_), cap_(other.cap_ > 0 ? other.cap_ : 4) {
    data_ = new T[cap_];
    for (int i = 0; i < size_; i++) {
      data_[i] = other.data_[i];
    }
  }

  DynamicArray(DynamicArray &&other) noexcept
      : data_(other.data_), size_(other.size_), cap_(other.cap_) {
    other.data_ = nullptr;
    other.size_ = 0;
    other.cap_ = 0;
  }

  DynamicArray &operator=(DynamicArray other) noexcept {
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
    std::swap(cap_, other.cap_);
    return *this;
  }

  ~DynamicArray() { delete[] data_; }

  void push_back(const T &value) {
    if (size_ == cap_) {
      resize(cap_ == 0 ? 4 : cap_ * 2);
    }
    data_[size_++] = value;
  }

  void pop_back() {
    if (size_ == 0) {
      throw std::out_of_range("DynamicArray::pop_back on empty array");
    }
    size_--;
  }

  void clear() { size_ = 0; }

  int size() const { return size_; }
  int capacity() const { return cap_; }
  bool empty() const { return size_ == 0; }

  T &operator[](int index) {
    if (index < 0 || index >= size_) {
      throw std::out_of_range("DynamicArray index out of range");
    }
    return data_[index];
  }

  const T &operator[](int index) const {
    if (index < 0 || index >= size_) {
      throw std::out_of_range("DynamicArray index out of range");
    }
    return data_[index];
  }

  T *data() { return data_; }
  const T *data() const { return data_; }
  T *begin() { return data_; }
  T *end() { return data_ + size_; }
  const T *begin() const { return data_; }
  const T *end() const { return data_ + size_; }
};

#endif
