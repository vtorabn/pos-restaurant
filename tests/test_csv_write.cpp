#include "test_utils.hpp"

#include <cstdio>

#include "CsvStorage.h"

int main() {
    const std::string inventoryPath = "tests/tmp/inventory_test.csv";
    const std::string billPath = "tests/tmp/bills_test.csv";
    std::remove(inventoryPath.c_str());
    std::remove(billPath.c_str());

    Inventory inventory = makeInventory();
    CsvStorage::saveInventory(inventoryPath, inventory);
    check(CsvStorage::loadInventory(inventoryPath).stock("thit bo") == 10, "luu va doc lai ton kho");

    bool caught = false;
    try { CsvStorage::saveInventory("khong_co_thu_muc/x.csv", inventory); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "ghi file vao thu muc khong ton tai thi bao loi");

    Bill first("B0001", "O0001", {"T01", "T02"},
               {BillLine("F01", "Pho bo", 2, Money(55000)), BillLine("D01", "Tra da", 1, Money(5000))},
               "GIAM10", Money(11500));
    Bill second("B0002", "O0002", {"T03"}, {BillLine("F02", "Bun cha", 1, Money(50000))}, "", Money(0));
    CsvStorage::appendBill(billPath, first);
    CsvStorage::appendBill(billPath, second);

    const std::vector<Bill> loaded = CsvStorage::loadBills(billPath);
    check(loaded.size() == 2, "doc lai du 2 hoa don");
    if (loaded.size() == 2) {
        check(loaded[0].id() == "B0001" && loaded[0].lines().size() == 2 && loaded[0].tableIds().size() == 2,
              "hoa don thu nhat khop du lieu");
        check(loaded[0].total() == first.total() && loaded[1].total() == second.total(),
              "tong tien khop sau khi ghi doc");
        check(loaded[0].promoCode() == "GIAM10" && loaded[1].promoCode().empty(),
              "ma khuyen mai khop sau khi ghi doc");
    }

    std::remove(inventoryPath.c_str());
    std::remove(billPath.c_str());
    return finishTest("test_csv_write");
}
