# D7

# **D7 — Nhật ký sử dụng AI & Bài phản tư cá nhân (Đặng Hoàng Lĩnh - 25162073)**

## **1. Nhật ký sử dụng AI của Lĩnh**

| Ngày | Công cụ AI | Mục đích / Yêu cầu thực tế | Đầu ra AI gợi ý | Cách Lĩnh kiểm chứng & quyết định |
| --- | --- | --- | --- | --- |
| **08/12** | Antigravity  | Phân tích trường dữ liệu 5 file `core/model/` và viết mẫu `Item.hpp` | Đề xuất `class Item` kèm 7 getter `const noexcept` và khóa `std::string itemCode` | Hỏi lại bản chất getter, **từ chối dạng `class` phức tạp**, đổi sang `struct` gọn và thống nhất khóa `int itemid` với nhóm. |
| **10/12** | Antigravity  | Gợi ý bộ test TDD cho `HashTable.hpp` | Sinh test dùng `<gtest/gtest.h>` | Biên dịch trên MSYS2 báo thiếu `gtest` → chuyển sang test C++17 thuần dùng `<cassert>`, tự sửa lỗi mất nút khi `rehash()`. |
| **15/12** | Antigravity  | Xin lộ trình nhiệm vụ và hướng dẫn dựng `WarehouseEngine.hpp` | Phát hiện 4 lỗi trong`HashTable::foreach()`; viết bản nháp `WarehouseEngine` dài | Sửa 4 lỗi `foreach()`; trùng tên `loadAll` với `CsvStorage` và thứ tự hàm. |
| **20/12** | Antigravity | Chẩn đoán lỗi trùng `findItem`, lỗi linker `CsvStorage` và kiểm tra toàn project | Chỉ ra thiếu link `CsvStorage.cpp` và phát hiện `Mc1Mc2Test.cpp` thiếu `initializer_list` | Tự biên dịch chuẩn từ thư mục gốc `g++ -std=c++17`, chạy pass 5/5 `warehouseengineTest.cpp`. |
| **21/12** | Antigravity  | Kiểm thử E2E giao diện Web (`localhost:8081`) và hướng dẫn mở thủ công | Chạy kiểm thử 6 tab Web + Live Self-Test 4/4, chỉ ra lỗi UI `warehouseUi.js` và `404 /favicon.ico` | Tự bật server cổng `8081` kiểm tra trực quan từng tab trên trình duyệt. |
| **22/12** | Antigravit | Xử lý truy cập `fefoHeaps_`/`nameTrie_` cho Web, viết `HashTableTest.cpp`, `Main.cpp` và rà soát lỗ hổng toàn project (`/code-review-and-quality`) | Đề xuất giữ `private` + mở `const` getter; phát hiện 5 lỗi Critical (socket timeout, CORS/CSRF, tràn `jsonGetInt`, mất `outOrders_` khi Undo, ghi CSV) và nạp đôi `WarehouseEngine` ở `Main.cpp` | Tự áp dụng bản vá, chạy biên dịch `-Wall -Wextra -Werror` xác nhận xanh sạch: `HashTableTest` 8/8, `warehouseengineTest` 5/5, `Mc1Mc2Test` PASS, `wms_app.exe --check` PASS (0 warning). |

## **2. AI-Audit (Các lần Lĩnh kiểm định & bác bỏ / chỉnh sửa gợi ý AI — Mục 12.2)**

1. **Audit #1 (08/12) — Bác bỏ `class Item` rườm rà:** AI viết `class` tách `.hpp`/`.cpp` kèm `noexcept` getter; Lĩnh đánh giá không phù hợp và đổi sang `struct` header-only dễ đọc, dễ vấn đáp.
2. **Audit #2 (10/12) — Bỏ `GoogleTest` không chạy được trên máy:** AI sinh test phụ thuộc `<gtest/gtest.h>` gây lỗi biên dịch trên MinGW-MSYS2; Lĩnh chuyển sang `<cassert>` chuẩn C++17 chạy độc lập bằng 1 lệnh `g++`.
3. **Audit #3 (15/12 & 17/12) — Bắt lỗi vi phạm cấm `std::vector` & đơn giản hóa `WarehouseEngine`:** AI dùng `std::vector` và viết bản nháp >300 dòng quá phức tạp; Lĩnh phát hiện vi phạm yêu cầu giảng viên, yêu cầu dùng `DynamicArray<T>` tự cài của nhóm và cắt gọn `InventoryService` còn 55 dòng.
4. **Audit #4 (22/12) — Bảo vệ đóng gói khi ghép Web:** Khi Web cần đọc `fefoHeaps_` và `nameTrie_`, không mở `public` trực tiếp mà chỉ mở `const` getter (`findFefoHeap`, `nameTrie`), đồng thời thêm `removeBatch()` để bỏ cơ chế dựng lại cả engine gây mất `outOrders_`.