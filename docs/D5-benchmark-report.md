# D5 – Báo cáo Thực nghiệm Benchmark (10.000 vs 100.000 bản ghi)

- **Người thực hiện:** Nguyễn Sinh Dương (MSSV: 25162019)
- **File mã nguồn:** `benchmark/DataGenerator.*`, `benchmark/NaiveBaseline.*`, `benchmark/BenchmarkRunner.*`, `core/algorithm/BinarySearch.*`, `core/ds/DynamicArray.hpp`

---

## 1. Môi trường & Phương pháp đo công bằng

- **Trình biên dịch:** `g++ 16.1.0` (MSYS2 UCRT64), cờ `-std=c++17 -Wall -Wextra -O2` (bật tối ưu hóa chuẩn để phản ánh đúng hiệu năng thực tế).
- **Lệnh tái lập:**
  ```powershell
  g++ -std=c++17 -Wall -Wextra -O2 -DBENCHMARK_MAIN persistence/CsvStorage.cpp benchmark/DataGenerator.cpp core/algorithm/BinarySearch.cpp benchmark/NaiveBaseline.cpp benchmark/BenchmarkRunner.cpp -o build/benchmark_runner.exe
  .\build\benchmark_runner.exe
  ```
- **Hai mốc quy mô chênh lệch đúng 10× (đúng Mục 5.3):**
  - **Mốc 10.000:** 10.000 `Item` · 20.000 `Batch` · 2.000 `ApplyOrder`
  - **Mốc 100.000:** 100.000 `Item` · 200.000 `Batch` · 20.000 `ApplyOrder`
- **Kiểm soát sai số & tái lập:**
  - Dùng `std::mt19937` với `seed = 42` cho `DataGenerator` (đảm bảo toàn vẹn khóa ngoại và `totalcount == sum(allowcount)`) và `seed = 123` cho chuỗi truy vấn → mọi phép đo so sánh `Naive` và `DSA` trên **cùng một phân bố dữ liệu**.
  - Dùng `std::chrono::steady_clock` (không bị nhảy giờ hệ thống) và biến `volatile long long sink = 0;` cộng dồn kết quả để cờ `-O2` không tối ưu hóa bỏ qua vòng lặp đo.
  - Phần dữ liệu của Dương dùng `DynamicArray<T>` tự cài đặt thay hoàn toàn `std::vector`.

---

## 2. Kết quả đo thực tế (`build/benchmark_results.csv`)

| Quy mô (`Item`) | Bài đo | Naive `O(n)` (ms) | DSA (ms) | SpeedUp | Độ phức tạp lý thuyết (DSA vs Naive) |
|---:|---|---:|---:|---:|---|
| 10.000 | `BulkLoad_CSV` (save + load) | 36.099 | 36.099 | 1.000× | $O(N)$ đọc/ghi đĩa tuần tự |
| 10.000 | `MC1_BinarySearch_1000q` | 1.558 | 0.069 | **22.541×** | $O(\log n)$ vs $O(n)$ |
| 10.000 | `MC1_HashTable_1000q` | 1.558 | 0.015 | **101.804×** | $O(1)$ avg vs $O(n)$ |
| 10.000 | `MC2_ExpiryIndex_100q` | 10.087 | 1.065 | **9.474×** | $O(\log n + K)$ vs $O(n)$ |
| 10.000 | `MC2_MinHeap_FEFO_200pop` | 3.676 | 0.110 | **33.357×** | $O(\log n)$ pop vs $O(n)$ quét |
| 100.000 | `BulkLoad_CSV` (save + load) | 287.646 | 287.646 | 1.000× | $O(N)$ đọc/ghi đĩa tuần tự |
| 100.000 | `MC1_BinarySearch_1000q` | 99.764 | 0.142 | **704.547×** | $O(\log n)$ vs $O(n)$ |
| 100.000 | `MC1_HashTable_1000q` | 99.764 | 0.022 | **4618.694×** | $O(1)$ avg vs $O(n)$ |
| 100.000 | `MC2_ExpiryIndex_100q` | 137.682 | 29.367 | **4.688×** | $O(\log n + K)$ vs $O(n)$ |
| 100.000 | `MC2_MinHeap_FEFO_200pop` | 101.809 | 0.192 | **530.806×** | $O(\log n)$ pop vs $O(n)$ quét |

---

## 3. Diễn giải khớp lý thuyết Big-O (MinBook Chương 2, 3, 5, 8, 9, 12, 13, 14)

| Bài đo | Hệ số tăng `Naive` (100k / 10k) | Hệ số tăng `DSA` (100k / 10k) | Giải thích lý thuyết & phần cứng |
|---|---:|---:|---|
| `BulkLoad_CSV` | ~7.97× | ~7.97× | Ghi và nạp tuần tự toàn bộ tệp CSV tăng tuyến tính $O(N)$ theo số bản ghi. Điều này chứng minh Tầng 3 chỉ nên chạy **1 lần lúc khởi động và lúc tắt** chứ không được truy vấn trực tiếp trên file. |
| `MC1_BinarySearch_1000q` | ~64.03× | **~2.06×** | $\log_2(100{.}000) / \log_2(10{.}000) \approx 16{,}6 / 13{,}3 \approx 1{,}25\times$ (+ ảnh hưởng cache miss khi mảng lớn lên). Thời gian vẫn giữ ở mức **0.142 ms**, nhanh hơn tuyến tính **704.5×**. |
| `MC1_HashTable_1000q` | ~64.03× | **~1.47×** | Bảng băm Separate Chaining giữ tải dưới `0.75` bằng `rehash` nên tra cứu giữ nguyên **$O(1)$ trung bình** (~0.022 ms cho 1.000 truy vấn), đạt mức tăng tốc **4.618.7×** ở mốc 100k. |
| `MC2_ExpiryIndex_100q` | ~13.65× | ~27.57× | Khoảng lọc `[20261201, 20270115]` (45 ngày) chiếm ~4,1% dải 3 năm, nên ở mốc 200.000 lô có tới $K \approx 8{.}300$ lô khớp trả về. Với $O(\log n + K)$, chi phí sao chép đầu ra $+K$ chiếm đa số khi $K$ lớn; dù vậy vẫn nhanh hơn quét tuyến tính **4.688×**. |
| `MC2_MinHeap_FEFO_200pop` | ~27.70× | **~1.75×** | 200 lần `pop()` trên mảng 200.000 phần tử chỉ tốn $200 \times \log_2(200{.}000) \approx 3{.}500$ bước (**0.192 ms**), trong khi quét tuyến tính phải duyệt lại mảng 200 lần (**101.809 ms** — chậm hơn **530.8×**). |

### Lưu ý kỹ thuật quan trọng từ thực nghiệm
1. **Hiệu ứng bộ nhớ đệm (CPU Cache):** Khi tăng từ 10k lên 100k, dữ liệu `Item`/`Batch` vượt dung lượng L2/L3 cache nên vòng quét tuyến tính `NaiveBaseline` bị tăng >10× (như MC1 nhảy ~64× dù lý thuyết là 10×), càng làm nổi bật lợi thế của CTDL $O(1)$ và $O(\log n)$ tránh quét toàn bộ RAM.
2. **Ranh giới áp dụng `BinarySearch` vs `HashTable`:** `BinarySearch` nhanh hơn **704×** ở 100k nhưng đòi hỏi mảng luôn giữ sắp xếp (thêm/xóa ở giữa tốn $O(n)$ dịch phần tử), do đó phù hợp kiểm tra dữ liệu tĩnh lúc bulk load, còn tác vụ tra cứu/cập nhật liên tục dùng `HashTable`.
