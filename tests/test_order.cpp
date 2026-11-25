#include "test_utils.hpp"

int main() {
    Menu menu = makeMenu();
    Order order("O1", "T01");
    order.addLine(menu.get("F01"), 2);
    order.addLine(menu.get("F01"), 1);
    check(order.lines().size() == 1 && order.lines()[0].quantity() == 3, "goi trung mon chua gui bep thi cong don");

    bool caught = false;
    try { order.addLine(menu.get("F01"), 0); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "Order tu choi so luong bang 0");

    caught = false;
    try { order.addLine(menu.get("F01"), 100); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "Order tu choi so luong 100");

    caught = false;
    try { order.addLine(menu.get("F01"), 97); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "Order tu choi tong so luong vuot 99");
    check(order.lines()[0].quantity() == 3, "loi so luong khong lam thay doi Order");
    check(order.subtotal() == Money(165000), "tinh tam tinh Order");

    order.markUnsentLinesSent();
    caught = false;
    try { order.removeLine("F01"); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong xoa duoc mon da gui bep");

    order.addLine(menu.get("F01"), 1);
    check(order.lines().size() == 2, "mon moi sau khi gui bep tao dong rieng");
    order.reduceLine("F01", 1);
    check(order.lines().size() == 1 && order.lines()[0].sent() && order.lines()[0].quantity() == 3,
          "giam mon moi chua gui bep khong anh huong dong cu da gui");

    caught = false;
    try { order.removeLine("D01"); }
    catch (const NotFoundException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "xoa mon khong co trong Order bi tu choi");

    ChangingPriceItem changingItem;
    Order secondOrder("O2", "T02");
    secondOrder.addLine(changingItem, 1);
    changingItem.setPrice(99000);
    check(secondOrder.lines()[0].unitPrice() == Money(10000), "don gia duoc chot tai thoi diem goi mon");

    Order drinkOrder("O3", "T03");
    drinkOrder.addLine(menu.get("D01"), 3, Money(15000), "L");
    check(drinkOrder.lines()[0].option() == "L" && drinkOrder.lines()[0].unitPrice() == Money(15000),
          "do uong luu co L va tinh phu thu dung");
    drinkOrder.reduceLine("D01", 1, "L");
    check(drinkOrder.lines().size() == 1 && drinkOrder.lines()[0].quantity() == 2,
          "giam 1 phan chi giam so luong, khong xoa ca dong");
    drinkOrder.reduceLine("D01", 2, "L");
    check(drinkOrder.lines().empty(), "giam het so luong thi moi xoa dong mon");

    return finishTest("test_order");
}
