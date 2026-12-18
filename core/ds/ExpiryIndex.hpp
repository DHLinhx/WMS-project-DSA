#pragma once

#include <cstddef>
#include <limits>
#include <map>
#include <utility>

#include "DynamicArray.hpp"
#include "../model/batch.hpp"

class ExpiryIndex {
public:
    using ExpiryKey = std::pair<int, int>;

private:
    std::map<ExpiryKey, Batch> tree_;

public:
    ExpiryIndex() = default;

    void insert(const Batch& batch) {
        ExpiryKey key{batch.expirydate, batch.batchid};
        tree_[key] = batch;
    }

    bool insertUnique(const Batch& batch) {
        ExpiryKey key{batch.expirydate, batch.batchid};
        return tree_.try_emplace(key, batch).second;
    }

    bool remove(int expiryDate, int batchId) {
        return tree_.erase({expiryDate, batchId}) > 0;
    }

    bool updateAllowCount(int expiryDate, int batchId, int newAllowCount) {
        if (newAllowCount < 0) {
            return false;
        }
        auto it = tree_.find({expiryDate, batchId});
        if (it == tree_.end()) {
            return false;
        }
        it->second.allowcount = newAllowCount;
        return true;
    }

    const Batch* find(int expiryDate, int batchId) const {
        auto it = tree_.find({expiryDate, batchId});
        if (it == tree_.end()) {
            return nullptr;
        }
        return &(it->second);
    }

    DynamicArray<Batch> queryRange(int fromDate, int toDate, bool onlyAvailable = false) const {
        DynamicArray<Batch> result;
        if (fromDate > toDate || tree_.empty()) {
            return result;
        }

        ExpiryKey lowKey{fromDate, std::numeric_limits<int>::min()};
        ExpiryKey highKey{toDate, std::numeric_limits<int>::max()};

        auto itStart = tree_.lower_bound(lowKey);
        auto itEnd = tree_.upper_bound(highKey);

        for (auto it = itStart; it != itEnd; ++it) {
            if (!onlyAvailable || it->second.allowcount > 0) {
                result.push_back(it->second);
            }
        }
        return result;
    }

    bool empty() const { return tree_.empty(); }
    std::size_t size() const { return tree_.size(); }
    void clear() { tree_.clear(); }
};
