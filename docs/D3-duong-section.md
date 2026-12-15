# D3 – Phần phân tích của DƯƠNG: DynamicArray, BinarySearch, Persistence & Benchmark

> Nội dung để tổng hợp vào `docs/D3-design-and-justification.md` (áp dụng khung lựa chọn Q1–Q4 theo Chương 16 MinBook).

## 1. Cấu trúc nền tự cài: `DynamicArray<T>` (`core/ds/DynamicArray.hpp` — Chương 5)

| Tiêu chí | Chi tiết |
|---|---|
| File sở hữu | `core/ds/DynamicArray.hpp` |
| Cấu trúc | Mảng động liền kề tự quản lý con trỏ thô `T* data_`, `size_`, `cap_` (Rule of 5 đầy đủ) |
| Độ phức tạp | `operator[]` $O(1)$, `push_back()` **$O(1)$ khấu hao / $O(n)$ xấu nhất**, `pop_back()` $O(1)$ |
| Bộ nhớ | $O(n)$ liền kề (tối đa $2\times$ kích thước thực, không tốn overhead con trỏ từng phần tử) |

- **Q1 – Thao tác chủ đạo:** Tầng Persistence, bộ sinh dữ liệu và Benchmark cần lưu danh sách `Item`, `Batch`, `ApplyOrder`, `BenchmarkRow` có kích thước biến thiên (từ 10 dòng CSV mẫu đến 100.000 bản ghi) và hỗ trợ truy cập ngẫu nhiên theo chỉ số `[i]` trong $O(1)$.
- **Q2 – Vì sao tự cài `DynamicArray` thay cho `std::vector`:** Đảm bảo yêu cầu thuần DSA (tự quản lý vùng nhớ cấp phát `new[]`/`delete[]` và copy-and-swap an toàn) trong toàn bộ module do Dương phụ trách. Chiến lược **nhân đôi sức chứa (`cap_ * 2`)** đảm bảo tổng số lần sao chép qua $n$ lần thêm là $O(n)$, giúp mỗi lần `push_back` đạt $O(1)$ khấu hao.
- **Q3 – Phương án bị loại:**
  - *Mảng tĩnh cố định:* Không mở rộng được khi nạp file CSV kích thước lớn hoặc dữ liệu 100k.
  - *Tăng sức chứa từng +1 ô:* Tốn $O(n^2)$ tổng phép sao chép (Chương 5, Mục 5.1) — không thể chạy ở mốc 100k.
  - *Danh sách liên kết:* Mất truy cập ngẫu nhiên $O(1)$ (làm `BinarySearch` suy biến từ $O(\log n)$ thành $O(n)$), tốn thêm bộ nhớ con trỏ và kém thân thiện CPU cache.
- **Q4 – Giới hạn & đánh đổi:** Đôi lúc gặp độ trễ $O(n)$ tại thời điểm nhân đôi vùng nhớ và giữ lại tối đa 50% dung lượng trống; không tự thu nhỏ `capacity` khi `pop_back()` để tránh hiện tượng *thrashing* nếu thêm/xóa xen kẽ.

---

## 2. Thuật toán Tìm kiếm Nhị phân: `BinarySearch` (`core/algorithm/BinarySearch.*` — Chương 12)

| Tiêu chí | `findItemById` | `lowerBoundByExpiry` |
|---|---|---|
| Thời gian | $O(\log n)$ (so sánh tối đa $\approx 17$ bước ở $n=10^5$) | $O(\log n)$ tìm biên đầu $\ge \text{fromDate}$ |
| Bộ nhớ phụ | $O(1)$ (cài đặt bằng vòng lặp `while`) | $O(1)$ |

- **Q1 – Thao tác chủ đạo:** Tìm kiếm vật tư theo `itemid` khi nạp hàng loạt (dữ liệu đã sắp theo mã) và định vị điểm bắt đầu của khoảng ngày `[fromDate, toDate]` trên danh sách lô đã sắp xếp.
- **Q2 – Thiết kế chuẩn Chương 12:** Dùng vòng lặp chặt `while (low <= high)`, tính `mid = low + (high - low) / 2` để tránh tràn số nguyên `int`, và luôn thu hẹp biên (`low = mid + 1` hoặc `high = mid - 1`) để đảm bảo dừng.
- **Q3 – Phương án bị loại:** *Tìm kiếm tuyến tính (`NaiveBaseline`)* tốn $O(n)$ (chậm hơn **704.5×** ở mốc 100k); dùng `BinarySearch` thay mảng băm khi dữ liệu đầu vào **tĩnh (đã sắp sẵn)** vì không tốn bộ nhớ phụ và không bị đụng độ.
- **Q4 – Giới hạn & ranh giới sử dụng:** Tiên quyết bắt buộc mảng phải đã sắp xếp trước (nếu chưa sắp sẽ sai âm thầm). Khi kho vận hành **động** (thêm/xóa/cập nhật liên tục), ta dùng `HashTable` (MC1) và `ExpiryIndex` Balanced BST (MC2) để tránh chi phí $O(n)$ dịch mảng khi chèn/xóa.

---

## 3. Tầng 3 Persistence (`CsvStorage`) & Thực nghiệm Benchmark (`BenchmarkRunner`)

- **Kiến trúc 3 tầng (Chương 4 – ADT & Mục 7.3):** `CsvStorage` (`persistence/CsvStorage.*`) giao tiếp với `WarehouseEngine` thông qua cấu trúc phẳng `WarehouseData`, tách biệt hoàn toàn lớp đĩa khỏi CTDL trên RAM. `CsvStorage` **chỉ cung cấp đúng hai hàm** `loadAll()` và `saveAll()` với độ phức tạp $O(N)$ thời gian — tuyệt đối không tìm kiếm trực tiếp trên file CSV vì chi phí đọc đĩa và quét $O(n)$ phá vỡ tốc độ của toàn hệ thống.
- **Đánh giá Benchmark 10k vs 100k (Mục 5.3):** Đo trực tiếp trên `g++ -O2` với `seed = 42` và `volatile sink` chứng minh khi quy mô tăng 10×: `NaiveBaseline` chậm đi từ ~1,5 ms lên ~100 ms, còn `HashTable` (4.618×), `BinarySearch` (704×) và `MinHeap FEFO` (530×) giữ vững mức dưới `0.2 ms` (chi tiết số liệu xem tại `docs/D5-benchmark-report.md`).
- **Tầng Presentation & Visualization (`feat/web-viz`):** Dự kiến dùng `HttpServer` nhẹ phục vụ giao diện web tĩnh và nối 6 nhóm endpoint JSON sang `core/service/` qua `JsonSerializer` của Hạo, kèm màn hình trực quan hóa `MinHeap`, `CancellableQueue` và biểu đồ Benchmark (không chứa logic DSA ở tầng này).
