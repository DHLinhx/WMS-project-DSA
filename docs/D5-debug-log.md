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
_(chờ Dương bổ sung)_
