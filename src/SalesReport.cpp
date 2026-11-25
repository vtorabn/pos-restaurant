#include "SalesReport.h"

#include <algorithm>
#include <map>
#include <numeric>

Money SalesReport::totalRevenue() const {
    return std::accumulate(bills_.begin(), bills_.end(), Money(),
                           [](Money acc, const Bill& b) { return acc + b.total(); });
}

Money SalesReport::totalDiscount() const {
    return std::accumulate(bills_.begin(), bills_.end(), Money(),
                           [](Money acc, const Bill& b) { return acc + b.discount(); });
}

std::vector<SalesReport::ItemSales> SalesReport::topItems(std::size_t n) const {
    // Bước 1: cộng dồn số lượng và doanh thu theo mã món
    std::map<std::string, ItemSales> byItem;
    for (const Bill& bill : bills_) {
        for (const BillLine& line : bill.lines()) {
            ItemSales& s = byItem[line.itemId()];
            s.itemId = line.itemId();
            s.itemName = line.itemName();
            s.quantity += line.quantity();
            s.revenue += line.total();
        }
    }
    // Bước 2: chuyển sang vector rồi sắp xếp giảm dần theo số lượng
    std::vector<ItemSales> sales;
    for (const auto& [id, s] : byItem) sales.push_back(s);
    std::sort(sales.begin(), sales.end(), [](const ItemSales& a, const ItemSales& b) {
        if (a.quantity != b.quantity) return a.quantity > b.quantity;
        return a.itemId < b.itemId;
    });
    if (sales.size() > n) sales.resize(n);  // chỉ giữ n món đầu
    return sales;
}
