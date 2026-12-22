# Peer Review (D6): Diệu review Dương

- **Người review:** Đặng Đình Diệu (MSSV: 25162013, GitHub: `dinhdieu07`)
- **Người được review:** Nguyễn Sinh Dương (MSSV: 25162019, GitHub: `duong517`)
- **File đã xem:** `core/ds/DynamicArray.hpp`, `core/algorithm/BinarySearch.hpp`, `core/algorithm/BinarySearch.cpp`, `persistence/CsvStorage.cpp`, `benchmark/BenchmarkRunner.cpp`, `presentation/api/Routes.hpp`, `presentation/api/Routes.cpp`

## 1. Điểm làm tốt
- **`DynamicArray<T>` (`core/ds/DynamicArray.hpp`):** Tự cài đặt gọn gàng, nhân đôi sức chứa `cap_ * 2` (dòng 66–68) đạt `O(1)` khấu hao, cài đủ copy constructor, toán tử gán và destructor (dòng 35–62) tránh lỗi dùng chung con trỏ, có kiểm tra vượt biên ở `operator[]` (dòng 87–99).
- **`BinarySearch` (`core/algorithm/BinarySearch.cpp`):** Dùng `mid = low + (high - low) / 2` (dòng 10, 29) tránh tràn số nguyên; hàm `lowerBoundByExpiry` trả đúng vị trí đầu tiên `>= fromDate` kể cả khi có nhiều lô trùng ngày hết hạn.
- **`CsvStorage` (`persistence/CsvStorage.cpp`):** Tuân thủ nghiêm Mục 7.3 — Tầng 3 chỉ thực hiện `loadAll()` và `saveAll()`, không truy vấn trên file; xử lý kỹ ký tự `CRLF` (`stripCR`, dòng 9–13) và dấu phẩy trong ngoặc kép (`splitCsv`/`escapeCsv`, dòng 16–39, 58–79).
- **`BenchmarkRunner.cpp` & `D5-benchmark-report.md`:** Thực nghiệm bài bản ở đúng 2 mốc 10k vs 100k (chênh 10× theo Mục 5.3), cố định `seed` (`42`, `123`), đo bằng `steady_clock` và dùng `volatile long long gSink` (dòng 23) để cờ `-O2` không tối ưu hóa bỏ vòng lặp.

## 2. Góp ý cần lưu ý
1. **Tách bạch Tầng 1 vs Tầng 2 ở `presentation/api/Routes.hpp` (dòng 35–48) và `Routes.cpp` (dòng 473–620):** Hiện lớp `Routes` nằm trong tầng `presentation/api/` nhưng lại giữ trực tiếp `CsvStorage`, `HashTable`, `BatchMinHeap`, `ExpiryIndex`, `Stack` và tự chạy `mergeSort`/quét tuyến tính `handlePrefixItems` (dòng 506–536). Theo Mục 7.1, nên chuyển phần giữ CTDL và xử lý nghiệp vụ sang `core/service/` (`WarehouseEngine`, `InboundService`, `ExpiryAlertService`, `Trie`), để `Routes` chỉ làm nhiệm vụ đọc HTTP request và xuất JSON.
2. **Bổ sung Move Semantics trong `DynamicArray.hpp` (dòng 24–62) cho khớp với D3:** Trong `docs/D3-duong-section.md` (dòng 26) ghi `DynamicArray` cài Rule of 5 (`copy`, `move`, `copy-and-swap`, `destructor`), nhưng mã nguồn hiện mới cài Rule of 3 (chưa có move constructor/move assignment `DynamicArray&&` và chưa có `reserve(n)`). Bổ sung thêm `move` sẽ giúp tránh copy sâu khi trả mảng 100k–200k phần tử từ `CsvStorage` hoặc `DataGenerator`.
3. **Gắn `const` cho phương thức của `BinarySearch` (`core/algorithm/BinarySearch.hpp`, dòng 10–12):** Hai hàm `findItemById` và `lowerBoundByExpiry` không thay đổi trạng thái đối tượng nên nên đánh dấu `const` (hoặc `static`) để có thể gọi bên trong các hàm `const` khác (như `Routes::handleGetItemById`).

## 3. Kết luận
Phần Persistence, BinarySearch và Benchmark của Dương làm rất kỹ, số liệu thực nghiệm tin cậy và bám sát lý thuyết Big-O. Mình đồng ý **Approve**, chỉ đề xuất cả nhóm sớm nối `Routes` qua tầng `core/service/` và `Trie` để kiến trúc 3 tầng hoàn hảo trước buổi bảo vệ.
