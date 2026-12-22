# WMS Kho Y Tế — Hệ thống Quản lý Kho Vật tư Y tế (C++17 RAM Engine)

Đồ án nhóm học phần **Cấu trúc Dữ liệu và Giải thuật (`DASA230179`)** — xây dựng một *records-and-decision engine* cho bài toán **Quản lý Kho Vật tư Y tế**. Toàn bộ thao tác tra cứu, lọc hạn dùng, điều phối xuất kho FEFO, tìm tiền tố và hoàn tác; tầng lưu trữ CSV chỉ nạp khi khởi động và ghi khi lưu.

---

## 1. Thành viên Nhóm 207 & Phân quyền sở hữu

| STT | MSSV | Họ và tên | Vai trò | Thành phần kỹ thuật sở hữu |
| ---: | --- | --- | --- | --- |
| 1 | `25162073` | Đặng Hoàng Lĩnh | Nhóm trưởng | `core/model/*`, `HashTable.hpp`, `WarehouseEngine.hpp`, `InventoryService.hpp`, `Main.cpp`, `HashTableTest.cpp`, `warehouseengineTest.cpp`, `README.md` |
| 2 | `25162045` | Trần Gia Huy | Thành viên | `MinHeap.hpp`, `Sorting.hpp`, `FefoDispatcher.hpp`, `minheaptest.cpp`, `sortingtest.cpp`, `Mc1Mc2Test.cpp`, tổng hợp `D5-debug-log` |
| 3 | `25162019` | Nguyễn Sinh Dương | Thành viên | `DynamicArray.hpp`, `BinarySearch.*`, `CsvStorage.*`, `benchmark/*`, `PersistenceRoundTripTest.cpp`, `D5-benchmark-report`, `HttpServer.*`, `Routes.*`, `presentation/web/*` |
| 4 | `25162030` | Nguyễn Gia Hạo | Thành viên | `DoublyLinkedList.hpp`, `CancellableQueue.hpp`, `Stack.hpp`, `InboundService.hpp`, `OrderDispatchService.hpp`, `JsonSerializer.hpp` và các unit test tương ứng |
| 5 | `25162013` | Đặng Đình Diệu | Thành viên | `ExpiryIndex.hpp`, `Trie.hpp`, `ExpiryAlertService.hpp`, `ExpiryIndexTest.cpp`, `TrieTest.cpp`, `ExpiryAlertServiceTest.cpp` |

---

## 2. Kiến trúc 3 tầng & Ánh xạ Yêu cầu → CTDL

```text
Main.cpp  ──►  Tầng 1: Presentation (presentation/api/ + presentation/web/)
                   │  Chỉ nhận input, gọi Service & hiển thị Web/SVG Visualization
                   ▼
               Tầng 2: DSA Core (core/ — 100% xử lý trên RAM)
                   │  WarehouseEngine đồng bộ 5 chỉ mục + 7 CTDL tự cài + ExpiryIndex
                   ▼
               Tầng 3: Persistence (persistence/CsvStorage.*)
                      CHỈ loadAll() khi khởi động và saveAll() khi lưu — không truy vấn trên file
```

| Yêu cầu | Mô tả nghiệp vụ | CTDL sử dụng | Độ phức tạp |
|---|---|---|---|
| **MC1** | Tra cứu chính xác vật tư / lô theo `itemid`, `batchid` | `HashTable` *(tự cài, Separate Chaining)* | `O(1)` trung bình |
| **MC2a** | Xuất kho ưu tiên hết hạn sớm nhất (**FEFO**) & Top-K tồn thấp | `MinHeap` *(tự cài)* + `FefoDispatcher` | `O(log n)` pop / `O(n)` build |
| **MC2b** | Lọc lô sắp hết hạn trong khoảng `[fromDate, toDate]` | `ExpiryIndex` *(bọc `std::map` khóa kép)* | `O(log n + K)` |
| **Tự chọn #1** | Gợi ý tìm kiếm tên vật tư theo tiền tố (hỗ trợ UTF-8) | `Trie` *(tự cài, con-trái/anh-em-phải)* | `O(L + K)` |
| **Tự chọn #2** | Hoàn tác (**Undo**) thao tác lập phiếu nhập kho | `Stack` + `DoublyLinkedList` *(tự cài)* | `O(1)` |
| **Tự chọn #3 & Xung đột (Mục 5.4)** | Hàng đợi duyệt đơn **FIFO** kèm **hủy theo `applyid` tức thì** | `CancellableQueue` = `DoublyLinkedList` + `HashTable<K, Node*>` *(tự cài)* | `O(1)` mọi thao tác |
| **Nền lưu trữ động** | Thay thế hoàn toàn `std::vector` trên toàn dự án | `DynamicArray<T>` *(tự cài)* | `O(1)` khấu hao `push_back` |

---

## 3. Cấu trúc thư mục

```text
WMS-project-DSA/
├── Main.cpp                 # Điểm khởi chạy lắp ráp 3 tầng (--check hoặc Web Server)
├── core/
│   ├── model/               # 5 struct: Item, Batch, ApplyOrder, OutOrder, OrderAction
│   ├── ds/                  # 7 CTDL tự cài + ExpiryIndex
│   ├── algorithm/           # Sorting (MergeSort/QuickSort), BinarySearch, FefoDispatcher
│   └── service/             # WarehouseEngine, InventoryService, InboundService, OrderDispatchService, ExpiryAlertService
├── persistence/             # CsvStorage.* và dữ liệu mẫu persistence/data/*.csv
├── presentation/            # HTTP Server C++ (api/) và giao diện Web + SVG Visualization (web/)
├── benchmark/               # DataGenerator, NaiveBaseline, BenchmarkRunner (10k vs 100k)
├── tests/                   # 14 bộ kiểm thử tự động (ds/, algorithm/, service/, integration/)
└── docs/                    # Hồ sơ bàn giao D1 – D7
```

---

## 4. Hướng dẫn Build & Chạy chương trình

**Yêu cầu:** Trình biên dịch `g++` hỗ trợ **C++17** (khuyến nghị MSYS2 UCRT64 / MinGW-w64 trên Windows). Chạy mọi lệnh dưới đây từ **thư mục gốc `WMS-project-DSA`** trên PowerShell:

### Biên dịch ứng dụng chính (`Main.cpp`)
```powershell
mkdir -Force build | Out-Null
g++ -std=c++17 -O2 -Wall -Wextra -I. Main.cpp persistence/CsvStorage.cpp core/algorithm/BinarySearch.cpp benchmark/DataGenerator.cpp benchmark/NaiveBaseline.cpp benchmark/BenchmarkRunner.cpp presentation/api/HttpServer.cpp presentation/api/Routes.cpp -lws2_32 -o build/wms_app.exe
```
*(Trên Linux/macOS bỏ cờ `-lws2_32`.)*

### Khởi chạy
```powershell
# 1. Kiểm tra nhanh luồng nạp Persistence -> DSA Core (không cần mở trình duyệt)
.\build\wms_app.exe --check

# 2. Chạy Web Server + Trực quan hóa DSA (mặc định cổng 8080, có thể truyền cổng khác như 8081)
.\build\wms_app.exe 8081
```
Mở trình duyệt truy cập **`http://localhost:8081`** (hoặc `8080`) để thao tác 6 tab kho, xem cây `MinHeap` / `CancellableQueue` SVG và chạy **Self-Test 4/4**.

---

## 5. Chạy Bộ Kiểm thử Tự động (15 bộ test)

```powershell
mkdir -Force build\tests | Out-Null

# Unit tests — Cấu trúc dữ liệu & Giải thuật
g++ -std=c++17 -Wall -Wextra -Werror tests/ds/HashTableTest.cpp -o build/tests/hashtable_test.exe && .\build\tests\hashtable_test.exe
g++ -std=c++17 -Wall -Wextra tests/ds/minheaptest.cpp -o build/tests/minheap_test.exe && .\build\tests\minheap_test.exe
g++ -std=c++17 -Wall -Wextra tests/ds/DoublyLinkedListTest.cpp -o build/tests/dll_test.exe && .\build\tests\dll_test.exe
g++ -std=c++17 -Wall -Wextra tests/ds/CancellableQueueTest.cpp -o build/tests/cq_test.exe && .\build\tests\cq_test.exe
g++ -std=c++17 -Wall -Wextra tests/ds/StackTest.cpp -o build/tests/stack_test.exe && .\build\tests\stack_test.exe
g++ -std=c++17 -Wall -Wextra tests/ds/ExpiryIndexTest.cpp -o build/tests/expiry_test.exe && .\build\tests\expiry_test.exe
g++ -std=c++17 -Wall -Wextra tests/ds/TrieTest.cpp -o build/tests/trie_test.exe && .\build\tests\trie_test.exe
g++ -std=c++17 -Wall -Wextra tests/algorithm/sortingtest.cpp -o build/tests/sorting_test.exe && .\build\tests\sorting_test.exe

# Service & Integration tests
g++ -std=c++17 -Wall -Wextra tests/service/InboundServiceTest.cpp -o build/tests/inbound_test.exe && .\build\tests\inbound_test.exe
g++ -std=c++17 -Wall -Wextra tests/service/OrderDispatchServiceTest.cpp -o build/tests/dispatch_test.exe && .\build\tests\dispatch_test.exe
g++ -std=c++17 -Wall -Wextra tests/service/ExpiryAlertServiceTest.cpp -o build/tests/alert_test.exe && .\build\tests\alert_test.exe
g++ -std=c++17 -Wall -Wextra -I. tests/service/warehouseengineTest.cpp persistence/CsvStorage.cpp -o build/tests/engine_test.exe && .\build\tests\engine_test.exe
g++ -std=c++17 -Wall -Wextra -I. tests/integration/Mc1Mc2Test.cpp -o build/tests/mc1mc2_test.exe && .\build\tests\mc1mc2_test.exe
g++ -std=c++17 -Wall -Wextra -I. tests/integration/PersistenceRoundTripTest.cpp persistence/CsvStorage.cpp benchmark/DataGenerator.cpp -o build/tests/roundtrip_test.exe && .\build\tests\roundtrip_test.exe
g++ -std=c++17 -Wall -Wextra -Werror tests/api/JsonSerializerTest.cpp -o build/tests/json_test.exe && .\build\tests\json_test.exe
```

---

## 6. Chạy Benchmark Hiệu năng (10.000 vs 100.000 bản ghi)

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -I. -DBENCHMARK_MAIN persistence/CsvStorage.cpp benchmark/DataGenerator.cpp core/algorithm/BinarySearch.cpp benchmark/NaiveBaseline.cpp benchmark/BenchmarkRunner.cpp -o build/benchmark_runner.exe
.\build\benchmark_runner.exe
```
Kết quả được xuất ra `build/benchmark_results.csv` (hiển thị trực tiếp trên Tab **Sơ đồ DSA & Benchmark** của Web) và phân tích chi tiết trong [docs/D5/](docs/D5/).

---

## 7. Mục lục Hồ sơ Bàn giao (`docs/`)

| Hạng mục | Mô tả | Thư mục / Vị trí |
|---|---|---|
| **D1** | Bài đọc-hiểu đề bài cá nhân của từng thành viên (≤ 1 trang) | [docs/D1/](docs/D1/) |
| **D2** | Tài liệu Yêu cầu & Bài toán (lĩnh vực, MC1/MC2, 3 yêu cầu tự chọn, xung đột) | [docs/D2/](docs/D2/) |
| **D3** | Báo cáo Thiết kế & Biện minh lựa chọn (7 tiêu chí, Q1–Q4, Mục 5.4, sơ đồ 3 tầng) | [docs/D3/](docs/D3/) |
| **D4** | Mã nguồn 3 tầng & lịch sử commit từng thành viên | Mã nguồn repo (`core/`, `persistence/`, `presentation/`, `main.cpp`) |
| **D5** | Bộ test tự động, Nhật ký Debug thực tế & Báo cáo Benchmark 10k vs 100k | [tests/](tests/) & [docs/D5/](docs/D5/) |
| **D6** | Peer Technical Review chéo giữa các thành viên (≤ 0.5 trang/người) | [docs/D6/](docs/D6/) |
| **D7** | Nhật ký sử dụng AI, AI-Audit & Bài phản tư cá nhân | [docs/D7/](docs/D7/) |