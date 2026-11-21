#pragma once
// PosApp: composition root. Dựng và nối các đối tượng, chạy vòng lặp lệnh console.
// Không chứa nghiệp vụ: nghiệp vụ nằm ở các service; PosApp chỉ lắp ráp và bắt lỗi ngoài cùng.
#include <iosfwd>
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
#include "MenuItemFactory.h"
#include "OrderCommands.h"
#include "OrderService.h"
#include "PromotionFactory.h"
#include "Staff.h"
#include "Table.h"

namespace pos {

struct PosConfig {
    std::string dataDir = "data";      // chứa menu.csv, tables.csv, inventory.csv, promotions.csv
    std::string outDir = "output";     // chứa bills.csv, kitchen_log.txt, inventory_state.csv
    std::string fixedTimestamp;        // rỗng: dùng giờ hệ thống; khác rỗng: cố định (demo/kiểm thử lặp lại)
    bool resumeInventory = false;      // true: nạp tồn kho từ outDir/inventory_state.csv nếu có
};

class PosApp {
public:
    enum class InputMode { Interactive, Script };

    explicit PosApp(PosConfig config, std::ostream& out);
    PosApp(const PosApp&) = delete;
    PosApp& operator=(const PosApp&) = delete;

    void load();                                  // nạp dữ liệu, dựng đối tượng, đăng ký lệnh (DataFileException nếu lỗi)
    int run(std::istream& in, InputMode mode);    // vòng lặp lệnh; lỗi nghiệp vụ được in ra và vòng lặp tiếp tục
    void saveState();                             // ghi tồn kho vào outDir/inventory_state.csv

    const std::vector<std::unique_ptr<Staff>>& staff() const noexcept { return staff_; }

private:
    std::string dataPath(const std::string& file) const;
    std::string outPath(const std::string& file) const;

    PosConfig config_;
    std::ostream& out_;
    MenuItemFactory itemFactory_;
    Menu menu_;
    TableManager tables_;
    Inventory inventory_;
    PromotionFactory promotionFactory_;
    BillingService billing_;
    std::vector<std::unique_ptr<Staff>> staff_;   // container đa hình, sở hữu nhân viên
    std::unique_ptr<KitchenLogObserver> kitchenLog_;
    std::unique_ptr<OrderService> orders_;
    std::unique_ptr<KitchenService> kitchen_;     // khai báo sau staff_/kitchenLog_: hủy trước các observer
    std::unique_ptr<MenuCommands> menuCommands_;
    std::unique_ptr<OrderCommands> orderCommands_;
    std::unique_ptr<KitchenCommands> kitchenCommands_;
    CommandRegistry registry_;
    bool loaded_ = false;
};

}  // namespace pos
