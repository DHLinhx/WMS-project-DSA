
## 1. Tuyên bố sở hữu & Đặc tả bài toán

- **Sinh viên sở hữu:** Trần Gia Huy — **MSSV:** 25162045 (GitHub: `artissonthemic`)
- **Phạm vi phụ trách:** Yêu cầu bắt buộc **MC2 (nhánh ưu tiên)**, điều phối xuất kho theo hạn dùng, giải thuật sắp xếp bổ trợ (Mục 6.3), kiểm thử tích hợp MC1/MC2 và tổng hợp nhật ký debug.
- **Đặc tả nghiệp vụ & Access Pattern:**
  1. **Xuất kho theo hạn dùng sớm nhất (FEFO — First Expired, First Out):** Mỗi vật tư có nhiều lô hàng với hạn sử dụng (`expirydate`, dạng `YYYYMMDD`) và số lượng khả dụng (`allowcount`) khác nhau. Khi duyệt một đơn xuất với số lượng `requestQty`, hệ thống phải lặp đi lặp lại việc tìm đúng lô có hạn dùng nhỏ nhất còn hợp lệ (`allowcount > 0` và chưa quá hạn `expirydate >= today`), trừ dần số lượng cho đến khi đủ; nếu tổng tồn hợp lệ không đủ thì từ chối toàn bộ đơn (không trừ dở dang). Trong khi đó, các lô nhập mới được bổ sung liên tục vào kho.
  2. **Cảnh báo vật tư thiếu hàng nghiêm trọng nhất:** Từ danh sách vật tư, hệ thống cần thường xuyên lấy ra các vật tư có mức chênh lệch tồn kho (`totalcount - remindthreshold`) thấp nhất để ưu tiên nhập bù.
  3. **Sắp xếp báo cáo & chuẩn bị dữ liệu nạp hàng loạt (Mục 6.3):** Khi xuất báo cáo tồn kho/lô hàng theo thứ tự hạn dùng hoặc chuẩn bị danh sách đã sắp cho bước nạp hàng loạt (`Bulk Load` / `BinarySearch`), hệ thống cần sắp xếp toàn bộ mảng bản ghi ở quy mô 10.000–100.000 phần tử, trong đó một số báo cáo yêu cầu giữ nguyên thứ tự tương đối ban đầu khi trùng khóa.

---

## 2. Quy trình quyết định Q1–Q4

### 2.1. Phân tích cho MC2

- **Q1 — Có cần thứ tự không?**
  Có, nhưng là **thứ tự cực trị (extremes — chỉ cần phần tử nhỏ nhất hiện tại)**, **không** cần duyệt toàn bộ tập lô theo thứ tự tăng dần và **không** cần truy vấn khoảng `[fromDate, toDate]` (tác vụ truy vấn khoảng đã tách riêng sang chỉ mục khoảng). Mỗi lần xuất chỉ cần biết đúng lô có `expirydate` nhỏ nhất (trùng ngày thì lấy `batchid` nhỏ hơn).
- **Q2 — Loại key là gì, workload ra sao?**
  Key là cặp số nguyên `(expirydate, batchid)` (với FEFO) và `(totalcount - remindthreshold, totalcount, itemid)` (với cảnh báo tồn thấp). Workload mang tính **động liên tục (dynamic workload)**: lô mới được thêm vào kho liên tục xen kẽ với các thao tác đọc/lấy phần tử nhỏ nhất lặp lại khi xuất kho; đồng thời có pha **nạp hàng loạt ban đầu (bulk load)** từ file CSV lên tới 100.000–200.000 lô.
- **Q3 — Có chấp nhận được worst-case không?**
  **Không chấp nhận** worst-case `O(N)` lặp lại cho thao tác tìm/xóa phần tử nhỏ nhất vì mỗi đơn xuất có thể chạm qua `k` lô trên quy mô 100k bản ghi. Cần cấu trúc đảm bảo **`O(log N)` chặt ở cả worst-case** cho thao tác thêm/lấy cực trị và `O(1)` để xem cực trị. Riêng chi phí giãn mảng động khi đầy (`O(N)` mỗi khi nhân đôi dung lượng) là **chấp nhận được** vì chỉ xảy ra `log2(N)` lần (chi phí khấu hao `O(1)` cho phần cấp phát).
- **Q4 — Các yếu tố phi tiệm cận (Non-asymptotic factors) là gì?**
  1. *Cache locality:* Biểu diễn cây nhị phân hoàn chỉnh bằng mảng liền kề (`T* data_`) giúp truy cập cha `(i-1)/2` và con `2i+1`, `2i+2` thân thiện với CPU cache hơn nhiều so với cấp phát từng nút rời rạc bằng con trỏ.
  2. *Bộ nhớ phụ:* Không tốn 2–3 con trỏ (`left`, `right`, `parent`) và màu/chiều cao trên mỗi phần tử như cây tìm kiếm nhị phân cân bằng; lưu con trỏ `Batch*` giúp cập nhật trực tiếp `allowcount` trên bản ghi gốc mà không sao chép struct.
  3. *Nạp hàng loạt:* Hỗ trợ xây dựng cấu trúc từ mảng có sẵn bằng thuật toán Floyd bottom-up trong `O(N)` thay vì `O(N log N)`.
  4. *Thuần DSA:* Tự cài hoàn toàn bằng mảng động `new[]`/`delete[]`, không dùng `std::priority_queue` hay `std::vector`.

### 2.2. Phân tích cho Giải thuật Sắp xếp

- **Q1 — Có cần thứ tự không?**
  Có — cần **thứ tự toàn phần (total ordering)** trên toàn bộ danh sách để xuất báo cáo theo hạn dùng/tồn kho và làm đầu vào cho `BinarySearch` khi nạp hàng loạt.
- **Q2 — Loại key là gì, workload ra sao?**
  Key so sánh tổng quát qua comparator (`BatchFefoLess`, `std::less`, `std::greater`). Workload là **xử lý theo lô (batch / offline)** trên mảng 10.000–100.000 phần tử; dữ liệu đọc từ CSV thực tế thường **đã gần sắp sẵn theo thời gian nhập** hoặc chứa **nhiều lô trùng ngày hết hạn**.
- **Q3 — Có chấp nhận được worst-case không?**
  - Với **báo cáo cần độ ổn định và độ trễ đảm bảo**: **không** chấp nhận worst-case `O(N^2)`, cần thuật toán đảm bảo `O(N log N)` ở mọi trường hợp.
  - Với **sắp xếp tại chỗ chuẩn bị bulk load**: có thể chấp nhận thuật toán có worst-case lý thuyết `O(N^2)` miễn là chọn pivot hợp lý (chọn phần tử giữa `mid` kết hợp phân hoạch 2 con trỏ) để tránh suy biến trên mảng đã sắp sẵn hoặc nhiều khóa trùng.
- **Q4 — Các yếu tố phi tiệm cận là gì?**
  `QuickSort` chạy tại chỗ (`O(log N)` stack), hằng số ẩn nhỏ và tận dụng cache rất tốt; `MergeSort` tốn thêm 1 mảng tạm `O(N)` (cấp phát 1 lần duy nhất `new T[n]` dùng chung cho toàn bộ đệ quy) đổi lại **giữ tính ổn định (stable)** và luôn đảm bảo `O(N log N)` kể cả dữ liệu xấu nhất.

---

## 3. Bảng so sánh 7 tiêu chí

### 3.1. So sánh các cấu trúc ứng viên cho MC2

| Tiêu chí (Chương 16) | Mảng động chưa sắp | Mảng đã sắp xếp | Danh sách liên kết | `HashTable` | `Balanced BST` | **Binary `MinHeap` (Chọn)** |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| 1. `find-by-key` | `O(N)` | `O(log N)` | `O(N)` | `O(1)` avg / `O(N)` worst | `O(log N)` | `O(N)` (không cần cho FEFO) |
| 2. `find-by-position` | `O(1)` | `O(1)` | `O(N)` | Không hỗ trợ | `O(log N)` (nếu augment) | Không hỗ trợ |
| 3. Chi phí `insert` / `delete` | Cuối `O(1)` avg; xóa min `O(N)` | Chèn **`O(N)`** (dịch mảng) | Đầu `O(1)`; tìm min `O(N)` | `O(1)` avg | `O(log N)` worst | **`push` / `pop` `O(log N)` worst** |
| 4. `ordered traversal` | `O(N log N)` (phải sort) | `O(N)` | `O(N log N)` | Không giữ thứ tự | `O(N)` (in-order) | Không hỗ trợ toàn phần (`O(N log N)` nếu pop hết) |
| 5. `range / neighbour query` | `O(N)` | `O(log N + K)` | `O(N)` | Không hỗ trợ | `O(log N + K)` | Không hỗ trợ (đã có `ExpiryIndex`) |
| 6. `extremes` (lô hết hạn sớm nhất) | `O(N)` | `O(1)` (đầu/cuối) | `O(N)` | `O(N)` | `O(log N)` (hoặc `O(1)` cache min) | **`peek` `O(1)`, `pop` `O(log N)`** |
| 7. `worst-case` vs. `average-case` | Xóa min luôn `O(N)` | Chèn luôn `O(N)` | Tìm min luôn `O(N)` | `O(1)` avg vs `O(N)` worst | Luôn `O(log N)` | **`peek` `O(1)`, `push`/`pop` luôn `O(log N)`**, `assign` `O(N)` |

### 3.2. So sánh các giải thuật sắp xếp ứng viên

| Thuật toán | Trung bình | Xấu nhất | Bộ nhớ phụ | Ổn định (Stable) | Vai trò trong WMS |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Bubble / Selection / Insertion Sort | `O(N^2)` | `O(N^2)` | `O(1)` | Có (Bubble, Insertion) | **Loại** — quá chậm ở 10k–100k bản ghi |
| **`MergeSort` (Chọn)** | `O(N log N)` | **`O(N log N)`** | `O(N)` | **Có** | Xuất báo cáo sắp xếp cần giữ thứ tự gốc khi trùng khóa |
| **`QuickSort` (Chọn)** | `O(N log N)` | `O(N^2)`* | `O(log N)` | Không | Sắp xếp tại chỗ chuẩn bị bulk load / `BinarySearch` |

*(Trong cài đặt `core/algorithm/sorting.hpp`, `QuickSort` chọn pivot ở giữa + phân hoạch 2 con trỏ nên tránh được `O(N^2)` với mảng đã sắp sẵn hoặc nhiều phần tử trùng).*

---

## 4. Quyết định thiết kế, Phương án bị loại, Đánh đổi & Điều kiện giới hạn

### 4.1. Quyết định chọn cho MC2 (Ưu tiên): `MinHeap` + `FefoDispatcher`
- **Cấu trúc chọn:** Tự cài `MinHeap<T, Compare>` (`core/ds/minheap.hpp`) bằng mảng động thuần DSA (`new T[]` / `delete[]`), nhận comparator tùy biến để dùng chung cho cả `BatchPtrFefoLess` (FEFO) lẫn `ItemLowStockLess` (cảnh báo tồn thấp).
- **Điều phối xuất kho (`core/algorithm/fefodispatcher.hpp`):** `FefoDispatcher::dispatch` áp dụng 2 cơ chế quan trọng:
  - **All-or-nothing (nguyên tử):** Kiểm tra tổng tồn hợp lệ qua `availableQuantity` trước khi trừ; nếu không đủ thì từ chối ngay (`InsufficientStock`), đảm bảo không trừ dở dang. Sau khi đủ tồn mới lặp `pop()` từ `MinHeap` để trừ `allowcount` từng lô trong `O(k log N)` (`k` là số lô chạm tới).
  - **Lazy deletion:** Lô có `allowcount <= 0` hoặc quá hạn (`expirydate < today`) bị loại khi nổi lên đỉnh heap.
- **Phương án bị loại (gắn với nghiệp vụ WMS):**
  1. *Mảng động chưa sắp:* Mỗi lần xuất kho phải quét toàn bộ danh sách lô (`O(N)`) để tìm lô hết hạn sớm nhất.
  2. *Mảng luôn sắp theo `expirydate`:* Mỗi lần nhập lô mới phải dịch chuyển mảng (`O(N)`), không phù hợp kho có nhập/xuất đan xen.
  3. *`HashTable`:* Loại bỏ hoàn toàn thứ tự nên không thể tìm lô có `expirydate` nhỏ nhất ngoài cách quét `O(N)`.
  4. *`Balanced BST` cho riêng tác vụ FEFO:* Cùng `O(log N)` nhưng tốn bộ nhớ con trỏ/nút, cache locality kém hơn và không có build-heap `O(N)`; truy vấn khoảng đã được `ExpiryIndex` phụ trách riêng.
  5. *`std::priority_queue`:* Không dùng vì `MinHeap` là một trong các CTDL trọng tâm phải tự cài đặt từ đầu theo Mục 6.2.
- **Đánh đổi (Trade-off) đã chấp nhận:**
  Chấp nhận không thể tìm hoặc xóa một lô hàng theo `batchid` bất kỳ trong `O(log N)` (chỉ truy cập nhanh đỉnh `O(1)`), chấp nhận tốn thêm `O(N)` nếu phải gọi `removeIf()` khi sửa đổi `expirydate` của một lô đang nằm giữa heap, và chấp nhận giữ tạm các lô đã hết số lượng/quá hạn trong mảng cho đến khi chúng nổi lên đỉnh (lazy deletion).
- **Điều kiện khiến lựa chọn này KHÔNG còn đúng nữa (CLO7 / Breaking conditions):**
  1. **Thao tác sửa hạn dùng (`decreaseKey`/`updateKey`) hoặc hủy lô ngẫu nhiên theo `batchid` diễn ra thường xuyên:** Lúc này `removeIf()` `O(N)` sẽ thành nút cổ chai; cần nâng cấp lên **Indexed Min-Heap** (`MinHeap` kết hợp `HashTable<batchid, index>` để cập nhật/xóa vị trí bất kỳ trong `O(log N)`).
  2. **Nghiệp vụ đòi hỏi vừa xuất FEFO vừa duyệt toàn bộ lô theo thứ tự tăng dần hoặc truy vấn khoảng ngày trên cùng một cấu trúc duy nhất:** Lúc này cần hợp nhất vào một `Balanced BST` duy nhất thay vì duy trì song song `MinHeap` và `ExpiryIndex`.
  3. **Tỷ lệ lô quá hạn/bị hủy tích tụ quá lớn (ví dụ > 80% số lô trong heap là lô rác chưa pop):** Lazy deletion sẽ làm mảng heap phình to và tăng chiều cao `log N` giả tạo; khi đó cần định kỳ gọi `removeIf()` để nén lại heap.

### 4.2. Quyết định chọn cho Sắp xếp (`core/algorithm/sorting.hpp`)
- **Đánh đổi đã chấp nhận:** Cung cấp song song `mergeSort` (tốn thêm mảng tạm `O(N)` để đổi lấy ổn định và `O(N log N)` chắc chắn) và `quickSort` (tiết kiệm bộ nhớ `O(log N)` nhưng không ổn định và tồn tại xác suất rất nhỏ rơi vào `O(N^2)` với chuỗi đầu vào được cố tình thiết kế đánh lừa pivot giữa).
- **Điều kiện khiến lựa chọn này KHÔNG còn đúng nữa:**
  1. Nếu dữ liệu khóa có miền giá trị nguyên hẹp cố định (ví dụ chỉ sắp theo ngày trong 1 năm ~365 giá trị) ở quy mô hàng triệu bản ghi, các thuật toán không so sánh như Counting Sort / Radix Sort (`O(N + K)`) sẽ nhanh hơn `O(N log N)`.
  2. Nếu dữ liệu vượt quá RAM, cần đổi sang External Merge Sort đọc/ghi theo khối trên đĩa.

---

## 5. Vị trí trong Kiến trúc 3 tầng & Bằng chứng kiểm chứng

- **Tầng 2 — DSA Core (`core/`):** Toàn bộ `core/ds/minheap.hpp`, `core/algorithm/fefodispatcher.hpp` và `core/algorithm/sorting.hpp` nằm hoàn toàn ở Tầng 2, chạy 100% trên RAM, không chứa mã đọc/ghi CSV hay mã giao diện.
- **Tầng 1 — Presentation:** Chỉ đọc dữ liệu chỉ đọc (`at(i)`, `size()`, `capacity()`, `isValidHeap()`) thông qua API/JSON để vẽ cấu trúc MinHeap trên `dsaVisualizer.js` (Mục 8).
- **Tầng 3 — Persistence:** Chỉ dùng `CsvStorage::loadAll()` lúc khởi động để nạp dữ liệu vào `MinHeap` / `HashTable`, không dùng truy vấn trên file.
- **Bằng chứng hiệu năng & Kiểm thử thực tế (thuần DSA, 0 `std::vector`, 0 `std::map` trong code của Huy):**
  - **Benchmark 10k vs 100k (`docs/D5-benchmark-report.md`):** Khi tăng quy mô 10×, xuất kho FEFO bằng `MinHeap` đạt tốc độ nhanh hơn **530.8×** so với quét tuyến tính `NaiveBaseline`, khớp với chênh lệch lý thuyết `O(k log N)` so với `O(k * N)`.
  - **Unit Test `tests/ds/minheaptest.cpp`:** PASS toàn bộ kịch bản (heap rỗng, 1 phần tử, nhiều lô trùng `expirydate` phá hòa theo `batchid`, comparator tồn thấp `ItemLowStockLess`, giãn mảng động, `assign`, `removeIf`, xuất FEFO nhiều lô, từ chối khi thiếu tồn, bỏ qua lô quá hạn/`allowcount=0`).
  - **Unit Test `tests/algorithm/sortingtest.cpp`:** PASS toàn bộ kịch bản (mảng rỗng/1 phần tử, đã sắp/sắp ngược, trùng giá trị, tính ổn định của `mergeSort`, test trực tiếp trên `Batch` + `BatchFefoLess`).
  - **Integration Test `tests/integration/mc1mc2test.cpp`:** PASS end-to-end nối trực tiếp `HashTable` (Lĩnh) + `MinHeap`/`FefoDispatcher`/`Sorting` (Huy) + `ExpiryIndex` (Diệu) + `OrderDispatchService` (Hạo).
