# D7 — Nhật ký sử dụng AI & Bài phản tư cá nhân

- **Sinh viên:** Đặng Đình Diệu — **MSSV:** 25162013 (GitHub: `dinhdieu07`)
- **Phân công:** `ExpiryIndex`, `Stack`, `Trie`, `InboundService`, `ExpiryAlertService`, `D3` (MC2 khoảng + Undo + Prefix), `D6` (review Dương)

---

## 1. Nhật ký sử dụng AI và cách tự kiểm chứng

| Ngày | Công cụ | Mục đích & phần công việc chịu ảnh hưởng | Cách tự kiểm chứng & chỉnh sửa của Diệu |
| :--- | :--- | :--- | :--- |
| 13/12 | Antigravity | Giải thích chi tiết phần việc Tuần 1, hướng dẫn quy trình Git (`clone`, `checkout -b`, `commit`, `push`, tạo PR) và khung nháp `D1`, `ExpiryIndex.hpp`, `Stack.hpp`. | Tự đối chiếu trường dữ liệu thực tế trong `core/model/batch.hpp` (`batchid`, `expirydate` kiểu `int YYYYMMDD`, chữ thường) và `core/model/orderaction.hpp`; tự sửa lỗi đặt nhầm file `ExpiryIndexTest.cpp` ở `core/ds/` sang `tests/ds/`, tự chạy `g++ -std=c++17 -Wall -Wextra` pass 100% `ExpiryIndexTest` và `StackTest`, mở PR #3 và PR #4 lên `main`. |
| 18/12 | Antigravity | Rà soát lại toàn bộ repo và sản phẩm cá nhân theo tài liệu yêu cầu chính thức (`group-project-requirement-final-v2`), phát hiện thiếu sót và hoàn thiện phần Tuần 2 (`Trie`, `InboundService`, `ExpiryAlertService`, `D3`, `D5`, `D6`, `D7`). | Tự kiểm tra kỹ từng mục của đề bài (Mục 2.1, 6.1, 6.2, 7, 12.2, 18), đọc trực tiếp góp ý của Hạo trong `docs/D6-peer-reviews/Hạo-review-Diệu.md` và mã nguồn của Dương trước khi viết `D6`; biên dịch và chạy lại toàn bộ 5 bộ test của Diệu + test tích hợp `mc1mc2test.cpp` và `BenchmarkRunner` với `-Wall -Wextra` không cảnh báo. |

---

## 2. AI-Audit (Kiểm chứng đầu ra AI theo Mục 12.2)

1. **AI-Audit #1 — Phát hiện lỗi vi phạm Mục 2.1 & Mục 18 #1 trong bản nháp D1 (`docs/D1-individual-reading/Diệu.md`):**
   - *Đoạn sản phẩm AI tạo ra:* Bản nháp D1 ngày 13/12 có Mục 3 ("Nhận định ban đầu về giải pháp CTDL & Giải thuật") liệt kê trực tiếp tên `Hash Table`, `Trie`, `Min-Heap`, `Balanced BST`, `Doubly Linked List`, `Stack`, `MergeSort/QuickSort`.
   - *Lỗi / giả định ẩn phát hiện được:* Khi đối chiếu lại yêu cầu chính thức Mục 2.1 (*"Đừng nêu tên cấu trúc dữ liệu trước khi hoàn thành phân tích"*) và Rubric A / Mục 18 #1, việc nêu tên CTDL ngay trong D1 bị coi là lối tắt ("cấu trúc trước") và sẽ bị trừ điểm.
   - *Thay đổi sau kiểm tra:* Xóa toàn bộ tên cấu trúc dữ liệu ở Mục 3 của `Diệu.md`, viết lại thành phần mô hình hóa bài toán chuẩn (Đầu vào, Đầu ra, Ràng buộc, Trường hợp biên).

2. **AI-Audit #2 — Kiểm tra biên & đồng bộ tích hợp ở `ExpiryIndex.hpp` và `WarehouseEngine.hpp`:**
   - *Đoạn sản phẩm AI tạo ra:* Bản `ExpiryIndex.hpp` Tuần 1 dùng `std::vector<Batch>` cho `queryRange` và hàm `updateAllowCount` chưa kiểm tra `newAllowCount < 0`.
   - *Lỗi / giả định ẩn phát hiện được:* Qua Peer Review D6 của Hạo (`Hạo-review-Diệu.md`) và đợt refactor thuần DSA của nhóm, phát hiện 2 điểm yếu: (a) nếu tầng gọi truyền nhầm số âm sẽ làm hỏng tồn kho; (b) cả nhóm đã thay `std::vector` bằng `DynamicArray<T>`. Ngoài ra khi đối chiếu tích hợp với `core/service/WarehouseEngine.hpp` (dòng 129), phát hiện Lĩnh gọi ngược thứ tự tham số `expiryIndex_.updateAllowCount(b->expirydate, b->allowcount, b->batchid)` thay vì `(expirydate, batchid, allowcount)`.
   - *Thay đổi sau kiểm tra:* Thêm kiểm tra `if (newAllowCount < 0) return false;`, bổ sung `insertUnique` bằng `try_emplace`, chuyển `queryRange` sang trả `DynamicArray<Batch>`, cập nhật `ExpiryIndexTest.cpp` kiểm chứng trực tiếp các case này và báo lỗi gọi ngược tham số trong `WarehouseEngine.hpp` để Lĩnh sửa.

---

## 3. Bài phản tư cá nhân

- **Khó khăn thực tế đã vượt qua:** Ở giai đoạn đầu mình còn lúng túng với quy trình Git trên VS Code (từng mở nhầm thư mục cha `DSA` khiến `git` báo `not a git repository`, đặt nhầm vị trí file test vào `core/ds/`, gặp lỗi OneDrive khóa thư mục rỗng khi chuyển nhánh và quên bấm commit trước khi `git push`). Sau khi tự xử lý từng lỗi và mở thành công 2 Pull Request sạch lên `main`, mình đã nắm chắc luồng tách nhánh và làm việc nhóm bằng Git.
- **Bài học sâu nhất về DSA:** Qua việc cài đặt và giải thích 3 cấu trúc mình phụ trách, mình hiểu rõ vì sao **phân tích bài toán phải đi trước khi chọn CTDL**:
  - Với `ExpiryIndex`, nếu chỉ dùng `expirydate` làm khóa đơn sẽ mất ngay các lô trùng hạn dùng (`2001` và `2003` cùng `20261220`), còn nếu dùng BST không cân bằng thì dữ liệu nhập theo ngày tăng dần sẽ làm cây suy biến về `O(N)`.
  - Với `Trie`, cách biểu diễn con (Left-Child Right-Sibling thay vì mảng 256 con trỏ) quyết định trực tiếp lượng RAM tiêu thụ ở quy mô 100.000 vật tư, và việc xóa nút phải cắt tỉa ngược cẩn thận để không làm hỏng các từ dài hơn dùng chung tiền tố.
  - Với `InboundService`, khi ghép nhiều chỉ mục (`HashTable`, `ExpiryIndex`, `MinHeap`) phải kiểm tra hợp lệ tất cả lô trước khi ghi (nguyên tử) để không bao giờ xảy ra lệch tồn kho.
- **Trách nhiệm khi dùng AI:** AI giúp rút ngắn thời gian dựng khung cú pháp và phát hiện nhanh lỗi đối chiếu yêu cầu, nhưng nếu không tự đọc từng dòng, tự kiểm tra edge case và tự biên dịch/chạy test lại thì vẫn có thể dính lỗi thiết kế (như bản D1 ban đầu lỡ nêu tên CTDL hoặc thiếu chặn số âm ở `updateAllowCount`).
