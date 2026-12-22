# BÀI ĐỌC - HIỂU CÁ NHÂN (D1)

**Chủ đề:** Hệ thống Kho hàng & Xử lý đơn hàng TMĐT  
**Sinh viên:** Trần Gia Huy — **MSSV:** 25162045

## 1. Hiểu cơ bản về hệ thống
Trong thương mại điện tử, khách đặt hàng trên nhiều kênh (website, Shopee, Lazada, TikTok Shop...) nhưng hàng hóa thực tế nằm ở kho. Hệ thống kho và xử lý đơn hàng đóng vai trò "cầu nối": nắm rõ kho đang có gì, tiếp nhận đơn từ các kênh, rồi điều phối để hàng được lấy, đóng gói và giao đến tay khách đúng hạn.

Mục tiêu chính là mọi con số tồn kho luôn chính xác và cập nhật tức thời, nhờ đó tránh bán vượt tồn, giao hàng nhanh và giảm chi phí nhân công, lưu kho, vận chuyển.

## 2. Luồng xử lý cơ bản
Một đơn hàng đi qua chuỗi bước: **nhập kho → cất hàng → nhận đơn → lấy hàng → đóng gói → giao vận → hoàn trả (nếu có)**. Mỗi bước đều làm thay đổi dữ liệu tồn kho, vì vậy hệ thống phải ghi nhận ngay để các bước sau và các sàn bán hàng luôn thấy số liệu đúng.

## 3. Các thành phần chính
- **Quản lý kho:** hàng được gắn mã SKU, mã vạch và vị trí (khu – kệ – ô). Với hàng có hạn dùng, hệ thống xuất theo FIFO (nhập trước xuất trước) hoặc FEFO (hết hạn trước xuất trước).
- **Quản lý tồn kho:** phân biệt tồn thực tế, tồn đã giữ chỗ cho đơn và tồn khả dụng (= thực tế – giữ chỗ). Chỉ tồn khả dụng mới được đẩy lên sàn; có cảnh báo khi xuống dưới mức tối thiểu.
- **Quản lý đơn hàng:** gom đơn về một nơi, lọc đơn trùng hoặc lỗi, chọn kho xuất hàng phù hợp, rồi theo dõi trạng thái từ "mới" đến "đã giao" hoặc "hoàn".
- **Lấy hàng & đóng gói:** tạo danh sách lấy hàng, quét mã vạch để đối chiếu, sau đó kết nối đơn vị vận chuyển để lấy mã vận đơn.

## 4. Những bài toán thuật toán thường gặp
- **Tối ưu lấy hàng:** gom nhiều đơn gần vị trí nhau vào một lượt và tìm đường đi ngắn nhất giữa các kệ, giúp nhân viên đi bộ ít hơn.
- **Phân bổ đơn:** chọn kho còn đủ hàng, gần khách hoặc có phí ship thấp nhất; nếu cần thì tách đơn giữa nhiều kho.
- **Dự báo nhập hàng:** dựa trên lịch sử bán để ước lượng nhu cầu, từ đó tính thời điểm và số lượng nên nhập.
