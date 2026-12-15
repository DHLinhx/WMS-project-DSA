#ifndef FEFO_DISPATCHER_HPP
#define FEFO_DISPATCHER_HPP

#include <cstddef>
#include <string>
#include <utility>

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
    FefoAllocation* allocations = nullptr;
    std::size_t allocationCount = 0;
    std::size_t allocationCapacity = 0;
    std::string message;

    FefoResult() = default;

    FefoResult(const FefoResult& other)
        : status(other.status),
          success(other.success),
          requested(other.requested),
          allocatedTotal(other.allocatedTotal),
          availableTotal(other.availableTotal),
          discardedBatches(other.discardedBatches),
          allocations(nullptr),
          allocationCount(other.allocationCount),
          allocationCapacity(other.allocationCount),
          message(other.message) {
        if (allocationCount > 0) {
            allocations = new FefoAllocation[allocationCount];
            for (std::size_t i = 0; i < allocationCount; ++i) {
                allocations[i] = other.allocations[i];
            }
        }
    }

    FefoResult(FefoResult&& other) noexcept
        : status(other.status),
          success(other.success),
          requested(other.requested),
          allocatedTotal(other.allocatedTotal),
          availableTotal(other.availableTotal),
          discardedBatches(other.discardedBatches),
          allocations(other.allocations),
          allocationCount(other.allocationCount),
          allocationCapacity(other.allocationCapacity),
          message(std::move(other.message)) {
        other.allocations = nullptr;
        other.allocationCount = 0;
        other.allocationCapacity = 0;
    }

    FefoResult& operator=(FefoResult other) noexcept {
        swap(other);
        return *this;
    }

    ~FefoResult() {
        delete[] allocations;
    }

    void swap(FefoResult& other) noexcept {
        std::swap(status, other.status);
        std::swap(success, other.success);
        std::swap(requested, other.requested);
        std::swap(allocatedTotal, other.allocatedTotal);
        std::swap(availableTotal, other.availableTotal);
        std::swap(discardedBatches, other.discardedBatches);
        std::swap(allocations, other.allocations);
        std::swap(allocationCount, other.allocationCount);
        std::swap(allocationCapacity, other.allocationCapacity);
        std::swap(message, other.message);
    }

    void addAllocation(int batchid, int qty) {
        if (allocationCount == allocationCapacity) {
            std::size_t newCap = (allocationCapacity == 0) ? 4 : allocationCapacity * 2;
            FefoAllocation* next = new FefoAllocation[newCap];
            for (std::size_t i = 0; i < allocationCount; ++i) {
                next[i] = allocations[i];
            }
            delete[] allocations;
            allocations = next;
            allocationCapacity = newCap;
        }
        allocations[allocationCount++] = FefoAllocation{batchid, qty};
    }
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

        std::size_t maxBatches = heap.size();
        Batch** taken = (maxBatches > 0) ? new Batch*[maxBatches] : nullptr;
        std::size_t takenCount = 0;
        int gathered = 0;

        while (gathered < requestQty && !heap.isEmpty()) {
            Batch* b = heap.peek();
            heap.pop();
            if (isDiscardable(*b, today)) {
                ++result.discardedBatches;
                continue;
            }
            taken[takenCount++] = b;
            gathered += b->allowcount;
        }
        result.availableTotal = gathered;

        // Khong du ton -> rollback
        if (gathered < requestQty) {
            for (std::size_t i = 0; i < takenCount; ++i) {
                heap.push(taken[i]);
            }
            delete[] taken;
            result.status = FefoStatus::InsufficientStock;
            result.message = "Khong du ton kho hop le: can " + std::to_string(requestQty) +
                             ", co " + std::to_string(gathered);
            return result;
        }

        int remaining = requestQty;
        for (std::size_t i = 0; i < takenCount; ++i) {
            Batch* b = taken[i];
            int take = (b->allowcount < remaining) ? b->allowcount : remaining;
            b->allowcount -= take;
            remaining -= take;
            result.addAllocation(b->batchid, take);
            if (b->allowcount > 0) {
                heap.push(b);
            }
        }

        delete[] taken;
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
