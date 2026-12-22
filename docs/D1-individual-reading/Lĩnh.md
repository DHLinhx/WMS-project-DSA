# D1

# **D1 — Bài đọc-hiểu đề bài cá nhân ( Đặng Hoàng Lĩnh - 25162073)**

## **1. Hiểu của bản thân về yêu cầu đề bài**

- Dữ liệu chỉ được đọc từ file lúc khởi động và lưu lại lúc tắt; mọi thao tác chính đều phải tự xử lý trong bộ nhớ chứ không nhờ SQL hay đọc/quét file trực tiếp.
- Mọi lựa chọn giải pháp sau này đều phải có lý do rõ ràng, so sánh phương án và kiểm chứng bằng thử nghiệm trên tập dữ liệu lớn (chênh lệch ít nhất 10 lần quy mô) để thấy rõ sự khác biệt về tốc độ.
- Toàn bộ quá trình làm việc phải có kiểm thử tự động, ghi lại lỗi thực tế gặp phải, review chéo trong nhóm và trung thực khi sử dụng công cụ AI.

## **2. Các nghiệp vụ chính trong bài**

1. **Quản lý danh mục vật tư:** Lưu thông tin từng loại thuốc/vật tư (mã, tên, nhóm hàng, đơn vị tính, giá, tổng tồn kho, ngưỡng cảnh báo sắp hết hàng) và cho phép thêm mới, chỉnh sửa, tra cứu nhanh.
2. **Nhập kho theo từng lô hàng:** Mỗi lần nhập sẽ tạo một lô mới gắn với vị trí kệ, số lượng nhập và **hạn sử dụng**; nếu thủ kho nhập nhầm số lượng hoặc hạn dùng trong lúc lập phiếu thì cần có thao tác **hoàn tác (Undo)** để sửa lại ngay.
3. **Theo dõi cảnh báo kho:** danh sách các lô **sắp hết hạn**và danh sách các mặt hàng **tồn kho thấp**.
4. **Tiếp nhận & xử lý đơn xuất kho:**  gửi đơn yêu cầu vật tư (có thể gồm nhiều mặt hàng trong một đơn); các đơn được xếp chờ duyệt lần lượt theo thứ tự gửi đến;