#pragma once
// ============================================================================
// test_utils.hpp - đồ dùng chung cho các file test (THAY THẾ test_utils.hpp + test_utils.hpp cũ).
//
// Không còn macro TEST / CHECK / CHECK_EQ, không còn Registrar. File này chỉ chứa:
//   1. Các đối tượng dựng sẵn (menu, bàn, kho) để test dùng lại.
//   2. Vài hàm tiện ích cho test file (thư mục tạm, ghi/đọc file).
// Việc kiểm tra kết quả do chính từng file test làm bằng assert(...) của <cassert>.
// ============================================================================
#include <unistd.h>

#include <cassert>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "BillingService.h"
#include "Inventory.h"
#include "KitchenService.h"
#include "Menu.h"
#include "MenuItem.h"
#include "OrderService.h"
#include "Table.h"

// assert() bị vô hiệu hóa nếu biên dịch với -DNDEBUG: khi đó test "đậu" giả. Chặn ngay từ đầu.
#ifdef NDEBUG
#error "Test dùng assert() nên không được biên dịch với -DNDEBUG"
#endif

namespace pos_test {

using namespace pos;

// ---------------------------------------------------------------------------
// Đường dẫn dữ liệu. Makefile/CMake đều định nghĩa sẵn POS_DATA_DIR và POS_TEST_DATA_DIR
// (đường dẫn tuyệt đối tới data/ và tests/data/) nên test chạy đúng dù đứng ở thư mục nào.
// Nếu không có macro thì dùng đường dẫn tương đối "data/" và "tests/data/" (chạy từ thư mục gốc dự án).
// ---------------------------------------------------------------------------
#ifdef POS_DATA_DIR
inline const std::string kData = std::string(POS_DATA_DIR) + "/";
#else
inline const std::string kData = "data/";
#endif

#ifdef POS_TEST_DATA_DIR
inline const std::string kTestData = std::string(POS_TEST_DATA_DIR) + "/";
#else
inline const std::string kTestData = "tests/data/";
#endif

// ---------------------------------------------------------------------------
// Món có giá thay đổi được: dùng để chứng minh "đơn giá được chốt" và hóa đơn là ảnh chụp.
// ---------------------------------------------------------------------------
class MutableItem final : public MenuItem {
public:
    MutableItem(std::string id, std::string name, std::int64_t vnd)
        : MenuItem(std::move(id), std::move(name)), price_(vnd) {}
    ItemKind kind() const override { return ItemKind::Food; }
    Money price() const override { return Money(price_); }
    std::vector<IngredientRequirement> ingredients() const override { return {{"x", 1}}; }
    std::string describe() const override { return "mutable " + id(); }
    void setPrice(std::int64_t vnd) { price_ = vnd; }

private:
    std::int64_t price_;
};

// ---------------------------------------------------------------------------
// Dữ liệu mẫu dựng bằng mã (không phụ thuộc file trong data/).
// ---------------------------------------------------------------------------
inline Menu buildSampleMenu() {
    Menu menu;
    menu.add(std::make_unique<Food>("F01", "Pho bo", Money(55000), 0, 8,
                                    std::vector<IngredientRequirement>{{"banh pho", 1}, {"thit bo", 1}}));
    menu.add(std::make_unique<Food>("F02", "Bun cha", Money(50000), 1, 10,
                                    std::vector<IngredientRequirement>{{"bun", 1}, {"thit heo", 1}}));
    menu.add(std::make_unique<Food>("F03", "Ga nuong", Money(90000), 3, 20,
                                    std::vector<IngredientRequirement>{{"ga", 1}}));
    menu.add(std::make_unique<Drink>("D01", "Tra da", Money(5000), DrinkSize::S,
                                     std::vector<IngredientRequirement>{{"tra", 1}}));
    menu.add(std::make_unique<Drink>("D02", "Ca phe sua", Money(25000), DrinkSize::M,
                                     std::vector<IngredientRequirement>{{"ca phe", 1}, {"sua", 1}}));
    menu.add(std::make_unique<Combo>("C01", "Combo pho ca phe",
                                     std::vector<const MenuItem*>{&menu.get("F01"), &menu.get("D02")}, 10));
    return menu;
}

inline TableManager buildTables() {
    TableManager tables;
    tables.add(Table("T01", 2));
    tables.add(Table("T02", 2));
    tables.add(Table("T03", 4));
    tables.add(Table("T04", 4));
    tables.add(Table("T05", 6));
    return tables;
}

inline Inventory buildInventory() {
    Inventory inv;
    inv.setStock("banh pho", 10);
    inv.setStock("thit bo", 10);
    inv.setStock("bun", 10);
    inv.setStock("thit heo", 10);
    inv.setStock("ga", 3);
    inv.setStock("tra", 50);
    inv.setStock("ca phe", 10);
    inv.setStock("sua", 10);
    return inv;
}

// Bộ đối tượng hoàn chỉnh (menu + bàn + kho + các service). Thứ tự khai báo = thứ tự khởi tạo.
struct Fixture {
    Menu menu = buildSampleMenu();
    TableManager tables = buildTables();
    Inventory inventory = buildInventory();
    BillingService billing;
    OrderService orders{menu, tables, billing, [] { return std::string("2026-01-01 00:00:00"); }};
    KitchenService kitchen{inventory};
};

// ---------------------------------------------------------------------------
// Chuỗi mô tả trạng thái để so sánh "trước và sau" khi kiểm tra bảo đảm mạnh (strong guarantee).
// ---------------------------------------------------------------------------
inline std::string snapshot(const Order& order) {
    std::string s = order.id() + "|tables:";
    for (const auto& t : order.tableIds()) s += t + ",";
    s += "|lines:";
    for (const auto& l : order.lines()) {
        s += l.itemId() + "x" + std::to_string(l.quantity()) + (l.sent() ? "S" : "U") + "@" +
             std::to_string(l.unitPrice().vnd()) + ";";
    }
    s += order.status() == Order::Status::Open ? "|open" : "|paid";
    return s;
}

inline std::string snapshot(const TableManager& tables) {
    std::string s;
    for (const auto& [id, t] : tables.all()) s += id + ":" + toString(t.status()) + ";";
    return s;
}

// ---------------------------------------------------------------------------
// Tiện ích file. TempDir tạo thư mục tạm riêng cho mỗi test và tự xóa khi hết phạm vi (RAII).
// ---------------------------------------------------------------------------
class TempDir {
public:
    TempDir() {
        static int counter = 0;
        path_ = std::filesystem::temp_directory_path() /
                ("pos_test_" + std::to_string(::getpid()) + "_" + std::to_string(++counter));
        std::filesystem::create_directories(path_);
    }
    ~TempDir() {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }
    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;
    std::string file(const std::string& name) const { return (path_ / name).string(); }
    std::string dir() const { return path_.string(); }

private:
    std::filesystem::path path_;
};

inline void writeFile(const std::string& path, const std::string& content) {
    std::ofstream out(path, std::ios::trunc);
    out << content;
}

inline std::string readFile(const std::string& path) {
    std::ifstream in(path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

}  // namespace pos_test
