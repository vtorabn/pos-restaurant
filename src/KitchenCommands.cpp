#include "KitchenCommands.h"

void KitchenCommands::registerOn(CommandRegistry& registry) {
    registry.add("send", "send <bàn>", "Gửi các món chưa gửi xuống bếp (trừ kho)", 1,
                 [&](const std::vector<std::string>& args, std::ostream& out) {
                     const KitchenTicket ticket = kitchen_.submit(orders_.orderOf(args[0]));
                     out << "Đã gửi bếp: " << ticket.toString() << '\n';
                     for (const std::string& err : kitchen_.lastObserverErrors()) {
                         out << "  [cảnh báo] một observer lỗi (nghiệp vụ vẫn thành công): " << err << '\n';
                     }
                 });
    registry.add("tickets", "tickets", "Xem hàng đợi phiếu bếp của đầu bếp", 0,
                 [&](const std::vector<std::string>&, std::ostream& out) {
                     out << chef_.describe() << '\n';
                     if (chef_.hasTickets()) out << "  Phiếu kế tiếp: " << chef_.peekNext().toString() << '\n';
                 });
    registry.add("cook", "cook", "Đầu bếp lấy phiếu kế tiếp (vào trước, ra trước)", 0,
                 [&](const std::vector<std::string>&, std::ostream& out) {
                     const KitchenTicket ticket = chef_.takeNext();
                     out << "Đang chế biến: " << ticket.toString() << '\n';
                 });
    registry.add("stock", "stock", "Xem tồn kho nguyên liệu", 0,
                 [&](const std::vector<std::string>&, std::ostream& out) {
                     for (const auto& [name, qty] : inventory_.all()) out << "  " << name << ": " << qty << '\n';
                 });
}
