#pragma once
// Staff (trừu tượng) -> Waiter, Chef. Chef đồng thời là IOrderObserver (đa kế thừa giao diện).
#include <queue>
#include <string>
#include <vector>

#include "IOrderObserver.h"
#include "KitchenTicket.h"

namespace pos {

class Staff {
public:
    Staff(std::string id, std::string name);
    virtual ~Staff() = default;
    Staff(const Staff&) = delete;
    Staff& operator=(const Staff&) = delete;

    const std::string& id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
    virtual std::string role() const = 0;
    virtual std::string describe() const;

private:
    std::string id_;
    std::string name_;
};

class Waiter final : public Staff {
public:
    using Staff::Staff;
    std::string role() const override { return "Phục vụ"; }
    void assignTable(const std::string& tableId);
    const std::vector<std::string>& tables() const noexcept { return tables_; }
    std::string describe() const override;

private:
    std::vector<std::string> tables_;
};

class Chef final : public Staff, public IOrderObserver {
public:
    using Staff::Staff;
    std::string role() const override { return "Đầu bếp"; }
    void onTicketSent(const KitchenTicket& ticket) override { queue_.push(ticket); }  // FIFO

    bool hasTickets() const noexcept { return !queue_.empty(); }
    std::size_t pendingCount() const noexcept { return queue_.size(); }
    const KitchenTicket& peekNext() const;   // NotFoundException nếu rỗng
    KitchenTicket takeNext();                // NotFoundException nếu rỗng
    std::string describe() const override;

private:
    std::queue<KitchenTicket> queue_;
};

}  // namespace pos
