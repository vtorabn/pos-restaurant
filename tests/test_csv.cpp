#include "test_utils.hpp"

#include "CsvStorage.h"
#include "PromotionFactory.h"
#include "StringUtil.h"

int main() {
    // Các hàm chuỗi được CsvStorage sử dụng để tách và kiểm tra dữ liệu CSV.
    check(trim("  a b \t\r\n") == "a b", "trim bo khoang trang hai dau");
    check(split("a,,b", ',').size() == 3, "split giu truong rong");
    check(toLower("PhO ABC") == "pho abc", "toLower doi chu ASCII");
    check(containsIgnoreCase("Pho Bo", "bo"), "containsIgnoreCase");
    check(parseInt(" 42 ", "x") == 42, "parseInt doc so hop le");
    check(padded("B", 7, 4) == "B0007", "padded them so 0");

    const std::string bad = "tests/data/";
    bool caught = false;
    try { CsvStorage::loadMenu(bad + "menu_bad_header.csv"); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV menu sai tieu de");

    caught = false;
    try { CsvStorage::loadMenu(bad + "menu_bad_columns.csv"); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV menu thieu cot");

    caught = false;
    try { CsvStorage::loadMenu(bad + "menu_bad_price.csv"); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV menu co gia sai");

    caught = false;
    try { CsvStorage::loadMenu(bad + "menu_duplicate_id.csv"); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV menu trung ma mon");

    caught = false;
    try { CsvStorage::loadMenu(bad + "menu_combo_missing_component.csv"); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV combo thieu mon thanh phan");

    caught = false;
    try { CsvStorage::loadMenu(bad + "khong_co_file.csv"); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV bao loi khi file khong ton tai");

    caught = false;
    try { CsvStorage::loadTables(bad + "tables_bad_seats.csv"); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV ban co so cho sai");

    caught = false;
    try { CsvStorage::loadInventory(bad + "inventory_negative.csv"); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV ton kho am");

    caught = false;
    try { CsvStorage::loadInventory(bad + "inventory_duplicate.csv"); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV ton kho trung nguyen lieu");

    caught = false;
    try { CsvStorage::loadInventory(bad + "empty.csv"); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV rong khong co tieu de");

    caught = false;
    try { CsvStorage::loadBills(bad + "bills_inconsistent.csv"); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV hoa don khong nhat quan");

    caught = false;
    try { CsvStorage::loadBills(bad + "bills_discount_too_big.csv"); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV hoa don co giam gia vuot tam tinh");

    PromotionFactory badPromotions;
    caught = false;
    try { CsvStorage::loadPromotions(bad + "promotions_bad_percent.csv", badPromotions); }
    catch (const DataFileException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "CSV khuyen mai co phan tram tren 100");

    caught = false;
    try { parseInt("12abc", "x"); }
    catch (const InvalidDataException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "parseInt tu choi ky tu thua");

    caught = false;
    try { parseInt("", "x"); }
    catch (const InvalidDataException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "parseInt tu choi chuoi rong");

    caught = false;
    try { parseInt("99999999999999999999", "x"); }
    catch (const InvalidDataException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "parseInt tu choi so vuot mien");

    std::string errorText;
    try { CsvStorage::loadMenu(bad + "menu_bad_price.csv"); }
    catch (const DataFileException& e) { errorText = e.what(); }
    check(errorText.find("menu_bad_price.csv:3") != std::string::npos, "thong bao loi co ten file va so dong");
    check(CsvStorage::loadBills(bad + "khong_co_file.csv").empty(), "file hoa don chua ton tai thi danh sach rong");

    const Menu sampleMenu = CsvStorage::loadMenu("data/menu.csv");
    check(sampleMenu.size() == 13, "data/menu.csv co 13 mon");
    check(CsvStorage::loadTables("data/tables.csv").all().size() == 6, "data/tables.csv co 6 ban");
    PromotionFactory promotions;
    CsvStorage::loadPromotions("data/promotions.csv", promotions);
    check(promotions.codes().size() == 3, "data/promotions.csv co 3 ma khuyen mai");
    return finishTest("test_csv");
}
