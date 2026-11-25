#include "Staff.h"

#include <algorithm>

#include "Exceptions.h"
#include "StringUtil.h"

Staff::Staff(std::string id, std::string name) : id_(std::move(id)), name_(std::move(name)) {
    if (trim(id_).empty() || trim(name_).empty()) throw InvalidDataException("nhân viên cần mã và tên");
}

std::string Staff::describe() const { return role() + " " + name() + " (" + id() + ")"; }

void Waiter::assignTable(const std::string& tableId) {
    if (trim(tableId).empty()) throw InvalidDataException("mã bàn rỗng");
    if (std::find(tables_.begin(), tables_.end(), tableId) == tables_.end()) tables_.push_back(tableId);
}

std::string Waiter::describe() const {
    std::string text = Staff::describe() + " phụ trách bàn:";
    for (const auto& t : tables_) text += " " + t;
    return text;
}

const KitchenTicket& Chef::peekNext() const {
    if (queue_.empty()) throw NotFoundException("phiếu bếp", "(hàng đợi rỗng)");
    return queue_.front();
}

KitchenTicket Chef::takeNext() {
    if (queue_.empty()) throw NotFoundException("phiếu bếp", "(hàng đợi rỗng)");
    KitchenTicket ticket = queue_.front();
    queue_.pop_front();
    return ticket;
}

std::vector<KitchenTicket> Chef::pendingTickets() const {
    return std::vector<KitchenTicket>(queue_.begin(), queue_.end());
}

std::string Chef::describe() const { return Staff::describe() + ", phiếu chờ: " + std::to_string(queue_.size()); }
