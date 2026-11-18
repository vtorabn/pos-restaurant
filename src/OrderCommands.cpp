#include "OrderCommands.h"

#include <memory>
#include <ostream>
#include <utility>

#include "Exceptions.h"
#include "StringUtil.h"

namespace pos {

namespace {

int parseQuantity(const std::string& text) {
    const std::int64_t q = util::parseInt(text, "số lượng");
    if (q < -1000 || q > 1000) return q < 0 ? -1000 : 1000;  // vẫn đi qua kiểm tra [1,99] của OrderLine
    return static_cast<int>(q);
}

void printOrder(std::ostream& out, const Order& order) {
    out << "Order " << order.id() << " - bàn";
    for (const auto& t : order.tableIds()) out << ' ' << t;
    out << '\n';
    if (order.empty()) out << "  (chưa có món)\n";
    for (const OrderLine& l : order.lines()) {
        out << "  " << l.item().name() << " (" << l.itemId() << ") x" << l.quantity() << " @ " << l.unitPrice()
            << " = " << l.lineTotal() << (l.sent() ? "  [đã gửi bếp]" : "  [chưa gửi bếp]") << '\n';
    }
    out << "  Tạm tính: " << order.subtotal() << '\n';
}

}  // namespace

void OrderCommands::registerOn(CommandRegistry& registry) {
    registry.add("tables", "tables", "Xem tất cả bàn và trạng thái", 0, [this](const auto&, std::ostream& out) {
        for (const auto& [id, t] : tables_.all()) out << "  " << id << "  " << t.seats() << " chỗ  " << toString(t.status()) << '\n';
    });
    registry.add("free", "free [số_chỗ_tối_thiểu]", "Tìm bàn trống đủ chỗ", 0, [this](const auto& args, std::ostream& out) {
        const int seats = args.empty() ? 1 : static_cast<int>(util::parseInt(args[0], "số chỗ"));
        const auto found = tables_.findFreeTables(seats);
        if (found.empty()) out << "  (không có bàn trống phù hợp)\n";
        for (const Table* t : found) out << "  " << t->id() << "  " << t->seats() << " chỗ\n";
    });
    registry.add("open", "open <bàn>", "Mở bàn và tạo order mới", 1, [this](const auto& args, std::ostream& out) {
        const Order& order = orders_.openTable(args[0]);
        out << "Đã mở bàn " << args[0] << ", order " << order.id() << '\n';
    });
    registry.add("order", "order <bàn>", "Xem order của bàn", 1,
                 [this](const auto& args, std::ostream& out) { printOrder(out, std::as_const(orders_).orderOf(args[0])); });
    registry.add("add", "add <bàn> <mã_món> <số_lượng>", "Gọi món (số lượng 1..99)", 3,
                 [this](const auto& args, std::ostream& out) {
                     orders_.addItem(args[0], args[1], parseQuantity(args[2]));
                     out << "Đã thêm " << args[2] << " x " << args[1] << " vào bàn " << args[0] << '\n';
                 });
    registry.add("remove", "remove <bàn> <mã_món>", "Xóa món chưa gửi bếp khỏi order", 2,
                 [this](const auto& args, std::ostream& out) {
                     orders_.removeLine(args[0], args[1]);
                     out << "Đã xóa món " << args[1] << " khỏi bàn " << args[0] << '\n';
                 });
    registry.add("merge", "merge <bàn_nguồn> <bàn_đích>", "Gộp order bàn nguồn vào bàn đích", 2,
                 [this](const auto& args, std::ostream& out) {
                     orders_.mergeTables(args[0], args[1]);
                     out << "Đã gộp bàn " << args[0] << " vào bàn " << args[1] << '\n';
                 });
    registry.add("split", "split <bàn_nguồn> <bàn_đích> <mã_món>...", "Tách các món sang bàn trống khác", 3,
                 [this](const auto& args, std::ostream& out) {
                     const std::vector<std::string> items(args.begin() + 2, args.end());
                     orders_.splitLines(args[0], args[1], items);
                     out << "Đã tách " << items.size() << " món từ bàn " << args[0] << " sang bàn " << args[1] << '\n';
                 });
    registry.add("promos", "promos", "Liệt kê mã khuyến mãi", 0, [this](const auto&, std::ostream& out) {
        for (const std::string& code : promotions_.codes()) out << "  " << promotions_.create(code)->describe() << '\n';
    });
    registry.add("pay", "pay <bàn> [mã_khuyến_mãi]", "Thanh toán, in hóa đơn, ghi bills.csv", 1,
                 [this](const auto& args, std::ostream& out) {
                     const std::unique_ptr<IPromotion> promo = args.size() > 1 ? promotions_.create(args[1]) : nullptr;
                     out << orders_.checkout(args[0], promo.get(), persist_).toString();
                 });
}

}  // namespace pos
