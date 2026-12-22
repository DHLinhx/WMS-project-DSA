# D3 – Phần Thiết kế & Biện minh lựa chọn của DƯƠNG (Khung Chương 16)

> Phần tài liệu cá nhân để tổng hợp vào `docs/D3-design-and-justification.md` (tuân thủ đầy đủ quy trình Mục 6.1, 7, 8 và Rubric B).

---

## 1. Bảng so sánh 7 tiêu chí theo Chương 16 (các cấu trúc ứng viên liên quan)

| Cấu trúc ứng viên | (1) Find-by-key | (2) Find-by-position | (3) Insert / Delete | (4) Ordered traversal | (5) Range / Neighbour query | (6) Extremes (min/max) | (7) Worst-case vs. Average-case |
|---|---|---|---|---|---|---|---|
| **Dynamic Array (chưa sắp)** | $O(n)$ scan | $O(1)$ | Cuối: $O(1)$ khấu hao ($O(n)$ khi resize); Đầu/giữa: $O(n)$ | $O(n \log n)$ (cần sort lại) | $O(n)$ | $O(n)$ | Resize $O(n)$ worst-case; các lượt thêm khác $O(1)$ |
| **Sorted Dynamic Array + Binary Search** | $O(\log n)$ | $O(1)$ | $O(n)$ (dịch phần tử giữ thứ tự) | $O(n)$ (đã sắp sẵn) | $O(\log n + K)$ | $O(1)$ | Tra cứu $O(\log n)$ ổn định cả worst-case |
| **Doubly Linked List** | $O(n)$ | $O(n)$ | Đầu/cuối hoặc nút đang giữ: $O(1)$; Vị trí bất kỳ: $O(n)$ | $O(n \log n)$ | $O(n)$ | $O(n)$ | $O(1)$ nhất quán tại đầu/cuối hoặc nút đã nắm con trỏ |
| **Hash Table (Separate Chaining)** | $O(1)$ avg / $O(n)$ worst | Không hỗ trợ | $O(1)$ avg ($O(n)$ khi rehash/đụng độ toàn phần) | Không giữ thứ tự | Không hỗ trợ | Không hỗ trợ | Nhạy cảm hàm băm & rehash: avg $O(1)$ vs worst $O(n)$ |
| **Balanced BST (`ExpiryIndex` — `std::map`)** | $O(\log n)$ worst | Không hỗ trợ (nếu không augment) | $O(\log n)$ worst | $O(n)$ (In-order) | $O(\log n + K)$ | $O(\log n)$ | Bảo đảm $O(\log n)$ chặt ở **cả worst-case** |
| **Binary Min-Heap** | $O(n)$ | Không hỗ trợ | `push`/`pop`: $O(\log n)$ | Không hỗ trợ toàn phần | Không hỗ trợ | `peek`: $O(1)$ | `build_heap` $O(n)$, `pop` $O(\log n)$ cả worst-case |

---

## 2. Áp dụng Quy trình Q1–Q4 Chương 16 cho từng thành phần của Dương

### 2.1 Cấu trúc nền tự cài: `DynamicArray<T>` (`core/ds/DynamicArray.hpp` — Chương 5)
- **Q1 — Có cần thứ tự không?** Chỉ cần giữ nguyên thứ tự nạp/sinh bản ghi từ CSV và bảng kết quả đo, không cần sắp xếp toàn phần ở mọi lần thêm. Yêu cầu nổi trội là đọc tuần tự và truy cập nhanh theo chỉ số `[i]`.
- **Q2 — Loại key là gì, workload ra sao?** Không tra cứu theo khóa trên mảng thô; khóa truy vấn là chỉ số nguyên `0 .. size-1`. Workload là **nạp/sinh hàng loạt (append liên tiếp)** từ 10 bản ghi mẫu tới 100.000 `Item` / 200.000 `Batch` với kích thước không biết trước khi biên dịch.
- **Q3 — Có chấp nhận được worst-case không?** Có. Chiến lược nhân đôi sức chứa (`cap_ * 2`) chỉ gây $O(n)$ tại các mốc lũy thừa của 2 ($\log_2 n$ lần trong suốt quá trình nạp), nên tổng công việc cho $n$ lần `push_back` là $O(n) \implies$ **$O(1)$ khấu hao**. Tầng Persistence và Benchmark chạy offline/lúc khởi động nên độ trễ tức thời khi cấp phát lại là hoàn toàn chấp nhận được.
- **Q4 — Các yếu tố phi tiệm cận:** Bộ nhớ liền kề giúp CPU nạp theo khối cache line nhanh gấp nhiều lần nhảy con trỏ khi quét 100k–200k phần tử; không tốn phụ phí 1–2 con trỏ/phần tử như danh sách liên kết; cài đặt gọn bằng `T* data_` với Rule of 3 (`copy constructor`, `operator=`, `destructor`) cùng khởi tạo `initializer_list` để thay thế hoàn toàn `std::vector` trong toàn bộ module của Dương.
- **Phương án bị loại:**
  - *Mảng tĩnh cố định:* không tự mở rộng khi file CSV hoặc bộ test vượt kích thước dự kiến.
  - *Mảng tăng từng `+1` ô khi đầy:* tổng chi phí sao chép lên tới $O(n^2)$ — chạm tường hiệu năng ngay ở mốc 100.000 bản ghi.
  - *Danh sách liên kết đơn/đôi:* mất truy cập ngẫu nhiên `[i]` $O(1)$, làm `BinarySearch` suy biến thành $O(n)$ và tốn gấp đôi bộ nhớ con trỏ ở mốc 200k lô.
- **Đánh đổi đã chấp nhận:** Dư tối đa 50% dung lượng trống chưa dùng sau lần nhân đôi, và không tự thu nhỏ `capacity` khi `pop_back()` để tránh cấp phát lặp lại (*thrashing*).
- **Điều kiện khiến lựa chọn không còn đúng:** Nếu hệ thống phải hỗ trợ **chèn/xóa thường xuyên ở đầu hoặc giữa danh sách** trong lúc vận hành (dịch chuyển $O(n)$), hoặc chạy trên thiết bị **real-time/nhúng không chấp nhận bất kỳ lần tạm dừng cấp phát lại $O(n)$ nào**, phải đổi sang Danh sách liên kết hoặc Bộ đệm vòng cố định.

### 2.2 Thuật toán Tìm kiếm Nhị phân: `BinarySearch` (`core/algorithm/BinarySearch.*` — Chương 12)
- **Q1 — Có cần thứ tự không?** Có. Hai tác vụ của module này là tìm đúng `itemid` trên danh sách đã sắp theo mã (`findItemById`) và nhảy tới lô đầu tiên có `expirydate >= fromDate` để lọc khoảng (`lowerBoundByExpiry`).
- **Q2 — Loại key là gì, workload ra sao?** Key số nguyên (`itemid`, `expirydate`). Workload mang tính **tĩnh (static / read-heavy)**: mảng đã sắp sẵn sau bước nạp hàng loạt (`Sorting`) hoặc sinh theo thứ tự tăng dần (`DataGenerator`), sau đó phục vụ nhiều truy vấn đọc mà không chèn/xóa đan xen.
- **Q3 — Có chấp nhận được worst-case không?** Có — `BinarySearch` đảm bảo **$O(\log n)$ chặt ở cả trường hợp xấu nhất** ($\le 17$ phép so sánh ở $n = 10^5$) và $O(1)$ bộ nhớ phụ nhờ viết bằng vòng lặp `while (low <= high)` với `mid = low + (high - low) / 2`.
- **Q4 — Các yếu tố phi tiệm cận:** Không cần cấp phát bảng băm hay nút cây, giữ được bộ nhớ nhỏ gọn trên mảng liền kề; cài đặt dưới 35 dòng, dễ kiểm chứng tính đúng đắn bằng bất biến vòng lặp.
- **Phương án bị loại:**
  - *Tìm kiếm tuyến tính (`NaiveBaseline`):* tốn $O(n)$ (đo thực nghiệm ở 100k chậm hơn **704.5×** so với `BinarySearch`).
  - *Hash Table cho truy vấn khoảng ngày:* Bảng băm loại bỏ thứ tự nên không trả lời được câu hỏi `expirydate >= fromDate` (`lowerBoundByExpiry`).
  - *Balanced BST cho dữ liệu chỉ đọc:* cùng $O(\log n)$ tìm kiếm nhưng tốn bộ nhớ con trỏ cho từng nút và kém thân thiện cache hơn mảng đã sắp xếp khi dữ liệu tĩnh.
- **Đánh đổi đã chấp nhận:** Phải chịu chi phí sắp xếp ban đầu $O(n \log n)$ (hoặc dữ liệu đầu vào phải đảm bảo đã sắp) trước khi gọi tìm kiếm.
- **Điều kiện khiến lựa chọn không còn đúng:** Khi workload chuyển sang **động (dynamic — nhập/xuất/hủy lô liên tục xen kẽ truy vấn)**, chi phí duy trì mảng luôn sắp sẽ bị đẩy lên $O(n)$ mỗi lần chèn/xóa — lúc đó **bắt buộc phải chuyển sang `HashTable`** (cho MC1) và **`ExpiryIndex` Balanced BST** (cho MC2 lọc khoảng).

### 2.3 Tầng 3 Persistence (`CsvStorage`) & Bằng chứng hiệu năng (`BenchmarkRunner`)
- **Q1–Q4 cho `CsvStorage` (`persistence/CsvStorage.*`, Mục 7.3 & Chương 4 ADT):**
  - *Tác vụ & Workload:* Cần lưu bền vững toàn bộ `Item`, `Batch`, `ApplyOrder` xuống ổ cứng và khôi phục lại khi bật ứng dụng. Không cần truy vấn, sắp xếp hay lọc trực tiếp trên file đĩa.
  - *Thiết kế & Đánh đổi:* Dùng gói phẳng `struct WarehouseData` làm biên giới giao tiếp (theo tinh thần tách biệt *interface* vs *representation* của Chương 4), chỉ cung cấp hai hàm $O(N)$ là `loadAll()` và `saveAll()`. Chấp nhận đọc/ghi toàn bộ tệp ở lúc mở/tắt (đo thực tế 100k items + 200k batches mất **287.646 ms**) để giữ **100% truy vấn nghiệp vụ chạy trên RAM** ở mức micro-giây.
  - *Phương án bị loại:* Truy vấn trực tiếp trên file CSV hoặc dùng `SELECT ... WHERE/ORDER BY` của SQLite (vi phạm Mục 7.3 & Mục 18 #3); dùng `std::vector` (đã thay bằng `DynamicArray`).
  - *Điều kiện khiến lựa chọn không còn đúng:* Khi dữ liệu vượt quá dung lượng RAM của một máy hoặc yêu cầu chịu lỗi mất điện tức thời sau từng giao dịch đơn lẻ (*ACID transaction*) thì CSV nạp/lưu nguyên khối không còn đáp ứng được.
- **Bằng chứng hiệu năng 10k vs 100k (Mục 5.3):** Đo thực nghiệm trên `g++ -O2` (`seed = 42`, `volatile sink`) trong `docs/D5-benchmark-report.md` cho thấy khi tăng 10× quy mô: `HashTable` đạt **4.618.7×**, `BinarySearch` đạt **704.5×**, `MinHeap FEFO` đạt **530.8×** và `ExpiryIndex` đạt **4.69×** (do khoảng lọc 45 ngày có $K \approx 8{.}300$ kết quả trả về trong $O(\log n + K)$).

---

## 3. Phân tầng Kiến trúc 3 tầng (Mục 7) & Vai trò Visualization (Mục 8)

| Tầng | Thành phần | Logic nghiệp vụ & yêu cầu thực thi tại tầng này | Không được phép làm |
|---|---|---|---|
| **Presentation** *(Tầng 1)* | `JsonSerializer.hpp`, `HttpServer`, `Routes`, `web/` | Tiếp nhận tham số tìm kiếm/lọc/nhập/xuất và hiển thị kết quả, biểu đồ benchmark, hình minh họa CTDL (Mục 8 — chỉ hỗ trợ giải thích trực quan, không thay thế lập luận DSA). | Không chứa logic Hash/Heap/BST/Sorting/FEFO. |
| **DSA Core** *(Tầng 2)* | `core/model/*`, `core/ds/*` (`DynamicArray`, `HashTable`, `MinHeap`, `ExpiryIndex`, `DoublyLinkedList`, `CancellableQueue`, `Stack`, `Trie`), `core/algorithm/*` (`BinarySearch`, `Sorting`, `FefoDispatcher`), `core/service/*` | Thực thi **toàn bộ** MC1, MC2, yêu cầu tự chọn (Undo, gợi ý tên) và yêu cầu xung đột (FIFO + hủy $O(1)$) trực tiếp trên RAM. | Không đọc/ghi trực tiếp file CSV trên đĩa. |
| **Persistence** *(Tầng 3)* | `persistence/CsvStorage.*`, `persistence/data/*.csv` | Nạp toàn bộ vào `WarehouseData` lúc khởi động (`loadAll`) và lưu toàn bộ khi kết thúc (`saveAll`). | Tuyệt đối không thực hiện tìm kiếm, lọc khoảng hay sắp xếp thay cho Tầng 2. |
