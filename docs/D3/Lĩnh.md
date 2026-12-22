# D3

# **D3 — Thiết kế & Biện minh Lựa chọn (Phần MC1 & Kiến trúc 3 tầng của Bản thân) (Đặng Hoàng Lĩnh-25162073)**

## **1. Bảng so sánh 7 tiêu chí cho MC1 (Tra cứu chính xác theo `itemid` / `batchid`)**

| Tiêu chí | Linear Scan (Mảng thường) | Sorted Array + Binary Search | Balanced BST  | HashTable Open Addressing | **HashTable Separate Chaining (ĐƯỢC CHỌN)** |
| --- | --- | --- | --- | --- | --- |
| 1. Tra cứu theo khóa (`find`) | `O(n)` | `O(log n)` | `O(log n)` | `O(1)` trung bình | **`O(1)` trung bình** |
| 2. Thêm mới (`insert`) | `O(1)` cuối mảng | `O(n)` (dịch mảng) | `O(log n)` | `O(1)` khấu hao | **`O(1)` khấu hao (rehash `> 0.75`)** |
| 3. Xóa (`remove`) | `O(n)` | `O(n)` (dịch mảng) | `O(log n)` | `O(1)` (cần tombstone) | **`O(1)` trung bình (gỡ node)** |
| 4. Truy vấn khoảng / thứ tự | Không | Có | Có | Không | Không *(không cần cho MC1)* |
| 5. Chi phí bộ nhớ phụ | Thấp nhất | Thấp nhất | Cao (3 con trỏ/nút) | Trung bình | Trung bình (mảng bucket + `next*`) |
| 6. Ổn định địa chỉ bộ nhớ khi `rehash` | Không | Không | Có | **Không** (dịch chuyển cả mảng) | **CÓ** (chỉ nối lại `Node*`, địa chỉ `Batch*` cố định) |
| 7. Độ phức tạp tự cài đặt | Rất dễ | Dễ | Rất khó (xoay cân bằng) | Trung bình | **Gọn, rõ ràng, dễ kiểm chứng** |

## **2. Quy trình Q1–Q4 (Chương 16) cho MC1**

- **Q1 — Thao tác nào xảy ra thường xuyên nhất?** Tra cứu chính xác vật tư/lô theo mã và cập nhật tồn kho liên tục mỗi khi nhập lô hoặc xuất kho.
- **Q2 — MC1 có cần duy trì thứ tự hay truy vấn khoảng không?Không.** MC1 chỉ cần so khớp bằng (`==`) theo khóa định danh.
- **Q3 — Ràng buộc hiệu năng & an toàn bộ nhớ đặc thù là gì?** Ở quy mô `100.000` vật tư và `200.000` lô, tra cứu phải giữ `O(1)` trung bình.
- **Q4 — Quyết định & giới hạn:** Chọn tự cài **`HashTable` dùng Separate Chaining**, tự động `rehash(capacity * 2 + 1)` khi `loadFactor > 0.75`. Khi `rehash`, hàm chỉ gắn lại con trỏ `curr->next` sang mảng bucket mới mà không di chuyển `Node`, nên địa chỉ `Batch*` hoàn toàn bất biến.*Giới hạn:* Nếu nhiều khóa có cùng giá trị băm, độ phức tạp xấu nhất có thể suy biến về `O(n)` → giảm thiểu bằng kích thước bảng lẻ (`101 → 203 → 407...`) và hàm băm đa thức cơ số `31` cho chuỗi.

## **3. Các phương án bị loại & lý do cụ thể**

- **Loại Linear Scan (`NaiveBaseline`):** Quét `O(n)` chậm gấp **4.618,7×** ở mốc `100.000` bản ghi (`99.764 ms` vs `0.022 ms` cho 1.000 truy vấn).
- **Loại Sorted Array + Binary Search cho kho động:** Dù nhanh hơn quét tuyến tính `704,5×` ở `100k`, mỗi lần thêm/xóa vật tư đều tốn `O(n)` dịch phần tử nên không phù hợp kho cập nhật liên tục.
- **Loại Open Addressing (`Linear/Quadratic Probing`):** Khi `rehash` phải cấp phát mảng mới và chép lại phần tử làm hỏng con trỏ `Batch*` trong `fefoHeaps_`, đồng thời phức tạp hóa thao tác xóa (`tombstone`).
- **Loại `std::unordered_map` và `std::vector`:** MC1 yêu cầu tự cài từ đầu theo Mục 6.2; đồng thời tuân thủ quy định bỏ hoàn toàn `std::vector` bằng `DynamicArray<T>`.

## **4. Kiến trúc 3 tầng & cơ chế đồng bộ trong `WarehouseEngine`**

```
text
+----------------------------------------------------------------------+
| TẦNG 1: PRESENTATION (presentation/api/ + presentation/web/)         |
|  - Nhận input người dùng, hiển thị giao diện & SVG DSA               |
|  - Chỉ đọc trạng thái CTDL qua const getter (không tự ý sửa dữ liệu) |
+----------------------------------+-----------------------------------+
                                   |
                                   v
+----------------------------------------------------------------------+
| TẦNG 2: DSA CORE (core/)                                             |
|  - core/model/   : 5 struct thuần                                    |
|  - core/service/ : InventoryService, WarehouseEngine                 |
|                    đồng bộ 5 CTDL:                                   |
|      * items_, batches_ : HashTable (MC1 O(1))                       |
|      * fefoHeaps_       : HashTable<int, MinHeap<Batch*>> (FEFO)     |
|      * expiryIndex_     : ExpiryIndex std::map (MC2 Range)           |
|      * nameTrie_        : Trie (Tìm tiền tố O(L + K))                |
|      * orderQueue_      : CancellableQueue (FIFO + hủy O(1))         |
+----------------------------------+-----------------------------------+
                                   | (chỉ nạp khi khởi động / lưu khi tắt)
                                   v
+----------------------------------------------------------------------+
| TẦNG 3: PERSISTENCE (persistence/CsvStorage.*)                       |
|  - Chỉ có loadAll() và saveAll() đọc/ghi CSV — KHÔNG tìm/lọc file    |
+----------------------------------------------------------------------+
```