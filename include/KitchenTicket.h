#pragma once
#include <string>
#include <vector>

struct TicketLine {
    std::string itemName;
    int quantity;
};

// Phiếu bếp bất biến (chỉ có getter).
class KitchenTicket {
public:
    KitchenTicket(std::string id, std::string orderId, std::vector<std::string> tableIds,
                  std::vector<TicketLine> lines);
    const std::string& id() const { return id_; }
    const std::string& orderId() const { return orderId_; }
    const std::vector<std::string>& tableIds() const { return tableIds_; }
    const std::vector<TicketLine>& lines() const { return lines_; }
    std::string toString() const;

private:
    std::string id_;
    std::string orderId_;
    std::vector<std::string> tableIds_;
    std::vector<TicketLine> lines_;
};
