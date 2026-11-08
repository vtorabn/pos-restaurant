// Unit test cho Inventory (kho nguyên liệu) - đặc biệt là bảo đảm MẠNH của consume().
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "CsvStorage.h"
#include "Exceptions.h"
#include "Inventory.h"
#include "test_utils.hpp"

using namespace pos;

namespace {
// Kho mẫu: bun = 5, thit = 3.
Inventory makeInventory() {
    Inventory inv;
    inv.setStock("bun", 5);
    inv.setStock("thit", 3);
    return inv;
}
}  // namespace

void test_set_and_read_stock() {
    Inventory inv = makeInventory();
    assert(inv.stock("bun") == 5);
    assert(inv.stock("khong co") == 0);  // chưa có thì trả về 0

    try {
        inv.setStock("bun", -1);  // âm
        assert(false);
    } catch (const InvalidDataException&) {
    }
    try {
        inv.setStock(" ", 1);  // tên rỗng
        assert(false);
    } catch (const InvalidDataException&) {
    }
    assert(inv.stock("bun") == 5);  // lỗi không làm đổi giá trị

    inv.setStock("bun", 0);  // 0 là hợp lệ
    assert(inv.stock("bun") == 0);

    std::cout << "  [PASS] Test set and read stock\n";
}

void test_consume_success_deducts_all() {
    Inventory inv = makeInventory();
    inv.consume({{"bun", 2}, {"thit", 3}});
    assert(inv.stock("bun") == 3);
    assert(inv.stock("thit") == 0);  // đúng biên: dùng hết

    std::cout << "  [PASS] Test consume success deducts all\n";
}

// Biên: dùng đúng bằng tồn thì được, vượt 1 đơn vị thì lỗi.
void test_consume_exact_boundary_and_one_over() {
    Inventory inv = makeInventory();
    inv.consume({{"bun", 5}});
    assert(inv.stock("bun") == 0);

    Inventory inv2 = makeInventory();
    try {
        inv2.consume({{"bun", 6}});  // N + 1
        assert(false);
    } catch (const OutOfIngredientException&) {
    }

    std::cout << "  [PASS] Test consume exact boundary and one over\n";
}

// Bảo đảm mạnh: nếu một nguyên liệu thiếu thì KHÔNG nguyên liệu nào bị trừ.
void test_strong_guarantee_failure_changes_nothing() {
    Inventory inv = makeInventory();
    try {
        inv.consume({{"bun", 2}, {"thit", 4}});  // bun đủ, thit thiếu
        assert(false);
    } catch (const OutOfIngredientException& e) {
        assert(e.ingredient() == "thit");
        assert(e.required() == 4);
        assert(e.available() == 3);
    }
    assert(inv.stock("bun") == 5);  // bun KHÔNG bị trừ
    assert(inv.stock("thit") == 3);

    std::cout << "  [PASS] Test strong guarantee failure changes nothing\n";
}

// Yêu cầu trùng tên được gộp trước khi kiểm tra: 2 + 2 = 4 > 3.
void test_duplicate_requirements_are_aggregated() {
    Inventory inv = makeInventory();
    try {
        inv.consume({{"thit", 2}, {"thit", 2}});
        assert(false);
    } catch (const OutOfIngredientException&) {
    }
    assert(inv.stock("thit") == 3);

    std::cout << "  [PASS] Test duplicate requirements are aggregated\n";
}

void test_unknown_ingredient_and_bad_input() {
    Inventory inv = makeInventory();

    try {
        inv.consume({{"nguyen lieu la", 1}});  // chưa có trong kho = hết hàng
        assert(false);
    } catch (const OutOfIngredientException&) {
    }
    try {
        inv.consume({{"bun", 0}});  // số lượng 0
        assert(false);
    } catch (const InvalidDataException&) {
    }
    try {
        inv.consume({{"bun", -2}});  // số lượng âm
        assert(false);
    } catch (const InvalidDataException&) {
    }
    assert(inv.stock("bun") == 5);

    inv.consume({});  // yêu cầu rỗng: không làm gì
    assert(inv.stock("bun") == 5);

    std::cout << "  [PASS] Test unknown ingredient and bad input\n";
}

// ---------- Đọc kho từ file CSV (dữ liệu thật + file lỗi trong tests/data/) ----------
void test_load_inventory_from_sample_file() {
    const Inventory inv = CsvStorage::loadInventory(pos_test::kData + "inventory.csv");
    assert(inv.stock("ga") == 3);

    std::cout << "  [PASS] Test load inventory from sample file\n";
}

void test_load_inventory_negative_file() {
    try {
        CsvStorage::loadInventory(pos_test::kTestData + "inventory_negative.csv");
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 2);  // lỗi nằm ở dòng 2
    }

    std::cout << "  [PASS] Test load inventory negative file\n";
}

void test_load_inventory_duplicate_file() {
    try {
        CsvStorage::loadInventory(pos_test::kTestData + "inventory_duplicate.csv");
        assert(false);
    } catch (const DataFileException& e) {
        assert(e.line() == 3);  // dòng thứ hai của cùng một nguyên liệu
    }

    std::cout << "  [PASS] Test load inventory duplicate file\n";
}

int main() {
    std::cout << "== test_inventory\n";
    test_set_and_read_stock();
    test_consume_success_deducts_all();
    test_consume_exact_boundary_and_one_over();
    test_strong_guarantee_failure_changes_nothing();
    test_duplicate_requirements_are_aggregated();
    test_unknown_ingredient_and_bad_input();
    test_load_inventory_from_sample_file();
    test_load_inventory_negative_file();
    test_load_inventory_duplicate_file();
    std::cout << "  => TAT CA TEST INVENTORY DAT\n";
    return 0;
}
