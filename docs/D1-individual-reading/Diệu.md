# BÀI ĐỌC - HIỂU ĐỀ BÀI CÁ NHÂN (D1)

**Đề tài:** Hệ thống Quản lý Kho hàng & Xử lý Đơn hàng Thương mại điện tử  
**Sinh viên:** [Đặng Đình Diệu] — **MSSV:** [25162013]

## 1. Tóm tắt quy trình nghiệp vụ từ bài đọc
Một hệ thống kho hàng và xử lý đơn hàng TMĐT vận hành dựa trên nền móng gồm đội ngũ nhân sự (nhận hàng, lấy hàng, đóng gói, CSKH, kế toán), hạ tầng kho chia khu rõ ràng (nhập, lưu trữ, đóng gói, hàng hoàn), trang thiết bị (kệ, máy quét mã vạch, máy in vận đơn) và dữ liệu nền (sơ đồ kệ, nhà cung cấp, khách hàng). Quy trình vận hành gồm 8 khâu khép kín:
1. **Khai báo hàng hóa:** Quản lý sản phẩm theo mã SKU/mã vạch, biến thể/combo và gắn mã vị trí từng ô kệ để tra cứu nhanh.
2. **Nhập kho:** Lập phiếu nhập, đối chiếu số lượng thực nhận, dán tem và đưa hàng lên đúng ô kệ.
3. **Lưu kho:** Theo dõi tồn theo vị trí/lô, xuất theo nguyên tắc FIFO/FEFO, cảnh báo tồn chạm ngưỡng tối thiểu, kiểm kê và đồng bộ số lượng bán.
4. **Tiếp nhận đơn:** Gom đơn từ nhiều kênh, lọc trùng/lỗi, hỗ trợ xác nhận, hủy, gộp/tách và phân bổ về kho phù hợp.
5. **Lấy hàng & đóng gói:** Giữ sẵn tồn kho theo đơn, gom danh sách lấy hàng tối ưu lộ trình và quét mã đối chiếu khi đóng gói.
6. **Giao hàng:** Kết nối hãng vận chuyển in vận đơn, theo dõi hành trình và đối soát COD.
7. **Hàng hoàn:** Kiểm tra ngoại quan để phân loại nhập lại kho khả dụng hoặc chuyển sang kho hàng lỗi.
8. **Báo cáo & kiểm soát:** Thống kê doanh thu, biến động tồn kho, hàng bán chạy/tồn lâu, phân quyền người dùng và lưu lịch sử thao tác.

## 2. Xác định phạm vi bài toán DSA của đồ án
Từ bài toán thực tế trên, nhóm giữ nguyên lõi dữ liệu và nghiệp vụ cốt lõi cần tốc độ cao ở quy mô lớn (10.000 – 100.000 bản ghi), đồng thời **trừu tượng hóa ngoài phạm vi môn học** các yếu tố phần cứng (máy quét, máy in) và tích hợp bên thứ ba (API sàn Shopee/Lazada/TikTok, đơn vị vận chuyển GHN/J&T, thanh toán COD). Toàn bộ truy vấn chạy trên RAM theo kiến trúc 3 tầng; file CSV chỉ dùng nạp lúc khởi động và lưu lúc kết thúc.

Các bài toán cốt lõi nhóm tập trung giải quyết:
- **Từ Bước 1 & 2 (Khai báo & Nhập kho):** Tra cứu chính xác hàng hóa/lô theo mã định danh; gợi ý tìm kiếm nhanh theo tiền tố tên vật tư; hỗ trợ hoàn tác (Undo) thao tác thêm/xóa lô khi nhân viên lập phiếu nhập tạm.
- **Từ Bước 3 & 8 (Lưu kho & Kiểm soát):** Quản lý tồn theo lô, xuất hàng ưu tiên lô hết hạn sớm nhất (FEFO), lọc nhanh danh sách lô sắp hết hạn trong khoảng `[fromDate, toDate]` và cảnh báo vật tư tồn dưới ngưỡng.
- **Từ Bước 4 & 5 (Tiếp nhận & Xuất đơn):** Duyệt đơn xuất theo thứ tự đến trước – xử lý trước (FIFO), đồng thời hủy nhanh một đơn bất kỳ theo mã đơn; xuất kho tự động trừ tồn trên từng lô theo FEFO.

## 3. Nhận định ban đầu về giải pháp CTDL & Giải thuật (Chương 1–16)
- **Tra cứu & gợi ý tên:** Dùng *Hash Table* cho tra cứu theo mã `O(1)` trung bình và *Trie* cho gợi ý theo tiền tố tên `O(L + K)`.
- **Ưu tiên FEFO, lọc khoảng hạn dùng & sắp xếp:** Dùng *Min-Heap* `O(log N)` cho xuất FEFO và cảnh báo tồn thấp; dùng *Balanced BST* với khóa ghép `(expirydate, batchid)` để lọc khoảng hạn sử dụng `[fromDate, toDate]` trong `O(log N + K)` (tránh mất dữ liệu khi nhiều lô trùng ngày); kết hợp *MergeSort/QuickSort* `O(N log N)` cho báo cáo.
- **Hàng đợi có hủy & Hoàn tác:** Kết hợp *Doubly Linked List + Hash Table* để vừa duyệt FIFO vừa hủy đơn theo mã trong `O(1)`; dùng *Stack* `O(1)` để hoàn tác (Undo) khi lập phiếu nhập.
- **Kiểm chứng:** Đối chiếu thực nghiệm (Benchmark) ở mốc 10.000 và 100.000 bản ghi so với quét tuyến tính `O(N)`.