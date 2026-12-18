#include <cassert>
#include <iostream>

#include "../../core/service/InboundService.hpp"

int main() {
    InboundService inbound;
    assert(inbound.stagingCount() == 0);
    assert(!inbound.canUndo());
    assert(!inbound.undo()); // Undo lúc rỗng phải trả false an toàn

    // 1. Test chặn lô không hợp lệ
    Batch invalidZeroId{0, 1001, "A1-01", 20270101, 50, 50};
    Batch invalidOverAllow{4001, 1001, "A1-01", 20270101, 50, 60};
    Batch invalidNegAllow{4002, 1001, "A1-01", 20270101, 50, -1};
    assert(!inbound.stageAddBatch(invalidZeroId));
    assert(!inbound.stageAddBatch(invalidOverAllow));
    assert(!inbound.stageAddBatch(invalidNegAllow));
    assert(inbound.stagingCount() == 0);

    // 2. Test thêm lô vào giỏ tạm, chặn trùng batchid, xóa lô & Undo nhiều bước
    Batch b1{4001, 1001, "A1-01", 20270110, 100, 100};
    Batch b2{4002, 1001, "A1-02", 20270105, 50, 50};
    Batch b3{4003, 1002, "B1-01", 20270220, 80, 80};

    assert(inbound.stageAddBatch(b1));
    assert(!inbound.stageAddBatch(b1)); // Trùng mã lô trong giỏ
    assert(inbound.stageAddBatch(b2));
    assert(inbound.stageAddBatch(b3));
    assert(inbound.stagingCount() == 3);
    assert(inbound.undoCount() == 3);

    // Xóa b2 khỏi giỏ -> còn 2 lô (b1, b3), undo stack tăng lên 4
    assert(inbound.stageRemoveBatch(4002));
    assert(!inbound.stageRemoveBatch(9999)); // Xóa mã không tồn tại
    assert(inbound.stagingCount() == 2);
    assert(inbound.undoCount() == 4);

    // Undo #1: khôi phục lại b2 vừa xóa
    OrderAction undone;
    assert(inbound.undo(&undone));
    assert(undone.type == OrderActionType::remove && undone.batch.batchid == 4002);
    assert(inbound.stagingCount() == 3);

    // Undo #2: hủy lệnh thêm b3 -> còn b1 và b2
    assert(inbound.undo(&undone));
    assert(undone.type == OrderActionType::add && undone.batch.batchid == 4003);
    assert(inbound.stagingCount() == 2);

    // 3. Test commitToIndexes nguyên tử: có 1 lô trỏ tới itemid không tồn tại -> KHÔNG ghi dở dang
    HashTable<int, Item> items(17);
    HashTable<int, Batch> batches(17);
    ExpiryIndex expiryIndex;
    HashTable<int, BatchMinHeap> fefoHeaps(17);

    items.insert(1001, Item{1001, "Thuoc Paracetamol 500mg", "Thuoc", "Hop", 25000, 0, 50});
    // Cố tình thêm b3 có itemid=1002 chưa có trong items
    assert(inbound.stageAddBatch(b3));
    auto failCommit = inbound.commitToIndexes(items, batches, expiryIndex, fefoHeaps);
    assert(!failCommit.success);
    assert(failCommit.committedCount == 0);
    assert(inbound.stagingCount() == 3); // Giỏ vẫn nguyên vẹn
    assert(batches.empty() && expiryIndex.empty());

    // Undo b3 -> chỉ còn b1 & b2 (đều thuộc itemid=1001) -> commit thành công và đồng bộ đủ 4 chỉ mục!
    assert(inbound.undo());
    auto okCommit = inbound.commitToIndexes(items, batches, expiryIndex, fefoHeaps);
    assert(okCommit.success);
    assert(okCommit.committedCount == 2);
    assert(inbound.stagingCount() == 0);
    assert(!inbound.canUndo()); // Stack Undo được dọn sau khi chốt phiếu

    // Kiểm tra đồng bộ 4 chỉ mục:
    // (a) HashTable<Item> tổng tồn = 100 + 50 = 150
    Item* item1001 = items.find(1001);
    assert(item1001 != nullptr && item1001->totalcount == 150);
    // (b) HashTable<Batch> đủ 2 lô
    assert(batches.size() == 2 && batches.contains(4001) && batches.contains(4002));
    // (c) ExpiryIndex có đủ 2 lô theo đúng thứ tự hạn dùng (b2: 20270105 trước b1: 20270110)
    auto range = expiryIndex.queryRange(20270101, 20270131, true);
    assert(range.size() == 2 && range[0].batchid == 4002 && range[1].batchid == 4001);
    // (d) MinHeap FEFO đưa b2 (hết hạn sớm nhất) lên đỉnh
    BatchMinHeap* heap1001 = fefoHeaps.find(1001);
    assert(heap1001 != nullptr && heap1001->size() == 2);
    assert(heap1001->peek()->batchid == 4002);

    // 4. Commit khi giỏ rỗng -> trả về false an toàn
    auto emptyCommit = inbound.commitToIndexes(items, batches, expiryIndex, fefoHeaps);
    assert(!emptyCommit.success);

    std::cout << "[PASS] All InboundService tests passed!" << std::endl;
    return 0;
}
