# D3 – Phần phân tích của HUY: MC2 (Ưu tiên) & Sắp xếp

> Nội dung để tổng hợp vào `docs/D3-design-and-justification.md` (không sửa trực tiếp file D3 chung của Lĩnh).

## 1. MC2 (Ưu tiên – FEFO & Cảnh báo tồn thấp): `MinHeap` + `FefoDispatcher`

| Tiêu chí | Chi tiết |
|---|---|
| File sở hữu | `core/ds/minheap.hpp`, `core/algorithm/fefodispatcher.hpp` |
| Cấu trúc | Binary Min-Heap tự cài trên mảng động, nhận comparator tùy biến |
| Độ phức tạp | `peek()` O(1), `push()`/`pop()` O(log n), `assign()` build-heap O(n), `FefoDispatcher::dispatch()` O(k log n) |
| Bộ nhớ | O(n), mảng tự nhân đôi khi đầy (khấu hao O(1)) |

- **Q1 – Thao tác chủ đạo:** Khi xuất kho theo FEFO, hệ thống liên tục tìm lô có `expirydate` nhỏ nhất, trừ số lượng rồi lấy tiếp lô sớm nhất kế tiếp; tương tự khi lấy top vật tư có `totalCount` thấp nhất. Chỉ cần phần tử nhỏ nhất ở đỉnh, không cần toàn bộ danh sách luôn có thứ tự.
- **Q2 – Vì sao chọn MinHeap:** Đảm bảo `peek()` O(1), `push()`/`pop()` O(log n) và nạp hàng loạt từ CSV bằng thuật toán Floyd (`assign`) chỉ O(n). Dùng con trỏ `Batch*` trong `BatchMinHeap` giúp trừ `allowcount` trực tiếp lên bản ghi gốc. Nếu 2 lô trùng `expirydate`, comparator so tiếp `batchid` để thứ tự xuất luôn ổn định và tái lập được.
- **Q3 – Phương án bị loại:**
  - *Mảng chưa sắp xếp:* lấy min tốn O(n) mỗi lần xuất → chậm khi quy mô 100k bản ghi.
  - *Mảng luôn sắp xếp:* chèn lô mới tốn O(n) để dịch phần tử.
  - *Balanced BST:* cùng O(log n) nhưng tốn bộ nhớ con trỏ và hằng số cao hơn; truy vấn khoảng `[fromDate, toDate]` đã có `ExpiryIndex` phụ trách.
  - *`std::priority_queue`:* không dùng vì đề yêu cầu tự cài CTDL lõi.
- **Q4 – Giới hạn & đánh đổi:** MinHeap không hỗ trợ tìm/xóa phần tử bất kỳ trong O(log n). Khắc phục bằng *lazy deletion* trong `FefoDispatcher` (lô hết số lượng `allowcount <= 0` hoặc quá hạn `expirydate < today` bị loại khi nổi lên đỉnh) và hàm `removeIf` O(n) khi cần sửa khóa. Khi tổng tồn hợp lệ không đủ, `FefoDispatcher` thực hiện *all-or-nothing* (rollback trả lại toàn bộ lô đã pop, không trừ dở dang).

## 2. Sắp xếp báo cáo & chuẩn bị Bulk Load: `Sorting` (`core/algorithm/sorting.hpp`)

| Thuật toán | Trung bình | Xấu nhất | Bộ nhớ phụ | Ổn định (Stable) | Ứng dụng trong WMS |
|---|---|---|---|---|---|
| `mergeSort` | O(n log n) | O(n log n) | O(n) | **Có** | Xuất báo cáo sắp xếp (giữ thứ tự gốc khi trùng khóa) |
| `quickSort` | O(n log n) | O(n²)* | O(log n) | Không | Sắp xếp tại chỗ chuẩn bị bulk load / `BinarySearch` |

- **Q1–Q2:** Hệ thống cần sắp xếp danh sách lô/vật tư theo nhiều tiêu chí (hạn dùng, tồn kho, mã) ở quy mô 10k–100k bản ghi nên bắt buộc dùng nhóm thuật toán O(n log n).
- **Q3 – Phương án bị loại:** Bubble/Selection/Insertion Sort toàn bộ tốn O(n²); `std::sort` không dùng vì tự cài theo Mục 6.3.
- **Q4 – Tối ưu & đánh đổi:** `quickSort` chọn pivot ở vị trí giữa `mid = left + (right - left) / 2` kết hợp phân hoạch 2 con trỏ (`i`, `j`) để tránh rơi vào trường hợp xấu O(n²) khi dữ liệu từ CSV đã sắp sẵn, sắp ngược hoặc có nhiều khóa trùng. `mergeSort` cấp phát 1 mảng tạm `temp` dùng chung xuyên suốt quá trình đệ quy để giảm cấp phát động lặp lại, đồng thời giữ tính ổn định nhờ chỉ lấy phần tử bên phải khi nó nhỏ hơn hẳn bên trái.
