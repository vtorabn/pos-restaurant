#pragma once
// CsvStorage: toàn bộ I/O file của hệ thống (Bài 8: ifstream/ofstream, getline, sstream). Định dạng CSV đơn giản:
//  - dòng đầu là tiêu đề bắt buộc; dòng trống và dòng bắt đầu bằng '#' bị bỏ qua;
//  - trường KHÔNG được chứa dấu phẩy (không hỗ trợ trích dẫn) - xem README.
// Mọi lỗi đọc file đều được đổi thành DataFileException(đường dẫn, số dòng, nguyên nhân).
#include <string>
#include <vector>

#include "Bill.h"
#include "Inventory.h"
#include "KitchenTicket.h"
#include "Menu.h"
#include "PromotionFactory.h"
#include "Table.h"

struct CsvRow {
    int line;                        // số dòng trong file (bắt đầu từ 1)
    std::vector<std::string> cells;  // đã trim
};

// Dữ liệu phiên làm việc đang mở, dùng để khôi phục bàn/order sau khi mở lại chương trình.
struct SavedOrderLine {
    std::string itemId;
    int quantity = 0;
    long long unitPrice = 0;
    bool sent = false;
    std::string option;  // cỡ đồ uống S/M/L; rỗng nếu không phải đồ uống
};

struct SavedOrder {
    std::string id;
    std::vector<std::string> tableIds;
    std::vector<SavedOrderLine> lines;
};

struct SavedTicket {
    std::string id;
    std::string orderId;
    std::vector<std::string> tableIds;
    std::vector<TicketLine> lines;
};

struct SavedSession {
    int nextOrderNumber = 1;
    int nextTicketNumber = 1;
    std::vector<SavedOrder> orders;
    std::vector<SavedTicket> tickets;
};

class CsvStorage {
public:
    // Đọc nguyên một file CSV: kiểm tra tiêu đề và số cột của từng dòng.
    static std::vector<CsvRow> readRows(const std::string& path, const std::vector<std::string>& expectedHeader);

    static Menu loadMenu(const std::string& path);
    static TableManager loadTables(const std::string& path);
    static Inventory loadInventory(const std::string& path);
    static void loadPromotions(const std::string& path, PromotionFactory& factory);

    static void saveInventory(const std::string& path, const Inventory& inventory);
    static SavedSession loadSession(const std::string& path);
    static void saveSession(const std::string& path, const SavedSession& session);
    // Thêm một hóa đơn vào cuối file (tạo file + tiêu đề nếu chưa có).
    static void appendBill(const std::string& path, const Bill& bill);
    // File chưa tồn tại -> danh sách rỗng (chưa có hóa đơn nào). File hỏng -> DataFileException.
    static std::vector<Bill> loadBills(const std::string& path);
};
