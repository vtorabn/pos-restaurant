#include "test_utils.hpp"

#include "BillingService.h"
#include "IPromotion.h"

int main() {
    Menu menu = makeMenu();
    Order order("O-BILL", "T01");
    order.addLine(menu.get("F01"), 2);
    order.addLine(menu.get("D01"), 1);
    BillingService billing;

    Bill noPromotion = billing.createBill(order, nullptr, "B0001");
    check(noPromotion.subtotal() == Money(115000), "BillingService tinh dung tam tinh");
    check(noPromotion.discount() == Money(0), "khong co promotion thi khong giam gia");
    check(noPromotion.total() == Money(115000), "tong hoa don khong khuyen mai");

    PercentPromotion tenPercent("GIAM10", 10);
    Bill discounted = billing.createBill(order, &tenPercent, "B0002");
    check(discounted.discount() == Money(11500), "BillingService goi Strategy de tinh giam gia");
    check(discounted.total() == Money(103500), "tong hoa don sau giam gia");
    check(discounted.lines().size() == 2 && discounted.lines()[0].unitPrice() == Money(55000),
          "hoa don chup lai ten gia so luong cua Order");
    check(order.subtotal() == Money(115000), "lap hoa don khong sua Order goc");

    Order emptyOrder("O-EMPTY", "T02");
    bool caught = false;
    try { billing.createBill(emptyOrder, nullptr, "B0003"); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong lap hoa don tu order rong");
    return finishTest("test_billing");
}
