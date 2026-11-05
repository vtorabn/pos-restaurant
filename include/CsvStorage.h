#pragma once
// CsvStorage: toàn bộ I/O file của hệ thống. Định dạng CSV đơn giản:
//  - dòng đầu là tiêu đề bắt buộc; dòng trống và dòng bắt đầu bằng '#' bị bỏ qua;
//  - trường KHÔNG được chứa dấu phẩy (không hỗ trợ trích dẫn) - xem README.
// Mọi lỗi đều được dịch thành DataFileException(đường dẫn, số dòng, nguyên nhân) ở ranh giới tầng này.
#include <string>
#include <vector>

#include "Bill.h"
#include "Inventory.h"
#include "Menu.h"
#include "MenuItemFactory.h"
#include "PromotionFactory.h"
#include "Table.h"

namespace pos {

struct CsvRow {
    std::size_t line;                // số dòng trong file (bắt đầu từ 1)
    std::vector<std::string> cells;  // đã trim
};

class CsvStorage {
public:
    // Đọc nguyên một file CSV: kiểm tra tiêu đề và số cột của từng dòng.
    static std::vector<CsvRow> readRows(const std::string& path, const std::vector<std::string>& expectedHeader);

    static Menu loadMenu(const std::string& path, const MenuItemFactory& factory);
    static TableManager loadTables(const std::string& path);
    static Inventory loadInventory(const std::string& path);
    static void loadPromotions(const std::string& path, PromotionFactory& factory);

    // Ghi vào file tạm rồi đổi tên: lỗi giữa chừng không làm hỏng file cũ.
    static void saveInventory(const std::string& path, const Inventory& inventory);
    // Thêm một hóa đơn vào cuối (tạo file + tiêu đề nếu chưa có). Ghi một lần duy nhất.
    static void appendBill(const std::string& path, const Bill& bill);
    // File chưa tồn tại -> danh sách rỗng (chưa có hóa đơn nào). File hỏng -> DataFileException.
    static std::vector<Bill> loadBills(const std::string& path);
};

}  // namespace pos
