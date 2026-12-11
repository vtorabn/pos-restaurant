#pragma once
#include <deque>
#include <string>
#include "Inventory.h"
#include "Menu.h"
#include "Observer.h"

struct Ticket {
    std::string orderId, tableId, itemId, name;
    int qty;
    int lineId{0};
};

// Bếp nhận phiếu qua Observer và chế biến theo FIFO.
class Kitchen : public IOrderObserver {
    std::deque<Ticket> queue;
public:
    void onOrderSent(const Order& order, const std::vector<OrderLine>& newLines) override;
    const std::deque<Ticket>& pending() const { return queue; }
    void moveTable(const std::string& from, const std::string& to);
    Ticket cookNext(Inventory& inventory, const Menu& menu);
};
