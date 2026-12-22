# Peer Review (D6): Dương review Lĩnh

- **Người review:** Nguyễn Sinh Dương (MSSV: 25162019, GitHub: `Duong` / nhánh `main`)
- **Người được review:** Đặng Hoàng Lĩnh (`DHLinhx`)
- **File đã xem:** `core/ds/hashtable.hpp`, `tests/hashtabletest.cpp`, `core/model/*.hpp`

## 1. Điểm làm tốt
- `HashTable` tự cài dùng **Separate Chaining** gọn gàng, hàm `hashkey(int)` xử lý đúng cả khóa âm (`if (h < 0) h += cap`, dòng 8), hàm `hashkey(string)` dùng cơ số 31 trên `unsigned char`.
- Cơ chế `rehash(capacity * 2 + 1)` khi `(count + 1.0) / capacity > 0.75` (dòng 32–50, 80–83) tái sử dụng trực tiếp các con trỏ `Node*` hiện có mà không cấp phát lại node mới — tránh rò rỉ bộ nhớ và giữ nguyên tốc độ $O(1)$ trung bình.
- Có đầy đủ destructor gọi `clear()` + `delete[] buckets` và khóa sao chép (`= delete`, dòng 61–67) tránh lỗi double-free con trỏ; bộ test `tests/hashtabletest.cpp` (450 dòng) phủ tốt và khi chạy thực nghiệm trên 100k bản ghi đạt tốc độ nhanh hơn quét tuyến tính **4.618×**.

## 2. Góp ý cần lưu ý khi ghép hệ thống
1. **Lỗi phân biệt chữ hoa/thường trong `core/model/orderaction.hpp` (dòng 4):** Hiện file đang viết `#include "Batch.hpp"` (chữ `B` hoa) trong khi file thật trên repo là `batch.hpp` (chữ thường). Trên Windows vẫn biên dịch được nhưng sang Linux/CI sẽ lỗi file not found — Lĩnh nên sửa lại thành `#include "batch.hpp"`.
2. **Bổ sung hàm duyệt toàn bảng cho `HashTable`:** Hiện `HashTable` mới có `find`, `insert`, `remove`, `contains` nhưng chưa có hàm duyệt toàn bộ phần tử (vd: `forEach` hoặc xuất ra `DynamicArray`). Khi ghép `WarehouseEngine`, Tầng 3 `CsvStorage::saveAll()` và API `/api/items` cần lấy toàn bộ danh sách `Item` hiện có để lưu đĩa và hiển thị Web.
3. **Nạp hàng loạt 100k & quy ước ngày:** Khi nạp dữ liệu lớn từ CSV có thể thêm hàm `reserve(expectedCount)` để tránh rehash nhiều lần liên tiếp; đồng thời nên chú thích rõ quy ước 2 kiểu ngày giữa `Batch::expirydate` (`int YYYYMMDD`) và `ApplyOrder::createdat` (`std::string YYYY-MM-DD`) để các tầng gọi đồng nhất.

## 3. Kết luận
Code rõ ràng, đảm bảo an toàn bộ nhớ con trỏ và hiệu năng thực tế rất tốt. Mình đồng ý **Approve**, chỉ cần Lĩnh chỉnh nhỏ dòng `#include` trong `orderaction.hpp` và bổ sung hàm duyệt `HashTable` khi hoàn thiện `WarehouseEngine`.
