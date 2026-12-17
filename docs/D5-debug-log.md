# D5 – Nhật ký Debug Thực tế (Tổng hợp cả nhóm)

> Huy phụ trách thu gom. Các thành viên ghi lỗi gặp phải theo mẫu dưới hoặc gửi cho Huy tổng hợp trước Ngày 12.

## Mẫu ghi nhận
- **Triệu chứng:** ...
- **Nguyên nhân gốc:** ...
- **Cách sửa:** ...
- **Test chống tái phát:** ...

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
_(chờ Lĩnh bổ sung)_

## 3. Lỗi của Hạo
_(chờ Hạo bổ sung)_

## 4. Lỗi của Diệu
_(chờ Diệu bổ sung)_

## 5. Lỗi của Dương

### Lỗi #1 – Lệch tên trường `Batch` khi đọc CSV và lỗi dán lặp hàm ở `BenchmarkRunner.cpp`
- **Ngày:** 11/12 & 15/12 | **File:** `persistence/CsvStorage.cpp`, `benchmark/BenchmarkRunner.cpp`
- **Triệu chứng:** Khi viết khối đọc `batches.csv`, trình biên dịch báo lỗi không tìm thấy thuộc tính `instock`, `produce_date`, `expiry_date`, `supplier`; khi hoàn thiện `BenchmarkRunner.cpp` xảy ra nguy cơ lỗi `redefinition` do đoạn thân hàm `runScale`/`runAllAndExport` bị dán lặp 2 lần (dòng 196–361). Ngoài ra khi kiểm tra `origin/main` (commit `6205934`), phát hiện `core/model/item.hpp` từng bị trống 0 byte sau khi merge và `core/model/orderaction.hpp` dùng `#include "Batch.hpp"` khác chữ hoa/thường tên file `batch.hpp`.
- **Nguyên nhân gốc:** Tin theo gợi ý autocomplete của IDE khi gõ nhanh mà chưa đối chiếu trực tiếp file `core/model/batch.hpp` và chưa kiểm tra kỹ toàn file sau khi chỉnh sửa.
- **Cách sửa:** Đối chiếu đúng 6 trường trong `batch.hpp` (`batchid`, `itemid`, `slot`, `expirydate`, `initialcount`, `allowcount`), xóa đoạn code bị dán lặp ở `BenchmarkRunner.cpp` (giữ đúng 194 dòng sạch), đồng thời báo cho Lĩnh kiểm tra `item.hpp` và ghi góp ý `orderaction.hpp` vào `D6`.
- **Test chống tái phát:** Biên dịch bắt buộc bằng `g++ -std=c++17 -Wall -Wextra -O2` cả bản thư viện (`-c`) và file chạy test; `PersistenceRoundTripTest.cpp` pass 4/4 (gồm cả `DynamicArray` và mốc 10k/100k) và `benchmark_runner.exe` chạy thông suốt 10/10 phép đo.
