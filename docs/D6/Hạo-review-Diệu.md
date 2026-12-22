# Peer Review (D6): Hạo review Diệu

- **Người review:** Hạo (MSSV: 25162030, GitHub: `gH-btc`)
- **Người được review:** Đặng Đình Diệu (`dinhdieu07`)
- **File đã xem:** `core/ds/ExpiryIndex.hpp`, `tests/ds/ExpiryIndexTest.cpp`

## 1. Điểm làm tốt
- Dùng khóa ghép `std::pair<int, int>{expirydate, batchid}` trong `std::map` (dòng 14–17) giải quyết đúng vấn đề nhiều lô bị trùng ngày hết hạn (như `b1` và `b3` cùng `20261220`) mà không bị ghi đè mất dữ liệu.
- Hàm `queryRange(fromDate, toDate, onlyAvailable)` (dòng 53–71) dùng `lower_bound` với `INT_MIN` và `upper_bound` với `INT_MAX` đạt đúng `O(log N + K)`, có kiểm tra sớm `fromDate > toDate` và `tree_.empty()`.
- File `ExpiryIndexTest.cpp` viết gọn, kiểm tra đủ các trường hợp: trùng ngày hết hạn, lọc `onlyAvailable`, khoảng ngày ngược và xóa ID không tồn tại.

## 2. Góp ý cần lưu ý khi ghép hệ thống
1. **Kiểm tra số âm ở `updateAllowCount` (dòng 34–41):** Hiện hàm chưa chặn `newAllowCount < 0`. Diệu nên thêm `if (newAllowCount < 0) return false;` để tránh ghi nhận tồn kho âm nếu tầng gọi truyền nhầm.
2. **Đồng bộ tồn kho khi tích hợp `WarehouseEngine` (dòng 17):** `tree_` trong `ExpiryIndex` đang lưu bản sao `Batch` theo giá trị (`std::map<ExpiryKey, Batch>`), trong khi `FefoDispatcher` của Huy lại trừ `allowcount` trực tiếp qua con trỏ `Batch*`. Lúc ghép chung, sau khi xuất kho xong thì `WarehouseEngine` phải nhớ gọi thêm `ExpiryIndex::updateAllowCount(...)`, nếu không số lượng hiển thị lúc lọc khoảng sẽ bị lệch so với tồn thực tế.
3. **Ghi đè trong `insert()` (dòng 23–26):** Lệnh `tree_[key] = batch;` sẽ âm thầm ghi đè nếu chèn trùng `(expirydate, batchid)`. Nếu cần phát hiện lỗi trùng mã lô thì có thể cân nhắc dùng `try_emplace` và trả về `bool`.

## 3. Kết luận
Code sạch, dễ đọc, đáp ứng đúng yêu cầu MC2 (lọc lô theo khoảng hạn dùng). Mình đồng ý **Approve**, chỉ cần Lĩnh và Diệu lưu ý điểm đồng bộ `allowcount` khi ghép vào `WarehouseEngine`.
