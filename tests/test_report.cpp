// Unit test cho SalesReport (UC6 - thống kê) trên dữ liệu mẫu data/bills_sample.csv.
#include <cassert>
#include <iostream>
#include <string>

#include "CsvStorage.h"
#include "SalesReport.h"
#include "test_utils.hpp"

using namespace pos;

void test_report_matches_hand_calculation() {
    // B0001 = 120.000 (không KM); B0002 = 200.000 - 20.000 = 180.000
    const SalesReport report(CsvStorage::loadBills(pos_test::kData + "bills_sample.csv"));
    assert(report.billCount() == 2);
    assert(report.totalRevenue() == Money(300000));
    assert(report.totalDiscount() == Money(20000));

    std::cout << "  [PASS] Test report matches hand calculation\n";
}

void test_top_items_ordering_and_tie_break() {
    const SalesReport report(CsvStorage::loadBills(pos_test::kData + "bills_sample.csv"));
    const auto top = report.topItems(3);
    assert(top.size() == 3);
    assert(top[0].itemId == "F02");  // 4 phần
    assert(top[0].quantity == 4);
    assert(top[0].revenue == Money(200000));
    assert(top[1].itemId == "D01");  // hòa 2 phần với F01 -> mã nhỏ hơn đứng trước
    assert(top[2].itemId == "F01");

    std::cout << "  [PASS] Test top items ordering and tie break\n";
}

void test_top_items_boundaries() {
    const SalesReport report(CsvStorage::loadBills(pos_test::kData + "bills_sample.csv"));
    assert(report.topItems(0).empty());
    assert(report.topItems(1).size() == 1);
    assert(report.topItems(100).size() == 3);  // N lớn hơn số món: trả về tất cả

    std::cout << "  [PASS] Test top items boundaries\n";
}

void test_empty_report_is_zero() {
    const SalesReport report(
        CsvStorage::loadBills("/khong/co/file/bills.csv"));  // chưa có file => rỗng
    assert(report.billCount() == 0);
    assert(report.totalRevenue() == Money(0));
    assert(report.totalDiscount() == Money(0));
    assert(report.topItems(5).empty());

    std::cout << "  [PASS] Test empty report is zero\n";
}

int main() {
    std::cout << "== test_report\n";
    test_report_matches_hand_calculation();
    test_top_items_ordering_and_tie_break();
    test_top_items_boundaries();
    test_empty_report_is_zero();
    std::cout << "  => TAT CA TEST REPORT DAT\n";
    return 0;
}
