# BÀI ĐỌC - HIỂU ĐỀ BÀI CÁ NHÂN (D1)

**Đề tài:** Hệ thống Quản lý Kho hàng & Xử lý Đơn hàng Thương mại điện tử  
**Sinh viên:** Hạo — **MSSV:** 25162030

## 1. Tóm tắt quy trình nghiệp vụ từ bài đọc
Một hệ thống quản lý kho hàng và xử lý đơn hàng TMĐT vận hành dựa trên các bộ phận nhân sự (nhập kho, soạn hàng, đóng gói, CSKH, kế toán), sơ đồ phân khu kho rõ ràng (khu nhận hàng, khu lưu trữ theo kệ, khu đóng gói, khu hàng hoàn) cùng dữ liệu nền về hàng hóa, vị trí kệ và nhà cung cấp. Chu trình nghiệp vụ diễn ra liên tục theo các bước:
1. **Khai báo vật tư & vị trí:** Quản lý sản phẩm theo mã định danh, phân loại, đơn vị tính và gắn ô kệ để dễ tìm.
2. **Nhập kho theo lô:** Kiểm đếm thực tế, ghi nhận lô mới kèm hạn sử dụng và xếp lên đúng vị trí kệ.
3. **Quản lý lưu kho:** Theo dõi tồn theo từng lô, ưu tiên xuất hàng cận hạn trước (FEFO), kiểm kê và cảnh báo khi tồn xuống dưới ngưỡng tối thiểu.
4. **Tiếp nhận & duyệt đơn:** Nhận đơn từ các kênh, kiểm tra hợp lệ, xếp hàng chờ duyệt theo thứ tự hoặc hủy đơn theo yêu cầu của người tạo.
5. **Xuất kho, đóng gói & giao nhận:** Phân bổ tồn kho theo lô cho từng đơn, giao cho đơn vị vận chuyển và xử lý hàng hoàn nếu khách trả lại.
6. **Báo cáo & kiểm soát:** Tổng hợp biến động nhập xuất, hàng tồn lâu/cận hạn và lưu lịch sử thao tác để đối soát.

## 2. Xác định phạm vi bài toán DSA của đồ án
Nhóm giữ lại phần dữ liệu cốt lõi và các thao tác truy vấn cần tốc độ cao ở quy mô 10.000 – 100.000 bản ghi, chạy hoàn toàn trên RAM theo kiến trúc 3 tầng (file CSV chỉ đọc khi khởi động và ghi lại khi tắt). Các thiết bị phần cứng (máy quét, máy in) và kết nối bên ngoài (API sàn TMĐT, hãng vận chuyển, thu hộ COD) được lược bỏ ngoài phạm vi môn học.

Các bài toán kỹ thuật chính nhóm cần giải quyết gồm:
- **Tra cứu & gợi ý:** Tra cứu chính xác hàng hóa/lô theo mã, đồng thời gợi ý nhanh tên vật tư theo tiền tố gõ vào.
- **Ưu tiên hạn dùng & lọc khoảng:** Xuất lô hết hạn sớm nhất (FEFO), cảnh báo vật tư dưới ngưỡng tồn và lọc danh sách lô sắp hết hạn trong khoảng `[fromDate, toDate]`.
- **Xử lý đơn & hoàn tác:** Duyệt đơn theo thứ tự vào trước ra trước (FIFO) nhưng vẫn cho phép hủy tức thời một đơn bất kỳ theo mã; hỗ trợ hoàn tác (Undo) thao tác khi lập phiếu nhập.

## 3. Định hướng giải pháp CTDL & Giải thuật (Chương 1–16)
- **Tra cứu & tiền tố:** Dùng *Hash Table* (`O(1)` trung bình) để tìm theo mã và *Trie* (`O(L + K)`) cho gợi ý tiền tố tên.
- **FEFO, khoảng hạn dùng & sắp xếp:** Dùng *Min-Heap* (`O(log N)`) cho xuất FEFO và cảnh báo tồn thấp; dùng *Balanced BST* với khóa ghép `(expirydate, batchid)` (`O(log N + K)`) để lọc khoảng ngày mà không bị trùng khi nhiều lô cùng hạn; dùng *MergeSort/QuickSort* (`O(N log N)`) cho báo cáo.
- **Hàng đợi có hủy & Undo:** Kết hợp *Doubly Linked List + Hash Table* (Composition) để vừa giữ FIFO vừa hủy theo mã trong `O(1)` trung bình; dùng *Stack* (`O(1)`) cho thao tác hoàn tác.
- **Kiểm chứng thực nghiệm:** Đo thời gian chạy ở 2 mốc 10.000 và 100.000 bản ghi để đối chiếu với quét tuyến tính `O(N)`.
