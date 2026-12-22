#include <cassert>
#include <iostream>
#include <string>

#include "../../core/ds/HashTable.hpp"
#include "../../core/model/Batch.hpp"
#include "../../core/model/Item.hpp"

namespace {

// 1. Trạng thái bảng rỗng & khởi tạo capacity biên (<= 0)
void testEmptyAndInitialCapacity() {
    HashTable<int, int> ht;
    assert(ht.empty());
    assert(ht.size() == 0);
    assert(ht.bucketcount() == 101);
    assert(ht.loadfactor() == 0.0);
    assert(ht.find(1001) == nullptr);
    assert(!ht.contains(1001));
    assert(!ht.remove(1001));

    // initialCap <= 0 phải tự đưa về mặc định 101
    HashTable<int, int> zeroCap(0);
    HashTable<int, int> negCap(-5);
    assert(zeroCap.bucketcount() == 101);
    assert(negCap.bucketcount() == 101);

    std::cout << "[PASS] 1. Empty state & boundary capacity\n";
}

// 2. Thêm, tra cứu MC1 (mutable + const), ghi đè trùng khóa với struct Item
void testInsertFindAndOverwriteItem() {
    HashTable<int, Item> items;
    items.insert(1001, Item{1001, "Paracetamol 500mg", "Thuoc", "Hop", 25000, 100, 20});
    items.insert(1002, Item{1002, "Khau trang N95", "VatTu", "Hop", 45000, 60, 80});

    assert(!items.empty());
    assert(items.size() == 2);
    assert(items.contains(1001));
    assert(items.contains(1002));
    assert(!items.contains(9999));

    // Sửa trực tiếp qua con trỏ find() không const
    Item* found = items.find(1001);
    assert(found != nullptr);
    assert(found->itemname == "Paracetamol 500mg");
    found->totalcount = 150;

    // Kiểm tra đọc qua overload const find()
    const HashTable<int, Item>& constRef = items;
    const Item* cFound = constRef.find(1001);
    assert(cFound != nullptr && cFound->totalcount == 150);
    assert(constRef.find(9999) == nullptr);

    // Chèn trùng khóa -> ghi đè giá trị, không tăng size()
    items.insert(1001, Item{1001, "Efferalgan 500mg", "Thuoc", "Hop", 28000, 150, 20});
    assert(items.size() == 2);
    assert(items.find(1001)->itemname == "Efferalgan 500mg");
    assert(items.find(1001)->price == 28000);

    std::cout << "[PASS] 2. Insert, find (mutable/const) & overwrite duplicate key\n";
}

// 3. Xử lý đụng độ Separate Chaining & xóa đầu/giữa/cuối cùng bucket
void testCollisionAndRemovePositions() {
    // cap = 5 -> 3 phần tử (loadFactor = 0.6 <= 0.75) chưa rehash
    // Các khóa 1, 6, 11 đều có hashkey(k, 5) == 1 -> nối thành xích: 11 -> 6 -> 1
    HashTable<int, std::string> col(5);
    col.insert(1, "node-1");
    col.insert(6, "node-6");
    col.insert(11, "node-11");

    assert(col.bucketcount() == 5);
    assert(col.size() == 3);
    assert(*col.find(1) == "node-1");
    assert(*col.find(6) == "node-6");
    assert(*col.find(11) == "node-11");

    // Xóa khóa không tồn tại nhưng cùng bucket (16 % 5 == 1)
    assert(!col.remove(16));
    assert(col.size() == 3);

    // Xóa nút ở GIỮA chuỗi (6): nhánh prev != nullptr
    assert(col.remove(6));
    assert(col.size() == 2);
    assert(!col.contains(6));
    assert(*col.find(11) == "node-11");
    assert(*col.find(1) == "node-1");

    // Xóa nút ở ĐẦU chuỗi (11): nhánh prev == nullptr
    assert(col.remove(11));
    assert(col.size() == 1);
    assert(!col.contains(11));
    assert(*col.find(1) == "node-1");

    // Xóa nút CUỐI CÙNG (1)
    assert(col.remove(1));
    assert(col.empty());
    assert(col.size() == 0);
    assert(!col.remove(1));

    // Chèn lại khóa vừa xóa
    col.insert(6, "node-6-reinsert");
    assert(col.size() == 1);
    assert(*col.find(6) == "node-6-reinsert");

    std::cout << "[PASS] 3. Collision chaining & remove (head/middle/tail/re-insert)\n";
}

// 4. Khóa số nguyên âm & khóa 0 (kiểm tra nhánh if (h < 0) h += cap)
void testNegativeAndZeroKeys() {
    HashTable<int, int> ht(7);
    ht.insert(0, 100);
    ht.insert(-1, 200);
    ht.insert(-7, 300);
    ht.insert(-9999, 400);

    assert(ht.size() == 4);
    assert(*ht.find(0) == 100);
    assert(*ht.find(-1) == 200);
    assert(*ht.find(-7) == 300);
    assert(*ht.find(-9999) == 400);

    assert(ht.remove(-7));
    assert(!ht.contains(-7));
    assert(ht.size() == 3);

    std::cout << "[PASS] 4. Zero & negative int keys\n";
}

// 5. Khóa chuỗi std::string (rỗng, ASCII, UTF-8)
void testStringKeys() {
    HashTable<std::string, int> ht(7);
    ht.insert("", 0);
    ht.insert("SKU-001", 1001);
    ht.insert("Paracetamol 500mg", 1002);
    ht.insert("Thuốc cảm cúm", 1003);

    assert(ht.size() == 4);
    assert(*ht.find("") == 0);
    assert(*ht.find("SKU-001") == 1001);
    assert(*ht.find("Paracetamol 500mg") == 1002);
    assert(*ht.find("Thuốc cảm cúm") == 1003);
    assert(ht.find("Khong-Co") == nullptr);

    ht.insert("SKU-001", 2001);
    assert(ht.size() == 4);
    assert(*ht.find("SKU-001") == 2001);

    assert(ht.remove("SKU-001"));
    assert(!ht.contains("SKU-001"));
    assert(ht.size() == 3);

    std::cout << "[PASS] 5. String keys (empty, ASCII, UTF-8)\n";
}

// 6. Rehash nhiều lần (chống tái phát lỗi mất nút) & giữ cố định địa chỉ Batch*
void testRehashAndPointerStability() {
    HashTable<int, Batch> batches(5);
    batches.insert(2001, Batch{2001, 1001, "A1-01", 20270101, 100, 100});

    // Lưu địa chỉ con trỏ TRƯỚC khi rehash
    const Batch* stablePtr2001 = batches.find(2001);
    assert(stablePtr2001 != nullptr);

    // Chèn 1000 lô -> kích hoạt rehash liên tiếp: 5 -> 11 -> 23 -> ... -> 1535
    for (int id = 2002; id <= 3000; ++id) {
        batches.insert(id, Batch{id, 1001, "A1-01", 20270101, 100, id % 100});
    }

    assert(batches.size() == 1000);
    assert(batches.bucketcount() > 5);
    assert(batches.loadfactor() <= 0.75);

    // Địa chỉ Node không đổi sau rehash -> MinHeap<Batch*> trong WarehouseEngine an toàn
    assert(batches.find(2001) == stablePtr2001);

    // Mọi phần tử đều phải còn nguyên vẹn sau nhiều lần rehash
    for (int id = 2001; id <= 3000; ++id) {
        const Batch* b = batches.find(id);
        assert(b != nullptr);
        assert(b->batchid == id);
        if (id == 2001) {
            assert(b->allowcount == 100);
        } else {
            assert(b->allowcount == id % 100);
        }
    }

    std::cout << "[PASS] 6. Multi-rehash (1000 items) & pointer stability\n";
}

// 7. Duyệt foreach const (chống tái phát lỗi quên khởi tạo i = 0 và thiếu const)
void testForEachConst() {
    HashTable<int, int> ht(11);

    int emptyVisits = 0;
    ht.foreach([&](int, int) { ++emptyVisits; });
    assert(emptyVisits == 0);

    long long expectedKeySum = 0;
    long long expectedValSum = 0;
    for (int k = 1; k <= 50; ++k) {
        ht.insert(k, k * 10);
        expectedKeySum += k;
        expectedValSum += k * 10;
    }

    const HashTable<int, int>& constHt = ht;
    int visited = 0;
    long long keySum = 0;
    long long valSum = 0;
    constHt.foreach([&](int k, int v) {
        ++visited;
        keySum += k;
        valSum += v;
    });

    assert(visited == 50);
    assert(keySum == expectedKeySum);
    assert(valSum == expectedValSum);

    std::cout << "[PASS] 7. Const foreach traversal\n";
}

// 8. clear() giải phóng sạch & tái sử dụng an toàn
void testClearAndReuse() {
    HashTable<int, int> ht(13);
    for (int i = 1; i <= 40; ++i) {
        ht.insert(i, i * 2);
    }
    assert(ht.size() == 40);

    ht.clear();
    assert(ht.empty());
    assert(ht.size() == 0);
    assert(ht.loadfactor() == 0.0);
    for (int i = 1; i <= 40; ++i) {
        assert(ht.find(i) == nullptr);
    }

    // Dùng lại bảng sau khi clear
    ht.insert(99, 990);
    assert(ht.size() == 1);
    assert(*ht.find(99) == 990);

    std::cout << "[PASS] 8. Clear & reuse safely\n";
}

}  // namespace

int main() {
    testEmptyAndInitialCapacity();
    testInsertFindAndOverwriteItem();
    testCollisionAndRemovePositions();
    testNegativeAndZeroKeys();
    testStringKeys();
    testRehashAndPointerStability();
    testForEachConst();
    testClearAndReuse();

    std::cout << "\nALL HASHTABLE TESTS PASSED (8/8)!\n";
    return 0;
}