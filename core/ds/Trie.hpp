#pragma once

#include <cstddef>
#include <string>

#include "DynamicArray.hpp"

class Trie {
private:
    struct Node {
        unsigned char ch = 0;
        Node* firstChild = nullptr;
        Node* nextSibling = nullptr;
        DynamicArray<int> itemIds;

        explicit Node(unsigned char c = 0) : ch(c) {}
    };

    Node* root_ = nullptr;
    std::size_t entryCount_ = 0;
    std::size_t nodeCount_ = 0;

    static unsigned char normalizeByte(unsigned char c) {
        if (c >= static_cast<unsigned char>('A') && c <= static_cast<unsigned char>('Z')) {
            return static_cast<unsigned char>(c - 'A' + 'a');
        }
        return c;
    }

    static bool containsId(const DynamicArray<int>& arr, int itemId) {
        for (int i = 0; i < arr.size(); ++i) {
            if (arr[i] == itemId) {
                return true;
            }
        }
        return false;
    }

    static bool removeId(DynamicArray<int>& arr, int itemId) {
        for (int i = 0; i < arr.size(); ++i) {
            if (arr[i] == itemId) {
                for (int j = i; j + 1 < arr.size(); ++j) {
                    arr[j] = arr[j + 1];
                }
                arr.pop_back();
                return true;
            }
        }
        return false;
    }

    Node* findChild(const Node* parent, unsigned char c) const {
        Node* curr = parent->firstChild;
        while (curr != nullptr && curr->ch < c) {
            curr = curr->nextSibling;
        }
        if (curr != nullptr && curr->ch == c) {
            return curr;
        }
        return nullptr;
    }

    Node* getOrCreateChild(Node* parent, unsigned char c) {
        Node* prev = nullptr;
        Node* curr = parent->firstChild;
        while (curr != nullptr && curr->ch < c) {
            prev = curr;
            curr = curr->nextSibling;
        }
        if (curr != nullptr && curr->ch == c) {
            return curr;
        }
        Node* created = new Node(c);
        created->nextSibling = curr;
        if (prev == nullptr) {
            parent->firstChild = created;
        } else {
            prev->nextSibling = created;
        }
        ++nodeCount_;
        return created;
    }

    void unlinkAndDeleteChild(Node* parent, Node* target) {
        Node* prev = nullptr;
        Node* curr = parent->firstChild;
        while (curr != nullptr) {
            if (curr == target) {
                if (prev == nullptr) {
                    parent->firstChild = curr->nextSibling;
                } else {
                    prev->nextSibling = curr->nextSibling;
                }
                delete curr;
                --nodeCount_;
                return;
            }
            prev = curr;
            curr = curr->nextSibling;
        }
    }

    const Node* findPrefixNode(const std::string& prefix) const {
        const Node* curr = root_;
        for (std::size_t i = 0; i < prefix.size(); ++i) {
            unsigned char c = normalizeByte(static_cast<unsigned char>(prefix[i]));
            curr = findChild(curr, c);
            if (curr == nullptr) {
                return nullptr;
            }
        }
        return curr;
    }

    void collectDfs(const Node* node, DynamicArray<int>& out, int limit) const {
        if (node == nullptr) {
            return;
        }
        if (limit > 0 && out.size() >= limit) {
            return;
        }

        for (int i = 0; i < node->itemIds.size(); ++i) {
            if (limit > 0 && out.size() >= limit) {
                return;
            }
            out.push_back(node->itemIds[i]);
        }

        for (const Node* child = node->firstChild; child != nullptr; child = child->nextSibling) {
            if (limit > 0 && out.size() >= limit) {
                return;
            }
            collectDfs(child, out, limit);
        }
    }

    bool removeRecursive(Node* node, const std::string& key, std::size_t depth,
                         int itemId, bool removeAllIds, int& removedCount) {
        if (depth == key.size()) {
            if (removeAllIds) {
                if (node->itemIds.empty()) {
                    return false;
                }
                removedCount = node->itemIds.size();
                node->itemIds.clear();
            } else {
                if (!removeId(node->itemIds, itemId)) {
                    return false;
                }
                removedCount = 1;
            }
            return (node != root_) && node->itemIds.empty() && (node->firstChild == nullptr);
        }

        unsigned char c = normalizeByte(static_cast<unsigned char>(key[depth]));
        Node* child = findChild(node, c);
        if (child == nullptr) {
            return false;
        }

        bool shouldPruneChild =
            removeRecursive(child, key, depth + 1, itemId, removeAllIds, removedCount);
        if (shouldPruneChild) {
            unlinkAndDeleteChild(node, child);
        }
        return (node != root_) && node->itemIds.empty() && (node->firstChild == nullptr);
    }

    void destroySubtree(Node* node) {
        if (node == nullptr) {
            return;
        }
        Node* child = node->firstChild;
        while (child != nullptr) {
            Node* nextSib = child->nextSibling;
            destroySubtree(child);
            child = nextSib;
        }
        delete node;
    }

public:
    Trie() {
        root_ = new Node(0);
        nodeCount_ = 1;
        entryCount_ = 0;
    }

    ~Trie() {
        destroySubtree(root_);
        root_ = nullptr;
        nodeCount_ = 0;
        entryCount_ = 0;
    }

    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;

    bool insert(const std::string& key, int itemId = 0) {
        if (key.empty()) {
            return false;
        }
        Node* curr = root_;
        for (std::size_t i = 0; i < key.size(); ++i) {
            unsigned char c = normalizeByte(static_cast<unsigned char>(key[i]));
            curr = getOrCreateChild(curr, c);
        }
        if (containsId(curr->itemIds, itemId)) {
            return false;
        }
        curr->itemIds.push_back(itemId);
        ++entryCount_;
        return true;
    }

    DynamicArray<int> searchPrefix(const std::string& prefix, int limit = -1) const {
        DynamicArray<int> result;
        if (entryCount_ == 0 || limit == 0) {
            return result;
        }
        const Node* start = findPrefixNode(prefix);
        if (start == nullptr) {
            return result;
        }
        collectDfs(start, result, limit);
        return result;
    }

    bool remove(const std::string& key, int itemId) {
        if (key.empty() || entryCount_ == 0) {
            return false;
        }
        int removedCount = 0;
        removeRecursive(root_, key, 0, itemId, false, removedCount);
        if (removedCount > 0) {
            entryCount_ -= static_cast<std::size_t>(removedCount);
            return true;
        }
        return false;
    }

    bool removeAll(const std::string& key) {
        if (key.empty() || entryCount_ == 0) {
            return false;
        }
        int removedCount = 0;
        removeRecursive(root_, key, 0, 0, true, removedCount);
        if (removedCount > 0) {
            entryCount_ -= static_cast<std::size_t>(removedCount);
            return true;
        }
        return false;
    }

    bool containsExact(const std::string& key) const {
        if (key.empty()) {
            return false;
        }
        const Node* node = findPrefixNode(key);
        return node != nullptr && !node->itemIds.empty();
    }

    bool startsWith(const std::string& prefix) const {
        if (entryCount_ == 0) {
            return false;
        }
        if (prefix.empty()) {
            return true;
        }
        return findPrefixNode(prefix) != nullptr;
    }

    void clear() {
        Node* child = root_->firstChild;
        while (child != nullptr) {
            Node* nextSib = child->nextSibling;
            destroySubtree(child);
            child = nextSib;
        }
        root_->firstChild = nullptr;
        root_->itemIds.clear();
        entryCount_ = 0;
        nodeCount_ = 1;
    }

    bool empty() const { return entryCount_ == 0; }
    std::size_t size() const { return entryCount_; }
    std::size_t nodeCount() const { return nodeCount_; }
};
