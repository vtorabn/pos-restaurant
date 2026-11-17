// Unit test cho UC5 - thanh toán (OrderService::checkout): thành công, lỗi và rollback.
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Exceptions.h"
#include "test_utils.hpp"

using namespace pos;
using pos_test::Fixture;
using pos_test::snapshot;

namespace {
// Gọi món rồi gửi bếp (điều kiện bắt buộc trước khi thanh toán).
void orderAndSend(Fixture& f, const std::string& table, const std::string& item, int qty) {
    f.orders.addItem(table, item, qty);
    f.kitchen.submit(f.orders.orderOf(table));
}

// Khuyến mãi "tham lam": cố tình vi phạm hợp đồng bằng cách giảm nhiều hơn tạm tính.
struct GreedyPromotion final : IPromotion {
    const std::string& code() const noexcept override { return code_; }
    std::string describe() const override { return "tham lam"; }
    Money discount(const Order& o) const override { return o.subtotal() + Money(1); }
    std::string code_ = "G";
};
}  // namespace

void test_checkout_success_without_promotion() {
    Fixture f;
    f.orders.openTable("T01");
    orderAndSend(f, "T01", "F01", 2);

    const Bill bill = f.orders.checkout("T01", nullptr);
    assert(bill.id() == "B0001");
    assert(bill.total() == Money(110000));
    assert(bill.timestamp() == "2026-01-01 00:00:00");
    assert(f.tables.get("T01").status() == TableStatus::Free);  // bàn được trả
    assert(f.orders.openOrderCount() == 0);

    try {
        f.orders.orderOf("T01");  // bàn đã trả nên không còn order
        assert(false);
    } catch (const InvalidOrderException&) {
    }

    std::cout << "  [PASS] Test checkout success without promotion\n";
}

void test_checkout_with_promotion_and_persist_called_once() {
    Fixture f;
    f.orders.openTable("T01");
    orderAndSend(f, "T01", "F01", 3);

    const PercentPromotion promo("GIAM10", 10);
    std::vector<std::string> persisted;
    const Bill bill = f.orders.checkout("T01", &promo, [&](const Bill& b) { persisted.push_back(b.id()); });

    assert(bill.discount() == Money(16500));
    assert(bill.total() == Money(148500));
    assert(persisted.size() == 1);  // hàm lưu được gọi đúng một lần
    assert(persisted[0] == bill.id());

    std::cout << "  [PASS] Test checkout with promotion and persist called once\n";
}

// Điều kiện không thỏa: ném lỗi và không để lại tác dụng phụ.
void test_checkout_preconditions_fail_without_side_effects() {
    Fixture f;
    f.orders.openTable("T01");
    const std::string tablesBefore = snapshot(f.tables);

    try { f.orders.checkout("T01", nullptr); assert(false); } catch (const InvalidOrderException&) {}  // order rỗng

    f.orders.addItem("T01", "F01", 1);
    const std::string orderBefore = snapshot(f.orders.orderOf("T01"));
    try { f.orders.checkout("T01", nullptr); assert(false); } catch (const InvalidOrderException&) {}  // chưa gửi bếp
    assert(snapshot(f.orders.orderOf("T01")) == orderBefore);

    try { f.orders.checkout("T02", nullptr); assert(false); } catch (const InvalidOrderException&) {}  // bàn chưa mở
    try { f.orders.checkout("T99", nullptr); assert(false); } catch (const NotFoundException&) {}      // bàn không có

    assert(snapshot(f.tables) == tablesBefore);  // trạng thái bàn không đổi sau mọi lần lỗi
    assert(f.tables.get("T01").status() == TableStatus::Occupied);

    std::cout << "  [PASS] Test checkout preconditions fail without side effects\n";
}

// Hàm lưu hóa đơn ném lỗi => order/bàn giữ nguyên, số hóa đơn không bị "đốt".
void test_checkout_persist_failure_rolls_back() {
    Fixture f;
    f.orders.openTable("T01");
    orderAndSend(f, "T01", "F01", 1);
    const std::string orderBefore = snapshot(f.orders.orderOf("T01"));
    const std::string tablesBefore = snapshot(f.tables);

    const auto failing = [](const Bill&) { throw DataFileException("bills.csv", 0, "ghi that bai"); };
    try {
        f.orders.checkout("T01", nullptr, failing);
        assert(false);
    } catch (const DataFileException&) {
    }

    assert(snapshot(f.orders.orderOf("T01")) == orderBefore);  // order vẫn Open, các dòng như cũ
    assert(snapshot(f.tables) == tablesBefore);                // bàn vẫn Occupied
    assert(f.orders.openOrderCount() == 1);

    const Bill bill = f.orders.checkout("T01", nullptr, [](const Bill&) {});  // thử lại thành công
    assert(bill.id() == "B0001");  // lần lỗi không làm mất số hóa đơn

    std::cout << "  [PASS] Test checkout persist failure rolls back\n";
}

void test_checkout_greedy_promotion_is_rejected() {
    const GreedyPromotion greedy;
    Fixture f;
    f.orders.openTable("T01");
    orderAndSend(f, "T01", "F01", 1);
    const std::string before = snapshot(f.orders.orderOf("T01"));

    try {
        f.orders.checkout("T01", &greedy);
        assert(false);
    } catch (const InvalidPromotionException&) {
    }
    assert(snapshot(f.orders.orderOf("T01")) == before);
    assert(f.tables.get("T01").status() == TableStatus::Occupied);

    std::cout << "  [PASS] Test checkout greedy promotion is rejected\n";
}

void test_checkout_of_merged_tables_frees_all() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.openTable("T02");
    f.orders.addItem("T01", "F01", 1);
    f.orders.addItem("T02", "D01", 1);
    f.orders.mergeTables("T02", "T01");
    f.kitchen.submit(f.orders.orderOf("T01"));

    const Bill bill = f.orders.checkout("T01", nullptr);
    assert(bill.tableIds().size() == 2);
    assert(f.tables.get("T01").status() == TableStatus::Free);
    assert(f.tables.get("T02").status() == TableStatus::Free);  // bàn đã gộp cũng được trả

    f.orders.openTable("T02");  // dùng lại được
    assert(f.tables.get("T02").status() == TableStatus::Occupied);

    std::cout << "  [PASS] Test checkout of merged tables frees all\n";
}

void test_checkout_table_reuse_and_double_checkout() {
    Fixture f;
    f.orders.openTable("T01");
    orderAndSend(f, "T01", "D01", 1);
    f.orders.checkout("T01", nullptr);

    try {
        f.orders.checkout("T01", nullptr);  // thanh toán lần hai
        assert(false);
    } catch (const InvalidOrderException&) {
    }

    f.orders.openTable("T01");
    orderAndSend(f, "T01", "D01", 1);
    assert(f.orders.checkout("T01", nullptr).id() == "B0002");  // số hóa đơn tiếp tục tăng

    std::cout << "  [PASS] Test checkout table reuse and double checkout\n";
}

void test_bill_numbering_can_continue_from_previous_runs() {
    Fixture f;
    f.orders.setNextBillNumber(42);
    f.orders.openTable("T01");
    orderAndSend(f, "T01", "D01", 1);
    assert(f.orders.checkout("T01", nullptr).id() == "B0042");

    try {
        f.orders.setNextBillNumber(0);  // số hóa đơn phải >= 1
        assert(false);
    } catch (const InvalidDataException&) {
    }

    std::cout << "  [PASS] Test bill numbering can continue from previous runs\n";
}

int main() {
    std::cout << "== test_checkout\n";
    test_checkout_success_without_promotion();
    test_checkout_with_promotion_and_persist_called_once();
    test_checkout_preconditions_fail_without_side_effects();
    test_checkout_persist_failure_rolls_back();
    test_checkout_greedy_promotion_is_rejected();
    test_checkout_of_merged_tables_frees_all();
    test_checkout_table_reuse_and_double_checkout();
    test_bill_numbering_can_continue_from_previous_runs();
    std::cout << "  => TAT CA TEST CHECKOUT DAT\n";
    return 0;
}
