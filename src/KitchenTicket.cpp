#include "KitchenTicket.h"

#include <sstream>

#include "Exceptions.h"

namespace pos {

KitchenTicket::KitchenTicket(std::string id, std::string orderId, std::vector<std::string> tableIds,
                             std::vector<TicketLine> lines)
    : id_(std::move(id)), orderId_(std::move(orderId)), tableIds_(std::move(tableIds)), lines_(std::move(lines)) {
    if (lines_.empty()) throw InvalidDataException("phiếu bếp phải có ít nhất một dòng");
}

std::string KitchenTicket::toString() const {
    std::ostringstream os;
    os << "Phiếu bếp " << id_ << " (order " << orderId_ << ", bàn";
    for (const auto& t : tableIds_) os << ' ' << t;
    os << "):";
    for (const auto& l : lines_) os << " " << l.itemName << " x" << l.quantity << ";";
    return os.str();
}

}  // namespace pos
