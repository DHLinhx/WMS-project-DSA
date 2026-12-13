#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "DoublyLinkedList.hpp"
#include "hashtable.hpp"

template <typename K, typename V>
class CancellableQueue {
public:
    struct Entry {
        K id;
        V value;
    };

private:
    using Node = typename DoublyLinkedList<Entry>::Node;

    DoublyLinkedList<Entry> list_;
    HashTable<K, Node*> index_;

public:
    explicit CancellableQueue(int initialBucketCap = 101)
        : index_(initialBucketCap) {}

    CancellableQueue(const CancellableQueue&) = delete;
    CancellableQueue& operator=(const CancellableQueue&) = delete;

    bool enqueue(const K& id, const V& value) {
        if (index_.contains(id)) {
            return false;
        }
        Node* node = list_.pushBack(Entry{id, value});
        index_.insert(id, node);
        return true;
    }

    V dequeue() {
        if (empty()) {
            throw std::underflow_error("CancellableQueue is empty");
        }
        Entry frontEntry = list_.popFront();
        index_.remove(frontEntry.id);
        return frontEntry.value;
    }

    bool cancelById(const K& id) {
        Node** nodePtr = index_.find(id);
        if (nodePtr == nullptr) {
            return false;
        }
        Node* target = *nodePtr;
        index_.remove(id);
        list_.removeNode(target);
        return true;
    }

    const V& peek() const {
        if (empty()) {
            throw std::underflow_error("CancellableQueue is empty");
        }
        return list_.front().value;
    }

    const V* findById(const K& id) const {
        auto* nodePtr = index_.find(id);
        if (nodePtr == nullptr) {
            return nullptr;
        }
        return &((*nodePtr)->data.value);
    }

    bool contains(const K& id) const {
        return index_.contains(id);
    }

    void clear() {
        index_.clear();
        list_.clear();
    }

    bool empty() const { return list_.empty(); }
    std::size_t size() const { return list_.size(); }
    std::size_t listSize() const { return list_.size(); }
    std::size_t mapSize() const { return static_cast<std::size_t>(index_.size()); }
    bool isConsistent() const { return listSize() == mapSize(); }
    std::vector<Entry> toVector() const {
        std::vector<Entry> result;
        result.reserve(list_.size());
        for (Node* curr = list_.getHead(); curr != nullptr; curr = curr->next) {
            result.push_back(curr->data);
        }
        return result;
    }
};