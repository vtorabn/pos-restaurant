#pragma once
#include <string>
#include <vector>

#include "Bill.h"

// UC6: thống kê từ danh sách hóa đơn (STL: map, sort + lambda, accumulate - Bài 9).
class SalesReport {
public:
    struct ItemSales {
        std::string itemId;
        std::string itemName;
        int quantity = 0;
        Money revenue;  // tổng tiền dòng (chưa trừ khuyến mãi cấp hóa đơn)
    };

    explicit SalesReport(std::vector<Bill> bills) : bills_(std::move(bills)) {}

    std::size_t billCount() const { return bills_.size(); }
    Money totalRevenue() const;   // tổng "TỔNG CỘNG" của các hóa đơn (sau giảm giá)
    Money totalDiscount() const;
    // N món bán chạy nhất theo số lượng (hòa -> theo mã món tăng dần). n == 0 -> rỗng.
    std::vector<ItemSales> topItems(std::size_t n) const;

private:
    std::vector<Bill> bills_;
};
