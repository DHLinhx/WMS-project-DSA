#pragma once

#include <cstddef>
#include <limits>
#include <map>
#include <utility>

#include "DynamicArray.hpp"
#include "../model/batch.hpp"

// Chỉ mục hạn sử dụng bọc Balanced BST (std::map - Red-Black Tree, hợp lệ theo Mục 6.2).
// Khóa ghép: (expirydate, batchid) tránh ghi đè khi nhiều lô cùng ngày hết hạn
// và hỗ trợ truy vấn khoảng [fromDate, toDate] trong O(log N + K).
class ExpiryIndex {
public:
    using ExpiryKey = std::pair<int, int>; // {expirydate, batchid}

private:
    std::map<ExpiryKey, Batch> tree_;

public:
    ExpiryIndex() = default;

    // Thêm mới hoặc cập nhật lô theo (expirydate, batchid) - O(log N)
    void insert(const Batch& batch) {
        ExpiryKey key{batch.expirydate, batch.batchid};
        tree_[key] = batch;
    }

    // Thêm mới có kiểm tra trùng khóa (không âm thầm ghi đè) - O(log N)
    bool insertUnique(const Batch& batch) {
        ExpiryKey key{batch.expirydate, batch.batchid};
        return tree_.try_emplace(key, batch).second;
    }

    // Xóa lô theo (expirydate, batchid) - O(log N)
    bool remove(int expiryDate, int batchId) {
        return tree_.erase({expiryDate, batchId}) > 0;
    }

    // Cập nhật số lượng khả dụng allowcount (chặn số âm theo Peer Review D6) - O(log N)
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

    // Tra cứu 1 lô theo (expirydate, batchid) - O(log N)
    const Batch* find(int expiryDate, int batchId) const {
        auto it = tree_.find({expiryDate, batchId});
        if (it == tree_.end()) {
            return nullptr;
        }
        return &(it->second);
    }

    // MC2: Truy vấn khoảng [fromDate, toDate] - O(log N + K)
    // onlyAvailable = true -> chỉ lấy lô còn hàng (allowcount > 0)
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
