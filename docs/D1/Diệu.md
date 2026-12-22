# BÀI ĐỌC - HIỂU ĐỀ BÀI CÁ NHÂN (D1)

**Đề tài:** Hệ thống Quản lý Kho hàng & Xử lý Đơn hàng Thương mại điện tử  
**Sinh viên:** Đặng Đình Diệu — **MSSV:** 25162013

## 1. Tóm tắt quy trình nghiệp vụ từ bài đọc
Một hệ thống kho hàng và xử lý đơn hàng TMĐT vận hành trên nền tảng gồm nhân sự kho (nhận hàng, lấy hàng, đóng gói, CSKH, kế toán), hạ tầng phân khu rõ ràng (nhập hàng, lưu trữ theo kệ, đóng gói, hàng hoàn), thiết bị hỗ trợ (kệ, máy quét mã vạch, máy in vận đơn) và dữ liệu gốc (sơ đồ kệ, nhà cung cấp, khách hàng). Quy trình nghiệp vụ gồm 8 khâu khép kín:
1. **Khai báo hàng hóa:** Quản lý mặt hàng theo mã SKU/mã vạch, biến thể hoặc combo và gắn mã vị trí ô kệ để tra cứu nhanh.
2. **Nhập kho:** Lập phiếu nhập, kiểm đếm số lượng thực nhận, dán tem và đưa hàng lên đúng ô kệ.
3. **Lưu kho:** Theo dõi tồn kho theo vị trí hoặc lô, xuất hàng theo nguyên tắc FIFO/FEFO, cảnh báo khi tồn chạm ngưỡng tối thiểu, hỗ trợ kiểm kê và đồng bộ số lượng bán.
4. **Tiếp nhận đơn:** Gom đơn từ nhiều kênh, lọc đơn trùng/lỗi, cho phép xác nhận, hủy, gộp hoặc tách đơn và phân bổ về kho phù hợp.
5. **Lấy hàng & đóng gói:** Giữ sẵn tồn kho cho từng đơn, lập danh sách lấy hàng và đối chiếu sản phẩm khi đóng gói.
6. **Giao hàng:** Kết nối hãng vận chuyển để in vận đơn, theo dõi hành trình và đối soát COD.
7. **Hàng hoàn:** Kiểm tra ngoại quan để nhập lại kho khả dụng hoặc chuyển sang kho hàng lỗi.
8. **Báo cáo & kiểm soát:** Thống kê doanh thu, biến động tồn kho, hàng bán chạy/tồn lâu, phân quyền người dùng và lưu lịch sử thao tác.

## 2. Xác định phạm vi bài toán của đồ án
Từ kịch bản thực tế trên, đồ án tập trung vào **lõi lưu trữ bản ghi và ra quyết định vận hành** cần tốc độ phản hồi nhanh ở quy mô lớn (từ 10.000 đến 100.000 bản ghi), đồng thời **loại trừ ngoài phạm vi môn học** các yếu tố phần cứng (máy quét mã vạch, máy in tem), bài toán định tuyến/đường đi ngắn nhất giữa các kệ và các tích hợp bên thứ ba (API sàn Shopee/Lazada/TikTok, đơn vị vận chuyển GHN/J&T, thanh toán COD). Toàn bộ truy vấn nghiệp vụ chạy trực tiếp trong bộ nhớ (RAM) theo kiến trúc 3 tầng; tệp lưu trữ ngoài chỉ dùng để nạp lúc khởi động và ghi lại lúc kết thúc.

Các nghiệp vụ trọng tâm cần giải quyết:
- **Tra cứu chính xác quy mô lớn (từ Bước 1 & 3):** Tìm nhanh thông tin vật tư, lô hàng hoặc đơn xuất theo mã định danh.
- **Ưu tiên hạn dùng & lọc theo khoảng (từ Bước 3 & 8):** Tự động ưu tiên xuất các lô có hạn sử dụng sớm nhất (FEFO), lọc danh sách lô sắp hết hạn trong một khoảng ngày `[fromDate, toDate]` theo thứ tự hạn dùng tăng dần, và phát hiện các vật tư có tồn kho dưới ngưỡng cảnh báo.
- **Điều phối đơn có xung đột yêu cầu (từ Bước 4 & 5):** Duyệt đơn yêu cầu xuất kho theo thứ tự gửi trước – xử lý trước (FIFO), đồng thời cho phép hủy tức thời một đơn bất kỳ đang chờ theo mã đơn.
- **Nghiệp vụ mở rộng (từ Bước 1 & 2):** Cho phép nhân viên hoàn tác (Undo) thao tác thêm hoặc xóa lô vừa thực hiện khi đang soạn phiếu nhập kho tạm; hỗ trợ gợi ý nhanh danh sách vật tư khi gõ các ký tự đầu của tên hàng hóa.

## 3. Mô hình hóa bài toán (Đầu vào, Đầu ra, Ràng buộc & Trường hợp biên)
- **Đầu vào (Input):**
  - Danh mục vật tư (`itemid`, tên vật tư, phân loại, đơn vị tính, đơn giá, tổng tồn kho `totalcount`, ngưỡng cảnh báo `remindthreshold`).
  - Các lô hàng nhập kho (`batchid`, `itemid`, vị trí kệ `slot`, hạn sử dụng dạng số nguyên `YYYYMMDD`, số lượng nhập ban đầu `initialcount`, số lượng còn khả dụng `allowcount`).
  - Các đơn yêu cầu xuất kho (`applyid`, người/bộ phận yêu cầu, trạng thái, ngày tạo, danh sách cặp `itemid` và số lượng yêu cầu) cùng tham số truy vấn (mã tra cứu, tiền tố tên, khoảng ngày `[fromDate, toDate]`, ngày hiện tại `today`).
- **Đầu ra (Output):**
  - Bản ghi vật tư/lô khớp mã; danh sách gợi ý vật tư theo tiền tố tên; danh sách các lô sắp hết hạn trong khoảng `[fromDate, toDate]` sắp tăng dần theo hạn dùng; danh sách cảnh báo vật tư tồn dưới ngưỡng; phiếu xuất kho ghi rõ từng lô đã phân bổ và trạng thái tồn kho được cập nhật đồng bộ.
- **Ràng buộc nghiệp vụ (Constraints):**
  - Các mã `itemid`, `batchid`, `applyid` là duy nhất và dương; `0 <= allowcount <= initialcount`.
  - Bất biến đồng bộ: tổng tồn `totalcount` của mỗi vật tư luôn bằng tổng `allowcount` của tất cả các lô thuộc vật tư đó.
  - Tính nguyên tử khi xuất đơn nhiều mặt hàng: chỉ xuất khi toàn bộ mặt hàng trong đơn đều đủ tồn chưa quá hạn; nếu thiếu dù chỉ một mặt hàng thì từ chối trọn đơn, không trừ kho dở dang.
- **Trường hợp biên (Edge Cases) cần xử lý ngay từ khâu thiết kế:**
  - Nhiều lô hàng có **cùng ngày hết hạn** (`expirydate` giống nhau nhưng `batchid` khác nhau) không được ghi đè mất dữ liệu khi lưu hoặc lọc khoảng.
  - Lô đã xuất hết (`allowcount == 0`) hoặc đã quá hạn (`expirydate < today`) phải được bỏ qua khi xuất FEFO và có thể lọc ẩn khi cảnh báo.
  - Kho rỗng, truy vấn mã không tồn tại, khoảng ngày ngược (`fromDate > toDate`), tiền tố rỗng hoặc không khớp tên nào, hoàn tác (Undo) khi chưa có thao tác nào, hoặc hủy một mã đơn không tồn tại / đã xử lý xong.
