#ifndef FEFO_DISPATCHER_HPP
#define FEFO_DISPATCHER_HPP

#include <cstddef>
#include <string>

#include "../ds/minheap.hpp"
#include "../model/batch.hpp"

// So sanh 2 con tro Batch theo han dung som nhat (trung ngay thi so batchid)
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
            for (std::size_t i = 0; i < allocationCount; i++) {
                allocations[i] = other.allocations[i];
            }
        }
    }

    FefoResult& operator=(const FefoResult& other) {
        if (this == &other) return *this;
        delete[] allocations;
        status = other.status;
        success = other.success;
        requested = other.requested;
        allocatedTotal = other.allocatedTotal;
        availableTotal = other.availableTotal;
        discardedBatches = other.discardedBatches;
        allocationCount = other.allocationCount;
        allocationCapacity = other.allocationCount;
        message = other.message;
        allocations = nullptr;
        if (allocationCount > 0) {
            allocations = new FefoAllocation[allocationCount];
            for (std::size_t i = 0; i < allocationCount; i++) {
                allocations[i] = other.allocations[i];
            }
        }
        return *this;
    }

    ~FefoResult() {
        delete[] allocations;
    }

    void addAllocation(int batchid, int qty) {
        if (allocationCount == allocationCapacity) {
            std::size_t newCap = (allocationCapacity == 0) ? 4 : allocationCapacity * 2;
            FefoAllocation* next = new FefoAllocation[newCap];
            for (std::size_t i = 0; i < allocationCount; i++) {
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
    // Tinh tong ton kho hop le (bo qua lo het hang hoac qua han)
    static int availableQuantity(const BatchMinHeap& heap, int today = 0) {
        int total = 0;
        for (std::size_t i = 0; i < heap.size(); i++) {
            const Batch* b = heap.at(i);
            if (!isDiscardable(*b, today)) {
                total += b->allowcount;
            }
        }
        return total;
    }

    // Xuat requestQty don vi theo thu tu FEFO (today = 0 neu khong kiem tra han)
    static FefoResult dispatch(BatchMinHeap& heap, int requestQty, int today = 0) {
        FefoResult result;
        result.requested = requestQty;

        if (requestQty <= 0) {
            result.status = FefoStatus::InvalidQuantity;
            result.message = "So luong yeu cau phai > 0";
            return result;
        }

        // Kiem tra du ton truoc khi tru de khong bi tru do dang
        int avail = availableQuantity(heap, today);
        result.availableTotal = avail;
        if (avail < requestQty) {
            result.status = FefoStatus::InsufficientStock;
            result.message = "Khong du ton kho hop le: can " + std::to_string(requestQty) +
                             ", co " + std::to_string(avail);
            return result;
        }

        int remaining = requestQty;
        while (remaining > 0 && !heap.isEmpty()) {
            Batch* b = heap.pop();
            if (isDiscardable(*b, today)) {
                result.discardedBatches++;
                continue;
            }

            int take = (b->allowcount < remaining) ? b->allowcount : remaining;
            b->allowcount -= take;
            remaining -= take;
            result.addAllocation(b->batchid, take);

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
};

#endif
