#include "test_utils.hpp"

#include "BillingService.h"
#include "OrderService.h"

int main() {
    Menu menu = makeMenu();
    TableManager tables = makeTables();
    BillingService billing;
    OrderService service(menu, tables, billing);

    Order& order = service.openTable("T01");
    check(order.id() == "O0001", "mo ban tao ma order moi");
    check(tables.get("T01").status() == TableStatus::Occupied, "mo ban chuyen trang thai sang dang dung");

    bool caught = false;
    try { service.openTable("T01"); }
    catch (const TableOccupiedException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong mo ban dang su dung");

    caught = false;
    try { service.openTable("T99"); }
    catch (const NotFoundException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong mo ban khong ton tai");

    caught = false;
    try { service.addItem("T02", "F01", 1); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong goi mon tai ban chua mo order");

    caught = false;
    try { service.addItem("T01", "NOPE", 1); }
    catch (const NotFoundException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "goi ma mon khong ton tai bi tu choi");

    service.addItem("T01", "F01", 2);
    check(service.orderOf("T01").lines().size() == 1, "OrderService them mon vao order");
    service.removeLine("T01", "F01");
    check(service.orderOf("T01").empty(), "OrderService xoa dong chua gui bep");
    check(service.openOrderCount() == 1, "so order dang mo duoc cap nhat");
    return finishTest("test_order_service");
}
