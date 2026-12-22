# D6

# D6 — Lĩnh review phần của Huy (Đặng Hoàng Lĩnh - 25162073)

- **Người review:** Lĩnh
- **Bạn được review:** Huy
- **Ngày:** 17/12/2026
- **Các file đã kiểm tra:** `core/ds/MinHeap.hpp`, `core/algorithm/Sorting.hpp`, `core/algorithm/FefoDispatcher.hpp` và 3 file test (`minheaptest.cpp`, `sortingtest.cpp`, `Mc1Mc2Test.cpp`).

## 1. Những điểm Huy làm tốt

- **Tự cài đúng yêu cầu, không dùng `std::vector`:** Cả `MinHeap` và kết quả xuất `FefoResult` đều tự quản lý mảng động, có đầy đủ hàm sao chép và hàm hủy giải phóng bộ nhớ nên dùng an toàn, không bị rò rỉ hay lỗi xóa trùng bộ nhớ.
- **Đúng nghiệp vụ kho y tế (FEFO):** Hàm xuất kho `FefoDispatcher::dispatch` luôn kiểm tra trước xem tổng tồn kho có đủ hay không rồi mới trừ (nếu không đủ thì từ chối), tự bỏ qua các lô đã quá hạn hoặc hết hàng.
- **Có kiểm thử đầy đủ:** viết test khá đầy đủ cho cả các trường hợp đặc biệt như heap rỗng, nhiều lô trùng ngày hết hạn, lô quá hạn.

## 2. Những lỗi nhỏ phát hiện & gợi ý sửa

1. **Thiếu kiểm tra đầu vào ở hàm `MinHeap::assign` (`MinHeap.hpp`, dòng 150–160):**
Nếu người gọi lỡ truyền vào mảng rỗng (`nullptr`) hoặc số lượng `n <= 0` thì hàm vẫn chạy tiếp, dễ làm lỗi truy cập bộ nhớ hoặc `size_` bị âm.
2. **Mảng cố định 16 phần tử trong `Mc1Mc2Test.cpp` (dòng 15–20):**
Struct tạm `AllocatedSlice` đang khai báo mảng cố định `data[16]`; nếu một đơn xuất lấy nhiều hơn 16 lô sẽ bị tràn mảng.

## 3. Kết luận

Code của Huy chạy đúng logic, bám sát yêu cầu MC2 và rất dễ ghép sử dụng. Chỉ cần sửa lỗi nhỏ ở trên là hoàn chỉnh.