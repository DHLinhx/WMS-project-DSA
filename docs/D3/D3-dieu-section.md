# D3 — Phần Thiết kế & Biện minh lựa chọn của DIỆU (Khung Chương 16)

> Phần tài liệu cá nhân để tổng hợp vào `docs/D3-design-and-justification.md`, tuân thủ đầy đủ khung lựa chọn Chương 16 (Mục 6.1), CLO7 (cấu trúc phân cấp & điều kiện suy giảm hiệu năng), Kiến trúc 3 tầng (Mục 7) và Rubric B.

---

## 1. Tuyên bố sở hữu & Đặc tả bài toán (Phân tích trước, chưa nêu tên CTDL)

- **Sinh viên sở hữu:** Đặng Đình Diệu — **MSSV:** 25162013 (GitHub: `dinhdieu07`)
- **Phạm vi phụ trách:**
  1. **MC2 (nhánh truy vấn khoảng):** Lọc danh sách các lô hàng sắp hết hạn trong khoảng ngày `[fromDate, toDate]` và tổng hợp cảnh báo (`ExpiryAlertService`).
  2. **Yêu cầu tự chọn 1 — Hoàn tác khi lập phiếu nhập kho (Undo):** Quản lý giỏ phiếu nhập tạm (thêm/xóa từng lô) và hoàn tác thao tác gần nhất theo thứ tự ngược lại, sau đó xác nhận nhập đồng bộ toàn kho (`InboundService`).
  3. **Yêu cầu tự chọn 2 — Gợi ý tìm kiếm vật tư theo tiền tố tên (Prefix Search):** Khi nhân viên nhập một chuỗi ký tự đầu của tên hàng hóa, trả về nhanh các mã vật tư có tên bắt đầu bằng chuỗi đó (không phân biệt chữ hoa/thường).
- **Đặc tả Access Pattern & Dominant Operation:**
  - **Nghiệp vụ 1 (Lọc lô theo khoảng hạn dùng):** Tập lô hàng biến động liên tục do nhập mới, xuất kho giảm `allowcount` và xóa lô. Thao tác chủ đạo là **truy vấn khoảng `[fromDate, toDate]`** trả kết quả theo thứ tự hạn dùng tăng dần, đồng thời phải giữ được **nhiều lô có cùng ngày hết hạn** (ví dụ trong `batches.csv`, lô `2001` và `2003` đều hết hạn ngày `20261220`).
  - **Nghiệp vụ 2 (Hoàn tác lập phiếu nhập):** Nhân viên liên tiếp thêm hoặc xóa lô trên giỏ phiếu nhập tạm; mỗi khi bấm Hoàn tác, hệ thống **chỉ cần lấy đúng thao tác vừa thực hiện gần nhất** để đảo ngược (xóa lô vừa thêm, hoặc khôi phục lô vừa xóa). Không bao giờ cần tìm hay sửa một thao tác ở giữa lịch sử.
  - **Nghiệp vụ 3 (Gợi ý theo tiền tố tên):** Người dùng gõ từng ký tự đầu (ví dụ `"Thuoc"`, `"Khau trang"`) trên danh mục 10.000–100.000 vật tư; thao tác chủ đạo là **truy vấn tất cả bản ghi khớp tiền tố `prefix`** theo thứ tự từ điển, xen kẽ với việc thêm vật tư mới hoặc sửa/xóa tên vật tư.

---

## 2. Quy trình quyết định Q1–Q4 theo Chương 16 (Mục 6.1)

### 2.1. MC2 (Khoảng): Chỉ mục hạn sử dụng (`core/ds/ExpiryIndex.hpp`)
- **Q1 — Có cần thứ tự không?**
  **Có — cần thứ tự toàn phần để truy vấn khoảng (range query)** `[fromDate, toDate]` và duyệt tăng dần theo ngày hết hạn. Chỉ tìm chính xác một ngày đơn lẻ hoặc chỉ lấy 1 phần tử nhỏ nhất (min) đều không đủ.
- **Q2 — Loại key là gì, workload ra sao?**
  Key là **khóa ghép số nguyên `(expirydate, batchid)`** (dạng `YYYYMMDD` kết hợp mã lô duy nhất) để xử lý triệt để trường hợp nhiều lô cùng ngày hết hạn. Workload là **động (dynamic)**: liên tục chèn lô mới khi nhập kho, cập nhật `allowcount` khi xuất FEFO, xóa lô khi hoàn tác/hủy, xen kẽ với truy vấn khoảng cảnh báo ở quy mô 20.000–200.000 lô.
- **Q3 — Có chấp nhận được worst-case không?**
  **Không chấp nhận** worst-case `O(N)` cho mỗi lần chèn/xóa/tìm biên khoảng. Đặc biệt trong kho thực tế, các lô nhập theo thời gian thường có `expirydate` gần như **tăng dần** — nếu dùng cây nhị phân tìm kiếm thường (không tự cân bằng), cây sẽ suy biến thành danh sách liên kết cao `O(N)` (**CLO7**). Do đó bắt buộc phải chọn cấu trúc tự cân bằng đảm bảo **`O(log N)` chặt ở mọi worst-case**.
- **Q4 — Các yếu tố phi tiệm cận là gì?**
  1. *Cho phép theo Mục 6.2:* Đề bài quy định Balanced BST không bắt buộc tự viết logic xoay AVL/Red-Black, nên dùng `std::map<std::pair<int, int>, Batch>` (cài đặt Red-Black Tree chuẩn) làm lõi bọc trong lớp `ExpiryIndex` vừa an toàn, không lỗi cân bằng, vừa gọn gàng.
  2. *Chi phí đầu ra `DynamicArray<Batch>`:* Trả kết quả bằng `DynamicArray<Batch>` tự cài thay cho `std::vector` để đồng bộ thuần DSA với toàn nhóm.
  3. *Bộ nhớ & đồng bộ:* Lưu bản sao `Batch` trong mỗi nút cây tốn thêm bộ nhớ nút (3 con trỏ + cờ màu), và đòi hỏi tầng service phải gọi `updateAllowCount(expirydate, batchid, newAllowCount)` sau khi xuất FEFO.

### 2.2. Yêu cầu tự chọn 1: Hoàn tác thao tác nhập kho (`core/ds/Stack.hpp`)
- **Q1 — Có cần thứ tự không?**
  Có, nhưng là **thứ tự LIFO (vào sau – ra trước)** theo lịch sử thao tác; tuyệt đối không cần sắp xếp theo khóa hay truy vấn khoảng.
- **Q2 — Loại key là gì, workload ra sao?**
  Không dùng key tra cứu; mỗi phần tử là một bản ghi thao tác `OrderAction { type, batch }`. Workload là chuỗi `push` (khi thêm/xóa lô vào giỏ tạm), `peek`/`pop` (khi bấm Hoàn tác) và `clear` (khi xác nhận chốt phiếu nhập).
- **Q3 — Có chấp nhận được worst-case không?**
  Muốn mọi thao tác `push`, `pop`, `peek`, `isEmpty` đạt **`O(1)` tuyệt đối ngay cả ở worst-case** (không có đột biến resize `O(N)`).
- **Q4 — Các yếu tố phi tiệm cận là gì?**
  Cài đặt bằng **danh sách liên kết đơn với con trỏ đỉnh `Node* top_`** cực kỳ ngắn gọn (~80 dòng), không cần dự đoán kích thước tối đa của giỏ nhập, khóa copy (`= delete`) và giải phóng bằng `~Stack()` tránh double-free/memory leak. Đây là 1 trong các cấu trúc tự cài đặt hoàn toàn từ đầu theo Mục 6.2 (không dùng `std::stack`).

### 2.3. Yêu cầu tự chọn 2: Tìm kiếm gợi ý tiền tố tên (`core/ds/Trie.hpp`)
- **Q1 — Có cần thứ tự không?**
  Có — cần **thứ tự theo từng ký tự tiền tố (prefix / lexicographical order)** để nhảy thẳng tới nhánh con khớp chuỗi tiền tố `prefix` có độ dài `L` mà không phụ thuộc tổng số vật tư `N`.
- **Q2 — Loại key là gì, workload ra sao?**
  Key là chuỗi tên vật tư `std::string` (gồm chữ hoa/thường, chữ số, khoảng trắng, thậm chí UTF-8 tiếng Việt; nhiều vật tư có thể trùng tên nhưng khác `itemid`). Workload gồm nạp toàn bộ danh mục lúc khởi động, thêm/sửa tên vật tư và truy vấn gợi ý liên tục theo từng phím gõ của người dùng.
- **Q3 — Có chấp nhận được worst-case không?**
  **Không chấp nhận** quét tuyến tính `O(N * L)` khi danh mục đạt 100.000 vật tư. Cần độ phức tạp tra cứu tiền tố chỉ phụ thuộc độ dài tiền tố `L` và số kết quả khớp `K` là **`O(L + K)`** (với bảng chữ cái hữu hạn), không suy giảm dù `N` tăng gấp 10 lần.
- **Q4 — Các yếu tố phi tiệm cận là gì?**
  1. *Tiết kiệm RAM thay vì mảng cố định 256 con trỏ:* Một mảng `Node* children[256]` tốn ~2 KB cho **mỗi nút** (ở 100.000 tên dài trung bình 20 ký tự sẽ phình tới hàng trăm MB). Vì vậy `Trie.hpp` tự cài dùng biểu diễn **Left-Child Right-Sibling** (`firstChild`, `nextSibling` sắp tăng dần theo `unsigned char ch`), giảm bộ nhớ mỗi nút xuống vài chục byte, hỗ trợ mọi ký tự chữ/số/khoảng trắng/UTF-8 không lo tràn chỉ số âm, và DFS tự động trả kết quả theo thứ tự từ điển.
  2. *Cắt tỉa nhánh rỗng (bottom-up pruning):* Khi `remove(key, itemId)`, các nút không còn `itemIds` và không còn con sẽ bị giải phóng ngược lên gốc để tránh phình bộ nhớ theo thời gian.

---

## 3. Bảng so sánh 7 tiêu chí chuẩn Chương 16 (Mục 6.1)

| Tiêu chí (Chương 16) | Mảng động chưa sắp | Mảng đã sắp xếp | `HashTable` | BST thường (không cân bằng) | **`Balanced BST` (`ExpiryIndex` — Chọn MC2 khoảng)** | **`Stack` tự cài (Chọn Undo)** | **`Trie` tự cài (Chọn Prefix)** |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| 1. `find-by-key` | `O(N)` | `O(log N)` | `O(1)` avg / `O(N)` worst | `O(log N)` avg / **`O(N)` worst** | **`O(log N)` worst** | Không hỗ trợ | **`O(L)`** theo độ dài chuỗi |
| 2. `find-by-position` | `O(1)` | `O(1)` | Không hỗ trợ | Không hỗ trợ | Không hỗ trợ (trừ khi augment) | Chỉ đỉnh `O(1)` | Không hỗ trợ |
| 3. Chi phí `insert` / `delete` | Cuối `O(1)` avg; giữa `O(N)` | **`O(N)`** (dịch mảng) | `O(1)` avg / `O(N)` rehash | `O(log N)` avg / **`O(N)` worst** | **`O(log N)` worst** | **`push`/`pop` `O(1)` worst** | **`O(L)`** (có pruning khi xóa) |
| 4. `ordered traversal` | `O(N log N)` (phải sort) | `O(N)` | **Không giữ thứ tự** | `O(N)` | **`O(N)`** (tăng dần theo hạn dùng) | Chỉ theo LIFO | **`O(tổng số nút)`** (thứ tự từ điển) |
| 5. `range / neighbour query` | `O(N)` | `O(log N + K)` | **Không hỗ trợ** | `O(log N + K)` avg / `O(N)` worst | **`O(log N + K)` worst** | Không hỗ trợ | **Prefix query `O(L + K)`** |
| 6. `extremes` | `O(N)` | `O(1)` | `O(N)` | `O(h)` (tới `O(N)`) | `O(log N)` | Đỉnh `peek` `O(1)` | Chuỗi nhỏ/lớn nhất `O(L)` |
| 7. `worst-case` vs. `average-case` | Quét luôn `O(N)` | Chèn/xóa luôn `O(N)` | `O(1)` avg vs `O(N)` worst | **Suy biến `O(N)`** khi dữ liệu tăng dần | **Luôn `O(log N)`** nhờ tự cân bằng | **Luôn `O(1)`** mọi trường hợp | **Luôn `O(L)`** không phụ thuộc `N` |

---

## 4. Phương án bị loại, Đánh đổi & Điều kiện giới hạn (CLO7 & CLO8)

### 4.1. Cho `ExpiryIndex` (MC2 — Truy vấn khoảng)
- **Phương án bị loại (gắn nghiệp vụ WMS):**
  1. *`HashTable` theo `expirydate`:* Bảng băm loại bỏ hoàn toàn quan hệ thứ tự `<` nên không thể tìm lô đầu tiên `>= fromDate`; muốn lọc khoảng `[fromDate, toDate]` buộc phải quét toàn bộ 200.000 lô (`O(N)`) hoặc duyệt từng ngày liên tiếp trong khoảng (rất kém nếu khoảng dài nhiều năm).
  2. *`MinHeap`:* Chỉ tối ưu lấy 1 lô hết hạn sớm nhất ở đỉnh (`FEFO`), không hỗ trợ nhảy thẳng tới một mốc `fromDate` bất kỳ ở giữa tập ngày mà không `pop` phá hủy cấu trúc.
  3. *Mảng đã sắp xếp theo `expirydate` (`BinarySearch`):* Dù lọc khoảng `O(log N + K)` rất tốt khi dữ liệu tĩnh, nhưng trong kho hàng lô mới được nhập và xóa liên tục -> mỗi lần chèn/xóa giữa mảng tốn `O(N)` dịch phần tử.
  4. *BST không tự cân bằng:* Hàng nhập kho theo dòng thời gian thường có `expirydate` gần như tăng dần -> chèn liên tiếp làm cây lệch hoàn toàn về một phía, suy biến thành `O(N)` cho mọi thao tác (**CLO7**).
  5. *`std::map<int, Batch>` chỉ dùng khóa đơn `expirydate`:* Khi 2 lô có cùng hạn sử dụng (như lô `2001` và `2003` cùng `20261220` trong `batches.csv`), lô sau sẽ ghi đè mất lô trước -> sai dữ liệu nghiêm trọng.
- **Đánh đổi đã chấp nhận:** Tốn thêm bộ nhớ phụ cho nút cây Red-Black và tốn `O(log N)` thay vì `O(1)` khi chèn/cập nhật từng lô; đồng thời phải đồng bộ `updateAllowCount` khi tầng xuất kho trừ tồn.
- **Điều kiện khiến lựa chọn KHÔNG còn đúng nữa & Điều kiện suy giảm hiệu năng (CLO7):**
  1. **Khi khoảng truy vấn `[fromDate, toDate]` quá rộng (gần bằng toàn bộ dải ngày):** Số kết quả `K` tiến gần `N`, lúc này thành phần `+K` (chi phí duyệt và sao chép đầu ra) chi phối toàn bộ thời gian chạy `O(log N + K)` (chính số liệu Benchmark 100k chứng minh: khoảng 45 ngày chiếm ~4,1% dải 3 năm trả về `K ≈ 8.300` lô nên SpeedUp giảm từ 9,47× xuống 4,69× so với quét tuyến tính).
  2. **Khi dữ liệu hoàn toàn tĩnh (chỉ nạp 1 lần rồi chỉ đọc):** Mảng đã sắp xếp + `BinarySearch` sẽ nhanh hơn nhờ cache locality liền kề và ít RAM hơn nút cây rời rạc.
  3. **Khi dữ liệu lớn vượt RAM:** Cần chuyển sang B-Tree / B+Tree trên đĩa để giảm số lần đọc trang (disk I/O), thay vì cây nhị phân cân bằng trên RAM.

### 4.2. Cho `Stack` (Yêu cầu tự chọn 1 — Undo)
- **Phương án bị loại:**
  1. *`Queue` (FIFO):* Hoàn tác thao tác cũ nhất trước thay vì thao tác vừa bấm nhầm gần nhất — sai hoàn toàn nghiệp vụ Undo.
  2. *`DynamicArray` không giới hạn hoặc `std::stack`:* `std::stack` không tính là CTDL tự cài (Mục 6.2); mảng động có bước resize `O(N)` ở worst-case.
- **Đánh đổi đã chấp nhận:** Dùng danh sách liên kết đơn tốn thêm 1 con trỏ `next` cho mỗi `OrderAction` và cache locality kém hơn mảng, nhưng đổi lại đảm bảo `O(1)` worst-case tuyệt đối.
- **Điều kiện khiến lựa chọn KHÔNG còn đúng nữa:**
  1. Nếu nghiệp vụ yêu cầu **Undo có giới hạn lịch sử cố định (vd. chỉ nhớ 50 bước gần nhất và tự bỏ bước cũ nhất khi đầy)** thì `Stack` đơn không xóa được đáy trong `O(1)` -> phải đổi sang **Deque / Circular Buffer**.
  2. Nếu yêu cầu **hủy một bước bất kỳ ở giữa lịch sử** chứ không theo thứ tự ngược lại -> phải đổi sang cấu trúc có chỉ mục theo ID.

### 4.3. Cho `Trie` (Yêu cầu tự chọn 2 — Gợi ý tiền tố)
- **Phương án bị loại:**
  1. *Quét tuyến tính `itemname.rfind(prefix, 0) == 0` trên toàn bộ mảng vật tư:* Tốn `O(N * L)` cho mỗi phím gõ — ở 100.000 vật tư sẽ gây giật/trễ rõ rệt khi người dùng gõ liên tục.
  2. *`HashTable` theo tên vật tư:* Chỉ tra khớp chính xác cả tên (`O(1)`), không thể trả lời truy vấn tiền tố một phần (muốn hỗ trợ phải băm mọi tiền tố con gây phình RAM gấp `L` lần và cực khó xóa/cập nhật).
  3. *`Trie` dùng mảng cố định `Node* children[256]`:* Quá tốn bộ nhớ (~2 KB/nút) khi phần lớn ô con bị `nullptr` với dữ liệu tên vật tư thưa.
- **Đánh đổi đã chấp nhận:** Biểu diễn Left-Child Right-Sibling phải duyệt tuyến tính tối đa `|\Sigma|` anh em tại mỗi nút thay vì tra mảng `O(1)` trực tiếp; ngoài ra mỗi ký tự trong tên tạo 1 nút trên Heap nên tổng bộ nhớ vẫn cao hơn mảng chuỗi phẳng nếu các tên không chia sẻ nhiều tiền tố chung.
- **Điều kiện khiến lựa chọn KHÔNG còn đúng nữa (CLO7):**
  1. **Nghiệp vụ đổi từ tìm theo tiền tố (*prefix*) sang tìm chuỗi con bất kỳ ở giữa tên (*substring search*, vd. gõ `"500mg"` để ra `"Thuoc Paracetamol 500mg"`):** `Trie` chuẩn chỉ khớp từ ký tự đầu tiên, không hỗ trợ tìm giữa chuỗi -> phải đổi sang Inverted Index (tách từ) hoặc Suffix Array/Trie.
  2. **Các tên vật tư rất dài và gần như không có tiền tố chung (ví dụ mã UUID ngẫu nhiên):** Cây phát sinh nhiều chuỗi nhánh đơn dài tốn bộ nhớ con trỏ -> nên nén đường đi thành **Radix Tree / Patricia Trie** để giảm mạnh số nút.
  3. **Bảng chữ cái cực lớn không chuẩn hóa (hàng chục nghìn ký tự Unicode khác nhau tại cùng một nút):** Danh sách anh em dài làm chi phí tìm con tại mỗi nút tăng lên -> cần thay danh sách anh em bằng mảng động có tìm kiếm nhị phân hoặc bảng băm tại nút.

---

## 5. Vị trí trong Kiến trúc 3 tầng (Mục 7) & Bằng chứng kiểm chứng

- **Tầng 2 — DSA Core (`core/`):**
  - `core/ds/ExpiryIndex.hpp`, `core/ds/Stack.hpp`, `core/ds/Trie.hpp`: chứa 100% CTDL trên RAM (thuần `DynamicArray` + con trỏ tự quản lý; riêng `ExpiryIndex` bọc `std::map` hợp lệ theo Mục 6.2).
  - `core/service/InboundService.hpp`: kết hợp giỏ tạm `DoublyLinkedList<Batch>` + `Stack<OrderAction>` (Undo) và `commitToIndexes(...)` nguyên tử đồng bộ `HashTable<Item>`, `HashTable<Batch>`, `ExpiryIndex`, `MinHeap`.
  - `core/service/ExpiryAlertService.hpp`: kết hợp `ExpiryIndex` (lọc khoảng `[fromDate, toDate]` và lô quá hạn `< today`) với `MinHeap<Item, ItemLowStockLess>` của Huy (Floyd build-heap `O(M)` + lấy top-K tồn thấp `O(K log M)`).
- **Tầng 1 (Presentation) & Tầng 3 (Persistence):** Toàn bộ mã của Diệu **không chứa bất kỳ dòng đọc/ghi CSV hay xử lý HTTP/HTML nào**, đảm bảo tách tầng sạch sẽ theo Mục 7.
- **Bằng chứng hiệu năng & Kiểm thử tự động (biên dịch sạch với `g++ -std=c++17 -Wall -Wextra`):**
  - **Benchmark thực tế (`docs/D5-benchmark-report.md`):** Bài đo `MC2_ExpiryIndex_100q` nhanh hơn quét tuyến tính **9.474×** ở mốc 10k lô (`1.065 ms` vs `10.087 ms`) và **4.688×** ở mốc 100k (`29.367 ms` vs `137.682 ms`, với `K ≈ 8.300` kết quả trả về trong mỗi truy vấn 45 ngày — khớp công thức `O(log N + K)`).
  - **Unit Test CTDL:** `tests/ds/ExpiryIndexTest.cpp` (trùng ngày hết hạn, chặn `newAllowCount < 0`, `insertUnique`, `onlyAvailable`, khoảng ngược), `tests/ds/StackTest.cpp` (LIFO, ném `underflow_error` khi rỗng, tích hợp `OrderAction`), `tests/ds/TrieTest.cpp` (không phân biệt hoa/thường, tiền tố rỗng/không khớp, tiền tố chồng lấp `"Bong"` vs `"Bong bang"`, nhiều `itemId` trùng tên, kiểm chứng cắt tỉa nút `nodeCount() == 1`, UTF-8 tiếng Việt).
  - **Unit Test Service:** `tests/service/InboundServiceTest.cpp` (chặn dữ liệu xấu, Undo thêm/xóa nhiều bước, commit nguyên tử và xác minh đồng bộ đủ 4 chỉ mục), `tests/service/ExpiryAlertServiceTest.cpp` (lô quá hạn, sắp hết hạn, top-K tồn thấp qua `MinHeap`).
