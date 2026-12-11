#include "Kitchen.h"
#include "Exceptions.h"

void Kitchen::onOrderSent(const Order& order, const std::vector<OrderLine>& newLines) {
    for (const auto& l : newLines)
        queue.push_back(Ticket{l.originOrderId, order.getTableId(), l.itemId, l.name, l.qty, l.lineId});
}

void Kitchen::moveTable(const std::string& from, const std::string& to) {
    for (auto& ticket : queue)
        if (ticket.tableId == from) ticket.tableId = to;
}

Ticket Kitchen::cookNext(Inventory& inventory, const Menu& menu) {
    if (queue.empty()) throw NotFound("Bếp không còn phiếu nào đang chờ");
    const Ticket& first = queue.front();
    const MenuItem* item = menu.find(first.itemId);
    if (!item) throw NotFound("Món " + first.itemId + " không còn trong thực đơn");
    inventory.consume(item->getRecipe(), first.qty);
    Ticket ticket = first;
    queue.pop_front();
    return ticket;
}
