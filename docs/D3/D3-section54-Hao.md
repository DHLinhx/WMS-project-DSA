# D3 — Phần biện minh thiết kế của HẠO: Yêu cầu xung đột (Mục 5.4)

> Nội dung để tổng hợp vào `docs/D3-design-and-justification.md` theo đúng khung Chương 16 (Mục 5.4, 6.1, 7, 9, 11).

## 1. Tuyên bố sở hữu & Đặc tả yêu cầu xung đột (Phân tích trước, chưa nêu tên CTDL)
- **Sinh viên sở hữu:** Hạo — **MSSV:** 25162030 (GitHub: `gH-btc`)
- **Phạm vi phụ trách:** Yêu cầu xung đột (Mục 5.4), luồng tiếp nhận/hủy/duyệt đơn xuất kho và chuẩn hóa JSON trả về cho API.
- **Đặc tả nghiệp vụ & Access Pattern:** Trong kho hàng, nhân viên liên tục gửi các đơn yêu cầu xuất kho (`ApplyOrder`, mỗi đơn có mã `applyid` duy nhất). Hàng đợi chờ duyệt phải hỗ trợ đồng thời các thao tác:
  1. **Gửi đơn mới:** Thêm đơn hợp lệ vào cuối hàng chờ xử lý.
  2. **Duyệt đơn tiếp theo (FIFO):** Lấy đúng đơn gửi sớm nhất đang chờ ở đầu hàng để kiểm tra tồn kho và xuất hàng.
  3. **Hủy đơn tức thời theo mã:** Cho phép người tạo hủy một đơn bất kỳ đang chờ (có thể nằm ở đầu, giữa hoặc cuối hàng đợi) chỉ dựa vào `applyid`.
  4. **Tra cứu & hiển thị hàng chờ:** Kiểm tra nhanh một `applyid` có đang chờ duyệt hay không, và duyệt qua toàn bộ hàng chờ theo thứ tự gửi để hiển thị lên giao diện web.
- **Cặp yêu cầu xung đột thực sự:** Hệ thống vừa đòi hỏi **duy trì thứ tự đến trước–ra trước (`O(1)`)** để duyệt công bằng, vừa đòi hỏi **tìm và xóa đích danh theo mã đơn ở vị trí bất kỳ (`O(1)`)**. Không có một cấu trúc dữ liệu đơn lẻ nào trong Chương 1–16 tối ưu đồng thời cả hai thao tác này.

## 2. Quy trình quyết định Q1–Q4 theo khung Chương 16 (Mục 6.1)

- **Q1 — Có cần thứ tự không?**
  Có, nhưng là **thứ tự thời gian tương đối (FIFO — đến trước ra trước)** theo lúc đơn được gửi vào hàng chờ. Hệ thống **không** cần sắp xếp theo giá trị khóa `applyid`, không cần truy vấn khoảng mã đơn (`[id1, id2]`) và không cần lấy phần tử min/max theo khóa.
- **Q2 — Loại key là gì, workload ra sao?**
  Key là số nguyên dương `int applyid`, duy nhất cho mỗi đơn đang chờ. Workload mang tính **động liên tục (dynamic workload)**: thao tác thêm đơn mới, duyệt đơn đầu hàng và hủy đơn theo mã diễn ra xen kẽ nhau, đi kèm tra cứu theo ID và duyệt tuần tự danh sách chờ để trả API JSON.
- **Q3 — Có chấp nhận được worst-case không?**
  **Chấp nhận được** worst-case lý thuyết `O(N)` của việc tra cứu theo mã khi xảy ra đụng độ toàn bộ. Lý do: trong hệ thống WMS, `applyid` là mã số nội bộ sinh tuần tự (không có dữ liệu độc hại hash-flooding từ bên ngoài); khi kết hợp kích thước bảng khởi tạo là số nguyên tố (`101`) và tự động mở rộng (`rehash` khi `load factor > 0.75`), xác suất đụng độ kéo dài rất thấp nên thời gian trung bình giữ ổn định ở `O(1)`.
- **Q4 — Các yếu tố phi tiệm cận là gì?**
  1. *Cache locality:* Kém hơn mảng liền kề vì các nút cấp phát rời rạc trên Heap, nhưng đổi lại tránh được chi phí dịch chuyển và copy toàn bộ đối tượng `ApplyOrder` (vốn chứa danh sách nhiều mặt hàng) mỗi khi lấy đơn đầu hoặc hủy đơn giữa.
  2. *Bộ nhớ phụ:* Mỗi đơn đang chờ tốn thêm dung lượng cho 2 con trỏ liên kết trước/sau và 1 nút chỉ mục.
  3. *Độ phức tạp cài đặt & đồng bộ:* Cần đảm bảo chặt chẽ hai thành phần không bao giờ lệch kích thước hay trỏ vào vùng nhớ đã giải phóng.
  4. *Chi phí `rehash` cục bộ:* Tại thời điểm vượt ngưỡng tải `0.75`, thao tác thêm đơn đơn lẻ đó có độ trễ tăng tạm thời để phân bổ lại các nút chỉ mục.

## 3. Bảng so sánh 7 tiêu chí chuẩn Chương 16 (Mục 6.1)

| Tiêu chí (Chương 16) | Mảng động (`DynamicArray`) | Chỉ `DoublyLinkedList` | Chỉ `HashTable` | `Balanced BST` | **Composition: `DoublyLinkedList + HashTable` (Chọn)** |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 1. `find-by-key` (theo `applyid`) | `O(N)` duyệt tuần tự | `O(N)` duyệt tuần tự | `O(1)` avg / `O(N)` worst | `O(log N)` | **`O(1)` avg / `O(N)` worst** |
| 2. `find-by-position` (đầu/cuối) | `O(1)` | `O(1)` nhờ `head_`/`tail_` | Không hỗ trợ | `O(log N)` | **`O(1)`** qua `head_`/`tail_` |
| 3. Chi phí `insert` / `delete` | Cuối `O(1)` avg; đầu/giữa **`O(N)`** | Đầu/cuối `O(1)`; xóa theo `Node*` **`O(1)`** (nhưng tìm theo ID mất `O(N)`) | `O(1)` avg | `O(log N)` | **Thêm cuối, lấy đầu, hủy theo ID đều `O(1)` avg** |
| 4. `ordered traversal` (theo FIFO) | `O(N)` | `O(N)` | **Không giữ thứ tự FIFO** | `O(N)` (chỉ theo key, không theo FIFO) | **`O(N)` đúng thứ tự FIFO** |
| 5. `range / neighbour query` | `O(N)` | `O(N)` | Không hỗ trợ | `O(log N + K)` | Không cần cho bài toán này |
| 6. `extremes` (đơn cũ nhất) | `O(1)` (ở index 0, nhưng xóa tốn `O(N)`) | `O(1)` ở `head_` | `O(N)` | `O(log N)` (nếu dùng timestamp làm key) | **`O(1)` ở `head_`** |
| 7. `worst-case` vs. `average-case` | Xóa đầu/giữa luôn `O(N)` | Tìm ID luôn `O(N)` | `O(1)` avg vs `O(N)` worst | Luôn `O(log N)` | **`O(1)` avg** (chỉ `O(N)` nếu bảng băm đụng độ toàn bộ hoặc lúc `rehash`) |

## 4. Giải pháp cho Mục 5.4, Khác biệt với LRU Cache & Phương án bị loại

### 4.1. Giải pháp chọn: Kết hợp cấu trúc (Composition)
Mình áp dụng mô hình **Composition** trong `core/ds/CancellableQueue.hpp`, kết hợp hai cấu trúc dữ liệu tự cài đặt:
- `DoublyLinkedList<Entry> list_` (`core/ds/DoublyLinkedList.hpp`): lưu các đơn theo đúng thứ tự FIFO. Hàm `pushBack()` trả về trực tiếp địa chỉ `Node*` vừa tạo; hàm `removeNode(Node*)` xử lý đủ 4 trường hợp (đầu, cuối, giữa, 1 phần tử) trong `O(1)`. Struct `Entry` lưu cả `K id` và `V value` để khi `dequeue()` pop phần tử đầu vẫn biết khóa `id` mà xóa đồng bộ khỏi bảng băm.
- `HashTable<K, Node*> index_` (`core/ds/hashtable.hpp` của Lĩnh): ánh xạ `applyid -> Node*` để tìm thẳng vị trí node trên danh sách trong `O(1)` trung bình.
- **Chi tiết tránh lỗi bộ nhớ & lệch đồng bộ:**
  - Trong `cancelById(id)`, `index_.find(id)` trả về con trỏ cấp hai `Node**` (vì `HashTable<K, V>::find` trả `V*` với `V = Node*`). Phải lưu `Node* target = *nodePtr;` **trước**, sau đó mới gọi `index_.remove(id)` rồi `list_.removeNode(target)` để tránh đọc vào vùng nhớ đã giải phóng (dangling pointer).
  - Trong `enqueue()`, kiểm tra `index_.contains(id)` để từ chối nếu trùng `applyid`, tránh ghi đè con trỏ làm node cũ trong `list_` bị mồ côi và giữ bất biến `list_.size() == index_.size()`.
  - Không dùng `std::vector` ở bất kỳ hàm nào; việc duyệt xuất dữ liệu dùng `forEach(Fn&& fn)` đi thẳng từ `list_.getHead()` tới `nullptr`.

### 4.2. Khác biệt với bài mẫu LRU Cache ở Chương 16
Dù cùng kết hợp danh sách liên kết đôi và bảng băm, bài toán này **không phải bản sao của LRU Cache**:
- **LRU Cache:** Có dung lượng cố định, tự động đuổi phần tử ở cuối khi đầy, và **thay đổi vị trí phần tử lên đầu mỗi lần đọc (`get`)**.
- **`CancellableQueue` trong WMS:** Không giới hạn dung lượng cứng để tự xóa đơn của nhân viên, **giữ nguyên vị trí FIFO khi tra cứu (`findById`)**, và chỉ xóa một node khi người dùng chủ động hủy (`cancelOrder`) hoặc hệ thống duyệt xuất (`dispatchNextOrder`).

### 4.3. Các phương án bị loại (gắn với nghiệp vụ WMS)
1. **Dùng mảng động (`DynamicArray`) làm hàng đợi:** Mỗi lần duyệt đơn đầu hàng (`popFront`) hoặc hủy đơn ở giữa phải dồn toàn bộ các đơn phía sau (`O(N)`), đồng thời việc dịch chuyển các struct `ApplyOrder` chứa danh sách mặt hàng gây tốn chi phí copy khi hàng đợi lớn.
2. **Chỉ dùng `DoublyLinkedList`:** Duyệt FIFO `O(1)` nhưng khi nhân viên hủy đơn giữa hàng đợi phải duyệt từ `head_` để so khớp `applyid` (`O(N)`), làm chậm thao tác hủy khi tồn đọng hàng nghìn đơn.
3. **Chỉ dùng `HashTable`:** Hủy và tra cứu theo `applyid` đạt `O(1)` trung bình nhưng bảng băm không bảo toàn thứ tự gửi, khiến việc tìm đơn gửi sớm nhất để duyệt xuất bị mất tính công bằng FIFO hoặc phải quét toàn bộ bảng (`O(N)`).
4. **Chỉ dùng `Balanced BST` (với khóa ghép `(createdTimestamp, applyid)`):** Dù đảm bảo worst-case `O(log N)` cho việc tìm và lấy đơn cũ nhất, nhưng muốn hủy chỉ bằng `applyid` (mà người dùng không nhớ timestamp) vẫn phải cần thêm bảng ánh xạ hoặc duyệt `O(N)`.
5. **Đánh đổi có chủ đích — Lazy Cancellation trên 1 Queue đơn (giữ 1 Queue + 1 tập các ID đã hủy):** Khi hủy đơn chỉ đánh dấu ID đã hủy mà không xóa khỏi Queue, đợi trôi lên đầu mới bỏ qua. Phương án này **bị loại** trong WMS vì: (a) các "đơn ma" đã hủy vẫn chiếm RAM và làm sai số đếm `pendingCount()` nếu không quản lý riêng, (b) khi hiển thị hàng chờ lên web (`JsonSerializer`) vẫn phải duyệt lọc bỏ các đơn đã hủy, và (c) không hỗ trợ xóa vật lý trực tiếp `Node*` để minh họa cấu trúc trên web (`dsaVisualizer.js`).

## 5. Đánh đổi đã chấp nhận & Điều kiện khiến lựa chọn không còn đúng nữa (Mục 6.1)

- **Đánh đổi (Trade-off) nhóm đã chấp nhận:**
  Chấp nhận tốn thêm bộ nhớ phụ (2 con trỏ `prev`/`next` trên mỗi node + 1 nút trong `HashTable`), chấp nhận cache locality kém hơn mảng liền kề, chấp nhận độ trễ cục bộ lúc `rehash`, và phải duy trì chặt chẽ bất biến đồng bộ `list_.size() == index_.size()` để đổi lấy `O(1)` trung bình cho cả 3 thao tác `enqueue`, `dequeue` và `cancelById`.
- **Điều kiện khiến lựa chọn này KHÔNG còn đúng nữa:**
  1. **Quy mô hàng đợi luôn rất nhỏ hoặc gần như không có hủy đơn:** Nếu số đơn chờ luôn dưới ~50 đơn hoặc tỷ lệ hủy `< 0,1%`, chi phí bộ nhớ phụ và bảo trì 2 cấu trúc là dư thừa — một mảng vòng hoặc `DoublyLinkedList` đơn lẻ sẽ gọn và nhanh hơn nhờ cache locality.
  2. **Hệ thống yêu cầu hard real-time (thời gian phản hồi cứng từng micro-giây):** Nếu không thể chấp nhận bất kỳ lần `rehash` đột ngột hay worst-case `O(N)` nào của bảng băm, phải bỏ `HashTable` và chuyển sang cấu trúc đảm bảo worst-case `O(log N)` như `Balanced BST`.
  3. **Thay đổi quy tắc duyệt đơn từ FIFO sang độ ưu tiên động:** Nếu kho chuyển sang duyệt đơn theo mức độ khẩn cấp hoặc hạng khách hàng (VIP xử lý trước dù gửi sau) thay vì FIFO, `DoublyLinkedList` không còn phù hợp mà phải đổi sang Indexed Priority Queue (`MinHeap + HashTable`).

## 6. Vị trí trong kiến trúc 3 tầng (Mục 7) & Kiểm chứng thực tế

- **Tầng 2 — DSA Core & Logic ứng dụng (`core/`):**
  - `core/ds/DoublyLinkedList.hpp` và `core/ds/CancellableQueue.hpp`: chứa toàn bộ CTDL và bất biến đồng bộ.
  - `core/service/OrderDispatchService.hpp`: nhận đơn hợp lệ, hủy đơn (copy lưu vết sang `DoublyLinkedList<ApplyOrder> processedOrders_` với trạng thái `cancelled` trước khi xóa khỏi queue) và `dispatchNextOrder()` kiểm tra đủ tồn kho toàn bộ mặt hàng trước khi trừ kho qua 2 callback nối sang `FefoDispatcher::availableQuantity` và `FefoDispatcher::dispatch` của Huy (đảm bảo tính nguyên tử, tránh đơn nhiều món bị trừ dở dang), rồi lưu phiếu xuất vào `DoublyLinkedList<OutOrder> outOrders_`.
- **Tầng 1 — Presentation/API (`presentation/api/JsonSerializer.hpp`):**
  - Thuần C++17 (0 thư viện ngoài, không dùng `std::vector`), chỉ đọc tham chiếu `const&` từ Tầng 2 để chuyển đủ 7 model (`Item`, `Batch`, `ApplyOrderItem`, `ApplyOrder`, `AllocatedBatch`, `OutOrder`, `OrderAction`), `DoublyLinkedList` và snapshot `CancellableQueue` (qua `forEach()`) thành chuỗi JSON (có `escape()` xử lý ký tự đặc biệt) cho `HttpServer` và `dsaVisualizer.js`.
- **Tầng 3 — Persistence (`persistence/`):** Chỉ nạp CSV khi khởi động và ghi khi tắt, không tham gia truy vấn duyệt/hủy đơn.
- **Kiểm chứng:** Toàn bộ 8 file code và test của Hạo đã loại bỏ hoàn toàn `std::vector`, `std::map`, `std::unordered_map`, biên dịch với `g++ -std=c++17 -Wall -Wextra` không cảnh báo và pass 100% qua 4 bộ test:
  - `tests/ds/DoublyLinkedListTest.cpp`
  - `tests/ds/CancellableQueueTest.cpp` (gồm cả Random Stress Test 1.000 thao tác với `initialBucketCap = 5` ép `rehash` nhiều lần, đối chiếu với mảng tuyến tính `NaiveBaseline` và luôn assert `isConsistent()`)
  - `tests/service/OrderDispatchServiceTest.cpp` (dùng `HashTable<int, int>` của Lĩnh giả lập tồn kho, kiểm chứng atomic dispatch)
  - `tests/api/JsonSerializerTest.cpp` (kiểm chứng `escape()` và toàn bộ model gồm `Item` và `CancellableQueue`)
