#include "test_utils.hpp"

#include "BillingService.h"
#include "OrderService.h"

static void failWhenSaving(const Bill&) {
    throw DataFileException("x.csv", 0, "dia day");
}

static int g_persisted = 0;
static void countWhenSaving(const Bill&) {
    ++g_persisted;
}

int main() {
    Menu menu = makeMenu();
    TableManager tables = makeTables();
    BillingService billing;
    OrderService service(menu, tables, billing);
    service.openTable("T01");
    service.addItem("T01", "F01", 2);

    bool caught = false;
    try { service.checkout("T01", nullptr); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong thanh toan khi con mon chua gui bep");

    service.orderOf("T01").markUnsentLinesSent();
    PercentPromotion tenPercent("GIAM10", 10);
    FixedAmountPromotion fiftyThousand("GIAM50K", Money(50000), Money(200000));
    Bill preview = service.previewCheckout("T01", &fiftyThousand);
    check(preview.id() == "B0001" && preview.discount() == Money(0),
          "xem truoc khuyen mai duoi muc toi thieu khong thay doi hoa don");
    check(service.openOrderCount() == 1 && tables.get("T01").status() == TableStatus::Occupied,
          "xem truoc thanh toan khong dong order hoac giai phong ban");
    check(preview.toString().find("GIAM50K không được áp dụng") != std::string::npos,
          "hoa don xem truoc noi ro khuyen mai khong du dieu kien");

    caught = false;
    try {
        service.checkout("T01", &tenPercent, failWhenSaving);
    } catch (const DataFileException&) {
        caught = true;
    } catch (const std::exception&) {
    }
    check(caught, "loi ghi hoa don duoc truyen len tang goi");
    check(tables.get("T01").status() == TableStatus::Occupied, "ghi hoa don loi thi ban van dang su dung");
    check(service.openOrderCount() == 1, "ghi hoa don loi thi order van duoc giu");

    g_persisted = 0;
    Bill bill = service.checkout("T01", &tenPercent, countWhenSaving);
    check(g_persisted == 1, "ham luu hoa don duoc goi mot lan");
    check(bill.id() == "B0001", "lan thanh toan that bai khong lam mat so hoa don");
    check(tables.get("T01").status() == TableStatus::Free, "thanh toan thanh cong giai phong ban");
    check(service.openOrderCount() == 0, "thanh toan thanh cong dong order");

    caught = false;
    try { service.checkout("T01", nullptr); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong thanh toan lai ban da tra");
    return finishTest("test_checkout");
}
