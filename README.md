# Đồ án OOP C++ — Quản lý Nhà hàng / POS (Nhóm 3)

Chương trình console mô phỏng POS nhà hàng: thực đơn, bàn, order, gửi bếp, gộp/tách bàn, thanh toán với khuyến mãi,
lưu/đọc CSV và báo cáo doanh thu.

> Dữ liệu trong `data/` và `tests/data/` là dữ liệu MẪU do nhóm tạo để demo/kiểm thử.

## 1. Môi trường
- C++20 (`-std=c++20 -Wall -Wextra`), đã kiểm chứng trong môi trường hiện tại với g++ 14.2.0 và CMake 3.31.6.
- Đã kiểm chứng cả GNU Make và CMake; build Make không có cảnh báo trong lượt kiểm tra cuối.

## 2. Build, test, chạy (chạy từ thư mục gốc dự án)
```bash
make -j4        # build build/pos_app và 19 chương trình test riêng
make test       # chạy lần lượt 19 bộ test (236 kiểm tra)
make demo       # chạy demo trong output/demo, không xóa bills.csv thật
./build/pos_app # mở trực tiếp menu chính gồm 6 nhóm chức năng và 0 để thoát
make clean
```
Thư mục `output/` phải tồn tại (đã có sẵn kèm file `.gitkeep`); chương trình ghi vào đó
`bills.csv`, `kitchen_log.txt`, `inventory_state.csv`, `session_state.csv`. Khi khởi động,
chương trình tự nạp `inventory_state.csv` và phiên bàn/order đang mở nếu có. Demo dùng riêng
`output/demo/`, không xóa hoặc sửa `output/bills.csv` của người dùng.
Với CMake (dùng thư mục build riêng để không đè lên thư mục của Make):
```bash
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Debug
cmake --build build-cmake -j4
ctest --test-dir build-cmake --output-on-failure
./build-cmake/pos_app
```

## 3. Giao diện menu dành cho người dùng
Khi chạy `./build/pos_app`, chương trình mở trực tiếp menu chính gồm 6 nhóm chức năng. Người dùng chọn bằng số, sau đó chương trình hỏi mã bàn, mã món, số lượng hoặc thông tin cần thiết; không cần tự gõ tên lệnh. Chọn `0` trong menu con để quay lại menu chính; chọn `0` ở menu chính để lưu dữ liệu và thoát. Chạy demo tự động riêng bằng `make demo`.

Menu chính được tổ chức thành **6 nhóm chức năng và 0 để thoát**:
1. **Quản lý bàn và gọi món:** xem/tìm bàn, mở bàn, thêm/xóa món, xem order, gộp và tách bàn.
2. **Quản lý thực đơn:** xem món, tìm kiếm, lọc theo loại/giá và sắp xếp.
3. **Bếp và kho nguyên liệu:** gửi order xuống bếp, xem phiếu, chế biến và xem tồn kho.
4. **Thanh toán và khuyến mãi:** xem mã khuyến mãi và thanh toán bàn.
5. **Báo cáo doanh thu:** xem doanh thu và danh sách món bán chạy.
6. **Nhân viên và hệ thống:** xem danh sách nhân viên, lưu/khôi phục tồn kho và xem hướng dẫn sử dụng.

Các thao tác chi tiết nằm trong menu con tương ứng. Cách nhóm này gom các chức năng phụ trợ (nhân viên, lưu/khôi phục và trợ giúp) vào một khu vực, không loại bỏ chức năng của chương trình.

### Demo tự động
`make demo` chạy cùng hệ thống menu số mà người dùng sử dụng. Các lựa chọn và dữ liệu nhập được đọc lần lượt từ `data/demo_script.txt`; file này chứa các lựa chọn menu con và thông tin đầu vào, không chứa lệnh nội bộ như `open`, `add`, `send` hay `pay`. Demo đi qua đủ 6 nhóm chức năng, trong đó nhóm 6 minh họa danh sách nhân viên và thao tác lưu/khôi phục dữ liệu. Sau mỗi thao tác không cần nhấn Enter để quay lại menu; demo đọc tuần tự các lựa chọn và dữ liệu đầu vào trong file kịch bản.

Bên trong chương trình, `PosApp` chuyển lựa chọn menu thành yêu cầu cho `CommandRegistry` và các Service. Các lệnh nội bộ chỉ là chi tiết triển khai; người dùng cuối không cần học hoặc nhập chúng.

## 4. Định dạng file CSV
Dòng đầu là tiêu đề bắt buộc; dòng trống và dòng bắt đầu bằng `#` bị bỏ qua; **trường không được chứa dấu phẩy**.
- `menu.csv`: `type,id,name,price,attr1,attr2,ingredients` (FOOD: attr1 = độ cay 0..3, attr2 = phút chế biến;
  DRINK: attr1 = cỡ S/M/L; COMBO: price để trống, attr1 = % giảm 0..50, attr2 = mã món thành phần cách nhau `;`).
- `tables.csv`: `id,seats` — `inventory.csv`: `name,quantity` — `promotions.csv`: `type,code,param1,param2,itemId`
- `bills.csv`: `billId,orderId,tables,promo,discount,itemId,itemName,quantity,unitPrice` (một dòng cho mỗi món của hóa đơn). Cỡ đồ uống đã chọn được ghi cùng tên món trên hóa đơn.
- `session_state.csv`: lưu mã tiếp theo, bàn/order chưa thanh toán và hàng đợi phiếu bếp để tiếp tục sau khi mở lại chương trình.

## 5. Cấu trúc thư mục
```
include/  src/        mã nguồn (.h / .cpp), main.cpp
data/                 dữ liệu mẫu + demo_script.txt
tests/test_*.cpp      19 bộ test chia theo chức năng
  test_utils.hpp/.cpp  hàm check() và dữ liệu dựng sẵn dùng chung cho test
  tests/data/          CSV lỗi cố ý để kiểm tra dữ liệu biên/lỗi
  tests/tmp/           nơi test ghi file tạm
output/               nơi chương trình ghi kết quả
```
