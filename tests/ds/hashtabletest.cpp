#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "../core/ds/hashtable.hpp"

namespace {

struct TestFailure : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

#define REQUIRE(expr)                                                   \
    do {                                                                \
        if (!(expr)) {                                                  \
            throw TestFailure(std::string("Line ") +                    \
                              std::to_string(__LINE__) +                \
                              ": FAILED -> " #expr);                    \
        }                                                               \
    } while (false)

#define REQUIRE_MSG(expr, msg)                                          \
    do {                                                                \
        if (!(expr)) {                                                  \
            throw TestFailure(std::string("Line ") +                    \
                              std::to_string(__LINE__) +                \
                              ": FAILED -> " #expr " (" + (msg) + ")"); \
        }                                                               \
    } while (false)

struct SampleItem {
    std::string code;
    int stock{0};

    bool operator==(const SampleItem& other) const {
        return code == other.code && stock == other.stock;
    }
};

// ============================================================================
// 1. Trạng thái khởi tạo & bảng rỗng
// ============================================================================

void testDefaultConstructedTableIsEmptyWithPositiveCapacity() {
    HashTable<std::string, int> table;

    REQUIRE(table.empty());
    REQUIRE(table.size() == 0);
    REQUIRE(table.bucketcount() > 0);
    REQUIRE(table.loadfactor() == 0.0);
}

void testFindOnEmptyTableReturnsNullptr() {
    HashTable<std::string, int> table;

    REQUIRE(table.find("SKU-001") == nullptr);
    REQUIRE(!table.contains("SKU-001"));
}

void testRemoveOnEmptyTableReturnsFalseAndKeepsSizeZero() {
    HashTable<std::string, int> table;

    REQUIRE(!table.remove("SKU-001"));
    REQUIRE(table.size() == 0);
    REQUIRE(table.empty());
}

void testClearOnEmptyTableIsSafeNoOp() {
    HashTable<int, int> table;

    table.clear();
    REQUIRE(table.empty());
    REQUIRE(table.size() == 0);
}

// ============================================================================
// 2. Chèn, tra cứu, cập nhật trùng khóa (MC1)
// ============================================================================

void testInsertAndFindSingleStringKey() {
    HashTable<std::string, int> table;

    table.insert("SKU-001", 100);

    REQUIRE(!table.empty());
    REQUIRE(table.size() == 1);
    REQUIRE(table.contains("SKU-001"));

    int* value = table.find("SKU-001");
    REQUIRE(value != nullptr);
    REQUIRE(*value == 100);
}

void testFindMissingKeyWhenTableNonEmptyReturnsNullptr() {
    HashTable<std::string, int> table;
    table.insert("SKU-001", 10);
    table.insert("SKU-002", 20);

    REQUIRE(table.find("SKU-999") == nullptr);
    REQUIRE(!table.contains("SKU-999"));
}

void testInsertDuplicateKeyOverwritesValueWithoutGrowingSize() {
    HashTable<std::string, int> table;
    table.insert("SKU-001", 10);

    table.insert("SKU-001", 99);

    REQUIRE(table.size() == 1);
    int* value = table.find("SKU-001");
    REQUIRE(value != nullptr);
    REQUIRE(*value == 99);

    // Xóa 1 lần phải hết hẳn (bắt lỗi chèn trùng 2 node cùng khóa)
    REQUIRE(table.remove("SKU-001"));
    REQUIRE(table.find("SKU-001") == nullptr);
    REQUIRE(table.size() == 0);
}

void testFindReturnsMutablePointerForInPlaceUpdate() {
    HashTable<std::string, int> table;
    table.insert("SKU-001", 50);

    int* value = table.find("SKU-001");
    REQUIRE(value != nullptr);
    *value = 35;

    int* updated = table.find("SKU-001");
    REQUIRE(updated != nullptr);
    REQUIRE(*updated == 35);
}

void testStoresAndRetrievesCustomStructValues() {
    HashTable<std::string, SampleItem> table;
    const SampleItem expected{"SKU-007", 25};

    table.insert("SKU-007", expected);

    SampleItem* found = table.find("SKU-007");
    REQUIRE(found != nullptr);
    REQUIRE(*found == expected);
}

// ============================================================================
// 3. Xử lý va chạm (Collision Chain: xóa đầu / giữa / cuối chuỗi)
// Với capacity = 11 và hashkey(int) = key % 11:
// 1, 12, 23 cùng nằm ở bucket 1 và 3/11 < 0.7 -> chuỗi: 23 -> 12 -> 1
// ============================================================================

void testFindReturnsAllValuesInSameCollisionBucket() {
    HashTable<int, std::string> table(11);
    table.insert(1, "one");
    table.insert(12, "twelve");
    table.insert(23, "twenty-three");

    REQUIRE(table.size() == 3);
    REQUIRE(table.find(1) != nullptr && *table.find(1) == "one");
    REQUIRE(table.find(12) != nullptr && *table.find(12) == "twelve");
    REQUIRE(table.find(23) != nullptr && *table.find(23) == "twenty-three");
}

void testRemoveHeadOfCollisionChainKeepsRemainingNodes() {
    HashTable<int, std::string> table(11);
    table.insert(1, "one");
    table.insert(12, "twelve");
    table.insert(23, "twenty-three");  // head

    REQUIRE(table.remove(23));
    REQUIRE(table.size() == 2);
    REQUIRE(table.find(23) == nullptr);
    REQUIRE(table.find(12) != nullptr && *table.find(12) == "twelve");
    REQUIRE(table.find(1) != nullptr && *table.find(1) == "one");
}

void testRemoveMiddleOfCollisionChainRelinksChain() {
    HashTable<int, std::string> table(11);
    table.insert(1, "one");
    table.insert(12, "twelve");        // middle
    table.insert(23, "twenty-three");

    REQUIRE(table.remove(12));
    REQUIRE(table.size() == 2);
    REQUIRE(table.find(12) == nullptr);
    REQUIRE(table.find(23) != nullptr && *table.find(23) == "twenty-three");
    REQUIRE(table.find(1) != nullptr && *table.find(1) == "one");
}

void testRemoveTailOfCollisionChainKeepsHeadAndMiddle() {
    HashTable<int, std::string> table(11);
    table.insert(1, "one");            // tail
    table.insert(12, "twelve");
    table.insert(23, "twenty-three");

    REQUIRE(table.remove(1));
    REQUIRE(table.size() == 2);
    REQUIRE(table.find(1) == nullptr);
    REQUIRE(table.find(23) != nullptr && *table.find(23) == "twenty-three");
    REQUIRE(table.find(12) != nullptr && *table.find(12) == "twelve");
}

// ============================================================================
// 4. Xóa, chèn lại & clear()
// ============================================================================

void testRemoveMissingKeyReturnsFalseWithoutChangingSize() {
    HashTable<std::string, int> table;
    table.insert("SKU-001", 10);

    REQUIRE(!table.remove("SKU-404"));
    REQUIRE(table.size() == 1);
    REQUIRE(table.contains("SKU-001"));
}

void testRemoveSameKeyTwiceReturnsFalseSecondTime() {
    HashTable<std::string, int> table;
    table.insert("SKU-001", 10);

    REQUIRE(table.remove("SKU-001"));
    REQUIRE(!table.remove("SKU-001"));
    REQUIRE(table.size() == 0);
}

void testRemoveThenReinsertKeyStoresNewValue() {
    HashTable<std::string, int> table;
    table.insert("SKU-001", 10);
    REQUIRE(table.remove("SKU-001"));

    table.insert("SKU-001", 77);

    REQUIRE(table.size() == 1);
    int* value = table.find("SKU-001");
    REQUIRE(value != nullptr);
    REQUIRE(*value == 77);
}

void testClearDeletesAllEntriesAndAllowsFreshInsertion() {
    HashTable<std::string, int> table;
    table.insert("A", 1);
    table.insert("B", 2);
    table.insert("C", 3);

    table.clear();

    REQUIRE(table.empty());
    REQUIRE(table.size() == 0);
    REQUIRE(table.find("A") == nullptr);
    REQUIRE(table.find("B") == nullptr);
    REQUIRE(table.find("C") == nullptr);

    table.insert("A", 99);
    REQUIRE(table.size() == 1);
    REQUIRE(table.find("A") != nullptr && *table.find("A") == 99);
}

// ============================================================================
// 5. Rehash (bắt trực tiếp lỗi mất node / hỏng con trỏ next trong rehash!)
// ============================================================================

void testRehashGrowsCapacityWhenLoadFactorExceedsThreshold() {
    HashTable<int, int> table(5);

    // Chèn phần tử thứ 4: (3 + 1.0) / 5 = 0.8 > 0.7 -> phải kích hoạt rehash
    table.insert(1, 10);
    table.insert(2, 20);
    table.insert(3, 30);
    table.insert(4, 40);

    REQUIRE(table.bucketcount() > 5);
    REQUIRE(table.loadfactor() <= 0.7 + 1e-9);
    REQUIRE(table.size() == 4);
    REQUIRE(table.find(1) != nullptr && *table.find(1) == 10);
    REQUIRE(table.find(2) != nullptr && *table.find(2) == 20);
    REQUIRE(table.find(3) != nullptr && *table.find(3) == 30);
    REQUIRE(table.find(4) != nullptr && *table.find(4) == 40);
}

void testRehashPreservesAllEntriesAcrossMultipleResizesAndCollisions() {
    HashTable<int, int> table(5);
    constexpr int kTotalKeys = 200;

    for (int i = 0; i < kTotalKeys; ++i) {
        table.insert(i, i * 10);
    }

    REQUIRE(table.size() == kTotalKeys);
    REQUIRE(table.loadfactor() <= 0.7 + 1e-9);

    for (int i = 0; i < kTotalKeys; ++i) {
        int* found = table.find(i);
        REQUIRE_MSG(found != nullptr, "Lost key after rehash: " + std::to_string(i));
        REQUIRE_MSG(*found == i * 10, "Wrong value for key: " + std::to_string(i));
    }

    REQUIRE(table.find(-1) == nullptr);
    REQUIRE(table.find(kTotalKeys) == nullptr);
}

void testRehashPreservesStringKeysAndAllowsRemovalAfterwards() {
    HashTable<std::string, int> table(5);
    constexpr int kTotalKeys = 100;

    for (int i = 0; i < kTotalKeys; ++i) {
        table.insert("SKU-" + std::to_string(i), i);
    }

    REQUIRE(table.size() == kTotalKeys);

    for (int i = 0; i < kTotalKeys; i += 2) {
        REQUIRE(table.remove("SKU-" + std::to_string(i)));
    }

    REQUIRE(table.size() == kTotalKeys / 2);

    for (int i = 0; i < kTotalKeys; ++i) {
        const std::string key = "SKU-" + std::to_string(i);
        if (i % 2 == 0) {
            REQUIRE_MSG(table.find(key) == nullptr, "Removed key still exists: " + key);
        } else {
            int* found = table.find(key);
            REQUIRE_MSG(found != nullptr, "Missing remaining key: " + key);
            REQUIRE(*found == i);
        }
    }
}

// ============================================================================
// 6. Edge Cases khóa (số âm, INT_MIN, chuỗi rỗng, UTF-8) & Const/Ownership
// ============================================================================

void testSupportsNegativeIntKeysIncludingIntMin() {
    HashTable<int, std::string> table(11);
    const int minInt = std::numeric_limits<int>::min();

    table.insert(-1, "neg-one");
    table.insert(-11, "neg-eleven");
    table.insert(-99999, "neg-large");
    table.insert(minInt, "int-min");

    REQUIRE(table.size() == 4);
    REQUIRE(table.find(-1) != nullptr && *table.find(-1) == "neg-one");
    REQUIRE(table.find(-11) != nullptr && *table.find(-11) == "neg-eleven");
    REQUIRE(table.find(-99999) != nullptr && *table.find(-99999) == "neg-large");
    REQUIRE(table.find(minInt) != nullptr && *table.find(minInt) == "int-min");
}

void testSupportsEmptyStringKey() {
    HashTable<std::string, int> table;

    table.insert("", 123);

    REQUIRE(table.size() == 1);
    REQUIRE(table.find("") != nullptr && *table.find("") == 123);
    REQUIRE(table.remove(""));
    REQUIRE(table.find("") == nullptr);
}

void testSupportsUtf8VietnameseStringKeys() {
    HashTable<std::string, int> table;
    const std::string key1 = "Găng tay y tế";
    const std::string key2 = "Khẩu trang N95";

    table.insert(key1, 40);
    table.insert(key2, 80);

    REQUIRE(table.find(key1) != nullptr && *table.find(key1) == 40);
    REQUIRE(table.find(key2) != nullptr && *table.find(key2) == 80);
}

void testSupportsReadOnlyQueriesOnConstReference() {
    HashTable<std::string, int> table;
    table.insert("SKU-001", 42);

    const HashTable<std::string, int>& constRef = table;
    REQUIRE(constRef.size() == 1);
    REQUIRE(!constRef.empty());
    REQUIRE(constRef.bucketcount() > 0);
    REQUIRE(constRef.loadfactor() > 0.0);
    REQUIRE(constRef.contains("SKU-001"));
    REQUIRE(!constRef.contains("SKU-999"));

    const int* found = constRef.find("SKU-001");
    REQUIRE(found != nullptr);
    REQUIRE(*found == 42);
}

void testCopyOperationsAreDeletedToPreventDoubleFree() {
    static_assert(!std::is_copy_constructible_v<HashTable<int, int>>);
    static_assert(!std::is_copy_assignable_v<HashTable<int, int>>);
}

struct TestCase {
    const char* name;
    void (*fn)();
};

}  // namespace

int main() {
    const std::vector<TestCase> tests = {
        {"DefaultConstructedTableIsEmptyWithPositiveCapacity", testDefaultConstructedTableIsEmptyWithPositiveCapacity},
        {"FindOnEmptyTableReturnsNullptr", testFindOnEmptyTableReturnsNullptr},
        {"RemoveOnEmptyTableReturnsFalseAndKeepsSizeZero", testRemoveOnEmptyTableReturnsFalseAndKeepsSizeZero},
        {"ClearOnEmptyTableIsSafeNoOp", testClearOnEmptyTableIsSafeNoOp},
        {"InsertAndFindSingleStringKey", testInsertAndFindSingleStringKey},
        {"FindMissingKeyWhenTableNonEmptyReturnsNullptr", testFindMissingKeyWhenTableNonEmptyReturnsNullptr},
        {"InsertDuplicateKeyOverwritesValueWithoutGrowingSize", testInsertDuplicateKeyOverwritesValueWithoutGrowingSize},
        {"FindReturnsMutablePointerForInPlaceUpdate", testFindReturnsMutablePointerForInPlaceUpdate},
        {"StoresAndRetrievesCustomStructValues", testStoresAndRetrievesCustomStructValues},
        {"FindReturnsAllValuesInSameCollisionBucket", testFindReturnsAllValuesInSameCollisionBucket},
        {"RemoveHeadOfCollisionChainKeepsRemainingNodes", testRemoveHeadOfCollisionChainKeepsRemainingNodes},
        {"RemoveMiddleOfCollisionChainRelinksChain", testRemoveMiddleOfCollisionChainRelinksChain},
        {"RemoveTailOfCollisionChainKeepsHeadAndMiddle", testRemoveTailOfCollisionChainKeepsHeadAndMiddle},
        {"RemoveMissingKeyReturnsFalseWithoutChangingSize", testRemoveMissingKeyReturnsFalseWithoutChangingSize},
        {"RemoveSameKeyTwiceReturnsFalseSecondTime", testRemoveSameKeyTwiceReturnsFalseSecondTime},
        {"RemoveThenReinsertKeyStoresNewValue", testRemoveThenReinsertKeyStoresNewValue},
        {"ClearDeletesAllEntriesAndAllowsFreshInsertion", testClearDeletesAllEntriesAndAllowsFreshInsertion},
        {"RehashGrowsCapacityWhenLoadFactorExceedsThreshold", testRehashGrowsCapacityWhenLoadFactorExceedsThreshold},
        {"RehashPreservesAllEntriesAcrossMultipleResizesAndCollisions", testRehashPreservesAllEntriesAcrossMultipleResizesAndCollisions},
        {"RehashPreservesStringKeysAndAllowsRemovalAfterwards", testRehashPreservesStringKeysAndAllowsRemovalAfterwards},
        {"SupportsNegativeIntKeysIncludingIntMin", testSupportsNegativeIntKeysIncludingIntMin},
        {"SupportsEmptyStringKey", testSupportsEmptyStringKey},
        {"SupportsUtf8VietnameseStringKeys", testSupportsUtf8VietnameseStringKeys},
        {"SupportsReadOnlyQueriesOnConstReference", testSupportsReadOnlyQueriesOnConstReference},
        {"CopyOperationsAreDeletedToPreventDoubleFree", testCopyOperationsAreDeletedToPreventDoubleFree},
    };

    int passed = 0;
    int failed = 0;

    for (const auto& tc : tests) {
        try {
            tc.fn();
            std::cout << "[ PASS ] " << tc.name << '\n';
            ++passed;
        } catch (const TestFailure& e) {
            std::cout << "[ FAIL ] " << tc.name << " -> " << e.what() << '\n';
            ++failed;
        } catch (const std::exception& e) {
            std::cout << "[ FAIL ] " << tc.name << " -> unexpected exception: " << e.what() << '\n';
            ++failed;
        }
    }

    std::cout << "\nSummary: " << passed << "/" << tests.size()
              << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}