// Unit test cho OrderLine và Order (giá trị sao chép được, đơn giá chốt, trạng thái đã gửi bếp).
#include <cassert>
#include <iostream>
#include <string>

#include "Exceptions.h"
#include "Order.h"
#include "test_utils.hpp"

using namespace pos;
using pos_test::MutableItem;

// Biên số lượng: hợp lệ trong [1,99].
void test_order_line_quantity_boundaries() {
    const Menu menu = pos_test::buildSampleMenu();

    try { OrderLine(menu.get("F01"), 0); assert(false); } catch (const InvalidOrderException&) {}
    try { OrderLine(menu.get("F01"), -3); assert(false); } catch (const InvalidOrderException&) {}
    try { OrderLine(menu.get("F01"), 100); assert(false); } catch (const InvalidOrderException&) {}

    OrderLine low(menu.get("F01"), 1);
    OrderLine high(menu.get("F01"), 99);
    assert(low.quantity() == 1);
    assert(high.quantity() == 99);

    std::cout << "  [PASS] Test order line quantity boundaries\n";
}

void test_add_same_item_merges_quantities() {
    const Menu menu = pos_test::buildSampleMenu();
    Order order("O1", "T01");
    order.addLine(menu.get("F01"), 2);
    order.addLine(menu.get("F01"), 3);
    order.addLine(menu.get("D01"), 1);

    assert(order.lines().size() == 2);
    assert(order.lines()[0].quantity() == 5);
    assert(order.subtotal() == Money(5 * 55000 + 5000));

    std::cout << "  [PASS] Test add same item merges quantities\n";
}

// Gộp vượt 99 bị từ chối và order giữ nguyên (bảo đảm mạnh).
void test_merge_beyond_99_is_rejected() {
    const Menu menu = pos_test::buildSampleMenu();
    Order order("O1", "T01");
    order.addLine(menu.get("F01"), 90);
    const std::string before = pos_test::snapshot(order);

    try {
        order.addLine(menu.get("F01"), 10);  // 100 > 99
        assert(false);
    } catch (const InvalidOrderException&) {
    }
    assert(pos_test::snapshot(order) == before);

    order.addLine(menu.get("F01"), 9);  // đúng biên 99
    assert(order.lines()[0].quantity() == 99);

    std::cout << "  [PASS] Test merge beyond 99 is rejected\n";
}

// Đơn giá chốt tại thời điểm gọi: đổi giá menu sau đó không ảnh hưởng dòng cũ.
void test_unit_price_is_locked_at_order_time() {
    MutableItem item("M1", "Mon doi gia", 1000);
    Order order("O1", "T01");
    order.addLine(item, 2);

    item.setPrice(5000);  // menu đổi giá
    assert(order.lines()[0].unitPrice() == Money(1000));
    assert(order.subtotal() == Money(2000));

    order.addLine(item, 1);  // dòng mới theo giá mới, KHÔNG gộp với dòng giá cũ
    assert(order.lines().size() == 2);
    assert(order.subtotal() == Money(2000 + 5000));

    std::cout << "  [PASS] Test unit price is locked at order time\n";
}

void test_remove_line_rules() {
    const Menu menu = pos_test::buildSampleMenu();
    Order order("O1", "T01");
    order.addLine(menu.get("F01"), 1);
    order.addLine(menu.get("D01"), 1);

    order.removeLine("D01");
    assert(order.lines().size() == 1);

    try { order.removeLine("D01"); assert(false); } catch (const NotFoundException&) {}  // đã xóa rồi
    try { order.removeLine("ZZZ"); assert(false); } catch (const NotFoundException&) {}  // mã lạ

    order.markUnsentLinesSent();
    try { order.removeLine("F01"); assert(false); } catch (const InvalidOrderException&) {}  // đã gửi bếp
    assert(order.lines().size() == 1);

    std::cout << "  [PASS] Test remove line rules\n";
}

void test_sent_flags_and_new_lines_after_sending() {
    const Menu menu = pos_test::buildSampleMenu();
    Order order("O1", "T01");
    assert(order.allLinesSent());  // order rỗng: đúng theo định nghĩa all_of

    order.addLine(menu.get("F01"), 2);
    assert(!order.allLinesSent());
    assert(order.unsentLines().size() == 1);

    order.markUnsentLinesSent();
    assert(order.allLinesSent());
    assert(order.unsentLines().empty());

    order.addLine(menu.get("F01"), 1);  // gọi thêm sau khi đã gửi: tạo dòng MỚI, chưa gửi
    assert(order.lines().size() == 2);
    assert(order.unsentLines().size() == 1);
    assert(order.unsentLines()[0]->quantity() == 1);

    std::cout << "  [PASS] Test sent flags and new lines after sending\n";
}

void test_paid_order_is_frozen() {
    const Menu menu = pos_test::buildSampleMenu();
    Order order("O1", "T01");
    order.addLine(menu.get("F01"), 1);
    order.markPaid();
    assert(order.status() == Order::Status::Paid);

    try { order.addLine(menu.get("F01"), 1); assert(false); } catch (const InvalidOrderException&) {}
    try { order.removeLine("F01"); assert(false); } catch (const InvalidOrderException&) {}
    try { order.markPaid(); assert(false); } catch (const InvalidOrderException&) {}

    std::cout << "  [PASS] Test paid order is frozen\n";
}

// Order là giá trị: sao chép xong thì hai bản độc lập.
void test_order_is_copyable_value() {
    const Menu menu = pos_test::buildSampleMenu();
    Order a("O1", "T01");
    a.addLine(menu.get("F01"), 1);

    Order b = a;
    b.addLine(menu.get("D01"), 1);

    assert(a.lines().size() == 1);
    assert(b.lines().size() == 2);

    std::cout << "  [PASS] Test order is copyable value\n";
}

int main() {
    std::cout << "== test_order\n";
    test_order_line_quantity_boundaries();
    test_add_same_item_merges_quantities();
    test_merge_beyond_99_is_rejected();
    test_unit_price_is_locked_at_order_time();
    test_remove_line_rules();
    test_sent_flags_and_new_lines_after_sending();
    test_paid_order_is_frozen();
    test_order_is_copyable_value();
    std::cout << "  => TAT CA TEST ORDER DAT\n";
    return 0;
}
