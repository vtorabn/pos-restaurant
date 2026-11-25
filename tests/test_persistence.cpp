#include "test_utils.hpp"

#include <cstdio>
#include <sstream>

#include "PosApp.h"

static void clearFiles(const std::string& dir) {
    std::remove((dir + "/bills.csv").c_str());
    std::remove((dir + "/kitchen_log.txt").c_str());
    std::remove((dir + "/inventory_state.csv").c_str());
    std::remove((dir + "/session_state.csv").c_str());
}

int main() {
    const std::string dir = "tests/tmp";
    clearFiles(dir);
    PosConfig config;
    config.outDir = dir;

    // Phiên 1: giảm kho, tạo hai order, gửi bếp và gộp hai bàn rồi thoát.
    {
        std::ostringstream output;
        PosApp app(config, output);
        app.load();
        std::istringstream input(
            "open T01\n"
            "add T01 F04 1\n"
            "send T01\n"
            "open T02\n"
            "add T02 F01 1\n"
            "merge T02 T01\n"
            "quit\n");
        app.run(input, false);
        const std::string text = output.str();
        check(text.find("Đã mở bàn T01, order O0001") != std::string::npos, "phien 1 tao order O0001");
        check(text.find("Phiếu bếp K0001") != std::string::npos, "phien 1 tao phieu bep K0001");
        check(text.find("Đã gộp bàn T02 vào bàn T01") != std::string::npos, "phien 1 gop hai ban");
        check(text.find("đã được lưu") != std::string::npos || text.find("order chưa thanh toán") != std::string::npos,
              "thoat khi con order se luu phien dang lam");
    }

    // Phiên 2: tự nạp tồn kho, trạng thái bàn/order, phiếu bếp và số thứ tự.
    {
        std::ostringstream output;
        PosApp app(config, output);
        app.load();
        std::istringstream input(
            "stock\n"
            "tables\n"
            "order T02\n"
            "tickets\n"
            "open T03\n"
            "add T03 D01 1 L\n"
            "send T03\n"
            "quit\n");
        app.run(input, false);
        const std::string text = output.str();
        check(text.find("ga: 2") != std::string::npos, "ton kho da tieu thu duoc tu dong nap lai");
        check(text.find("T02  2 chỗ  Đã gộp") != std::string::npos, "trang thai ban da gop duoc khoi phuc");
        check(text.find("Order O0001 - bàn T01 T02") != std::string::npos, "order va quan he hai ban duoc khoi phuc");
        check(text.find("Phiếu bếp K0001") != std::string::npos, "hang doi bep duoc khoi phuc");
        check(text.find("Đã mở bàn T03, order O0003") != std::string::npos, "ma order khong bi danh lai sau restart");
        check(text.find("Đã thêm 1 x D01 cỡ L") != std::string::npos, "do uong nhan duoc lua chon co L");
        check(text.find("Phiếu bếp K0002") != std::string::npos, "ma phieu bep khong bi danh lai sau restart");
        check(text.find("cỡ L") != std::string::npos, "order hien thi co do uong da chon");
    }

    // Phiên 3: giảm món theo số lượng, thanh toán sau khi gửi bếp; hóa đơn gắn đúng orderId.
    {
        std::ostringstream output;
        PosApp app(config, output);
        app.load();
        std::istringstream input(
            "send T01\n"
            "pay T01\n"
            "pay T03\n"
            "quit\n");
        app.run(input, false);
        const std::string text = output.str();
        check(text.find("Phiếu bếp K0003") != std::string::npos, "ma phieu bep tiep tuc K0003");
        check(text.find("HÓA ĐƠN B0001") != std::string::npos && text.find("Order: O0001") != std::string::npos,
              "hoa don thu nhat giu dung orderId");
        check(text.find("HÓA ĐƠN B0002") != std::string::npos && text.find("Order: O0003") != std::string::npos,
              "hoa don thu hai giu dung orderId khac");
        check(text.find("Trà đá (cỡ L) (D01)") != std::string::npos,
              "hoa don the hien co do uong da chon");
    }

    // Phiên 4: sau khi các order trước đã thanh toán, số order và ticket vẫn tiếp tục.
    {
        std::ostringstream output;
        PosApp app(config, output);
        app.load();
        std::istringstream input("open T04\nadd T04 F02 1\nsend T04\nquit\n");
        app.run(input, false);
        const std::string text = output.str();
        check(text.find("Đã mở bàn T04, order O0004") != std::string::npos, "order tiep theo la O0004");
        check(text.find("Phiếu bếp K0004") != std::string::npos, "phieu bep tiep theo la K0004");
    }

    clearFiles(dir);
    return finishTest("test_persistence");
}
