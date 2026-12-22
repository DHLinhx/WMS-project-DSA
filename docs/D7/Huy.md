# D7 – Nhật ký dùng AI & Bài phản tư (Cá nhân) – Huy

**Họ tên:** Trần Gia Huy  
**Phụ trách:** `MinHeap`, `FefoDispatcher`, `Sorting`, `Mc1Mc2Test`, `D5-debug-log`

## 1. Nhật ký sử dụng AI

| Ngày | Công cụ | Mục đích | Tóm tắt yêu cầu | Phản hồi của AI | Cách kiểm chứng & chỉnh sửa của Huy |
|---|---|---|---|---|---|
| 07/12 | Antigravity | Tổng hợp kế hoạch cá nhân | Tóm tắt phần việc của Huy từ kế hoạch nhóm | Bảng phân việc, lịch theo ngày, checklist | Đối chiếu lại với file kế hoạch của nhóm |
| 13/12 | Antigravity | Hỗ trợ cài `MinHeap`, `FefoDispatcher` & test Tuần 1 | Điều chỉnh code C++ khớp `core/model/batch.hpp` của Lĩnh | Sinh code `minheap.hpp`, `fefodispatcher.hpp`, `minheaptest.cpp` | Biên dịch `g++ -std=c++17 -Wall -Wextra -Wpedantic`, chạy 12/12 test pass; dọn gọn comment; tự học từng hàm để nắm rõ |
| 14/12 | Antigravity | Hỗ trợ cài `Sorting` (`mergeSort`, `quickSort`) & test Tuần 2 | Cài MergeSort/QuickSort tự cài khớp `BatchFefoLess` | Sinh `sorting.hpp`, `sortingtest.cpp` | Biên dịch và chạy 8/8 test pass (kể cả 100k phần tử đã sắp) |

## 2. AI-Audit (Hoàn thiện cùng nhóm buổi họp Ngày 12/14)
- **Phần đã tự kiểm chứng bằng Unit Test:** `minheaptest.cpp` (12/12 pass), `sortingtest.cpp` (8/8 pass).
- **Lỗi phát hiện & xử lý khi ghép với repo nhóm:** lệch kiểu `expirydate` (`string` → `int YYYYMMDD`) và tên trường viết thường trong `batch.hpp`.

## 3. Bài phản tư cá nhân _(Huy tự bổ sung thêm bằng lời của mình trước Ngày 14)_
- **Điều học được:** Cách biểu diễn cây nhị phân hoàn chỉnh bằng mảng động (`parent`, `left`, `right`), cách chọn comparator phá hòa (`expirydate` rồi `batchid`), và lý do chọn pivot ở giữa kết hợp phân hoạch 2 con trỏ trong QuickSort để tránh rơi vào O(n²).
- **Khó khăn gặp phải:** Làm quen quy trình Git nhánh riêng (`feat/min-heap`, `feat/sorting-tests`) và đồng bộ tên biến/kiểu dữ liệu với model của trưởng nhóm.
- **Nếu làm lại sẽ cải thiện gì:** Chốt sớm tên trường và kiểu dữ liệu của `model/` trước khi viết bản nháp đầu tiên.
