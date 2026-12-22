#ifndef WAREHOUSE_ENGINE_HPP
#define WAREHOUSE_ENGINE_HPP

#include <string>

#include "../algorithm/fefodispatcher.hpp"
#include "../ds/CancellableQueue.hpp"
#include "../ds/DynamicArray.hpp"
#include "../ds/ExpiryIndex.hpp"
#include "../ds/hashtable.hpp"
#include "../ds/minheap.hpp"
#include "../ds/Trie.hpp"
#include "../model/applyorder.hpp"
#include "../model/batch.hpp"
#include "../model/item.hpp"
#include "../model/outorder.hpp"

class WarehouseEngine {
private:
    HashTable<int, Item> items_;
    HashTable<int, Batch> batches_;
    HashTable<int, BatchMinHeap> fefoHeaps_;
    ExpiryIndex expiryIndex_;
    Trie nameTrie_;
    CancellableQueue<int, ApplyOrder> orderQueue_;
    HashTable<int, ApplyOrder> doneOrders_;
    HashTable<int, OutOrder> outOrders_;
    int nextOutId_ = 1;

public:
    WarehouseEngine() = default;

    ~WarehouseEngine() {
        clear();
    }

    WarehouseEngine(const WarehouseEngine&) = delete;
    WarehouseEngine& operator=(const WarehouseEngine&) = delete;

    void clear() {
        fefoHeaps_.clear();
        batches_.clear();
        items_.clear();
        expiryIndex_.clear();
        nameTrie_.clear();
        orderQueue_.clear();
        doneOrders_.clear();
        outOrders_.clear();
        nextOutId_ = 1;
    }

    bool addItem(const Item& item) {
        if (item.itemid <= 0 || item.itemname.empty() ||
            item.price < 0 || item.remindthreshold < 0 ||
            items_.contains(item.itemid)) {
            return false;
        }
        Item clean = item;
        clean.totalcount = 0;  // Tồn kho luôn tính theo các lô hợp lệ
        items_.insert(clean.itemid, clean);
        nameTrie_.insert(clean.itemname, clean.itemid);
        return true;
    }

    bool updateItem(const Item& update) {
        Item* cur = items_.find(update.itemid);
        if (cur == nullptr || update.itemname.empty() ||
            update.price < 0 || update.remindthreshold < 0) {
            return false;
        }
        if (cur->itemname != update.itemname) {
            nameTrie_.remove(cur->itemname, cur->itemid);
            nameTrie_.insert(update.itemname, cur->itemid);
        }
        cur->itemname = update.itemname;
        cur->category = update.category;
        cur->unit = update.unit;
        cur->price = update.price;
        cur->remindthreshold = update.remindthreshold;
        return true;
    }

    Item* findItem(int itemId) { return items_.find(itemId); }
    const Item* findItem(int itemId) const { return items_.find(itemId); }

    DynamicArray<int> searchItemIdsByPrefix(const std::string& prefix) const {
        return nameTrie_.searchPrefix(prefix);
    }

    bool addBatch(const Batch& batch) {
        Item* owner = items_.find(batch.itemid);
        if (owner == nullptr || batch.batchid <= 0 || batches_.contains(batch.batchid)) {
            return false;
        }
        if (batch.expirydate <= 0 || batch.initialcount <= 0 ||
            batch.allowcount < 0 || batch.allowcount > batch.initialcount) {
            return false;
        }

        batches_.insert(batch.batchid, batch);
        Batch* saved = batches_.find(batch.batchid);

        owner->totalcount += saved->allowcount;
        expiryIndex_.insert(*saved);

        if (saved->allowcount > 0) {
            BatchMinHeap* heap = fefoHeaps_.find(saved->itemid);
            if (heap == nullptr) {
                fefoHeaps_.insert(saved->itemid, BatchMinHeap());
                heap = fefoHeaps_.find(saved->itemid);
            }
            heap->push(saved);
        }
        return true;
    }

    // Xóa đồng bộ 1 lô khỏi cả 4 cấu trúc (dùng cho Undo nhập kho, không mất outOrders_)
    bool removeBatch(int batchId) {
        Batch* b = batches_.find(batchId);
        if (b == nullptr) return false;

        // 1. Gỡ con trỏ Batch* khỏi MinHeap TRƯỚC khi xóa node trong batches_
        BatchMinHeap* heap = fefoHeaps_.find(b->itemid);
        if (heap != nullptr) {
            heap->removeIf([batchId](const Batch* ptr) {
                return ptr == nullptr || ptr->batchid == batchId;
            });
        }

        // 2. Gỡ khỏi ExpiryIndex và trừ lại tồn kho của vật tư
        expiryIndex_.remove(b->expirydate, b->batchid);
        Item* owner = items_.find(b->itemid);
        if (owner != nullptr) {
            owner->totalcount -= b->allowcount;
            if (owner->totalcount < 0) owner->totalcount = 0;
        }

        // 3. Xóa khỏi HashTable batches_
        return batches_.remove(batchId);
    }

    const Batch* findBatch(int batchId) const { return batches_.find(batchId); }

    bool canFulfill(int itemId, int qty, int today) const {
        const BatchMinHeap* heap = fefoHeaps_.find(itemId);
        if (heap == nullptr || qty <= 0) return false;
        return FefoDispatcher::availableQuantity(*heap, today) >= qty;
    }

    bool allocateFefo(int itemId, int qty, int today, OutOrder& outOrder) {
        BatchMinHeap* heap = fefoHeaps_.find(itemId);
        Item* owner = items_.find(itemId);
        if (heap == nullptr || owner == nullptr) return false;

        FefoResult res = FefoDispatcher::dispatch(*heap, qty, today);
        if (!res.success) return false;

        owner->totalcount -= res.allocatedTotal;

        for (int i = 0; i < (int)res.allocationCount; i++) {
            Batch* b = batches_.find(res.allocations[i].batchid);
            if (b != nullptr) {
                expiryIndex_.updateAllowCount(b->expirydate, b->batchid, b->allowcount);
                outOrder.allocatedbatches.push_back(AllocatedBatch{
                    b->batchid, b->itemid, b->slot, b->expirydate, res.allocations[i].quantity
                });
            }
        }
        return true;
    }

    bool submitOrder(const ApplyOrder& inputOrder) {
        if (inputOrder.applyid <= 0 || inputOrder.items.empty()) return false;
        if (orderQueue_.contains(inputOrder.applyid) || doneOrders_.contains(inputOrder.applyid)) return false;
        for (int i = 0; i < (int)inputOrder.items.size(); i++) {
            if (inputOrder.items[i].itemid <= 0 || inputOrder.items[i].requestedcount <= 0) return false;
        }
        ApplyOrder order = inputOrder;
        order.status = ApplyOrderStatus::pending;
        return orderQueue_.enqueue(order.applyid, order);
    }

    bool cancelOrder(int applyId) {
        const ApplyOrder* cur = orderQueue_.findById(applyId);
        if (cur == nullptr) return false;

        ApplyOrder cancelled = *cur;
        cancelled.status = ApplyOrderStatus::cancelled;
        orderQueue_.cancelById(applyId);
        doneOrders_.insert(cancelled.applyid, cancelled);
        return true;
    }

    bool dispatchNextOrder(int today, OutOrder& outOrder) {
        if (orderQueue_.empty()) return false;

        ApplyOrder order = orderQueue_.dequeue();

        HashTable<int, long long> need(17);
        for (int i = 0; i < (int)order.items.size(); i++) {
            int id = order.items[i].itemid;
            long long qty = order.items[i].requestedcount;
            long long* cur = need.find(id);
            long long totalNeed = (cur != nullptr) ? (*cur + qty) : qty;
            need.insert(id, totalNeed);

            const BatchMinHeap* heap = fefoHeaps_.find(id);
            long long avail = (heap != nullptr) ? FefoDispatcher::availableQuantity(*heap, today) : 0;
            if (avail < totalNeed) {
                order.status = ApplyOrderStatus::rejected;
                doneOrders_.insert(order.applyid, order);
                return false;
            }
        }

        outOrder = OutOrder{};
        outOrder.outid = nextOutId_++;
        outOrder.applyid = order.applyid;
        outOrder.outdate = today;
        outOrder.status = OutOrderStatus::completed;

        for (int i = 0; i < (int)order.items.size(); i++) {
            allocateFefo(order.items[i].itemid, order.items[i].requestedcount, today, outOrder);
        }

        order.status = ApplyOrderStatus::dispatched;
        doneOrders_.insert(order.applyid, order);
        outOrders_.insert(outOrder.outid, outOrder);
        return true;
    }

    void loadHistoricalOrder(const ApplyOrder& order) {
        if (order.applyid <= 0) return;
        if (order.status == ApplyOrderStatus::pending) {
            submitOrder(order);
        } else if (!doneOrders_.contains(order.applyid)) {
            doneOrders_.insert(order.applyid, order);
        }
    }

    int itemCount() const { return items_.size(); }
    int batchCount() const { return batches_.size(); }
    int pendingOrderCount() const { return (int)orderQueue_.size(); }

    const HashTable<int, Item>& items() const { return items_; }
    const HashTable<int, Batch>& batches() const { return batches_; }
    const HashTable<int, BatchMinHeap>& fefoHeaps() const { return fefoHeaps_; }
    const BatchMinHeap* findFefoHeap(int itemId) const { return fefoHeaps_.find(itemId); }
    const ExpiryIndex& expiryIndex() const { return expiryIndex_; }
    const Trie& nameTrie() const { return nameTrie_; }
    const CancellableQueue<int, ApplyOrder>& pendingOrders() const { return orderQueue_; }
    const HashTable<int, ApplyOrder>& doneOrders() const { return doneOrders_; }
    const HashTable<int, OutOrder>& outOrders() const { return outOrders_; }
};

#endif