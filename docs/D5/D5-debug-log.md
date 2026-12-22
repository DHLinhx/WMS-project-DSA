# D5-debug-log

# D5 – Nhật ký Debug Thực tế (Tổng hợp cả nhóm)

## Mẫu ghi nhận

- **Triệu chứng:** …
- **Nguyên nhân gốc:** …
- **Cách sửa:** …
- **Test chống tái phát:** …

---

## 1. Lỗi của Huy

### Lỗi #1 – Lệch kiểu dữ liệu `expirydate` và tên trường với `core/model/batch.hpp`

- **Ngày:** 13/12 | **File:** `core/algorithm/fefodispatcher.hpp`
- **Triệu chứng:** Thiết kế ban đầu giả định `expiryDate` là `std::string` (`"YYYY-MM-DD"`) và tên trường viết camelCase (`batchId`, `allowCount`), nhưng model thật của Lĩnh dùng chữ thường (`batchid`, `allowcount`) và `expirydate` kiểu `int` (`YYYYMMDD`).
- **Nguyên nhân gốc:** Chưa đồng bộ trực tiếp với file `core/model/batch.hpp` trước khi viết bản nháp.
- **Cách sửa:** `#include "../model/batch.hpp"`, viết `BatchPtrFefoLess` và `FefoDispatcher` đọc trực tiếp `batchid`, `expirydate` (`int`), `allowcount`.
- **Test chống tái phát:** `tests/ds/minheaptest.cpp` kiểm thử trực tiếp trên `Batch` và `BatchFefoLess` từ `core/model/batch.hpp` (12/12 pass).

---

## 2. Lỗi của Lĩnh

### **Lỗi #1 – Mất nút khi `rehash()` và 4 lỗi trong `foreach()` của `HashTable`**

- **Ngày:** 10/12 & 15/12 | **File:** `core/ds/HashTable.hpp`
- **Triệu chứng:** Khi chèn vượt ngưỡng tải `0.75` gây `rehash()`, một số phần tử bị mất khi tra lại; sau khi bổ sung hàm `foreach()`, trình biên dịch báo lỗi không tồn tại `curr->data`, không gọi được trên đối tượng `const` và có nguy cơ đọc chỉ số rác.
- **Nguyên nhân gốc:** Trong `rehash()`, quên gán `curr->next = newbuckets[idx]` trước khi đưa nút lên đầu bucket mới (làm đứt danh sách liên kết trong bucket); trong `foreach()`, quên khởi tạo `i = 0`, gọi nhầm `curr->data` thay vì `(curr->key, curr->value)` và thiếu từ khóa `const`.
- **Cách sửa:** Bổ sung đầy đủ `curr->next = newbuckets[idx]; newbuckets[idx] = curr;` trong `rehash()` (dòng 42–43) và sửa `foreach(Fn&& fn) const` khởi tạo `i = 0`, gọi `fn(curr->key, curr->value)` (dòng 151–160).
- **Test chống tái phát:** `tests/ds/HashTableTest.cpp` (biên dịch với `-Wall -Wextra -Werror`, pass 8/8): test #6 chèn 1.000 `Batch` kích hoạt nhiều lần `rehash` xác minh đủ 1.000 khóa và giữ cố định con trỏ `Batch*`; test #7 kiểm chứng `constHt.foreach(...)`.

## 3. Lỗi của Hạo

### Lỗi #1 – Không biên dịch được khi ghép `CancellableQueue.hpp` với `hashtable.hpp` (thiếu `public:`, constructor/destructor và lỗi `rehash()`)

- **Ngày:** 13/12 | **File:** `core/ds/CancellableQueue.hpp`, `core/ds/hashtable.hpp`
- **Triệu chứng:** Khi kéo `hashtable.hpp` từ `main` về để ghép `CancellableQueue`, không gọi được `insert`/`find`/`remove`/`size`, gặp hàng loạt lỗi cú pháp (`bucktets`, `cosnt`, `haskey`, `nulllptr`, `cur`/`curr`, `const K* key` thay vì `const K& key`), và hàm `rehash()` thiếu dòng nối `curr->next = newbuckets[idx];` nên dễ mất node khi đụng độ bucket.
- **Nguyên nhân gốc:** Bản đầu tiên của `hashtable.hpp` đẩy lên `main` chưa có mục `public:`, thiếu constructor/destructor khởi tạo `buckets`/`capacity`/`count` và chưa được compile thử trước khi merge.
- **Cách sửa:** Báo Lĩnh sửa lại đầy đủ trên `main` rồi mới `git merge main` vào nhánh `feat/cancellable-queue`. Trong `CancellableQueue::cancelById()`, do `index_.find(id)` trả `Node**`, mình chép sẵn `Node* target = *nodePtr;` trước rồi mới gọi `index_.remove(id)` và `list_.removeNode(target)` để tránh đọc vùng nhớ đã giải phóng (dangling pointer).
- **Test chống tái phát:** `tests/ds/CancellableQueueTest.cpp` có bài stress test 1.000 thao tác ngẫu nhiên với `initialBucketCap = 5` ép `rehash` nhiều lần, đối chiếu với mảng tuyến tính `NaiveBaseline` và luôn `assert(q.isConsistent())` sau mọi thao tác.

### Lỗi #2 – Lỗi linker `undefined reference to 'WinMain'`, commit nhầm file rỗng và Windows chặn chạy `.exe` test

- **Ngày:** 07/12 & 14/12 | **File:** `core/ds/DoublyLinkedList.hpp`, `presentation/api/JsonSerializer.hpp`, `tests/ds/DoublyLinkedListTest.cpp`, `tests/api/JsonSerializerTest.cpp`
- **Triệu chứng:** Chạy `g++ -std=c++17 -Wall -Wextra` báo `undefined reference to 'WinMain'`; lúc commit `JsonSerializer` Git hiện `2 files changed, 0 insertions(+)`. Khi lưu và biên dịch ra file `.exe`, PowerShell lại báo `An Application Control policy has blocked this file`.
- **Nguyên nhân gốc:** Lúc đầu bấm nhầm tạo thư mục tên `DoublyLinkedList.hpp` trong Explorer và quên bấm `Ctrl + S` trong VS Code nên file test trên ổ đĩa vẫn trống (không có `int main()`). Sau khi compile thành công thì tính năng Smart App Control trên Windows 11 chặn các file `.exe` tự biên dịch không có chữ ký số.
- **Cách sửa:** Xóa thư mục tạo nhầm, tạo lại đúng file trong VS Code và bật **Auto Save** để không quên lưu nữa; cấu hình lại Smart App Control để chạy được file test biên dịch cục bộ.
- **Test chống tái phát:** Luôn biên dịch với `-Wall -Wextra` và chạy thấy `[PASS]` trên cả 4 file test của Hạo (`DoublyLinkedListTest.cpp`, `CancellableQueueTest.cpp`, `OrderDispatchServiceTest.cpp`, `JsonSerializerTest.cpp`) trước khi xóa `.exe` tạm và `git commit`.

### Lỗi #3 – Chưa serialize được `Item` do `item.hpp` từng trống và còn sót `std::vector` / `std::unordered_map`

- **Ngày:** 14/12–15/12 | **File:** `core/ds/CancellableQueue.hpp`, `core/service/OrderDispatchService.hpp`, `presentation/api/JsonSerializer.hpp`, `tests/ds/CancellableQueueTest.cpp`, `tests/service/OrderDispatchServiceTest.cpp`
- **Triệu chứng:** Khi mới viết `JsonSerializer.hpp`, chưa thêm được hàm `toJson(const Item&)` vì `core/model/item.hpp` trên `main` trống 0 byte. Sau đó khi nhóm rà lại yêu cầu thuần DSA, phát hiện 5 file trên còn `#include <vector>` hoặc `#include <unordered_map>`.
- **Nguyên nhân gốc:** `item.hpp` chưa được đẩy nội dung ở đợt merge đầu; còn bản nháp ban đầu dùng tạm `std::vector` cho hàm `toVector()`, mảng lịch sử, mảng kết quả `allocateItem` và dùng `std::unordered_map` để giả lập tồn kho trong file test.
- **Cách sửa:** Nhắc Lĩnh bổ sung `item.hpp` rồi merge `origin/main` để thêm `toJson(long long)` và `toJson(const Item&)` (gồm `isLowStock`). Sau đó bỏ sạch `<vector>` và `<unordered_map>` ở toàn bộ 8 file của Hạo: đổi `toVector()` thành `forEach()`, đổi `processedOrders_`/`outOrders_` sang `DoublyLinkedList`, nâng `toJsonArray` thành template tổng quát + thêm `toJson(const DoublyLinkedList<T>&)`, và đổi mock trong test sang `HashTable<int, int>` + struct mảng thô (`NaiveBaseline`, `BatchSlice`).
- **Test chống tái phát:** Quét toàn bộ 8 file của Hạo xác nhận 0 kết quả `<vector>`, `<map>`, `<unordered_map>`; biên dịch và chạy lại cả 4 file test với `g++ -std=c++17 -Wall -Wextra` đều 0 warning và pass 100%.

## 4. Lỗi của Diệu

### Lỗi #1 – Đặt nhầm vị trí file test `ExpiryIndexTest.cpp`, thiếu chặn số âm ở `updateAllowCount` & còn dùng `std::vector`

- **Ngày:** 13/12 & 18/12 | **File:** `core/ds/ExpiryIndex.hpp`, `tests/ds/ExpiryIndexTest.cpp`
- **Triệu chứng:** Khi chạy `git add tests/ds/ExpiryIndexTest.cpp`, Git báo `pathspec did not match any files` do file test được tạo nhầm trong `core/ds/`. Sau khi Hạo review (D6), phát hiện thêm hàm `updateAllowCount()` chưa chặn `newAllowCount < 0` và `queryRange()` vẫn trả `std::vector<Batch>` trong khi toàn nhóm đã chuyển sang `DynamicArray<T>`.
- **Nguyên nhân gốc:** Nhấp chuột phải tạo file nhầm thư mục `core/ds/` trong VS Code; bản nháp Tuần 1 mới kiểm tra trường hợp lô không tồn tại mà chưa chặn đầu vào âm.
- **Cách sửa:** Di chuyển test về đúng `tests/ds/ExpiryIndexTest.cpp`; thêm `if (newAllowCount < 0) return false;` trong `updateAllowCount`, bổ sung `insertUnique()` dùng `try_emplace`, và chuyển `queryRange()` sang trả `DynamicArray<Batch>`.
- **Test chống tái phát:** `tests/ds/ExpiryIndexTest.cpp` assert `!index.updateAllowCount(20261220, 2001, -10)` và `!index.insertUnique(b1)`, đồng thời biên dịch kiểm chứng tương thích với `mc1mc2test.cpp`, `BenchmarkRunner.cpp` và `Routes.cpp`.

### Lỗi #2 – Nguy cơ làm hỏng nhánh tiền tố chồng lấp khi xóa trong `Trie` & phát hiện lỗi truyền ngược tham số khi tích hợp `WarehouseEngine`

- **Ngày:** 18/12 | **File:** `core/ds/Trie.hpp`, `core/service/WarehouseEngine.hpp` (dòng 129)
- **Triệu chứng:** Khi thiết kế hàm `Trie::remove(key, itemId)`, nếu xóa từ ngắn là tiền tố của từ dài hơn (vd. xóa `"Bong"` khi vẫn còn `"Bong bang vo trung"`) hoặc xóa 1 trong 2 `itemId` trùng tên mà không kiểm tra điều kiện `node->itemIds.empty() && node->firstChild == nullptr` thì có nguy cơ xóa nhầm nhánh con hoặc để lại nút rỗng rò rỉ bộ nhớ. Ngoài ra, khi kiểm tra ghép vào `core/service/WarehouseEngine.hpp` (dòng 129), phát hiện gọi ngược tham số `expiryIndex_.updateAllowCount(b->expirydate, b->allowcount, b->batchid)` thay vì `(expirydate, batchid, allowcount)`.
- **Nguyên nhân gốc:** Thiếu kiểm tra đồng thời số `itemId` còn lại và `firstChild` ở bước đệ quy cắt tỉa ngược; phía gọi nhầm thứ tự 2 tham số kiểu `int` cạnh nhau (`batchId` và `newAllowCount`).
- **Cách sửa:** Cài đặt `removeRecursive()` chỉ cắt tỉa nút khi `node != root_ && node->itemIds.empty() && node->firstChild == nullptr`, theo dõi `nodeCount()` để xác minh; ghi nhận lỗi dòng 129 của `WarehouseEngine.hpp` báo Lĩnh sửa lại đúng thứ tự `(b->expirydate, b->batchid, b->allowcount)`.
- **Test chống tái phát:** `tests/ds/TrieTest.cpp` kiểm thử xóa từ ngắn `"Bong"` không ảnh hưởng `"Bong bang vo trung"`, xóa 1 trong 2 `itemId` trùng tên, và xác minh `pruneTrie.nodeCount() == 1` sau khi xóa hết toàn bộ khóa.

## 5. Lỗi của Dương

### Lỗi #1 – Lệch tên trường `Batch` khi đọc CSV và lỗi dán lặp hàm ở `BenchmarkRunner.cpp`

- **Ngày:** 11/12 & 15/12 | **File:** `persistence/CsvStorage.cpp`, `benchmark/BenchmarkRunner.cpp`
- **Triệu chứng:** Khi viết khối đọc `batches.csv`, trình biên dịch báo lỗi không tìm thấy thuộc tính `instock`, `produce_date`, `expiry_date`, `supplier`; khi hoàn thiện `BenchmarkRunner.cpp` xảy ra nguy cơ lỗi `redefinition` do đoạn thân hàm `runScale`/`runAllAndExport` bị dán lặp 2 lần (dòng 196–361). Ngoài ra khi kiểm tra `origin/main` (commit `6205934`), phát hiện `core/model/item.hpp` từng bị trống 0 byte sau khi merge và `core/model/orderaction.hpp` dùng `#include "Batch.hpp"` khác chữ hoa/thường tên file `batch.hpp`.
- **Nguyên nhân gốc:** Tin theo gợi ý autocomplete của IDE khi gõ nhanh mà chưa đối chiếu trực tiếp file `core/model/batch.hpp` và chưa kiểm tra kỹ toàn file sau khi chỉnh sửa.
- **Cách sửa:** Đối chiếu đúng 6 trường trong `batch.hpp` (`batchid`, `itemid`, `slot`, `expirydate`, `initialcount`, `allowcount`), xóa đoạn code bị dán lặp ở `BenchmarkRunner.cpp` (giữ đúng 194 dòng sạch), đồng thời báo cho Lĩnh kiểm tra `item.hpp` và ghi góp ý `orderaction.hpp` vào `D6`.
- **Test chống tái phát:** Biên dịch bắt buộc bằng `g++ -std=c++17 -Wall -Wextra -O2` cả bản thư viện (`-c`) và file chạy test; `PersistenceRoundTripTest.cpp` pass 4/4 (gồm cả `DynamicArray` và mốc 10k/100k) và `benchmark_runner.exe` chạy thông suốt 10/10 phép đo.