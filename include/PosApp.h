#pragma once
// PosApp: dựng và nối các đối tượng, chạy vòng lặp lệnh console.
// Không chứa nghiệp vụ: nghiệp vụ nằm ở các service; PosApp chỉ lắp ráp và bắt lỗi ngoài cùng.
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "BillingService.h"
#include "CommandRegistry.h"
#include "Inventory.h"
#include "KitchenCommands.h"
#include "KitchenLogObserver.h"
#include "KitchenService.h"
#include "Menu.h"
#include "MenuCommands.h"
#include "OrderCommands.h"
#include "OrderService.h"
#include "PromotionFactory.h"
#include "Staff.h"
#include "Table.h"

struct PosConfig {
    std::string dataDir = "data";    // chứa menu.csv, tables.csv, inventory.csv, promotions.csv
    std::string outDir = "output";   // chứa bills.csv, kitchen_log.txt, inventory_state.csv, session_state.csv
};

class PosApp {
public:
    explicit PosApp(const PosConfig& config, std::ostream& out);
    PosApp(const PosApp&) = delete;
    PosApp& operator=(const PosApp&) = delete;

    void load();  // nạp dữ liệu, dựng đối tượng, đăng ký lệnh (DataFileException nếu lỗi)
    // Bộ xử lý dòng lệnh nội bộ, chủ yếu dùng kiểm thử CommandRegistry.
    // Người dùng cuối thao tác qua runMenu(), không cần nhập các lệnh này.
    void run(std::istream& in, bool echo);
    // Menu số dành cho người dùng; scripted=true dùng data/demo_script.txt theo cùng luồng lựa chọn.
    void runMenu(std::istream& in, bool scripted = false);
    void saveState();     // ghi tồn kho và phiên làm việc đang mở
    void restoreState();  // đọc lại tồn kho từ outDir/inventory_state.csv

    const std::vector<std::unique_ptr<Staff>>& staff() const { return staff_; }

private:
    std::string dataPath(const std::string& file) const { return config_.dataDir + "/" + file; }
    std::string outPath(const std::string& file) const { return config_.outDir + "/" + file; }

    PosConfig config_;
    std::ostream& out_;
    Menu menu_;
    TableManager tables_;
    Inventory inventory_;
    PromotionFactory promotionFactory_;
    BillingService billing_;
    std::vector<std::unique_ptr<Staff>> staff_;   // container đa hình, sở hữu nhân viên
    std::unique_ptr<KitchenLogObserver> kitchenLog_;
    Chef* chef_ = nullptr;  // con trỏ không sở hữu; đối tượng do staff_ sở hữu
    std::unique_ptr<OrderService> orders_;
    std::unique_ptr<KitchenService> kitchen_;
    std::unique_ptr<MenuCommands> menuCommands_;
    std::unique_ptr<OrderCommands> orderCommands_;
    std::unique_ptr<KitchenCommands> kitchenCommands_;
    CommandRegistry registry_;
    bool loaded_ = false;
};
