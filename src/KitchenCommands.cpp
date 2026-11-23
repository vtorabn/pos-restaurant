#include "KitchenCommands.h"

#include <ostream>

namespace pos {

void KitchenCommands::registerOn(CommandRegistry& registry) {
    registry.add("send", "send <bàn>", "Gửi các món chưa gửi xuống bếp (trừ kho)", 1,
                 [this](const auto& args, std::ostream& out) {
                     const KitchenTicket ticket = kitchen_.submit(orders_.orderOf(args[0]));
                     out << "Đã gửi bếp: " << ticket.toString() << '\n';
                     for (const std::string& err : kitchen_.lastObserverErrors()) {
                         out << "  [cảnh báo] một observer lỗi (nghiệp vụ vẫn thành công): " << err << '\n';
                     }
                 });
    registry.add("tickets", "tickets", "Xem hàng đợi phiếu bếp của đầu bếp", 0, [this](const auto&, std::ostream& out) {
        out << chef_.describe() << '\n';
        if (chef_.hasTickets()) out << "  Phiếu kế tiếp: " << chef_.peekNext().toString() << '\n';
    });
    registry.add("cook", "cook", "Đầu bếp lấy phiếu kế tiếp (FIFO)", 0, [this](const auto&, std::ostream& out) {
        out << "Đang chế biến: " << chef_.takeNext().toString() << '\n';
    });
    registry.add("stock", "stock", "Xem tồn kho nguyên liệu", 0, [this](const auto&, std::ostream& out) {
        for (const auto& [name, qty] : inventory_.all()) out << "  " << name << ": " << qty << '\n';
    });
}

}  // namespace pos
