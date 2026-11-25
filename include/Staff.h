#pragma once
// Staff (trừu tượng) -> Waiter, Chef. Chef đồng thời là IOrderObserver (đa kế thừa giao diện, Bài 5).
#include <deque>
#include <string>
#include <vector>

#include "IOrderObserver.h"
#include "KitchenTicket.h"

class Staff {
public:
    Staff(std::string id, std::string name);
    virtual ~Staff() = default;
    Staff(const Staff&) = delete;
    Staff& operator=(const Staff&) = delete;

    const std::string& id() const { return id_; }
    const std::string& name() const { return name_; }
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
    const std::vector<std::string>& tables() const { return tables_; }
    std::string describe() const override;

private:
    std::vector<std::string> tables_;
};

class Chef final : public Staff, public IOrderObserver {
public:
    using Staff::Staff;
    std::string role() const override { return "Đầu bếp"; }
    void onTicketSent(const KitchenTicket& ticket) override { queue_.push_back(ticket); }  // vào cuối hàng đợi

    bool hasTickets() const { return !queue_.empty(); }
    std::size_t pendingCount() const { return queue_.size(); }
    std::vector<KitchenTicket> pendingTickets() const;
    const KitchenTicket& peekNext() const;  // NotFoundException nếu rỗng
    KitchenTicket takeNext();               // lấy từ đầu hàng đợi (FIFO); NotFoundException nếu rỗng
    std::string describe() const override;

private:
    std::deque<KitchenTicket> queue_;
};
