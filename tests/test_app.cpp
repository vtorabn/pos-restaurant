// Kiểm thử đầu-cuối qua lớp console (PosApp): đưa kịch bản lệnh vào bằng istringstream,
// đọc kết quả từ ostringstream và kiểm tra file được ghi ra.
#include <cassert>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "CsvStorage.h"
#include "Exceptions.h"
#include "PosApp.h"
#include "test_utils.hpp"

using namespace pos;

namespace {
const std::string kDataDir = POS_DATA_DIR;  // thư mục data/ (macro do Makefile/CMake định nghĩa)

// Cấu hình dùng thư mục tạm cho đầu ra và giờ cố định để kết quả lặp lại được.
PosConfig configFor(const pos_test::TempDir& tmp, bool resume = false) {
    PosConfig c;
    c.dataDir = kDataDir;
    c.outDir = tmp.file("out");
    c.fixedTimestamp = "2026-11-20 12:00:00";
    c.resumeInventory = resume;
    return c;
}

// Dựng app, nạp dữ liệu, chạy kịch bản, trả về toàn bộ văn bản in ra.
std::string runScript(const PosConfig& config, const std::string& script) {
    std::ostringstream out;
    PosApp app(config, out);
    app.load();
    std::istringstream in(script);
    app.run(in, PosApp::InputMode::Script);
    return out.str();
}

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
}  // namespace

void test_full_demo_script() {
    pos_test::TempDir tmp;
    const std::string out = runScript(configFor(tmp), pos_test::readFile(kDataDir + "/demo_script.txt"));

    assert(has(out, "LỖI: Bàn T01 đang được sử dụng"));
    assert(has(out, "LỖI: Thiếu nguyên liệu 'ga': cần 4, còn 3"));
    assert(has(out, "Số hóa đơn: 5   Doanh thu: 747.500 VND   Tổng giảm giá: 109.000 VND"));
    assert(has(out, "TỔNG CỘNG: 150.000 VND"));  // MUA3TANG1 trên bàn gộp
    assert(has(out, "TỔNG CỘNG: 191.500 VND"));  // GIAM50K
    assert(!has(out, "LỖI HỆ THỐNG"));

    // Dữ liệu đã được lưu và đọc lại được.
    const auto bills = CsvStorage::loadBills(tmp.file("out/bills.csv"));
    assert(bills.size() == 5);
    const Inventory saved = CsvStorage::loadInventory(tmp.file("out/inventory_state.csv"));
    assert(saved.stock("ga") == 0);
    const std::string kitchenLog = pos_test::readFile(tmp.file("out/kitchen_log.txt"));
    assert(has(kitchenLog, "Phiếu bếp K0005"));

    std::cout << "  [PASS] Test full demo script\n";
}

// Lỗi nghiệp vụ được in ra và vòng lặp lệnh vẫn tiếp tục.
void test_errors_do_not_stop_the_loop() {
    pos_test::TempDir tmp;
    const std::string out = runScript(
        configFor(tmp), "bogus\nadd\nopen T99\nadd T01 F01 1\nopen T01\nadd T01 F01 abc\nadd T01 F01 2\norder T01\n");

    assert(has(out, "LỖI: Không tìm thấy lệnh"));
    assert(has(out, "LỖI: Dữ liệu không hợp lệ: thiếu tham số. Cú pháp: add <bàn> <mã_món> <số_lượng>"));
    assert(has(out, "LỖI: Không tìm thấy bàn: T99"));
    assert(has(out, "LỖI: Thao tác order không hợp lệ: bàn T01 chưa mở"));
    assert(has(out, "phải là số nguyên"));
    assert(has(out, "Phở bò tái (F01) x2"));  // lệnh hợp lệ sau chuỗi lỗi vẫn chạy

    std::cout << "  [PASS] Test errors do not stop the loop\n";
}

void test_inventory_state_persists_and_resume_restores_it() {
    pos_test::TempDir tmp;
    runScript(configFor(tmp), "open T01\nadd T01 F04 3\nsend T01\n");  // dùng hết 3 gà, rồi thoát => tự lưu

    const std::string freshOut = runScript(configFor(tmp, false), "open T01\nadd T01 F04 3\nsend T01\n");
    assert(has(freshOut, "Đã gửi bếp"));  // không resume: kho nạp lại từ data/

    runScript(configFor(tmp), "open T01\nadd T01 F04 3\nsend T01\n");  // lưu lại trạng thái "ga = 0"
    const std::string resumed = runScript(configFor(tmp, true), "open T01\nadd T01 F04 1\nsend T01\n");
    assert(has(resumed, "LỖI: Thiếu nguyên liệu 'ga': cần 1, còn 0"));  // resume: nhớ kho đã cạn

    std::cout << "  [PASS] Test inventory state persists and resume restores it\n";
}

void test_bill_numbers_continue_across_runs() {
    pos_test::TempDir tmp;
    const std::string script = "open T01\nadd T01 D01 1\nsend T01\npay T01\n";
    const std::string first = runScript(configFor(tmp), script);
    const std::string second = runScript(configFor(tmp), script);

    assert(has(first, "HÓA ĐƠN B0001"));
    assert(has(second, "HÓA ĐƠN B0002"));
    assert(CsvStorage::loadBills(tmp.file("out/bills.csv")).size() == 2);

    std::cout << "  [PASS] Test bill numbers continue across runs\n";
}

// Ghi hóa đơn thất bại thì bàn KHÔNG được trả.
void test_pay_failure_to_persist_leaves_table_occupied() {
    pos_test::TempDir tmp;
    std::ostringstream out;
    PosApp app(configFor(tmp), out);
    app.load();

    // Biến bills.csv thành THƯ MỤC => appendBill ném DataFileException trong lúc thanh toán.
    std::filesystem::create_directories(tmp.file("out/bills.csv"));
    std::istringstream in("open T01\nadd T01 D01 1\nsend T01\npay T01\ntables\n");
    app.run(in, PosApp::InputMode::Script);

    const std::string text = out.str();
    assert(has(text, "LỖI: "));
    assert(has(text, "T01  2 chỗ  Đang dùng"));  // bàn không bị trả vì ghi hóa đơn thất bại
    assert(!has(text, "HÓA ĐƠN B0001"));

    std::cout << "  [PASS] Test pay failure to persist leaves table occupied\n";
}

void test_search_filter_sort_report_commands() {
    pos_test::TempDir tmp;
    const std::string out = runScript(
        configFor(tmp), "search CÀ\nsearch cà phê\nfilter drink\nprice 1 4000\nsort name\nreport\nprice 10 5\nfilter xyz\n");

    assert(has(out, "Cà phê sữa"));
    assert(has(out, "(không có món phù hợp)"));            // price 1 4000
    assert(has(out, "Số hóa đơn: 0   Doanh thu: 0 VND"));  // chưa có bills.csv
    assert(has(out, "LỖI: Dữ liệu không hợp lệ: khoảng giá"));
    assert(has(out, "loại món phải là food, drink hoặc combo"));

    std::cout << "  [PASS] Test search, filter, sort, report commands\n";
}

void test_load_errors_are_data_file_exception() {
    pos_test::TempDir tmp;
    PosConfig config = configFor(tmp);
    config.dataDir = "/khong/ton/tai";

    std::ostringstream out;
    PosApp app(config, out);
    try {
        app.load();
        assert(false);
    } catch (const DataFileException&) {
    }

    std::cout << "  [PASS] Test load errors are DataFileException\n";
}

// run() trước load() là lỗi lập trình (logic_error), không phải lỗi nghiệp vụ.
void test_run_before_load_is_a_programming_error() {
    pos_test::TempDir tmp;
    std::ostringstream out;
    PosApp app(configFor(tmp), out);
    std::istringstream in("help\n");

    try {
        app.run(in, PosApp::InputMode::Script);
        assert(false);
    } catch (const std::logic_error&) {
    }

    std::cout << "  [PASS] Test run before load is a programming error\n";
}

void test_staff_listing_is_polymorphic() {
    pos_test::TempDir tmp;
    std::ostringstream out;
    PosApp app(configFor(tmp), out);
    app.load();
    assert(app.staff().size() == 3);
    assert(has(runScript(configFor(tmp), "staff\n"), "Đầu bếp Hùng (C01)"));

    std::cout << "  [PASS] Test staff listing is polymorphic\n";
}

int main() {
    std::cout << "== test_app\n";
    test_full_demo_script();
    test_errors_do_not_stop_the_loop();
    test_inventory_state_persists_and_resume_restores_it();
    test_bill_numbers_continue_across_runs();
    test_pay_failure_to_persist_leaves_table_occupied();
    test_search_filter_sort_report_commands();
    test_load_errors_are_data_file_exception();
    test_run_before_load_is_a_programming_error();
    test_staff_listing_is_polymorphic();
    std::cout << "  => TAT CA TEST APP DAT\n";
    return 0;
}
