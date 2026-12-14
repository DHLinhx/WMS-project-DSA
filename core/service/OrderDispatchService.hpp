#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "../ds/CancellableQueue.hpp"
#include "../model/applyorder.hpp"
#include "../model/outorder.hpp"

struct DispatchResult {
    bool success = false;
    std::string message;
    ApplyOrder applyOrder;
    OutOrder outOrder;
};

class OrderDispatchService {
private:
    CancellableQueue<int, ApplyOrder> pendingQueue_;
    std::vector<ApplyOrder> processedOrders_;
    std::vector<OutOrder> outOrders_;
    int nextOutId_ = 1;

public:
    OrderDispatchService() = default;

    bool submitOrder(const ApplyOrder& inputOrder) {
        if (inputOrder.applyid <= 0 || inputOrder.items.empty()) {
            return false;
        }
        for (const auto& item : inputOrder.items) {
            if (item.itemid <= 0 || item.requestedcount <= 0) {
                return false;
            }
        }

        ApplyOrder order = inputOrder;
        order.status = ApplyOrderStatus::pending;
        return pendingQueue_.enqueue(order.applyid, order);
    }

    bool cancelOrder(int applyId) {
        const ApplyOrder* existing = pendingQueue_.findById(applyId);
        if (existing == nullptr) {
            return false;
        }

        ApplyOrder cancelledOrder = *existing;
        cancelledOrder.status = ApplyOrderStatus::cancelled;

        if (!pendingQueue_.cancelById(applyId)) {
            return false;
        }

        processedOrders_.push_back(cancelledOrder);
        return true;
    }

    template <typename CanFulfillFn, typename AllocateFn>
    DispatchResult dispatchNextOrder(int outDate, CanFulfillFn&& canFulfill, AllocateFn&& allocateItem) {
        DispatchResult res;
        if (pendingQueue_.empty()) {
            res.message = "Hang doi duyet don dang rong";
            return res;
        }

        ApplyOrder order = pendingQueue_.dequeue();

        for (const auto& item : order.items) {
            if (!canFulfill(item.itemid, item.requestedcount, outDate)) {
                order.status = ApplyOrderStatus::rejected;
                processedOrders_.push_back(order);
                res.success = false;
                res.applyOrder = order;
                res.message = "Khong du ton kho cho itemId=" + std::to_string(item.itemid);
                return res;
            }
        }

        OutOrder out;
        out.outid = nextOutId_++;
        out.applyid = order.applyid;
        out.outdate = outDate;
        out.status = OutOrderStatus::completed;

        for (const auto& item : order.items) {
            std::vector<AllocatedBatch> allocated = allocateItem(item.itemid, item.requestedcount, outDate);
            for (const auto& ab : allocated) {
                out.allocatedbatches.push_back(ab);
            }
        }

        order.status = ApplyOrderStatus::dispatched;
        processedOrders_.push_back(order);
        outOrders_.push_back(out);

        res.success = true;
        res.message = "OK";
        res.applyOrder = order;
        res.outOrder = out;
        return res;
    }

    const CancellableQueue<int, ApplyOrder>& getPendingQueue() const { return pendingQueue_; }
    const std::vector<ApplyOrder>& getProcessedOrders() const { return processedOrders_; }
    const std::vector<OutOrder>& getOutOrders() const { return outOrders_; }
    const ApplyOrder* findPendingOrder(int applyId) const { return pendingQueue_.findById(applyId); }
    std::size_t pendingCount() const { return pendingQueue_.size(); }
};