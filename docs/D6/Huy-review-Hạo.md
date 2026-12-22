# Peer Review (D6): Huy review Hạo

- **Người review:** Trần Gia Huy (MSSV: 25162045, GitHub: `artissonthemic`)
- **Người được review:** Hạo (`gH-btc`)
- **File đã xem:** `core/ds/DoublyLinkedList.hpp`, `core/ds/CancellableQueue.hpp`, `core/service/OrderDispatchService.hpp`, `presentation/api/JsonSerializer.hpp`, `tests/service/OrderDispatchServiceTest.cpp`

## 1. Điểm làm tốt
- **`DoublyLinkedList::removeNode(Node*)` (dòng 55–74):** Xử lý đúng cả 4 trường hợp xóa đầu, giữa, cuối và danh sách 1 phần tử trong `O(1)`; đã xóa copy constructor và `operator=` (dòng 30–31) để tránh lỗi double-free.
- **`CancellableQueue` (dòng 30–57):** Ghép `DoublyLinkedList` với `HashTable<K, Node*>` đạt đúng `O(1)` cho cả `enqueue`, `dequeue` và `cancelById`; có thêm `isConsistent()` (dòng 87) kiểm tra đồng bộ kích thước `listSize() == mapSize()`.
- **`OrderDispatchService::dispatchNextOrder` (dòng 69–78):** Kiểm tra `canFulfill` cho toàn bộ mặt hàng trước khi gọi `allocateItem`, đảm bảo nguyên tử (atomic) — đơn có nhiều vật tư mà 1 vật tư thiếu tồn thì bị `rejected` và không trừ dở dang.
- **`JsonSerializer`:** Escape ký tự đặc biệt chuẩn và hỗ trợ trực tiếp `DoublyLinkedList`, `CancellableQueue` không phụ thuộc `std::vector`.

## 2. Góp ý cần lưu ý
1. **Trùng `itemid` trong cùng 1 `ApplyOrder` (`OrderDispatchService.hpp`, dòng 69–78):** Nếu 1 đơn có 2 dòng cùng `itemid` (ví dụ mỗi dòng xin 8, kho còn 10), vòng lặp `canFulfill` kiểm tra từng dòng riêng lẻ đều trả `true`, nhưng đến vòng `allocateItem` dòng 2 sẽ thiếu hàng. Nên cộng dồn `requestedcount` theo `itemid` hoặc chặn trùng `itemid` ngay trong `submitOrder()`.
2. **Trùng `applyid` với đơn đã xử lý (`OrderDispatchService.hpp`, dòng 27–40):** `submitOrder()` hiện chỉ kiểm tra trùng `applyid` trong `pendingQueue_`, chưa chặn việc gửi lại mã đơn đã nằm trong `processedOrders_` (đã duyệt hoặc đã hủy).

## 3. Kết luận
Code sạch, đúng kiến trúc Composition `O(1)` theo Mục 5.4 và test chạy rõ ràng. Mình đồng ý **Approve**, chỉ cần lưu ý 2 trường hợp biên ở `OrderDispatchService` khi nhận dữ liệu từ API.
