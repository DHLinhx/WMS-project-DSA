# BÀI ĐỌC - HIỂU CÁ NHÂN (D1)

**Chủ đề:** Hệ thống Quản lý Kho hàng & Xử lý Đơn hàng  
**Sinh viên:** Nguyễn Sinh Dương — **MSSV:** 25162019

## 1. Tổng quan & Mục tiêu
Hệ thống kết hợp quản lý vận hành kho và xử lý đơn hàng nhằm số hóa quy trình từ nhập kho theo lô, lưu trữ, kiểm soát tồn kho – hạn sử dụng đến tiếp nhận, duyệt và hủy đơn xuất kho.

**Mục tiêu:** Đồng bộ tồn kho thời gian thực (tránh xuất vượt tồn), tăng tốc độ tra cứu – xuất đơn và duy trì hiệu năng ổn định khi dữ liệu tăng quy mô lớn (10.000 đến 100.000 bản ghi).

## 2. Các chức năng
- **Nhập & Lưu trữ:** Nhập kho theo lô hàng, quản lý giỏ phiếu nhập tạm hỗ trợ hoàn tác (Undo), và lưu/nạp dữ liệu qua file CSV lúc khởi động và kết thúc (không truy vấn trực tiếp trên file).
- **Quản lý tồn kho:** Tra cứu nhanh vật tư theo mã (`itemid`), tìm gợi ý theo tiền tố tên vật tư, cảnh báo tồn dưới ngưỡng tối thiểu, quản lý lô hàng theo nguyên tắc FEFO và lọc lô sắp hết hạn theo khoảng ngày `[fromDate, toDate]`.
- **Điều phối đơn hàng:** Tiếp nhận và duyệt đơn yêu cầu xuất kho theo thứ tự đến trước – xử lý trước (FIFO), đồng thời cho phép hủy nhanh một đơn bất kỳ theo mã đơn (`applyid`).
- **Xuất kho & Đóng gói:** Tự động trích chọn các lô có hạn sử dụng sớm nhất (FEFO) để lập phiếu xuất kho, trừ số lượng khả dụng theo từng lô và cập nhật đồng bộ tồn kho.
- **Hiển thị & Kiểm chứng:** Giao diện Web thao tác kho, minh họa trực quan cấu trúc dữ liệu và đo hiệu năng đối chứng ở mốc 10.000 và 100.000 bản ghi.

## 3. Các giải pháp & thuật toán trọng tâm (Chương 1–16)
- **Giải pháp tra cứu & tìm kiếm nhanh (Chương 8, 12, 15):** Dùng bảng băm (*Hash Table*) tra cứu chính xác vật tư theo mã trong $O(1)$ trung bình, tìm kiếm nhị phân (*Binary Search*) $O(\log n)$ trên danh sách đã sắp xếp và cây tiền tố (*Trie*) gợi ý tên vật tư trong $O(L)$.
- **Giải pháp ưu tiên hạn dùng, lọc khoảng & sắp xếp (Chương 12, 13, 14):** Dùng *Min-Heap* $O(\log n)$ điều phối xuất lô hết hạn sớm nhất (FEFO) và cảnh báo tồn thấp, dùng cây tìm kiếm nhị phân cân bằng (*Balanced BST*) lọc lô sắp hết hạn theo khoảng `[fromDate, toDate]` trong $O(\log n + K)$, kết hợp *MergeSort/QuickSort* $O(n \log n)$ cho báo cáo và nạp hàng loạt.
- **Giải pháp hàng đợi có hủy, Undo & kiểm chứng hiệu năng (Chương 3, 6, 7, 16):** Kết hợp *Doubly Linked List + Hash Table* để vừa duyệt đơn FIFO vừa hủy theo mã trong $O(1)$; dùng *Stack* $O(1)$ cho hoàn tác (Undo) nhập kho; đánh giá độ phức tạp và đo benchmark 10k vs 100k đối chứng với quét tuyến tính $O(n)$.
