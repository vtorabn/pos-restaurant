// Unit test cho Bill, BillLine và BillingService.
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

#include "Bill.h"
#include "BillingService.h"
#include "Exceptions.h"
#include "IPromotion.h"
#include "test_utils.hpp"

using namespace pos;
using pos_test::MutableItem;

namespace {
// Khuyến mãi vi phạm hợp đồng: giảm nhiều hơn tạm tính.
struct GreedyPromotion final : IPromotion {
    const std::string& code() const noexcept override { return code_; }
    std::string describe() const override { return "tham lam"; }
    Money discount(const Order& o) const override { return o.subtotal() + Money(1); }
    std::string code_ = "GREEDY";
};
}  // namespace

void test_bill_without_promotion() {
    const Menu menu = pos_test::buildSampleMenu();
    Order order("O1", "T01");
    order.addLine(menu.get("F01"), 2);
    order.addLine(menu.get("D01"), 3);

    const Bill bill = BillingService{}.createBill(order, nullptr, "B0001", "2026-01-01 10:00:00");
    assert(bill.subtotal() == Money(125000));
    assert(bill.discount() == Money(0));
    assert(bill.total() == Money(125000));
    assert(bill.lines().size() == 2);
    assert(bill.promoCode().empty());

    std::cout << "  [PASS] Test bill without promotion\n";
}

void test_bill_with_percent_promotion() {
    const Menu menu = pos_test::buildSampleMenu();
    Order order("O1", "T01");
    order.addLine(menu.get("F01"), 3);

    const PercentPromotion promo("GIAM10", 10);
    const Bill bill = BillingService{}.createBill(order, &promo, "B0002", "t");
    assert(bill.subtotal() == Money(165000));
    assert(bill.discount() == Money(16500));
    assert(bill.total() == bill.subtotal() - bill.discount());  // bất biến: tổng = tạm tính - giảm giá
    assert(bill.promoCode() == "GIAM10");

    std::cout << "  [PASS] Test bill with percent promotion\n";
}

// Hóa đơn là ảnh chụp: đổi giá menu hoặc sửa order sau đó không làm đổi hóa đơn.
void test_bill_is_a_snapshot() {
    MutableItem item("M1", "Mon", 10000);
    Order order("O1", "T01");
    order.addLine(item, 2);

    const Bill bill = BillingService{}.createBill(order, nullptr, "B1", "t");
    item.setPrice(99999);    // menu đổi giá
    order.addLine(item, 5);  // order tiếp tục thay đổi

    assert(bill.total() == Money(20000));
    assert(bill.lines()[0].itemName() == "Mon");

    std::cout << "  [PASS] Test bill is a snapshot\n";
}

void test_billing_rejects_empty_order_and_greedy_promotion() {
    const Menu menu = pos_test::buildSampleMenu();

    Order empty("O1", "T01");
    try {
        BillingService{}.createBill(empty, nullptr, "B1", "t");
        assert(false);
    } catch (const InvalidOrderException&) {
    }

    Order order("O2", "T01");
    order.addLine(menu.get("F01"), 1);
    const GreedyPromotion greedy;
    try {
        BillingService{}.createBill(order, &greedy, "B1", "t");
        assert(false);
    } catch (const InvalidPromotionException&) {
    }

    std::cout << "  [PASS] Test billing rejects empty order and greedy promotion\n";
}

// Bất biến của Bill/BillLine được kiểm tra ngay trong constructor.
void test_bill_constructor_enforces_invariants() {
    const std::vector<BillLine> lines{BillLine("F01", "Pho", 1, Money(55000))};

    Bill exact("B1", "t", "O1", {"T01"}, lines, "", Money(55000));  // giảm đúng bằng tạm tính: được
    assert(exact.total() == Money(0));

    try { Bill("B1", "t", "O1", {"T01"}, lines, "X", Money(55001)); assert(false); }
    catch (const InvalidPromotionException&) {}   // giảm quá tạm tính
    try { Bill("B1", "t", "O1", {"T01"}, {}, "", Money(0)); assert(false); }
    catch (const InvalidDataException&) {}        // không có dòng nào
    try { Bill("", "t", "O1", {"T01"}, lines, "", Money(0)); assert(false); }
    catch (const InvalidDataException&) {}        // mã hóa đơn rỗng
    try { Bill("B1", "t", "O1", {}, lines, "", Money(0)); assert(false); }
    catch (const InvalidDataException&) {}        // không có bàn
    try { BillLine("F01", "Pho", 0, Money(1)); assert(false); }
    catch (const InvalidDataException&) {}        // số lượng 0
    try { BillLine("F01", "Pho", 100, Money(1)); assert(false); }
    catch (const InvalidDataException&) {}        // số lượng 100

    std::cout << "  [PASS] Test bill constructor enforces invariants\n";
}

void test_bill_to_string_contains_key_figures() {
    const Menu menu = pos_test::buildSampleMenu();
    Order order("O1", "T01");
    order.addLine(menu.get("F02"), 2);

    const PercentPromotion promo("GIAM10", 10);
    const std::string text = BillingService{}.createBill(order, &promo, "B0007", "2026-01-01").toString();
    assert(text.find("B0007") != std::string::npos);
    assert(text.find("100.000 VND") != std::string::npos);  // tạm tính
    assert(text.find("10.000 VND") != std::string::npos);   // giảm giá
    assert(text.find("90.000 VND") != std::string::npos);   // tổng cộng

    std::cout << "  [PASS] Test bill toString contains key figures\n";
}

int main() {
    std::cout << "== test_billing\n";
    test_bill_without_promotion();
    test_bill_with_percent_promotion();
    test_bill_is_a_snapshot();
    test_billing_rejects_empty_order_and_greedy_promotion();
    test_bill_constructor_enforces_invariants();
    test_bill_to_string_contains_key_figures();
    std::cout << "  => TAT CA TEST BILLING DAT\n";
    return 0;
}
