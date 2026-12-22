#include <cassert>
#include <filesystem>
#include <iostream>

#include "../../core/service/ExpiryAlertService.hpp"
#include "../../core/service/InboundService.hpp"
#include "../../core/service/InventoryService.hpp"
#include "../../core/service/WarehouseEngine.hpp"
#include "../../persistence/CsvStorage.hpp"

int main() {
    CsvStorage storage;
    WarehouseData sample = storage.loadAll("persistence/data");

    // 1. Nạp dữ liệu mẫu từ CSV vào WarehouseEngine
    WarehouseEngine engine;
    for (int i = 0; i < sample.items.size(); i++) {
        Item it = sample.items[i];
        it.totalcount = 0;  // Tính lại theo các Batch để tránh cộng đôi
        assert(engine.addItem(it));
    }
    for (int i = 0; i < sample.batches.size(); i++) {
        assert(engine.addBatch(sample.batches[i]));
    }
    for (int i = 0; i < sample.applyOrders.size(); i++) {
        engine.loadHistoricalOrder(sample.applyOrders[i]);
    }

    assert(engine.itemCount() == 10);
    assert(engine.batchCount() == 18);
    assert(engine.pendingOrderCount() == 3);  // 3001, 3002, 3003

    InventoryService inv(engine);

    // 2. Test InventoryService: MC1 O(1) + Validate + Trie của DIỆU
    assert(inv.findById(1001) != nullptr && inv.findById(1001)->totalcount == 190);
    assert(inv.findById(9999) == nullptr);
    assert(inv.findById(-5) == nullptr);

    // Validate chặn dữ liệu sai / trùng mã
    assert(!inv.addItem(Item{0, "Sai ID", "Thuoc", "Hop", 1000, 0, 5}));
    assert(!inv.addItem(Item{1001, "Trung ID", "Thuoc", "Hop", 1000, 0, 5}));
    assert(!inv.addItem(Item{1011, "", "Thuoc", "Hop", 1000, 0, 5}));
    assert(!inv.addItem(Item{1011, "Gia am", "Thuoc", "Hop", -10, 0, 5}));

    // Thêm vật tư mới -> tồn kho ban đầu tự đưa về 0 và vào Trie
    assert(inv.addItem(Item{1011, "Thuoc Panadol 500mg", "Thuoc", "Hop", 30000, 999, 20}));
    assert(inv.findById(1011)->totalcount == 0);
    DynamicArray<Item> panHits = inv.searchByPrefix("THUOC PAN");
    assert(panHits.size() == 1 && panHits[0].itemid == 1011);

    // Đổi tên vật tư -> đồng bộ xóa tên cũ & thêm tên mới trên Trie, giữ nguyên tồn 190
    Item edited = *inv.findById(1001);
    edited.itemname = "Efferalgan 500mg";
    edited.price = 28000;
    assert(inv.updateItem(edited));
    assert(inv.searchByPrefix("thuoc para").empty());
    DynamicArray<Item> effHits = inv.searchByPrefix("efferalgan");
    assert(effHits.size() == 1 && effHits[0].itemid == 1001);
    assert(inv.findById(1001)->totalcount == 190);
    assert(inv.findById(1001)->price == 28000);
    assert(inv.searchByPrefix("").empty());
    std::cout << "[PASS] 1. InventoryService (MC1 + Validate + Trie)\n";

    // 3. Test FEFO dispatch đồng bộ 4 cấu trúc: batches_ <-> items_ <-> fefoHeaps_ <-> expiryIndex_
    // Đơn 3001 yêu cầu: 1001:50 (rút 40 từ lô 2001, 10 từ lô 2003) và 1004:20 (lô 2008)
    OutOrder out1;
    assert(engine.dispatchNextOrder(20261215, out1));
    assert(out1.applyid == 3001);
    assert(out1.allocatedbatches.size() == 3);
    assert(out1.allocatedbatches[0].batchid == 2001 && out1.allocatedbatches[0].allocatedcount == 40);
    assert(out1.allocatedbatches[1].batchid == 2003 && out1.allocatedbatches[1].allocatedcount == 10);
    assert(out1.allocatedbatches[2].batchid == 2008 && out1.allocatedbatches[2].allocatedcount == 20);

    assert(inv.findById(1001)->totalcount == 140);
    assert(inv.findById(1004)->totalcount == 430);
    assert(engine.findBatch(2001)->allowcount == 0);
    assert(engine.findBatch(2003)->allowcount == 20);
    assert(engine.expiryIndex().find(20261220, 2001)->allowcount == 0);
    assert(engine.expiryIndex().find(20261220, 2003)->allowcount == 20);
    std::cout << "[PASS] 2. WarehouseEngine FEFO 4-way sync\n";

    // 4. Test hủy đơn O(1) & đơn lặp cùng itemid bị thiếu hàng (không trừ dở dang)
    assert(engine.cancelOrder(3002));
    assert(engine.cancelOrder(3003));
    assert(engine.pendingOrderCount() == 0);
    assert(engine.doneOrders().find(3002)->status == ApplyOrderStatus::cancelled);

    ApplyOrder dupOrder;
    dupOrder.applyid = 3999;
    dupOrder.requesterid = "KHOA-TEST";
    dupOrder.createdat = "2026-12-20";
    dupOrder.items.push_back(ApplyOrderItem{1002, 40});
    dupOrder.items.push_back(ApplyOrderItem{1002, 40});  // Tổng 80 > tồn 60 của 1002
    assert(engine.submitOrder(dupOrder));

    OutOrder outFail;
    assert(!engine.dispatchNextOrder(20261215, outFail));
    assert(inv.findById(1002)->totalcount == 60);  // Không bị trừ dở dang
    assert(engine.doneOrders().find(3999)->status == ApplyOrderStatus::rejected);
    std::cout << "[PASS] 3. CancellableQueue cancel O(1) & atomic reject\n";

    // 5. Test ghép InboundService (giỏ tạm + Stack Undo) & ExpiryAlertService (MC2 + Top tồn thấp)
    InboundService inbound;
    assert(inbound.stageAddBatch(Batch{2101, 1011, "E1-01", 20270501, 50, 50}));
    assert(inbound.stageAddBatch(Batch{2102, 1011, "E1-02", 20270601, 30, 30}));
    assert(inbound.undo());  // Hoàn tác lô 2102

    InboundCommitResult commitRes = inbound.commitInbound(
        [&](const Batch& b) { return engine.findItem(b.itemid) != nullptr && engine.findBatch(b.batchid) == nullptr; },
        [&](const Batch& b) { engine.addBatch(b); }
    );
    assert(commitRes.success && commitRes.committedCount == 1);
    assert(engine.findBatch(2101) != nullptr && engine.findBatch(2102) == nullptr);
    assert(inv.findById(1011)->totalcount == 50);

    assert(engine.addBatch(Batch{2199, 1011, "E1-99", 20270401, 25, 25}));
    assert(inv.findById(1011)->totalcount == 75);
    assert(engine.removeBatch(2199));
    assert(!engine.removeBatch(2199));
    assert(engine.findBatch(2199) == nullptr);
    assert(engine.expiryIndex().find(20270401, 2199) == nullptr);
    assert(inv.findById(1011)->totalcount == 50);
    assert(engine.outOrders().size() == 1); 

    ExpiryAlertService alertSvc;
    DynamicArray<Batch> expiring = alertSvc.getExpiringBatches(engine.expiryIndex(), 20261215, 20261231, true);
    bool has2001 = false;
    bool has2003 = false;
    for (int i = 0; i < expiring.size(); i++) {
        if (expiring[i].batchid == 2001) has2001 = true;
        if (expiring[i].batchid == 2003) has2003 = true;
    }
    assert(!has2001 && has2003);  // 2001 đã cạn nên không báo, 2003 còn 20

    DynamicArray<Item> allItems;
    engine.items().foreach([&](int, const Item& it) { allItems.push_back(it); });
    DynamicArray<Item> topLow = alertSvc.getTopLowStockItems(allItems, 3, true);
    assert(topLow.size() == 3);
    assert(topLow[0].itemid == 1005);  // 90 - 150 = -60 (thiếu nhiều nhất)
    assert(topLow[1].itemid == 1002);  // 60 - 80 = -20
    assert(topLow[2].itemid == 1007);  // 35 - 40 = -5
    std::cout << "[PASS] 4. InboundService (Undo) & ExpiryAlertService (MC2 + LowStock)\n";

    // 6. Test xuất từ Engine -> lưu CSV -> nạp lại vào Engine mới (Round-Trip)
    WarehouseData exported;
    engine.items().foreach([&](int, const Item& it) { exported.items.push_back(it); });
    engine.batches().foreach([&](int, const Batch& b) { exported.batches.push_back(b); });
    engine.pendingOrders().forEach([&](const CancellableQueue<int, ApplyOrder>::Entry& e) {
        exported.applyOrders.push_back(e.value);
    });
    engine.doneOrders().foreach([&](int, const ApplyOrder& o) { exported.applyOrders.push_back(o); });

    std::filesystem::create_directories("build/test_engine_roundtrip");
    storage.saveAll("build/test_engine_roundtrip", exported);
    WarehouseData reloaded = storage.loadAll("build/test_engine_roundtrip");

    WarehouseEngine engine2;
    for (int i = 0; i < reloaded.items.size(); i++) {
        Item it = reloaded.items[i];
        it.totalcount = 0;
        engine2.addItem(it);
    }
    for (int i = 0; i < reloaded.batches.size(); i++) {
        engine2.addBatch(reloaded.batches[i]);
    }
    assert(engine2.itemCount() == 11);
    assert(engine2.batchCount() == 19);
    assert(engine2.findItem(1001)->totalcount == 140);
    assert(engine2.findItem(1011)->totalcount == 50);
    std::cout << "[PASS] 5. Engine <-> CsvStorage Round-Trip\n";

    std::cout << "\nALL WAREHOUSE ENGINE & SERVICE TESTS PASSED!\n";
    return 0;
}