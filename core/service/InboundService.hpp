 #pragma once

#include <cstddef>
#include <string>

#include "../algorithm/fefodispatcher.hpp"
#include "../ds/DoublyLinkedList.hpp"
#include "../ds/DynamicArray.hpp"
#include "../ds/ExpiryIndex.hpp"
#include "../ds/Stack.hpp"
#include "../ds/hashtable.hpp"
#include "../model/batch.hpp"
#include "../model/item.hpp"
#include "../model/orderaction.hpp"

struct InboundCommitResult {
    bool success = false;
    int committedCount = 0;
    std::string message;
    DynamicArray<Batch> committedBatches;
};

class InboundService {
private:
    DoublyLinkedList<Batch> stagingCart_;
    Stack<OrderAction> undoStack_;

    static bool isValidBatch(const Batch& batch) {
        if (batch.batchid <= 0 || batch.itemid <= 0 || batch.expirydate <= 0) {
            return false;
        }
        if (batch.initialcount <= 0 || batch.allowcount < 0 ||
            batch.allowcount > batch.initialcount) {
            return false;
        }
        return true;
    }

    DoublyLinkedList<Batch>::Node* findNodeInCart(int batchId) const {
        auto* curr = stagingCart_.getHead();
        while (curr != nullptr) {
            if (curr->data.batchid == batchId) {
                return curr;
            }
            curr = curr->next;
        }
        return nullptr;
    }

public:
    InboundService() = default;

    bool stageAddBatch(const Batch& batch) {
        if (!isValidBatch(batch)) {
            return false;
        }
        if (findNodeInCart(batch.batchid) != nullptr) {
            return false;
        }
        stagingCart_.pushBack(batch);
        undoStack_.push(OrderAction{OrderActionType::add, batch});
        return true;
    }

    bool stageRemoveBatch(int batchId) {
        auto* target = findNodeInCart(batchId);
        if (target == nullptr) {
            return false;
        }
        Batch removed = target->data;
        stagingCart_.removeNode(target);
        undoStack_.push(OrderAction{OrderActionType::remove, removed});
        return true;
    }

    bool undo(OrderAction* outUndone = nullptr) {
        if (undoStack_.isEmpty()) {
            return false;
        }
        OrderAction last = undoStack_.pop();
        if (last.type == OrderActionType::add) {
            auto* target = findNodeInCart(last.batch.batchid);
            if (target != nullptr) {
                stagingCart_.removeNode(target);
            }
        } else {
            if (findNodeInCart(last.batch.batchid) == nullptr) {
                stagingCart_.pushBack(last.batch);
            }
        }
        if (outUndone != nullptr) {
            *outUndone = last;
        }
        return true;
    }

    template <typename CanCommitFn, typename CommitBatchFn>
    InboundCommitResult commitInbound(CanCommitFn&& canCommitBatch,
                                      CommitBatchFn&& onCommitBatch) {
        InboundCommitResult res;
        if (stagingCart_.empty()) {
            res.message = "Gio phieu nhap dang rong";
            return res;
        }

        for (auto* curr = stagingCart_.getHead(); curr != nullptr; curr = curr->next) {
            if (!canCommitBatch(curr->data)) {
                res.success = false;
                res.message = "Lo hang khong hop le hoac trung ma batchid=" +
                              std::to_string(curr->data.batchid);
                return res;
            }
        }

        while (!stagingCart_.empty()) {
            Batch batch = stagingCart_.popFront();
            onCommitBatch(batch);
            res.committedBatches.push_back(batch);
            ++res.committedCount;
        }
        undoStack_.clear();

        res.success = true;
        res.message = "OK";
        return res;
    }

    InboundCommitResult commitToIndexes(HashTable<int, Item>& items,
                                        HashTable<int, Batch>& batches,
                                        ExpiryIndex& expiryIndex,
                                        HashTable<int, BatchMinHeap>& fefoHeaps) {
        return commitInbound(
            [&](const Batch& b) {
                return items.contains(b.itemid) && !batches.contains(b.batchid);
            },
            [&](const Batch& b) {
                batches.insert(b.batchid, b);
                Batch* saved = batches.find(b.batchid);
                Item* owner = items.find(b.itemid);
                if (saved == nullptr || owner == nullptr) {
                    return;
                }

                owner->totalcount += saved->allowcount;

                expiryIndex.insert(*saved);

                if (saved->allowcount > 0) {
                    BatchMinHeap* heap = fefoHeaps.find(saved->itemid);
                    if (heap == nullptr) {
                        fefoHeaps.insert(saved->itemid, BatchMinHeap());
                        heap = fefoHeaps.find(saved->itemid);
                    }
                    if (heap != nullptr) {
                        heap->push(saved);
                    }
                }
            });
    }

    DynamicArray<Batch> getStagingBatches() const {
        DynamicArray<Batch> out;
        for (auto* curr = stagingCart_.getHead(); curr != nullptr; curr = curr->next) {
            out.push_back(curr->data);
        }
        return out;
    }

    void clearCart() {
        stagingCart_.clear();
        undoStack_.clear();
    }

    bool canUndo() const { return !undoStack_.isEmpty(); }
    std::size_t stagingCount() const { return stagingCart_.size(); }
    std::size_t undoCount() const { return undoStack_.size(); }
    const DoublyLinkedList<Batch>& stagingCart() const { return stagingCart_; }
    const Stack<OrderAction>& undoStack() const { return undoStack_; }
};
