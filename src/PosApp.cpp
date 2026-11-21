#include "PosApp.h"

#include <filesystem>
#include <iostream>
#include <set>
#include <stdexcept>

#include "CsvStorage.h"
#include "Exceptions.h"
#include "StringUtil.h"

namespace pos {

namespace fs = std::filesystem;

PosApp::PosApp(PosConfig config, std::ostream& out) : config_(std::move(config)), out_(out) {}

std::string PosApp::dataPath(const std::string& file) const { return (fs::path(config_.dataDir) / file).string(); }
std::string PosApp::outPath(const std::string& file) const { return (fs::path(config_.outDir) / file).string(); }

void PosApp::load() {
    std::error_code ec;
    fs::create_directories(config_.outDir, ec);
    if (ec) throw DataFileException(config_.outDir, 0, "không tạo được thư mục đầu ra: " + ec.message());

    menu_ = CsvStorage::loadMenu(dataPath("menu.csv"), itemFactory_);
    tables_ = CsvStorage::loadTables(dataPath("tables.csv"));
    const std::string statePath = outPath("inventory_state.csv");
    inventory_ = (config_.resumeInventory && fs::exists(statePath))
                     ? CsvStorage::loadInventory(statePath)
                     : CsvStorage::loadInventory(dataPath("inventory.csv"));
    CsvStorage::loadPromotions(dataPath("promotions.csv"), promotionFactory_);

    // Nhân viên: dữ liệu mẫu cố định trong mã (quyết định thiết kế: không có file staff.csv).
    auto waiter1 = std::make_unique<Waiter>("W01", "Lan");
    waiter1->assignTable("T01");
    waiter1->assignTable("T02");
    auto waiter2 = std::make_unique<Waiter>("W02", "Minh");
    waiter2->assignTable("T03");
    staff_.clear();
    staff_.push_back(std::move(waiter1));
    staff_.push_back(std::move(waiter2));
    staff_.push_back(std::make_unique<Chef>("C01", "Hùng"));
    Chef* chef = nullptr;
    for (const auto& s : staff_) {
        if (auto* c = dynamic_cast<Chef*>(s.get())) chef = c;
    }

    kitchenLog_ = std::make_unique<KitchenLogObserver>(outPath("kitchen_log.txt"));

    const std::string timestamp = config_.fixedTimestamp;
    OrderService::ClockFn clock;
    if (!timestamp.empty()) clock = [timestamp] { return timestamp; };
    orders_ = std::make_unique<OrderService>(menu_, tables_, billing_, clock);

    const std::string billsPath = outPath("bills.csv");
    const auto existingBills = CsvStorage::loadBills(billsPath);  // để đánh số hóa đơn tiếp nối
    std::set<std::string> billIds;
    for (const Bill& b : existingBills) billIds.insert(b.id());
    orders_->setNextBillNumber(static_cast<int>(billIds.size()) + 1);

    kitchen_ = std::make_unique<KitchenService>(inventory_);
    for (const auto& s : staff_) {  // cross-cast: mọi nhân viên là observer thì được gắn
        if (auto* observer = dynamic_cast<IOrderObserver*>(s.get())) kitchen_->attach(observer);
    }
    kitchen_->attach(kitchenLog_.get());

    menuCommands_ = std::make_unique<MenuCommands>(menu_, [billsPath] { return CsvStorage::loadBills(billsPath); });
    orderCommands_ = std::make_unique<OrderCommands>(
        *orders_, tables_, promotionFactory_, [billsPath](const Bill& bill) { CsvStorage::appendBill(billsPath, bill); });
    kitchenCommands_ = std::make_unique<KitchenCommands>(*kitchen_, *orders_, *chef, inventory_);

    registry_ = CommandRegistry{};
    menuCommands_->registerOn(registry_);
    orderCommands_->registerOn(registry_);
    kitchenCommands_->registerOn(registry_);
    registry_.add("staff", "staff", "Liệt kê nhân viên (gọi describe() đa hình)", 0,
                  [this](const auto&, std::ostream& out) {
                      for (const auto& s : staff_) out << "  " << s->describe() << '\n';
                  });
    registry_.add("save", "save", "Lưu tồn kho hiện tại ra output/inventory_state.csv", 0,
                  [this](const auto&, std::ostream& out) {
                      saveState();
                      out << "Đã lưu tồn kho vào " << outPath("inventory_state.csv") << '\n';
                  });
    registry_.add("help", "help", "Hiện danh sách lệnh", 0,
                  [this](const auto&, std::ostream& out) { registry_.printHelp(out); });
    registry_.add("quit", "quit", "Lưu tồn kho và thoát", 0, [](const auto&, std::ostream&) {});
    loaded_ = true;
}

void PosApp::saveState() { CsvStorage::saveInventory(outPath("inventory_state.csv"), inventory_); }

int PosApp::run(std::istream& in, InputMode mode) {
    if (!loaded_) throw std::logic_error("PosApp::run gọi trước load()");
    out_ << "=== POS Nhà hàng (gõ 'help' để xem lệnh, 'quit' để thoát) ===\n";
    std::string line;
    while (true) {
        if (mode == InputMode::Interactive) out_ << "pos> " << std::flush;
        if (!std::getline(in, line)) break;
        const std::string text = util::trim(line);
        if (mode == InputMode::Script) {
            if (text.empty()) continue;
            if (text.front() == '#') { out_ << text << '\n'; continue; }
            out_ << "pos> " << text << '\n';
        }
        if (text.empty()) continue;
        if (util::toLowerAscii(text) == "quit" || util::toLowerAscii(text) == "exit") break;
        // try/catch ngoài cùng của vòng lặp: lỗi nghiệp vụ được báo rõ, trạng thái đã được service bảo toàn.
        try {
            registry_.execute(text, out_);
        } catch (const PosException& e) {
            out_ << "LỖI: " << e.what() << '\n';
        } catch (const std::exception& e) {
            out_ << "LỖI HỆ THỐNG: " << e.what() << '\n';
        }
    }
    saveState();
    out_ << "Đã lưu tồn kho. Tạm biệt.\n";
    return 0;
}

}  // namespace pos
