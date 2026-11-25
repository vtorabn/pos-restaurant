#include "test_utils.hpp"

#include "CsvStorage.h"
#include "SalesReport.h"

int main() {
    SalesReport report(CsvStorage::loadBills("data/bills_sample.csv"));
    check(report.billCount() == 2, "co 2 hoa don mau");
    check(report.totalRevenue() == Money(300000), "doanh thu bang 300.000 VND");
    check(report.totalDiscount() == Money(20000), "tong giam gia bang 20.000 VND");

    const auto top = report.topItems(2);
    check(top.size() == 2 && top[0].itemId == "F02" && top[0].quantity == 4, "mon ban chay nhat dung");
    check(top.size() == 2 && top[1].itemId == "D01", "khi hoa so luong thi sap xep theo ma mon");
    check(report.topItems(0).empty(), "top 0 mon tra danh sach rong");
    check(report.topItems(100).size() == 3, "top lon hon so mon hien co");
    check(SalesReport({}).totalRevenue() == Money(0), "bao cao khong co hoa don co doanh thu 0");
    return finishTest("test_report");
}
