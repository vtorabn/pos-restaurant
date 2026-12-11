#include "Report.h"
#include <algorithm>
#include <numeric>

namespace report {
Money totalRevenue(const std::vector<Bill>& bills) {
    return std::accumulate(bills.begin(), bills.end(), Money{}, [](Money s, const Bill& b) { return s + b.total; });
}

std::vector<std::pair<std::string, int>> topItems(const std::vector<Bill>& bills, std::size_t n) {
    std::map<std::string, int> count;
    for (const auto& b : bills)
        for (const auto& l : b.lines) count[l.name] += l.qty;
    std::vector<std::pair<std::string, int>> v(count.begin(), count.end());
    std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.second != b.second ? a.second > b.second : a.first < b.first; });
    if (v.size() > n) v.erase(v.begin() + static_cast<long>(n), v.end());
    return v;
}
}
