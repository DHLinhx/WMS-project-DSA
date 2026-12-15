# D1 – Đọc hiểu đề bài (Cá nhân) – Huy

**Họ tên:** Trần Gia Huy  
**Đề tài nhóm:** Hệ thống Quản lý Kho & Xử lý Đơn hàng (`wms-dsa-project`) – C++

## 1. Hiểu bài toán chung
Hệ thống quản lý kho gồm nhiều vật tư (`Item`), mỗi vật tư có nhiều lô hàng (`Batch`) với hạn sử dụng (`expirydate`) và số lượng khả dụng (`allowcount`) riêng. Khi có đơn xuất kho, hệ thống cần tra cứu nhanh theo mã, xuất ưu tiên các lô hết hạn sớm nhất (FEFO), lọc cảnh báo lô sắp hết hạn trong khoảng ngày, hỗ trợ hủy đơn và đảm bảo chạy tốt khi dữ liệu tăng từ 10.000 lên 100.000 bản ghi.

## 2. Phần việc em phụ trách – MC2 (Ưu tiên) & Sắp xếp
- **Yêu cầu nghiệp vụ:** Khi xuất hàng phải luôn lấy từ lô có hạn sử dụng sớm nhất trước (FEFO) để tránh hàng quá hạn; đồng thời hỗ trợ tìm nhanh các vật tư có tổng tồn kho thấp nhất (`totalCount`) để cảnh báo nhập thêm.
- **Hướng giải quyết:**
  - Tự cài `MinHeap` bằng mảng động (không dùng `std::priority_queue`), hỗ trợ truyền comparator để dùng chung cho 2 tiêu chí (`expirydate` và `totalCount`), đảm bảo `peek()` O(1), `push()`/`pop()` O(log n).
  - Cài `FefoDispatcher` lặp `peek`/`pop` trên `MinHeap` để trừ `allowcount` từng lô theo đúng thứ tự hết hạn.
  - Tự cài `MergeSort` / `QuickSort` (Tuần 2) cho báo cáo sắp xếp và chuẩn bị dữ liệu bulk load.
- **Trường hợp biên cần xử lý:** heap rỗng, heap có 1 phần tử, nhiều lô trùng ngày hết hạn (phá hòa theo `batchid`), số lượng yêu cầu ≤ 0, không đủ tồn kho (rollback, không trừ dở dang), lô có `allowcount = 0` hoặc đã quá hạn.
- **Đề xuất thống nhất với nhóm:** Khi xuất vượt tổng tồn hợp lệ thì từ chối cả đơn (all-or-nothing) thay vì xuất một phần để dữ liệu nhất quán và dễ kiểm thử.
