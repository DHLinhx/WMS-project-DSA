# BÀI ĐỌC - HIỂU CÁ NHÂN (D1)

**Chủ đề:** Hệ thống Quản lý Kho hàng & Xử lý Đơn hàng  
**Sinh viên:** Nguyễn Sinh Dương — **MSSV:** 25162019

## 1. Tổng quan & Mục tiêu
Hệ thống kết hợp quản lý vận hành kho và xử lý đơn hàng nhằm số hóa quy trình từ nhập kho theo lô, lưu trữ, kiểm soát tồn kho – hạn sử dụng đến tiếp nhận, duyệt và hủy đơn xuất kho.

**Mục tiêu:** Đồng bộ tồn kho thời gian thực (tránh xuất vượt tồn), tăng tốc độ tra cứu – xuất đơn và duy trì hiệu năng ổn định khi dữ liệu tăng quy mô lớn (từ 10.000 lên 100.000 bản ghi).

## 2. Các chức năng nghiệp vụ
- **Nhập & Lưu trữ:** Nhập kho theo lô hàng, quản lý giỏ phiếu nhập tạm cho phép hoàn tác thao tác vừa thực hiện khi nhập nhầm, và nạp/lưu toàn bộ dữ liệu qua tệp phẳng CSV lúc khởi động và kết thúc (không truy vấn trực tiếp trên tệp).
- **Quản lý tồn kho:** Tra cứu chính xác thông tin vật tư theo mã (`itemid`), tìm gợi ý vật tư theo phần đầu tên gọi, cảnh báo các vật tư có tồn dưới ngưỡng tối thiểu, và lọc danh sách lô sắp hết hạn trong khoảng ngày `[fromDate, toDate]`.
- **Điều phối & Xuất đơn:** Tiếp nhận và duyệt đơn yêu cầu xuất kho theo thứ tự gửi trước – xử lý trước, đồng thời cho phép hủy tức thời một đơn bất kỳ đang chờ theo mã đơn (`applyid`). Khi xuất kho phải tự động ưu tiên trừ các lô có hạn sử dụng sớm nhất trước (FEFO) và cập nhật đồng bộ tổng tồn.
- **Kiểm chứng & Hiển thị:** Đo thực nghiệm hiệu năng ở hai mốc quy mô chênh nhau tối thiểu 10 lần (10.000 vs 100.000 bản ghi) và cung cấp giao diện thao tác trực quan.

## 3. Mô hình hóa bài toán (Đầu vào, Đầu ra, Ràng buộc & Trường hợp biên)
- **Đầu vào (Input):**
  - Danh mục vật tư (`itemid`, tên, phân loại, đơn vị, đơn giá, tổng tồn `totalcount`, ngưỡng cảnh báo `remindthreshold`).
  - Danh sách lô hàng (`batchid`, `itemid`, vị trí kệ, hạn dùng `YYYYMMDD`, số lượng ban đầu, số lượng khả dụng `allowcount`).
  - Các đơn yêu cầu xuất kho (`applyid`, khoa yêu cầu, trạng thái, ngày tạo, danh sách cặp `itemid : requestedcount`).
- **Đầu ra (Output):** Bản ghi vật tư khớp mã, danh sách gợi ý theo phần đầu tên, danh sách lô nằm trong khoảng hạn dùng `[fromDate, toDate]`, danh sách cảnh báo tồn thấp, phiếu xuất ghi nhận chi tiết từng lô đã phân bổ và trạng thái kho cập nhật nhất quán.
- **Ràng buộc & Trường hợp biên (Constraints & Edge Cases):**
  - Mã vật tư, mã lô và mã đơn là duy nhất; luôn bảo toàn bất biến `tổng tồn vật tư == tổng số lượng khả dụng của các lô thuộc vật tư đó`.
  - Đơn gồm nhiều mặt hàng chỉ được xuất khi **tất cả** mặt hàng đều đủ tồn (nếu thiếu dù chỉ một món thì từ chối trọn đơn, không trừ dở dang).
  - Bỏ qua lô đã cạn (`allowcount == 0`); khi nhiều lô có cùng ngày hết hạn thì ưu tiên lô có mã nhỏ hơn để kết quả xác định.
  - Xử lý an toàn các trường hợp biên: kho rỗng, mã không tồn tại, khoảng ngày ngược (`fromDate > toDate`), hủy đơn không tồn tại hoặc hoàn tác khi chưa có thao tác nào.
