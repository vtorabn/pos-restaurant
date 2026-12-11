# Đồ án OOP C++ – Quản lý Nhà hàng / POS (chủ đề 7)

Chương trình quản lý nhà hàng chạy trên console. Người dùng chọn chức năng bằng menu số. Dự án sử dụng C++17 và STL, không cần cài thêm thư viện ngoài.

## Build và chạy

Yêu cầu: CMake 3.12 trở lên và trình biên dịch có hỗ trợ C++17.

**Linux / Ubuntu / WSL2** – mở terminal tại thư mục `OOP_POS`:

```bash
cmake -S . -B build
cmake --build build -j4
./build/pos_app
```

Chạy kiểm thử:

```bash
cd build
ctest --output-on-failure
```

**Windows (PowerShell, Visual Studio)**:

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\pos_app.exe
```

Nên chạy chương trình từ thư mục gốc `OOP_POS` để chương trình tìm thấy thư mục `data`.

## Các lệnh Makefile

| Lệnh | Chức năng |
|---|---|
| `make build` | Biên dịch chương trình và kiểm thử |
| `make run` | Chạy chương trình tương tác |
| `make demo` | Chạy kịch bản demo |
| `make test` | Chạy bộ kiểm thử |
| `make clean` | Xóa thư mục `build` |

`make demo` tương đương `./build/pos_app --demo`. Demo dùng một đối tượng nhà hàng riêng, không ghi đè dữ liệu đang chạy; báo cáo trong demo chỉ tính các hóa đơn phát sinh từ chính kịch bản demo, không cộng lịch sử hóa đơn có sẵn.

## Các chức năng chính

1. **Bàn và gọi món:** xem bàn, mở bàn, gọi món, xem Order, gửi món xuống bếp, gộp và tách bàn, đóng bàn chưa gọi món. Khi tách, chuyển toàn bộ dòng món chưa gửi bếp đã chọn.
2. **Thực đơn:** xem, tìm kiếm theo tên (không phân biệt hoa thường với chữ cái không dấu; chữ có dấu phải gõ đúng dạng như trong thực đơn, ví dụ `phở` tìm ra "Phở bò" nhưng `PHỞ` thì không) và sắp xếp theo giá. Danh sách món được đọc từ `menu.csv`; Combo có giá bán cố định theo gói, không tính bằng tổng giá món lẻ.
3. **Bếp và kho:** xem hàng đợi FIFO, nấu món, xem tồn kho và nhập thêm nguyên liệu (chỉ nguyên liệu đã có trong kho). Chương trình kiểm tra tổng nhu cầu nguyên liệu của các Order đang mở trước khi nhận món.
4. **Thanh toán:** xem hóa đơn tạm tính, chọn khuyến mãi và thanh toán tiền mặt.
5. **Báo cáo:** xem tổng doanh thu trên lịch sử hóa đơn và món bán chạy.
6. **Hệ thống:** xem lịch sử tương tác và chạy demo tự động.

## Khuyến mãi

- `NONE`: không giảm giá.
- `GIAM10`: giảm 10% tổng hóa đơn.
- `VIP20`: giảm 20% khi tổng tiền trước khuyến mãi lớn hơn 400.000 đồng.
- `GIAM50K`: giảm 50.000 đồng khi tổng tiền từ 300.000 đồng.

Đồ án chỉ hỗ trợ thanh toán tiền mặt, không có phí thanh toán.

## Lưu và đọc dữ liệu

Khi khởi động, chương trình đọc cấu hình bàn, thực đơn, tồn kho và lịch sử hóa đơn. Chương trình chỉ tự động lưu file bị thay đổi: nấu món hoặc nhập thêm nguyên liệu sẽ lưu `inventory.csv`; thanh toán sẽ lưu `bills.csv`. Các thao tác chỉ xem hàng đợi, xem kho hoặc xem hóa đơn tạm tính không ghi file.

| File | Nội dung |
|---|---|
| `tables.csv` | Mã bàn và sức chứa ban đầu |
| `menu.csv` | Danh sách món và công thức nguyên liệu |
| `inventory.csv` | Số lượng nguyên liệu trong kho |
| `bills.csv` | Lịch sử hóa đơn đã thanh toán |

Order đang mở, trạng thái bàn trong phiên và hàng đợi bếp không được lưu để khôi phục sau khi tắt chương trình. Khi chạy lại, các bàn bắt đầu ở trạng thái trống; thực đơn, tồn kho và lịch sử hóa đơn vẫn được giữ.

## Một số nội dung OOP được sử dụng

| Nội dung | Ví dụ trong chương trình |
|---|---|
| Kế thừa, đa hình | `MenuItem` – `Food/Drink/Combo`; `DiscountPolicy` và các chính sách khuyến mãi |
| Đóng gói | Thuộc tính quan trọng được quản lý qua phương thức của lớp |
| Smart pointer, RAII | `std::unique_ptr`; stream tự đóng file |
| Ngoại lệ | `OutOfIngredient`, `TableOccupied`, `InvalidInput`, `NotFound`, `FileError` |
| STL | `vector`, `map`, `deque`, `sort`, `find_if`, `accumulate` |
| Strategy | `DiscountPolicy` với các chính sách khuyến mãi |
| Factory | `MenuItemFactory` và `PromoFactory` |
| Observer | Restaurant thông báo cho Kitchen và ActivityLog |
| Value type | Lớp `Money` |
| I/O | Đọc thực đơn; lưu/đọc kho và hóa đơn bằng CSV |

Bộ kiểm thử nằm trong `test/test_pos.cpp`; dữ liệu kiểm thử riêng nằm trong `test/fixtures`. Chạy bằng `make test` hoặc CTest.

## Định dạng CSV

Các file CSV dùng dấu chấm phẩy (`;`) để phân tách trường. Mã bàn và mã món có dạng một chữ cái theo loại, theo sau bởi đúng hai chữ số, ví dụ `T01`, `F01`, `D01`, `C01`.

- `menu.csv`: `loại;mã;tên;giá;tham số;công thức`; Food và Combo dùng `-` ở cột tham số, Drink lưu cỡ S/M/L.
- `inventory.csv`: `tên nguyên liệu;số lượng`.
- `tables.csv`: `mã bàn;sức chứa ban đầu`.
- `bills.csv` (mã hóa đơn đánh số liên tục B01, B02...; số tiền phải khớp các dòng món): `mã hóa đơn;mã bàn;khuyến mãi;tạm tính;giảm;tổng;danh sách món`.
