#include "KitchenService.h"

#include <algorithm>
#include <exception>

#include "Exceptions.h"
#include "StringUtil.h"

namespace pos {

void KitchenService::attach(IOrderObserver* observer) {
    if (observer == nullptr) throw InvalidDataException("observer rỗng");
    if (std::find(observers_.begin(), observers_.end(), observer) != observers_.end()) return;  // đã gắn
    observers_.push_back(observer);
}

void KitchenService::detach(IOrderObserver* observer) noexcept {
    observers_.erase(std::remove(observers_.begin(), observers_.end(), observer), observers_.end());
}

KitchenTicket KitchenService::submit(Order& order) {
    if (order.status() != Order::Status::Open) throw InvalidOrderException("order đã thanh toán, không gửi bếp");
    const auto unsent = order.unsentLines();
    if (unsent.empty()) throw InvalidOrderException("không có món mới để gửi bếp");

    // (2) dựng phiếu + gom nguyên liệu (chưa đụng tới kho/order)
    std::vector<TicketLine> ticketLines;
    std::vector<IngredientRequirement> requirements;
    for (const OrderLine* line : unsent) {
        ticketLines.push_back({line->item().name(), line->quantity()});
        for (const auto& req : line->item().ingredients()) {
            requirements.push_back({req.name, req.quantity * line->quantity()});
        }
    }
    KitchenTicket ticket(util::padded("K", ticketSeq_ + 1, 4), order.id(), order.tableIds(), std::move(ticketLines));

    // (3) trừ kho: ném OutOfIngredientException mà không đổi gì
    inventory_.consume(requirements);

    // (4) commit không ném
    order.markUnsentLinesSent();
    ++ticketSeq_;

    // (5) thông báo, cô lập lỗi observer
    observerErrors_.clear();
    for (IOrderObserver* observer : observers_) {
        try {
            observer->onTicketSent(ticket);
        } catch (const std::exception& e) {
            observerErrors_.push_back(e.what());
        }
    }
    return ticket;
}

}  // namespace pos
