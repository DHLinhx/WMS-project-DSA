#include <cassert>
#include <iostream>

#include "../../core/ds/ExpiryIndex.hpp"

int main() {
    ExpiryIndex index;
    assert(index.empty());
    assert(index.size() == 0);
    assert(index.queryRange(20260101, 20261231).empty());

    // Dữ liệu mô phỏng từ persistence/data/batches.csv (2 lô trùng ngày 20261220)
    Batch b1{2001, 1001, "A1-01", 20261220, 100, 40};
    Batch b2{2002, 1001, "A1-02", 20270315, 150, 120};
    Batch b3{2003, 1001, "A1-03", 20261220, 50, 30};  // Trùng ngày với b1
    Batch b4{2004, 1002, "A2-01", 20261215, 100, 25};
    Batch b5{2007, 1003, "A3-02", 20261130, 50, 0};   // Đã hết hàng

    assert(index.insertUnique(b1));
    assert(!index.insertUnique(b1)); // Không cho ghi đè trùng khóa
    index.insert(b2);
    index.insert(b3);
    index.insert(b4);
    index.insert(b5);
    assert(index.size() == 5);

    // 1. Truy vấn khoảng [20261215, 20261220] (bao gồm 2 đầu biên)
    auto r1 = index.queryRange(20261215, 20261220);
    assert(r1.size() == 3);
    assert(r1[0].batchid == 2004); // 20261215
    assert(r1[1].batchid == 2001); // 20261220, id nhỏ đứng trước
    assert(r1[2].batchid == 2003); // 20261220, id lớn đứng sau

    // 2. Lọc onlyAvailable = true (bỏ qua b5 có allowcount = 0)
    auto rAll = index.queryRange(20261101, 20261231, false);
    auto rAvail = index.queryRange(20261101, 20261231, true);
    assert(rAll.size() == 4);
    assert(rAvail.size() == 3);

    // 3. Edge cases: khoảng ngược (fromDate > toDate) & khoảng rỗng
    assert(index.queryRange(20270101, 20260101).empty());
    assert(index.queryRange(20250101, 20251231).empty());

    // 4. Cập nhật allowcount (chặn số âm theo D6 của Hạo) và xóa lô
    assert(!index.updateAllowCount(20261220, 2001, -10)); // Phải từ chối số âm
    const Batch* unchanged = index.find(20261220, 2001);
    assert(unchanged != nullptr && unchanged->allowcount == 40);

    assert(index.updateAllowCount(20261220, 2001, 0));
    const Batch* found = index.find(20261220, 2001);
    assert(found != nullptr && found->allowcount == 0);
    assert(index.queryRange(20261215, 20261220, true).size() == 2);

    assert(index.remove(20261220, 2003));
    assert(!index.remove(20261220, 9999)); // Xóa lô không tồn tại
    assert(index.size() == 4);

    std::cout << "[PASS] All ExpiryIndex tests passed!" << std::endl;
    return 0;
}
