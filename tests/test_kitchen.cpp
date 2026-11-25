#include "test_utils.hpp"

#include "KitchenService.h"

int main() {
    Menu menu = makeMenu();
    Order order("O1", "T01");
    order.addLine(menu.get("F02"), 2);

    Inventory stock = makeInventory();
    KitchenService kitchen(stock);
    CountingObserver counter;
    ThrowingObserver broken;
    kitchen.attach(&broken);
    kitchen.attach(&counter);
    kitchen.attach(&counter);

    bool caught = false;
    try { kitchen.attach(nullptr); }
    catch (const InvalidDataException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "attach tu choi observer null");

    KitchenTicket ticket = kitchen.submit(order);
    check(ticket.id() == "K0001", "phieu bep co ma tu dong");
    check(stock.stock("bun") == 1, "gui bep tru kho nguyen lieu");
    check(order.allLinesSent(), "gui bep danh dau cac mon da gui");
    check(counter.count == 1, "observer hop le nhan mot thong bao");
    check(kitchen.lastObserverErrors().size() == 1, "loi observer duoc co lap va ghi nhan");

    caught = false;
    try { kitchen.submit(order); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong gui lai khi khong con mon moi");

    order.addLine(menu.get("F02"), 5);
    caught = false;
    try { kitchen.submit(order); }
    catch (const OutOfIngredientException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "gui bep tu choi khi thieu nguyen lieu");
    check(stock.stock("bun") == 1, "gui bep that bai thi kho khong thay doi");
    check(!order.allLinesSent() && counter.count == 1, "gui bep that bai thi order va observer khong thay doi");

    kitchen.detach(&broken);
    kitchen.detach(&counter);
    return finishTest("test_kitchen");
}
