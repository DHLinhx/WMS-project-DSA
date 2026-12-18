#include <cassert>
#include <iostream>
#include <string>

#include "../../core/ds/Trie.hpp"

int main() {
    // 1. Test Trie rỗng & edge cases đầu vào rỗng
    Trie trie;
    assert(trie.empty());
    assert(trie.size() == 0);
    assert(trie.nodeCount() == 1); // chỉ có root
    assert(!trie.insert("", 1001));
    assert(trie.searchPrefix("").empty());
    assert(trie.searchPrefix("Thuoc").empty());
    assert(!trie.startsWith(""));
    assert(!trie.containsExact("Thuoc"));
    assert(!trie.remove("Thuoc", 1001));

    // 2. Chèn dữ liệu mô phỏng persistence/data/items.csv
    assert(trie.insert("Thuoc Paracetamol 500mg", 1001));
    assert(!trie.insert("Thuoc Paracetamol 500mg", 1001)); // chặn trùng (key, itemId)
    assert(trie.insert("Thuoc Amoxicillin 500mg", 1002));
    assert(trie.insert("Thuoc Vitamin C 1000mg", 1003));
    assert(trie.insert("Khau trang y te N95", 1004));
    assert(trie.insert("Khau trang y te 4 lop", 1005));
    assert(trie.insert("Bong", 1006));              // từ ngắn là tiền tố của từ dài hơn
    assert(trie.insert("Bong bang vo trung", 1007));
    assert(trie.insert("Bong gon y te", 1008));
    assert(trie.size() == 8);

    // 3. Test tiền tố không phân biệt chữ hoa/thường & thứ tự từ điển
    auto thuocRes = trie.searchPrefix("THUOC ");
    assert(thuocRes.size() == 3);
    assert(thuocRes[0] == 1002); // Amoxicillin
    assert(thuocRes[1] == 1001); // Paracetamol
    assert(thuocRes[2] == 1003); // Vitamin C

    // Test giới hạn limit
    auto top2 = trie.searchPrefix("thuoc", 2);
    assert(top2.size() == 2);
    assert(top2[0] == 1002 && top2[1] == 1001);
    assert(trie.searchPrefix("thuoc", 0).empty());

    // Test tiền tố rỗng trả về toàn bộ 8 vật tư
    auto allRes = trie.searchPrefix("");
    assert(allRes.size() == 8);

    // Test tiền tố không khớp
    assert(trie.searchPrefix("KhongTonTai").empty());
    assert(!trie.startsWith("KhongTonTai"));

    // 4. Test tiền tố chồng lấp ("Bong" là tiền tố của "Bong bang..." và "Bong gon...")
    auto bongRes = trie.searchPrefix("bong");
    assert(bongRes.size() == 3);
    assert(bongRes[0] == 1006); // "Bong"
    assert(bongRes[1] == 1007); // "Bong bang vo trung"
    assert(bongRes[2] == 1008); // "Bong gon y te"

    // Xóa từ ngắn "Bong" KHÔNG được làm hỏng 2 từ dài hơn
    assert(trie.remove("Bong", 1006));
    assert(!trie.containsExact("Bong"));
    assert(trie.containsExact("Bong bang vo trung"));
    assert(trie.containsExact("Bong gon y te"));
    auto bongAfter = trie.searchPrefix("bong");
    assert(bongAfter.size() == 2);
    assert(bongAfter[0] == 1007 && bongAfter[1] == 1008);

    // 5. Test 2 vật tư trùng tên khác itemId
    assert(trie.insert("Khau trang y te N95", 2004));
    assert(trie.size() == 8);
    auto ktRes = trie.searchPrefix("khau trang y te n");
    assert(ktRes.size() == 2);
    assert(ktRes[0] == 1004 && ktRes[1] == 2004);
    assert(trie.remove("Khau trang y te N95", 1004));
    assert(trie.containsExact("Khau trang y te N95")); // vẫn còn 2004
    auto ktAfter = trie.searchPrefix("khau trang y te n");
    assert(ktAfter.size() == 1 && ktAfter[0] == 2004);

    // 6. Test cắt tỉa nút (pruning) khi xóa toàn bộ phần tử -> nodeCount quay về 1
    Trie pruneTrie;
    assert(pruneTrie.insert("abc", 1));
    assert(pruneTrie.insert("abd", 2));
    assert(pruneTrie.insert("ab", 3));
    assert(pruneTrie.nodeCount() == 5); // root + a + b + c + d

    assert(pruneTrie.remove("abc", 1));
    assert(pruneTrie.nodeCount() == 4); // đã xóa nút c

    assert(pruneTrie.remove("abd", 2));
    assert(pruneTrie.nodeCount() == 3); // đã xóa nút d, giữ a và b cho "ab"

    assert(!pruneTrie.remove("ab", 999)); // sai itemId -> không xóa
    assert(pruneTrie.remove("ab", 3));
    assert(pruneTrie.empty());
    assert(pruneTrie.nodeCount() == 1); // cắt tỉa sạch về đúng 1 nút root!

    // 7. Test UTF-8 tiếng Việt có dấu & clear()
    assert(pruneTrie.insert("Thuốc cảm cúm", 501));
    assert(pruneTrie.insert("Thuốc nhỏ mắt", 502));
    auto vnRes = pruneTrie.searchPrefix("Thuốc");
    assert(vnRes.size() == 2);
    pruneTrie.clear();
    assert(pruneTrie.empty() && pruneTrie.nodeCount() == 1);

    std::cout << "[PASS] All Trie tests passed!" << std::endl;
    return 0;
}
