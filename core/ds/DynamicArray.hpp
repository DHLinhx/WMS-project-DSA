#ifndef DYNAMIC_ARRAY_HPP
#define DYNAMIC_ARRAY_HPP

#include <initializer_list>
#include <stdexcept>

template <typename T> class DynamicArray {
private:
  T *data_;
  int size_;
  int cap_;

  // Tang suc chua mang len newCap va chep du lieu cu sang
  void resize(int newCap) {
    T *newData = new T[newCap];
    for (int i = 0; i < size_; i++) {
      newData[i] = data_[i];
    }
    delete[] data_;
    data_ = newData;
    cap_ = newCap;
  }

public:
  // 1. Khoi tao mang rong (mac dinh suc chua = 4)
  DynamicArray(int initialCap = 4) {
    if (initialCap <= 0) {
      initialCap = 4;
    }
    size_ = 0;
    cap_ = initialCap;
    data_ = new T[cap_];
  }

  // 1b. Khoi tao tu danh sach ngoac nhon, vi du: {{1, 10}, {2, 20}}
  DynamicArray(std::initializer_list<T> list) {
    size_ = 0;
    cap_ = 4;
    if ((int)list.size() > cap_) {
      cap_ = (int)list.size();
    }
    data_ = new T[cap_];
    for (const T &x : list) {
      data_[size_] = x;
      size_++;
    }
  }

  // 2. Copy Constructor: tao mang moi doc lap, tranh dung chung con tro
  DynamicArray(const DynamicArray &other) {
    size_ = other.size_;
    cap_ = other.cap_;
    data_ = new T[cap_];
    for (int i = 0; i < size_; i++) {
      data_[i] = other.data_[i];
    }
  }

  // 3. Toan tu gan (=): giai phong mang cu truoc khi chep mang moi
  DynamicArray &operator=(const DynamicArray &other) {
    if (this == &other) {
      return *this;
    }
    delete[] data_;
    size_ = other.size_;
    cap_ = other.cap_;
    data_ = new T[cap_];
    for (int i = 0; i < size_; i++) {
      data_[i] = other.data_[i];
    }
    return *this;
  }

  // 4. Destructor: giai phong bo nho khi mang ket thuc vong doi
  ~DynamicArray() { delete[] data_; }

  // Them phan tu vao cuoi mang: O(1) khau hao
  void push_back(const T &value) {
    if (size_ == cap_) {
      resize(cap_ * 2);
    }
    data_[size_] = value;
    size_++;
  }

  // Xoa phan tu cuoi mang: O(1)
  void pop_back() {
    if (size_ == 0) {
      throw std::out_of_range("Mang rong, khong the pop_back");
    }
    size_--;
  }

  void clear() { size_ = 0; }
  int size() const { return size_; }
  int capacity() const { return cap_; }
  bool empty() const { return size_ == 0; }

  // Truy cap theo chi so: O(1), co kiem tra vuot bien
  T &operator[](int index) {
    if (index < 0 || index >= size_) {
      throw std::out_of_range("Chi so vuot ngoai pham vi mang");
    }
    return data_[index];
  }

  const T &operator[](int index) const {
    if (index < 0 || index >= size_) {
      throw std::out_of_range("Chi so vuot ngoai pham vi mang");
    }
    return data_[index];
  }

  // Ho tro mergeSort va vong lap for-each (JsonSerializer / Dispatch)
  T *data() { return data_; }
  const T *data() const { return data_; }
  T *begin() { return data_; }
  T *end() { return data_ + size_; }
  const T *begin() const { return data_; }
  const T *end() const { return data_ + size_; }
};

#endif
