#include "test_utils.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>

#include "PosApp.h"

static void clearOutput(const std::string& dir) {
    std::remove((dir + "/bills.csv").c_str());
    std::remove((dir + "/kitchen_log.txt").c_str());
    std::remove((dir + "/inventory_state.csv").c_str());
    std::remove((dir + "/session_state.csv").c_str());
}

int main() {
    const std::string dir = "tests/tmp";
    clearOutput(dir);

    PosConfig config;
    config.outDir = dir;
    {
        std::ostringstream output;
        PosApp app(config, output);
        app.load();
        std::istringstream script(
            "open T01\n"
            "open T01\n"
            "add T01 F01 2\n"
            "add T01 F01 100\n"
            "pay T01\n"
            "send T01\n"
            "pay T01 GIAM10\n"
            "lenhla\n"
            "save\n"
            "quit\n");
        app.run(script, false);
        const std::string text = output.str();
        check(text.find("Đã mở bàn T01, order O0001") != std::string::npos, "lenh open mo ban thanh cong");
        check(text.find("Không thể thực hiện thao tác. Vui lòng kiểm tra thông tin và thử lại.") != std::string::npos,
              "loi nghiep vu duoc thong bao bang loi ich nguoi dung");
        check(text.find("số lượng phải trong [1,99]") == std::string::npos,
              "khong lo chi tiet kiem tra so luong noi bo");
        check(text.find("còn món chưa gửi bếp") == std::string::npos,
              "khong lo noi dung exception noi bo");
        check(text.find("HÓA ĐƠN B0001") != std::string::npos, "thanh toan in hoa don");
        check(text.find("Không tìm thấy lệnh") == std::string::npos && text.find("Cú pháp:") == std::string::npos,
              "khong lo ten lenh va cu phap noi bo");
    }
    {
        std::ostringstream output;
        PosApp app(config, output);
        app.load();
        std::istringstream script("open T02\nadd T02 F02 1\nsend T02\nrestore\nstock\npay T02\nreport 1\n");
        app.run(script, false);
        const std::string text = output.str();
        check(text.find("HÓA ĐƠN B0002") != std::string::npos, "so hoa don noi tiep giua hai lan chay");
        check(text.find("Đã khôi phục tồn kho") != std::string::npos, "lenh restore doc lai ton kho");
        check(text.find("Số hóa đơn: 2") != std::string::npos, "lenh report doc duoc hoa don da luu");
    }

    clearOutput(dir);
    {
        std::ostringstream output;
        PosApp app(config, output);
        app.load();
        // Không cần nhấn Enter sau từng thao tác; chọn 0 để quay lại rồi thoát.
        std::istringstream menuInput("1\n1\n1\n0\n0\n");
        app.runMenu(menuInput);
        const std::string text = output.str();
        check(text.find("QUẢN LÝ NHÀ HÀNG POS") != std::string::npos, "menu chinh duoc hien thi");
        check(text.find("6. Nhân viên và hệ thống") != std::string::npos, "menu chinh co 6 nhom chuc nang");
        check(text.find("7. Lưu / khôi phục dữ liệu") == std::string::npos &&
                  text.find("8. Hướng dẫn sử dụng") == std::string::npos,
              "menu chinh khong con cac muc rieng 7 va 8");
        check(text.find("T01") != std::string::npos, "lua chon bang so mo duoc danh sach ban");
        check(text.find("Đã lưu dữ liệu. Tạm biệt.") != std::string::npos, "thoat menu va luu du lieu");
        check(text.find("Nhấn Enter để quay lại") == std::string::npos, "khong con buoc Enter giua thao tac");
        const std::string submenuTitle = "QUẢN LÝ BÀN VÀ GỌI MÓN";
        const std::size_t firstTitle = text.find(submenuTitle);
        check(firstTitle != std::string::npos && text.find(submenuTitle, firstTitle + 1) == std::string::npos,
              "menu con khong in lai toan bo sau moi thao tac");
    }

    clearOutput(dir);
    {
        std::ostringstream output;
        PosApp app(config, output);
        app.load();
        // T01 T02 phải bị từ chối ở ô mã bàn; chương trình hỏi lại và nhận T01.
        std::istringstream input("1\n3\nT01 T02\nT01\n0\n0\n");
        app.runMenu(input);
        const std::string text = output.str();
        check(text.find("chỉ nhập một giá trị") != std::string::npos, "nhap thua token duoc thong bao");
        check(text.find("Đã mở bàn T01") != std::string::npos, "nhap lai ma ban hop le thanh cong");
    }

    clearOutput(dir);
    {
        std::ostringstream output;
        PosApp app(config, output);
        app.load();
        // Giá không phải số: báo lỗi thân thiện, không lộ chi tiết parseInt/CommandRegistry.
        std::istringstream invalidNumber("2\n4\nabc\n50000\n0\n0\n");
        app.runMenu(invalidNumber);
        const std::string text = output.str();
        check(text.find("Thông tin nhập chưa hợp lệ") != std::string::npos, "du lieu so sai co thong bao than thien");
        check(text.find("phải là số nguyên") == std::string::npos &&
                  text.find("Cú pháp:") == std::string::npos,
              "khong lo thong tin parse va cu phap lenh noi bo");
    }

    clearOutput(dir);
    {
        std::ostringstream output;
        PosApp app(config, output);
        app.load();
        // Nhóm 6 gom nhân viên, lưu, khôi phục và hướng dẫn vào một menu con.
        std::istringstream systemMenuInput("6\n1\n6\n2\n6\n3\n6\n4\n0\n0\n");
        app.runMenu(systemMenuInput);
        const std::string text = output.str();
        check(text.find("NHÂN VIÊN VÀ HỆ THỐNG") != std::string::npos, "lua chon 6 mo menu he thong");
        check(text.find("Phục vụ Lan") != std::string::npos, "menu he thong co chuc nang xem nhan vien");
        check(text.find("Đã lưu tồn kho và phiên làm việc") != std::string::npos, "menu he thong co chuc nang luu");
        check(text.find("Đã khôi phục tồn kho từ") != std::string::npos, "menu he thong co chuc nang khoi phuc");
        check(text.find("HƯỚNG DẪN") != std::string::npos, "menu he thong co huong dan su dung");
    }

    clearOutput(dir);
    {
        std::ostringstream output;
        PosApp app(config, output);
        app.load();
        std::istringstream emptyCook("3\n3\n0\n0\n");
        app.runMenu(emptyCook);
        const std::string text = output.str();
        check(text.find("Hiện không có phiếu bếp đang chờ chế biến") != std::string::npos, "bep rong duoc bao loi than thien");
        check(text.find("Đang chế biến:") == std::string::npos, "khong in nua cau dang che bien khi hang doi rong");
    }

    clearOutput(dir);
    {
        std::ostringstream output;
        PosApp app(config, output);
        app.load();
        std::ifstream demo("data/demo_script.txt");
        check(static_cast<bool>(demo), "kich ban demo menu so ton tai");
        if (demo) {
            app.runMenu(demo, true);
            const std::string text = output.str();
            check(text.find("DEMO TỰ ĐỘNG QUA MENU SỐ") != std::string::npos, "demo chay qua giao dien menu so");
            check(text.find("UC1 - Quản lý bàn") != std::string::npos &&
                      text.find("UC6 - Báo cáo") != std::string::npos,
                  "demo co cac tieu de use case de de theo doi");
            check(text.find("6. Nhân viên và hệ thống") != std::string::npos, "demo dung cung menu chinh 6 nhom");
            check(text.find("Đã mở bàn T01") != std::string::npos, "demo mo ban thong qua lua chon menu");
            check(text.find("Không đủ nguyên liệu") != std::string::npos, "demo the hien tinh huong ngoai le thieu nguyen lieu");
            check(text.find("Đã gộp bàn T04 vào bàn T03") != std::string::npos, "demo the hien gop ban");
            check(text.find("Đã tách") != std::string::npos, "demo the hien tach ban");
            check(text.find("Xác nhận thanh toán?") != std::string::npos, "demo co buoc xac nhan thanh toan");
            check(text.find("HÓA ĐƠN") != std::string::npos, "demo the hien thanh toan va hoa don");
            check(text.find("Số hóa đơn:") != std::string::npos, "demo the hien bao cao doanh thu");
            check(text.find("pos>") == std::string::npos, "demo khong in giao dien lenh noi bo pos>");
        }
    }

    clearOutput(dir);
    return finishTest("test_app");
}
