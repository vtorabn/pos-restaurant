// Unit test cho CsvStorage (đọc): dữ liệu mẫu hợp lệ, file lỗi trong tests/data/, và định dạng đặc biệt.
// Mọi lỗi file phải là DataFileException có đường dẫn (và số dòng nếu có).
#include <cassert>
#include <iostream>
#include <string>

#include "CsvStorage.h"
#include "Exceptions.h"
#include "test_utils.hpp"

using namespace pos;

namespace {
const std::string kData = pos_test::kData;         // "data/"       - dữ liệu mẫu hợp lệ
const std::string kBad = pos_test::kTestData;      // "tests/data/" - file lỗi cố ý
}  // namespace

// ---------- đọc dữ liệu mẫu hợp lệ ----------
void test_load_sample_menu() {
    const MenuItemFactory factory;
    const Menu menu = CsvStorage::loadMenu(kData + "menu.csv", factory);

    assert(menu.size() == 13);
    assert(menu.filterByKind(ItemKind::Food).size() == 6);
    assert(menu.filterByKind(ItemKind::Drink).size() == 5);
    assert(menu.filterByKind(ItemKind::Combo).size() == 2);
    assert(menu.get("C01").price() == Money(76500));
    assert(menu.get("C02").price() == Money(174250));
    assert(menu.get("F01").name() == "Phở bò tái");  // UTF-8 nguyên vẹn

    std::cout << "  [PASS] Test load sample menu\n";
}

void test_load_sample_tables_inventory_promotions() {
    const TableManager tables = CsvStorage::loadTables(kData + "tables.csv");
    assert(tables.all().size() == 6);

    const Inventory inv = CsvStorage::loadInventory(kData + "inventory.csv");
    assert(inv.stock("ga") == 3);

    PromotionFactory promos;
    CsvStorage::loadPromotions(kData + "promotions.csv", promos);
    assert(promos.codes().size() == 3);

    std::cout << "  [PASS] Test load sample tables, inventory, promotions\n";
}

// ---------- lỗi file ----------
void test_missing_file_reports_path() {
    const MenuItemFactory factory;
    try {
        CsvStorage::loadMenu("/khong/ton/tai/menu.csv", factory);
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.path() == "/khong/ton/tai/menu.csv");
        assert(e.line() == 0);  // lỗi không gắn với dòng cụ thể
    }

    std::cout << "  [PASS] Test missing file reports path\n";
}

void test_bad_price_reports_line_number() {
    const MenuItemFactory factory;
    try {
        CsvStorage::loadMenu(kBad + "menu_bad_price.csv", factory);
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 3);
        assert(std::string(e.what()).find("menu_bad_price.csv:3") != std::string::npos);
    }

    std::cout << "  [PASS] Test bad price reports line number\n";
}

void test_duplicate_menu_id_reports_second_occurrence() {
    const MenuItemFactory factory;
    try {
        CsvStorage::loadMenu(kBad + "menu_duplicate_id.csv", factory);
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 3);  // dòng chứa mã trùng (lần xuất hiện thứ hai)
    }

    std::cout << "  [PASS] Test duplicate menu id reports second occurrence\n";
}

void test_wrong_column_count() {
    const MenuItemFactory factory;
    try {
        CsvStorage::loadMenu(kBad + "menu_bad_columns.csv", factory);
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 2);
    }

    std::cout << "  [PASS] Test wrong column count\n";
}

void test_wrong_header() {
    const MenuItemFactory factory;
    try {
        CsvStorage::loadMenu(kBad + "menu_bad_header.csv", factory);
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 1);  // tiêu đề nằm ở dòng 1
    }

    std::cout << "  [PASS] Test wrong header\n";
}

void test_combo_with_missing_component() {
    const MenuItemFactory factory;
    try {
        CsvStorage::loadMenu(kBad + "menu_combo_missing_component.csv", factory);
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 3);
    }

    std::cout << "  [PASS] Test combo with missing component\n";
}

void test_empty_file_is_rejected() {
    try {
        CsvStorage::loadTables(kBad + "empty.csv");
        assert(false);
    } catch (const DataFileException& e) {
        assert(std::string(e.what()).find("tiêu đề") != std::string::npos);  // thiếu dòng tiêu đề
    }

    std::cout << "  [PASS] Test empty file is rejected\n";
}

void test_bad_tables_file() {
    try {
        CsvStorage::loadTables(kBad + "tables_bad_seats.csv");
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 3);
    }

    std::cout << "  [PASS] Test bad tables file\n";
}

void test_bad_inventory_files() {
    try {
        CsvStorage::loadInventory(kBad + "inventory_negative.csv");
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 2);
    }
    try {
        CsvStorage::loadInventory(kBad + "inventory_duplicate.csv");
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 3);
    }

    std::cout << "  [PASS] Test bad inventory files\n";
}

void test_bad_promotions_file() {
    PromotionFactory promos;
    try {
        CsvStorage::loadPromotions(kBad + "promotions_bad_percent.csv", promos);
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 3);
    }

    std::cout << "  [PASS] Test bad promotions file\n";
}

void test_corrupt_bill_files() {
    try {
        CsvStorage::loadBills(kBad + "bills_inconsistent.csv");
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 3);
    }
    try {
        CsvStorage::loadBills(kBad + "bills_discount_too_big.csv");
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 2);
    }

    std::cout << "  [PASS] Test corrupt bill files\n";
}

// ---------- định dạng: bỏ qua chú thích/dòng trống, chịu CRLF và khoảng trắng ----------
void test_comments_blank_lines_crlf_and_spaces_are_tolerated() {
    pos_test::TempDir tmp;
    pos_test::writeFile(tmp.file("t.csv"),
                        "# chú thích\r\n\r\nid , seats\r\n  T01 , 2 \r\n# giữa file\r\nT02,4\r\n");

    const TableManager tables = CsvStorage::loadTables(tmp.file("t.csv"));
    assert(tables.all().size() == 2);
    assert(tables.get("T01").seats() == 2);

    std::cout << "  [PASS] Test comments, blank lines, CRLF and spaces are tolerated\n";
}

void test_header_only_file_yields_empty_result() {
    pos_test::TempDir tmp;
    pos_test::writeFile(tmp.file("t.csv"), "id,seats\n");
    assert(CsvStorage::loadTables(tmp.file("t.csv")).all().empty());

    std::cout << "  [PASS] Test header only file yields empty result\n";
}

int main() {
    std::cout << "== test_csv\n";
    test_load_sample_menu();
    test_load_sample_tables_inventory_promotions();
    test_missing_file_reports_path();
    test_bad_price_reports_line_number();
    test_duplicate_menu_id_reports_second_occurrence();
    test_wrong_column_count();
    test_wrong_header();
    test_combo_with_missing_component();
    test_empty_file_is_rejected();
    test_bad_tables_file();
    test_bad_inventory_files();
    test_bad_promotions_file();
    test_corrupt_bill_files();
    test_comments_blank_lines_crlf_and_spaces_are_tolerated();
    test_header_only_file_yields_empty_result();
    std::cout << "  => TAT CA TEST CSV DAT\n";
    return 0;
}
