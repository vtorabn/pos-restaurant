#include "SalesReport.h"

#include <algorithm>
#include <numeric>
#include <unordered_map>

namespace pos {

Money SalesReport::totalRevenue() const {
    return std::accumulate(bills_.begin(), bills_.end(), Money{},
                           [](Money acc, const Bill& b) { return acc + b.total(); });
}

Money SalesReport::totalDiscount() const {
    return std::accumulate(bills_.begin(), bills_.end(), Money{},
                           [](Money acc, const Bill& b) { return acc + b.discount(); });
}

std::vector<SalesReport::ItemSales> SalesReport::topItems(std::size_t n) const {
    std::unordered_map<std::string, ItemSales> byItem;
    for (const Bill& bill : bills_) {
        for (const BillLine& line : bill.lines()) {
            ItemSales& s = byItem[line.itemId()];
            s.itemId = line.itemId();
            s.itemName = line.itemName();
            s.quantity += line.quantity();
            s.revenue += line.total();
        }
    }
    std::vector<ItemSales> sales;
    sales.reserve(byItem.size());
    for (auto& [id, s] : byItem) sales.push_back(std::move(s));

    const std::size_t count = std::min(n, sales.size());
    std::partial_sort(sales.begin(), sales.begin() + static_cast<std::ptrdiff_t>(count), sales.end(),
                      [](const ItemSales& a, const ItemSales& b) {
                          if (a.quantity != b.quantity) return a.quantity > b.quantity;
                          return a.itemId < b.itemId;
                      });
    sales.resize(count);
    return sales;
}

}  // namespace pos
