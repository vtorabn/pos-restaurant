#pragma once
#include <functional>
#include <vector>

#include "Bill.h"
#include "CommandRegistry.h"
#include "Menu.h"

// Lệnh console cho thực đơn và báo cáo (UC2 xem/tìm/lọc, UC6 thống kê). Không chứa nghiệp vụ:
// chỉ phân tích tham số, gọi Menu/SalesReport và in kết quả.
class MenuCommands {
public:
    using BillSource = std::function<std::vector<Bill>()>;  // nguồn hóa đơn (tách khỏi CsvStorage - DIP)

    MenuCommands(const Menu& menu, BillSource billSource) : menu_(menu), billSource_(billSource) {}
    void registerOn(CommandRegistry& registry);

private:
    const Menu& menu_;
    BillSource billSource_;
};
