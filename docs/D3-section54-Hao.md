# Mục 5.4: Thiết kế & Lập luận cho Yêu cầu Xung đột (Hạo)

*(Phần nội dung cho `docs/D3-design-and-justification.md` — mảng Hàng đợi duyệt đơn & Xuất kho)*

## Q1. Mô tả yêu cầu xung đột
Ở khâu xử lý đơn yêu cầu xuất kho (`ApplyOrder`), hệ thống phải đảm bảo đồng thời hai yêu cầu trái ngược nhau:
1. **Duyệt đơn theo thứ tự FIFO:** Đơn nào gửi trước phải được lấy ra xử lý trước (`enqueue` ở cuối, `dequeue` ở đầu đều đạt `O(1)`).
2. **Hủy đơn tức thời theo mã đơn (`applyid`):** Người dùng có thể hủy một đơn đang chờ ở bất kỳ vị trí nào (đầu, giữa hoặc cuối hàng đợi) chỉ bằng `applyid` với thời gian `O(1)`.

## Q2. Các phương án xem xét & Phương án lựa chọn

| Phương án | `enqueue` | `dequeue` (FIFO) | `cancelById` | Lý do chọn / loại |
| :--- | :--- | :--- | :--- | :--- |
| Chỉ dùng Queue / Danh sách liên kết | `O(1)` | `O(1)` | `O(N)` | **Loại:** Muốn hủy theo `applyid` phải duyệt từ đầu để tìm, chậm khi hàng đợi lớn. |
| Chỉ dùng `HashTable` | `O(1)` avg | `O(N)` | `O(1)` avg | **Loại:** Bảng băm không lưu thứ tự trước/sau nên mất tính chất FIFO. |
| **Composition: `DoublyLinkedList` + `HashTable`** | **`O(1)` avg** | **`O(1)` avg** | **`O(1)` avg** | **Chọn:** Giữ được cả FIFO lẫn hủy theo ID trong `O(1)` trung bình (worst-case `O(N)` nếu bảng băm đụng độ toàn bộ). |

## Q3. Thiết kế chi tiết, đánh đổi & bảo toàn bất biến
- **Danh sách liên kết đôi tự cài (`core/ds/DoublyLinkedList.hpp`):** Dùng template `<typename T>`. Điểm mấu chốt là hàm `pushBack()` trả về trực tiếp địa chỉ `Node*` vừa tạo; hàm `removeNode(Node*)` dùng hai con trỏ `prev` và `next` để nối thẳng hai node lân cận rồi `delete`, xử lý đủ 4 trường hợp biên (đầu, cuối, giữa, danh sách 1 phần tử) trong `O(1)`. Class có Destructor gọi `clear()` chống rò rỉ bộ nhớ và khóa copy (`= delete`) để tránh lỗi double-free con trỏ.
- **Ghép Composition trong `core/ds/CancellableQueue.hpp`:**
  - `list_` (`DoublyLinkedList<Entry>`) giữ thứ tự FIFO. Struct `Entry` lưu cả `K id` và `V value` để khi `dequeue()` lấy node đầu vẫn biết khóa `id` mà xóa khỏi bảng băm.
  - `index_` (`HashTable<K, Node*>`) ánh xạ `applyid` sang địa chỉ `Node*` trên `list_`.
  - Khi `cancelById(id)`: gọi `index_.find(id)` (trả về `Node**` vì `HashTable<K, V>::find` trả về `V*`). Nếu khác `nullptr`, phải lưu `Node* target = *nodePtr;` trước rồi mới gọi `index_.remove(id);` và `list_.removeNode(target);` để tránh đọc vào vùng nhớ đã bị `HashTable` giải phóng (dangling pointer).
  - Trong `enqueue()`, kiểm tra `index_.contains(id)` để chặn chèn trùng ID, tránh ghi đè con trỏ làm node cũ trong `list_` bị mồ côi và gây lệch kích thước hai CTDL (`list_.size() == index_.size()`).
- **Đánh đổi:** Tốn thêm bộ nhớ cho 2 con trỏ `prev`/`next` trên mỗi node và 1 entry trong `HashTable` để đổi lấy thời gian `O(1)` cho cả ba thao tác.
- **Kết nối Tầng Service & API:**
  - `core/service/OrderDispatchService.hpp`: nhận đơn hợp lệ, hủy đơn (copy lưu vết sang `processedOrders_` với trạng thái `cancelled` trước khi xóa khỏi queue) và `dispatchNextOrder()` kiểm tra đủ tồn kho toàn bộ mặt hàng trong đơn trước rồi mới trừ kho qua callback nối với `FefoDispatcher` của Huy (đảm bảo tính nguyên tử, tránh đơn nhiều món bị trừ dở dang).
  - `presentation/api/JsonSerializer.hpp`: đặt ở Tầng 1, thuần C++17 (không thư viện ngoài), chỉ đọc `const&` để chuyển các model (`Item`, `Batch`, `ApplyOrder`, `OutOrder`, `OrderAction`) và snapshot `CancellableQueue` (`listSize`, `mapSize`, `isConsistent`) sang JSON, có hàm `escape()` xử lý ký tự đặc biệt.

## Q4. Kiểm chứng
Toàn bộ code đã biên dịch bằng `g++ -std=c++17 -Wall -Wextra` không cảnh báo và pass 100% qua 4 bộ test tự động:
- `tests/ds/DoublyLinkedListTest.cpp`: kiểm tra xóa giữa, cuối, phần tử duy nhất và ngoại lệ khi rỗng.
- `tests/ds/CancellableQueueTest.cpp`: kiểm tra hủy đầu/giữa/cuối/rỗng/ID trùng/ID không tồn tại và Random Stress Test 1.000 thao tác với `initialBucketCap = 5` (ép `HashTable` rehash nhiều lần), đối chiếu từng bước với mảng tuyến tính baseline (thuần DSA, không dùng `std::vector`) và luôn assert `isConsistent()`.
- `tests/service/OrderDispatchServiceTest.cpp`: kiểm tra chặn đơn sai, hủy `O(1)` và kiểm chứng đơn nhiều món thiếu hàng không bị trừ dở dang.
- `tests/api/JsonSerializerTest.cpp`: kiểm tra `escape()` ký tự đặc biệt và serialize đầy đủ các model (bao gồm `Item` và `CancellableQueue`).
