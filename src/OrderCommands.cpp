#include "OrderCommands.h"

#include "Exceptions.h"
#include "StringUtil.h"

static void printOrder(std::ostream& out, const Order& order) {
    out << "Order " << order.id() << " - bàn";
    for (const auto& t : order.tableIds()) out << ' ' << t;
    out << '\n';
    if (order.empty()) out << "  (chưa có món)\n";
    for (const OrderLine& l : order.lines()) {
        out << "  " << l.item().name() << " (" << l.itemId() << ")";
        if (!l.option().empty()) out << " cỡ " << l.option();
        out << " x" << l.quantity() << " @ " << l.unitPrice()
            << " = " << l.lineTotal() << (l.sent() ? "  [đã gửi bếp]" : "  [chưa gửi bếp]") << '\n';
    }
    out << "  Tạm tính: " << order.subtotal() << '\n';
}

void OrderCommands::registerOn(CommandRegistry& registry) {
    registry.add("tables", "tables", "Xem tất cả bàn và trạng thái", 0,
                 [&](const std::vector<std::string>&, std::ostream& out) {
                     for (const auto& [id, t] : tables_.all()) {
                         out << "  " << id << "  " << t.seats() << " chỗ  " << toString(t.status()) << '\n';
                     }
                 });
    registry.add("free", "free [số_chỗ_tối_thiểu]", "Tìm bàn trống đủ chỗ", 0,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     const int seats = args.empty() ? 1 : parseInt(args[0], "số chỗ");
                     const auto found = tables_.findFreeTables(seats);
                     if (found.empty()) out << "  (không có bàn trống phù hợp)\n";
                     for (const Table* t : found) out << "  " << t->id() << "  " << t->seats() << " chỗ\n";
                 });
    registry.add("open", "open <bàn>", "Mở bàn và tạo order mới", 1,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     const Order& order = orders_.openTable(args[0]);
                     out << "Đã mở bàn " << args[0] << ", order " << order.id() << '\n';
                 });
    registry.add("order", "order <bàn>", "Xem order của bàn", 1,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     printOrder(out, orders_.orderOf(args[0]));
                 });
    registry.add("add", "add <bàn> <mã_món> <số_lượng> [cỡ]", "Gọi món; đồ uống có thể chọn S/M/L", 3,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     const std::string size = args.size() > 3 ? args[3] : "";
                     orders_.addItem(args[0], args[1], parseInt(args[2], "số lượng"), size);
                     out << "Đã thêm " << args[2] << " x " << args[1]
                         << (size.empty() ? "" : " cỡ " + size) << " vào bàn " << args[0] << '\n';
                 });
    registry.add("remove", "remove <bàn> <mã_món> [số_lượng] [cỡ]", "Giảm số lượng món chưa gửi bếp", 2,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     if (args.size() == 2) {
                         orders_.removeLine(args[0], args[1]);
                         out << "Đã xóa toàn bộ món " << args[1] << " khỏi bàn " << args[0] << '\n';
                     } else {
                         const int quantity = parseInt(args[2], "số lượng cần giảm");
                         const std::string size = args.size() > 3 ? args[3] : "";
                         orders_.removeQuantity(args[0], args[1], quantity, size);
                         out << "Đã giảm " << quantity << " x " << args[1] << " khỏi bàn " << args[0] << '\n';
                     }
                 });
    registry.add("merge", "merge <bàn_nguồn> <bàn_đích>", "Gộp order bàn nguồn vào bàn đích", 2,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     orders_.mergeTables(args[0], args[1]);
                     out << "Đã gộp bàn " << args[0] << " vào bàn " << args[1] << '\n';
                 });
    registry.add("split", "split <bàn_nguồn> <bàn_đích> <mã_món>...", "Tách các món sang bàn trống khác", 3,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     const std::vector<std::string> items(args.begin() + 2, args.end());
                     orders_.splitLines(args[0], args[1], items);
                     out << "Đã tách " << items.size() << " món từ bàn " << args[0] << " sang bàn " << args[1] << '\n';
                 });
    registry.add("promos", "promos", "Liệt kê mã khuyến mãi", 0,
                 [&](const std::vector<std::string>&, std::ostream& out) {
                     for (const std::string& code : promotions_.codes()) {
                         out << "  " << promotions_.get(code).describe() << '\n';  // gọi ảo (Strategy)
                     }
                 });
    registry.add("preview", "preview <bàn> [mã_khuyến_mãi]", "Xem trước hóa đơn, chưa thanh toán", 1,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     const IPromotion* promo = nullptr;
                     if (args.size() > 1) promo = &promotions_.get(args[1]);
                     out << orders_.previewCheckout(args[0], promo).toString();
                 });
    registry.add("pay", "pay <bàn> [mã_khuyến_mãi]", "Thanh toán, in hóa đơn, ghi bills.csv", 1,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     const IPromotion* promo = nullptr;  // nullptr = không dùng khuyến mãi
                     if (args.size() > 1) promo = &promotions_.get(args[1]);
                     out << orders_.checkout(args[0], promo, persist_).toString();
                 });
}
