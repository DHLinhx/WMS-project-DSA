#pragma once

#include <cstddef>
#include <stdexcept>

template <typename T>
class Stack {
private:
    struct Node {
        T data;
        Node* next;

        explicit Node(const T& value, Node* nextNode = nullptr)
            : data(value), next(nextNode) {}
    };

    Node* top_ = nullptr;
    std::size_t size_ = 0;

public:
    Stack() = default;

    ~Stack() {
        clear();
    }

    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const T& value) {
        Node* node = new Node(value, top_);
        top_ = node;
        ++size_;
    }

    T pop() {
        if (isEmpty()) {
            throw std::underflow_error("Stack is empty");
        }
        Node* oldTop = top_;
        T value = oldTop->data;
        top_ = oldTop->next;
        delete oldTop;
        --size_;
        return value;
    }

    const T& peek() const {
        if (isEmpty()) {
            throw std::underflow_error("Stack is empty");
        }
        return top_->data;
    }

    T& peek() {
        if (isEmpty()) {
            throw std::underflow_error("Stack is empty");
        }
        return top_->data;
    }

    bool isEmpty() const { return size_ == 0; }
    bool empty() const { return isEmpty(); }
    std::size_t size() const { return size_; }

    void clear() {
        while (top_ != nullptr) {
            Node* oldTop = top_;
            top_ = top_->next;
            delete oldTop;
        }
        size_ = 0;
    }
};
