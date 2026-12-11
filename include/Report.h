#pragma once
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "Billing.h"

// Báo cáo doanh thu: thống kê bằng STL (<numeric>, <algorithm>, map) và lambda.
namespace report {
Money totalRevenue(const std::vector<Bill>& bills);
std::vector<std::pair<std::string, int>> topItems(const std::vector<Bill>& bills, std::size_t n);
}
