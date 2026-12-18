#include <cassert>
#include <iostream>

#include "../../core/service/ExpiryAlertService.hpp"

int main() {
    ExpiryAlertService alertService;
    ExpiryIndex expiryIndex;

    // 1. Test trên dữ liệu rỗng
    DynamicArray<Item> emptyItems;
    assert(alertService.getExpiringBatches(expiryIndex, 20261201, 20261231).empty());
    assert(alertService.getExpiredBatches(expiryIndex, 20261215).empty());
    assert(alertService.getTopLowStockItems(emptyItems, 5).empty());

    // 2. Nạp các lô hàng mẫu (quá hạn, sắp hết hạn, trùng ngày, đã xuất hết, còn hạn xa)
    expiryIndex.insert(Batch{2001, 1001, "A1-01", 20261130, 50, 10});  // Quá hạn, còn hàng
    expiryIndex.insert(Batch{2002, 1001, "A1-02", 20261125, 50, 0});   // Quá hạn, đã hết hàng
    expiryIndex.insert(Batch{2003, 1002, "A2-01", 20261220, 100, 40}); // Sắp hết hạn
    expiryIndex.insert(Batch{2004, 1003, "A3-01", 20261220, 80, 25});  // Trùng ngày 20261220
    expiryIndex.insert(Batch{2005, 1004, "B1-01", 20261228, 60, 0});   // Sắp hết hạn nhưng allowcount=0
    expiryIndex.insert(Batch{2006, 1005, "C1-01", 20270601, 120, 120});// Hạn xa

    // Lô đã quá hạn trước today=20261215 (onlyAvailable=true -> chỉ lấy 2001)
    auto expiredAvail = alertService.getExpiredBatches(expiryIndex, 20261215, true);
    assert(expiredAvail.size() == 1 && expiredAvail[0].batchid == 2001);
    auto expiredAll = alertService.getExpiredBatches(expiryIndex, 20261215, false);
    assert(expiredAll.size() == 2 && expiredAll[0].batchid == 2002 && expiredAll[1].batchid == 2001);

    // Lô sắp hết hạn trong [20261215, 20261231] (onlyAvailable=true -> lấy 2003, 2004)
    auto expiring = alertService.getExpiringBatches(expiryIndex, 20261215, 20261231, true);
    assert(expiring.size() == 2);
    assert(expiring[0].batchid == 2003 && expiring[1].batchid == 2004);

    // Khoảng ngược -> rỗng
    assert(alertService.getExpiringBatches(expiryIndex, 20270101, 20261201, true).empty());

    // 3. Test Top-K vật tư tồn kho thấp trên MinHeap + ItemLowStockLess
    // slack = totalcount - remindthreshold (càng nhỏ càng nghiêm trọng)
    DynamicArray<Item> items;
    items.push_back(Item{1001, "Paracetamol", "Thuoc", "Hop", 25000, 190, 50}); // slack = +140 (không thấp)
    items.push_back(Item{1002, "Amoxicillin", "Thuoc", "Hop", 42000, 60, 80});  // slack = -20
    items.push_back(Item{1004, "Khau trang N95", "Vat tu", "Hop", 120000, 45, 100}); // slack = -55 (nghiêm trọng nhất)
    items.push_back(Item{1005, "Khau trang 4 lop", "Vat tu", "Hop", 38000, 90, 150}); // slack = -60 (còn nghiêm trọng hơn!)
    items.push_back(Item{1009, "Gang tay size M", "Vat tu", "Hop", 95000, 100, 100}); // slack = 0 (chạm ngưỡng)

    // Top 2 tồn thấp nghiêm trọng nhất: 1005 (-60), rồi 1004 (-55)
    auto top2 = alertService.getTopLowStockItems(items, 2, true);
    assert(top2.size() == 2);
    assert(top2[0].itemid == 1005);
    assert(top2[1].itemid == 1004);

    // Lấy toàn bộ vật tư dưới/chạm ngưỡng (topK = 10 > 4 ứng viên)
    auto allLow = alertService.getTopLowStockItems(items, 10, true);
    assert(allLow.size() == 4);
    assert(allLow[0].itemid == 1005);
    assert(allLow[1].itemid == 1004);
    assert(allLow[2].itemid == 1002);
    assert(allLow[3].itemid == 1009);

    // topK <= 0 -> rỗng
    assert(alertService.getTopLowStockItems(items, 0, true).empty());
    assert(alertService.getTopLowStockItems(items, -3, true).empty());

    // 4. Test buildSummary tích hợp cả 3 cảnh báo
    auto summary = alertService.buildSummary(expiryIndex, items, 20261215, 20261215, 20261231, 3, true);
    assert(summary.expiredBatches.size() == 1);
    assert(summary.expiringBatches.size() == 2);
    assert(summary.lowStockItems.size() == 3);
    assert(summary.lowStockItems[0].itemid == 1005);

    std::cout << "[PASS] All ExpiryAlertService tests passed!" << std::endl;
    return 0;
}
