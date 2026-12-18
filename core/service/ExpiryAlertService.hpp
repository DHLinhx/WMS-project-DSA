#pragma once

#include <cstddef>

#include "../ds/DynamicArray.hpp"
#include "../ds/ExpiryIndex.hpp"
#include "../ds/minheap.hpp"
#include "../model/batch.hpp"
#include "../model/item.hpp"

struct ExpiryAlertSummary {
    DynamicArray<Batch> expiredBatches;
    DynamicArray<Batch> expiringBatches;
    DynamicArray<Item> lowStockItems;
};

// Tầng 2 (DSA Core): Nghiệp vụ cảnh báo hạn sử dụng (MC2 khoảng) & tồn kho thấp (MC2 ưu tiên)
// - Lọc lô trong khoảng [fromDate, toDate] qua ExpiryIndex: O(log N + K)
// - Lấy top-K vật tư tồn thấp nghiêm trọng nhất bằng MinHeap + Floyd build-heap: O(M + K log M)
class ExpiryAlertService {
public:
    ExpiryAlertService() = default;

    // MC2 (Khoảng): Lấy các lô có hạn sử dụng thuộc [fromDate, toDate] tăng dần theo (expirydate, batchid)
    DynamicArray<Batch> getExpiringBatches(const ExpiryIndex& expiryIndex,
                                           int fromDate,
                                           int toDate,
                                           bool onlyAvailable = true) const {
        return expiryIndex.queryRange(fromDate, toDate, onlyAvailable);
    }

    // Lọc các lô đã quá hạn trước ngày today (expirydate < today) - O(log N + K)
    DynamicArray<Batch> getExpiredBatches(const ExpiryIndex& expiryIndex,
                                          int today,
                                          bool onlyAvailable = true) const {
        if (today <= 0) {
            return DynamicArray<Batch>();
        }
        return expiryIndex.queryRange(0, today - 1, onlyAvailable);
    }

    // MC2 (Ưu tiên): Lấy top-K vật tư tồn thấp nhất dựa trên MinHeap + ItemLowStockLess
    // Độ phức tạp: lọc O(N) + Floyd build-heap O(M) + pop K lần O(K log M).
    DynamicArray<Item> getTopLowStockItems(const DynamicArray<Item>& allItems,
                                           int topK,
                                           bool onlyBelowThreshold = true) const {
        DynamicArray<Item> result;
        if (topK <= 0 || allItems.empty()) {
            return result;
        }

        DynamicArray<Item> candidates;
        for (int i = 0; i < allItems.size(); ++i) {
            if (!onlyBelowThreshold || allItems[i].isLowStock()) {
                candidates.push_back(allItems[i]);
            }
        }
        if (candidates.empty()) {
            return result;
        }

        MinHeap<Item, ItemLowStockLess> lowStockHeap;
        lowStockHeap.assign(candidates.data(), static_cast<std::size_t>(candidates.size()));

        int count = 0;
        while (!lowStockHeap.empty() && count < topK) {
            result.push_back(lowStockHeap.pop());
            ++count;
        }
        return result;
    }

    // Tổng hợp đầy đủ báo cáo cảnh báo (lô đã quá hạn, lô sắp hết hạn, top tồn thấp)
    ExpiryAlertSummary buildSummary(const ExpiryIndex& expiryIndex,
                                    const DynamicArray<Item>& allItems,
                                    int today,
                                    int fromDate,
                                    int toDate,
                                    int topLowStockK = 10,
                                    bool onlyAvailable = true) const {
        ExpiryAlertSummary summary;
        summary.expiredBatches = getExpiredBatches(expiryIndex, today, onlyAvailable);
        summary.expiringBatches = getExpiringBatches(expiryIndex, fromDate, toDate, onlyAvailable);
        summary.lowStockItems = getTopLowStockItems(allItems, topLowStockK, true);
        return summary;
    }
};
