// Unit test cho CsvStorage (ghi): saveInventory (ghi tạm rồi đổi tên) và appendBill / loadBills.
#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>

#include "BillingService.h"
#include "CsvStorage.h"
#include "Exceptions.h"
#include "test_utils.hpp"

using namespace pos;

namespace {
// Hóa đơn mẫu: 2 bàn, 2 dòng, tạm tính 115.000.
Bill makeBill(const std::string& id, const std::string& promoCode = "", std::int64_t discount = 0) {
    return Bill(id, "2026-01-01 10:00:00", "O1", {"T01", "T02"},
                {BillLine("F01", "Pho bo", 2, Money(55000)), BillLine("D01", "Tra da", 1, Money(5000))},
                promoCode, Money(discount));
}
}  // namespace

// ---------- tồn kho ----------
void test_inventory_roundtrip() {
    pos_test::TempDir tmp;
    Inventory inv;
    inv.setStock("bun", 5);
    inv.setStock("ga", 0);

    CsvStorage::saveInventory(tmp.file("inv.csv"), inv);
    const Inventory loaded = CsvStorage::loadInventory(tmp.file("inv.csv"));
    assert(loaded.all() == inv.all());
    assert(!std::filesystem::exists(tmp.file("inv.csv.tmp")));  // file tạm đã được dọn

    std::cout << "  [PASS] Test inventory roundtrip\n";
}

void test_inventory_save_replaces_old_content() {
    pos_test::TempDir tmp;
    Inventory a;
    a.setStock("a", 1);
    a.setStock("b", 2);
    CsvStorage::saveInventory(tmp.file("inv.csv"), a);

    Inventory b;
    b.setStock("c", 3);
    CsvStorage::saveInventory(tmp.file("inv.csv"), b);

    assert(CsvStorage::loadInventory(tmp.file("inv.csv")).all() == b.all());  // nội dung cũ bị thay hoàn toàn

    std::cout << "  [PASS] Test inventory save replaces old content\n";
}

// Ghi lỗi giữa chừng không được làm hỏng file cũ.
void test_inventory_save_failure_leaves_old_file_intact() {
    pos_test::TempDir tmp;
    Inventory good;
    good.setStock("bun", 7);
    CsvStorage::saveInventory(tmp.file("inv.csv"), good);

    // Chặn file tạm bằng cách tạo THƯ MỤC cùng tên: không thể mở để ghi.
    std::filesystem::create_directory(tmp.file("inv.csv.tmp"));

    Inventory other;
    other.setStock("bun", 999);
    try {
        CsvStorage::saveInventory(tmp.file("inv.csv"), other);
        assert(false);
    } catch (const DataFileException&) {
    }
    assert(CsvStorage::loadInventory(tmp.file("inv.csv")).stock("bun") == 7);  // bản cũ còn nguyên

    std::cout << "  [PASS] Test inventory save failure leaves old file intact\n";
}

void test_save_into_missing_directory_fails() {
    Inventory inv;
    try {
        CsvStorage::saveInventory("/khong/co/thu/muc/inv.csv", inv);
        assert(false);
    } catch (const DataFileException&) {
    }

    std::cout << "  [PASS] Test save into missing directory fails\n";
}

// ---------- hóa đơn ----------
void test_bill_append_creates_header_and_roundtrips() {
    pos_test::TempDir tmp;
    const std::string path = tmp.file("bills.csv");
    assert(CsvStorage::loadBills(path).empty());  // chưa có file => rỗng, không lỗi

    CsvStorage::appendBill(path, makeBill("B0001"));
    const auto bills = CsvStorage::loadBills(path);
    assert(bills.size() == 1);

    const Bill& b = bills[0];
    assert(b.id() == "B0001");
    assert(b.tableIds().size() == 2);
    assert(b.lines().size() == 2);
    assert(b.total() == Money(115000));
    assert(b.timestamp() == "2026-01-01 10:00:00");

    std::cout << "  [PASS] Test bill append creates header and roundtrips\n";
}

void test_bill_append_twice_keeps_single_header() {
    pos_test::TempDir tmp;
    const std::string path = tmp.file("bills.csv");
    CsvStorage::appendBill(path, makeBill("B0001"));
    CsvStorage::appendBill(path, makeBill("B0002", "GIAM10", 11500));

    const std::string text = pos_test::readFile(path);
    assert(text.find("billId") == 0);                    // tiêu đề nằm ở đầu file
    assert(text.find("billId", 1) == std::string::npos);  // và chỉ xuất hiện một lần

    const auto bills = CsvStorage::loadBills(path);
    assert(bills.size() == 2);
    assert(bills[1].id() == "B0002");
    assert(bills[1].discount() == Money(11500));
    assert(bills[1].promoCode() == "GIAM10");
    assert(bills[1].total() == Money(103500));

    std::cout << "  [PASS] Test bill append twice keeps single header\n";
}

void test_bill_append_rejects_commas_and_unwritable_path() {
    pos_test::TempDir tmp;

    // Trường chứa dấu phẩy sẽ làm hỏng định dạng CSV => bị từ chối, không ghi dở.
    const Bill commaBill("B1", "t", "O1", {"T01"}, {BillLine("F01", "Pho, bo", 1, Money(1000))}, "", Money(0));
    try {
        CsvStorage::appendBill(tmp.file("b.csv"), commaBill);
        assert(false);
    } catch (const InvalidDataException&) {
    }
    assert(!std::filesystem::exists(tmp.file("b.csv")));

    try {
        CsvStorage::appendBill(tmp.dir(), makeBill("B1"));  // đường dẫn là thư mục
        assert(false);
    } catch (const DataFileException&) {
    }

    std::cout << "  [PASS] Test bill append rejects commas and unwritable path\n";
}

void test_corrupt_bill_files_report_line() {
    try {
        CsvStorage::loadBills(pos_test::kTestData + "bills_inconsistent.csv");
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 3);
    }
    try {
        CsvStorage::loadBills(pos_test::kTestData + "bills_discount_too_big.csv");
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 2);
    }

    std::cout << "  [PASS] Test corrupt bill files report line\n";
}

int main() {
    std::cout << "== test_csv_write\n";
    test_inventory_roundtrip();
    test_inventory_save_replaces_old_content();
    test_inventory_save_failure_leaves_old_file_intact();
    test_save_into_missing_directory_fails();
    test_bill_append_creates_header_and_roundtrips();
    test_bill_append_twice_keeps_single_header();
    test_bill_append_rejects_commas_and_unwritable_path();
    test_corrupt_bill_files_report_line();
    std::cout << "  => TAT CA TEST CSV WRITE DAT\n";
    return 0;
}
