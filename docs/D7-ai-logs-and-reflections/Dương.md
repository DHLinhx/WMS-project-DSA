# Nhật ký sử dụng AI & Bài phản tư cá nhân (D7)

- **Sinh viên:** Nguyễn Sinh Dương — **MSSV:** 25162019
- **Phân công:** `DynamicArray`, `CsvStorage` (Persistence), `DataGenerator`, `BinarySearch`, `NaiveBaseline`, `BenchmarkRunner`, `PersistenceRoundTripTest`, `HttpServer` & Web Visualization

## 1. Nhật ký sử dụng AI và cách tự kiểm chứng

| Thời gian | Việc đã hỏi AI | Cách tự kiểm chứng & sửa lại trên máy |
| :--- | :--- | :--- |
| 10/12 | Nhờ rà soát lại phạm vi `D1` theo đề cương Chương 1–16 và giải thích cách 5 model trong `core/model/*.hpp` liên kết với phần Persistence & Benchmark của mình. | Tự đối chiếu các mục ngoài phạm vi (lộ trình ngắn nhất, dự báo sức mua, API vận chuyển) để sửa lại thành bản Word `D1` giữ nguyên bố cục 3 mục. |
| 10–11/12 | Hỏi hướng dẫn tự code C++ cơ bản cho `CsvStorage` (`split`, `loadAll`, `saveAll`), giải thích `enum class ApplyOrderStatus`, vòng tách `orders.csv` (`itemid:qty;...`) và xử lý khi kẹt màn hình `COMMIT_EDITMSG`. | Tự gõ `CsvStorage.hpp/.cpp` và sửa lỗi IDE autocomplete gán nhầm trường `Batch` (`instock`, `expiry_date` → `slot`, `expirydate`, `initialcount`, `allowcount`), rồi tự chạy `g++ -std=c++17 -Wall -Wextra` kiểm tra 0 cảnh báo. |
| 12/12 | Hỏi hướng dẫn tự code `DataGenerator` (mốc 10k & 100k, lý do dùng `mt19937` với `seed` cố định) và kiểm thử `PersistenceRoundTripTest`. | Tự bổ sung đầy đủ các lệnh `assert` cho cả mốc `10000` và `100000`; chạy `PersistenceRoundTripTest.cpp` pass 3/3 test trước khi commit lên `feat/persistence-csv`. |
| 14/12 | Nhờ giải thích bức tranh tổng thể 3 tầng (các file của 5 bạn liên kết với nhau thế nào, `BinarySearch` dùng ở đâu), hướng dẫn tự code `BinarySearch` và nhờ kiểm tra/sửa lỗi chữ ký hàm + cảnh báo `-Wsign-compare` ở `NaiveBaseline`. | Tự gõ `BinarySearch.hpp/.cpp` chuẩn Chương 12 (`while low <= high`, `mid` tránh tràn số); đối chiếu `NaiveBaseline` khớp đúng 3 bài đo MC1/MC2 và biên dịch sạch `-Wall -Wextra`. Phát hiện thêm `core/model/item.hpp` từng bị trống trên `origin/main` (commit `6205934`) và lỗi `#include "Batch.hpp"` sai chữ hoa/thường trong `orderaction.hpp`. |
| 15/12 | Nhờ hỗ trợ cài `BenchmarkRunner` nối với `HashTable`, `MinHeap`, `ExpiryIndex` của đồng đội, dựng mô phỏng 3 tầng (`wms_project_simulator.html`) để hình dung luồng chạy, sau đó chuyển toàn bộ module của mình sang **thuần DSA (`DynamicArray.hpp`, bỏ `std::vector`)** và nháp bộ báo cáo `D3`, `D5`, `D6`, `D7`. | Phát hiện và xóa đoạn hàm bị dán lặp ở cuối `BenchmarkRunner.cpp` (tránh lỗi `redefinition`); kiểm tra `VECTOR_HITS=0` trên mọi file của Dương; chạy `PersistenceRoundTripTest` pass 4/4 (kèm `Test 0` kiểm tra `DynamicArray`) và chạy thật `benchmark_runner.exe` lấy số liệu đối chứng 10k vs 100k rồi tự đọc lại toàn bộ giải thích từng dòng trước khi đẩy lên `main`. |

## 2. Phản tư cá nhân
- **Về kiến trúc 3 tầng & liên kết giữa các thành viên:** Nhờ sơ đồ liên kết giữa 5 model của Lĩnh, tầng đĩa CSV, lõi DSA trong RAM và tầng API/Web, mình hiểu rõ vì sao `CsvStorage` chỉ được `loadAll()` lúc mở và `saveAll()` lúc tắt mà không truy vấn trực tiếp trên file.
- **Về tìm bug & kiểm chứng code:** Qua các lỗi thực tế gặp phải (autocomplete sai tên trường `Batch`, cảnh báo `-Wsign-compare`, dán trùng hàm trong `BenchmarkRunner`, lỗi `#include "Batch.hpp"` và file `item.hpp` rỗng trên remote), mình tập được thói quen luôn đối chiếu file header gốc, biên dịch với `-Wall -Wextra` và chạy lại unit/integration test ngay sau mỗi lần sửa.
- **Về việc sử dụng AI:** Với các phần thuật toán và module được AI hỗ trợ viết nhanh hay chuyển đổi sang `DynamicArray`, mình luôn kiểm chứng lại bằng test thực tế, chạy đo benchmark thật ở mốc 10k vs 100k.
