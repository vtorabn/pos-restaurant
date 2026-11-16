// Unit test cho OrderService: UC1 (mở bàn) và UC2 (gọi món / xóa món).
#include <cassert>
#include <iostream>
#include <string>

#include "Exceptions.h"
#include "test_utils.hpp"

using namespace pos;
using pos_test::Fixture;

// ---------- UC1: mở bàn ----------
void test_uc1_open_table_success() {
    Fixture f;
    Order& order = f.orders.openTable("T01");
    assert(f.tables.get("T01").status() == TableStatus::Occupied);
    assert(order.id() == "O0001");
    assert(f.orders.openOrderCount() == 1);
    assert(f.orders.openTable("T02").id() == "O0002");

    std::cout << "  [PASS] Test UC1 open table success\n";
}

// Mọi lần mở bàn lỗi đều không được làm đổi trạng thái, kể cả bộ đếm mã order.
void test_uc1_open_table_errors_leave_state_unchanged() {
    Fixture f;
    f.orders.openTable("T01");
    const std::string before = pos_test::snapshot(f.tables);

    try {
        f.orders.openTable("T01");  // bàn đang dùng
        assert(false);
    } catch (const TableOccupiedException&) {
    }
    try {
        f.orders.openTable("T99");  // bàn không tồn tại
        assert(false);
    } catch (const NotFoundException&) {
    }

    assert(pos_test::snapshot(f.tables) == before);
    assert(f.orders.openOrderCount() == 1);
    assert(f.orders.openTable("T02").id() == "O0002");  // số order không bị "đốt" bởi lần lỗi

    std::cout << "  [PASS] Test UC1 open table errors leave state unchanged\n";
}

// ---------- UC2: gọi món ----------
void test_uc2_add_items_and_subtotal() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.addItem("T01", "F01", 2);
    f.orders.addItem("T01", "C01", 1);
    f.orders.addItem("T01", "F01", 1);  // gộp vào dòng F01

    const Order& o = f.orders.orderOf("T01");
    assert(o.lines().size() == 2);
    assert(o.subtotal() == Money(3 * 55000 + 76500));

    std::cout << "  [PASS] Test UC2 add items and subtotal\n";
}

void test_uc2_add_item_errors() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.addItem("T01", "F01", 1);
    const std::string before = pos_test::snapshot(f.orders.orderOf("T01"));

    try { f.orders.addItem("T01", "F01", 0); assert(false); } catch (const InvalidOrderException&) {}    // biên dưới
    try { f.orders.addItem("T01", "F01", 100); assert(false); } catch (const InvalidOrderException&) {}  // biên trên
    try { f.orders.addItem("T01", "NOPE", 1); assert(false); } catch (const NotFoundException&) {}       // món không có
    try { f.orders.addItem("T02", "F01", 1); assert(false); } catch (const InvalidOrderException&) {}    // bàn chưa mở
    try { f.orders.addItem("T99", "F01", 1); assert(false); } catch (const NotFoundException&) {}        // bàn không có

    assert(pos_test::snapshot(f.orders.orderOf("T01")) == before);  // order không đổi

    std::cout << "  [PASS] Test UC2 add item errors\n";
}

void test_uc2_remove_line() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.addItem("T01", "F01", 1);
    f.orders.addItem("T01", "D01", 1);

    f.orders.removeLine("T01", "D01");
    assert(f.orders.orderOf("T01").lines().size() == 1);

    try { f.orders.removeLine("T01", "D01"); assert(false); } catch (const NotFoundException&) {}      // đã xóa
    try { f.orders.removeLine("T02", "F01"); assert(false); } catch (const InvalidOrderException&) {}  // bàn chưa mở

    std::cout << "  [PASS] Test UC2 remove line\n";
}

void test_order_of_unopened_or_unknown_table() {
    Fixture f;
    try { f.orders.orderOf("T01"); assert(false); } catch (const InvalidOrderException&) {}  // chưa mở
    try { f.orders.orderOf("T99"); assert(false); } catch (const NotFoundException&) {}      // không có bàn

    std::cout << "  [PASS] Test order of unopened or unknown table\n";
}

int main() {
    std::cout << "== test_order_service\n";
    test_uc1_open_table_success();
    test_uc1_open_table_errors_leave_state_unchanged();
    test_uc2_add_items_and_subtotal();
    test_uc2_add_item_errors();
    test_uc2_remove_line();
    test_order_of_unopened_or_unknown_table();
    std::cout << "  => TAT CA TEST ORDER SERVICE DAT\n";
    return 0;
}
