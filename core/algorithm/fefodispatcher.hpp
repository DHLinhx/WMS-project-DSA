#ifndef FEFO_DISPATCHER_HPP
#define FEFO_DISPATCHER_HPP

#include <cstddef>
#include <string>
#include <vector>

#include "../ds/minheap.hpp"
#include "../model/batch.hpp"

// So sanh con tro Batch theo han dung som nhat
struct BatchPtrFefoLess {
    bool operator()(const Batch* a, const Batch* b) const {
        if (a->expirydate != b->expirydate) return a->expirydate < b->expirydate;
        return a->batchid < b->batchid;
    }
};

using BatchMinHeap = MinHeap<Batch*, BatchPtrFefoLess>;

struct FefoAllocation {
    int batchid = 0;
    int quantity = 0;
};

enum class FefoStatus {
    Success,
    InvalidQuantity,
    InsufficientStock
};

struct FefoResult {
    FefoStatus status = FefoStatus::InvalidQuantity;
    bool success = false;
    int requested = 0;
    int allocatedTotal = 0;
    int availableTotal = 0;
    std::size_t discardedBatches = 0;
    std::vector<FefoAllocation> allocations;
    std::string message;
};

class FefoDispatcher {
private:
    static bool isDiscardable(const Batch& b, int today) {
        if (b.allowcount <= 0) return true;
        if (today > 0 && b.expirydate < today) return true;
        return false;
    }

public:
    // today = 0: bo qua kiem tra qua han; nguoc lai dung YYYYMMDD
    static FefoResult dispatch(BatchMinHeap& heap, int requestQty, int today = 0) {
        FefoResult result;
        result.requested = requestQty;

        if (requestQty <= 0) {
            result.status = FefoStatus::InvalidQuantity;
            result.message = "So luong yeu cau phai > 0";
            return result;
        }

        std::vector<Batch*> taken;
        int gathered = 0;
        while (gathered < requestQty && !heap.isEmpty()) {
            Batch* b = heap.peek();
            heap.pop();
            if (isDiscardable(*b, today)) {
                ++result.discardedBatches;
                continue;
            }
            taken.push_back(b);
            gathered += b->allowcount;
        }
        result.availableTotal = gathered;

        // Khong du ton -> rollback
        if (gathered < requestQty) {
            for (Batch* b : taken) {
                heap.push(b);
            }
            result.status = FefoStatus::InsufficientStock;
            result.message = "Khong du ton kho hop le: can " + std::to_string(requestQty) +
                             ", co " + std::to_string(gathered);
            return result;
        }

        int remaining = requestQty;
        for (Batch* b : taken) {
            int take = (b->allowcount < remaining) ? b->allowcount : remaining;
            b->allowcount -= take;
            remaining -= take;
            result.allocations.push_back(FefoAllocation{b->batchid, take});
            if (b->allowcount > 0) {
                heap.push(b);
            }
        }

        result.status = FefoStatus::Success;
        result.success = true;
        result.allocatedTotal = requestQty;
        result.message = "OK";
        return result;
    }

    static int availableQuantity(const BatchMinHeap& heap, int today = 0) {
        int total = 0;
        for (std::size_t i = 0; i < heap.size(); ++i) {
            const Batch* b = heap.at(i);
            if (!isDiscardable(*b, today)) {
                total += b->allowcount;
            }
        }
        return total;
    }
};

#endif
