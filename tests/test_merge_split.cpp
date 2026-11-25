#include "test_utils.hpp"

#include "BillingService.h"
#include "OrderService.h"

int main() {
    Menu menu = makeMenu();
    TableManager tables = makeTables();
    BillingService billing;
    OrderService service(menu, tables, billing);

    service.openTable("T01");
    service.openTable("T02");
    service.addItem("T01", "F01", 60);
    service.addItem("T02", "F01", 60);

    bool caught = false;
    try { service.mergeTables("T02", "T01"); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "gop that bai khi tong so luong vuot 99");
    check(service.orderOf("T01").lines()[0].quantity() == 60 && service.orderOf("T02").lines()[0].quantity() == 60,
          "gop loi thi hai order giu nguyen");
    check(tables.get("T02").status() == TableStatus::Occupied && service.openOrderCount() == 2,
          "gop loi thi trang thai ban va so order giu nguyen");

    caught = false;
    try { service.mergeTables("T01", "T01"); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong gop ban voi chinh no");

    caught = false;
    try { service.mergeTables("T03", "T01"); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong gop ban dang trong");

    service.removeLine("T02", "F01");
    service.addItem("T02", "D01", 2);
    service.mergeTables("T02", "T01");
    check(tables.get("T02").status() == TableStatus::Merged, "ban nguon chuyen sang trang thai da gop");
    check(service.openOrderCount() == 1, "gop thanh cong thi con mot order");
    check(service.orderOf("T02").id() == service.orderOf("T01").id(), "ban nguon cung tro den order dich");
    check(service.orderOf("T01").lines().size() == 2, "order dich nhan du mon cua hai ban");

    caught = false;
    try { service.splitLines("T01", "T03", {"F01", "NOPE"}); }
    catch (const NotFoundException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "tach mon khong ton tai bi tu choi");
    check(tables.get("T03").status() == TableStatus::Free && service.openOrderCount() == 1,
          "tach loi thi ban dich va order giu nguyen");

    caught = false;
    try { service.splitLines("T01", "T03", {"F01", "D01"}); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong tach het tat ca mon khoi order nguon");

    caught = false;
    try { service.splitLines("T01", "T01", {"D01"}); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong tach sang chinh ban nguon");

    caught = false;
    try { service.splitLines("T01", "T02", {"D01"}); }
    catch (const TableOccupiedException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong tach sang ban khong trong");

    service.splitLines("T01", "T03", {"D01"});
    check(service.openOrderCount() == 2 && tables.get("T03").status() == TableStatus::Occupied,
          "tach thanh cong tao order moi va chiem ban dich");
    check(service.orderOf("T03").lines().size() == 1 && service.orderOf("T01").lines().size() == 1,
          "mon duoc chuyen sang order moi");
    return finishTest("test_merge_split");
}
