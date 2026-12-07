#pragma once

#include <cstddef>
#include <stdexcept>

template <typename T>
class DoublyLinkedList {
public:
    struct Node {
        T data;
        Node* prev;
        Node* next;

        explicit Node(const T& value)
            : data(value), prev(nullptr), next(nullptr) {}
    };

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;

public:
    DoublyLinkedList() = default;

    ~DoublyLinkedList() {
        clear();
    }

    // Khóa copy mặc định để tránh lỗi double-free con trỏ
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    // Thêm vào cuối danh sách trong O(1), trả về con trỏ Node* để CancellableQueue lưu vào HashTable
    Node* pushBack(const T& value) {
        Node* node = new Node(value);
        if (tail_ == nullptr) {
            head_ = tail_ = node;
        } else {
            tail_->next = node;
            node->prev = tail_;
            tail_ = node;
        }
        ++size_;
        return node;
    }

    // Lấy và xóa phần tử đầu danh sách trong O(1)
    T popFront() {
        if (empty()) {
            throw std::underflow_error("DoublyLinkedList is empty");
        }
        T value = head_->data;
        removeNode(head_);
        return value;
    }

    // Xóa trực tiếp 1 node theo con trỏ trong O(1) (xử lý đủ 4 case: đầu, cuối, giữa, duy nhất)
    void removeNode(Node* node) {
        if (node == nullptr) {
            return;
        }

        if (node->prev != nullptr) {
            node->prev->next = node->next;
        } else {
            head_ = node->next;
        }

        if (node->next != nullptr) {
            node->next->prev = node->prev;
        } else {
            tail_ = node->prev;
        }

        delete node;
        --size_;
    }

    const T& front() const {
        if (empty()) {
            throw std::underflow_error("DoublyLinkedList is empty");
        }
        return head_->data;
    }

    void clear() {
        Node* curr = head_;
        while (curr != nullptr) {
            Node* nextNode = curr->next;
            delete curr;
            curr = nextNode;
        }
        head_ = nullptr;
        tail_ = nullptr;
        size_ = 0;
    }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    Node* getHead() const { return head_; }
    Node* getTail() const { return tail_; }
};