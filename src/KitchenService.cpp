#include "KitchenService.h"

#include <algorithm>

#include "Exceptions.h"
#include "StringUtil.h"

void KitchenService::attach(IOrderObserver* observer) {
    if (observer == nullptr) throw InvalidDataException("observer rỗng");
    if (std::find(observers_.begin(), observers_.end(), observer) != observers_.end()) return;  // đã gắn rồi
    observers_.push_back(observer);
}

void KitchenService::detach(IOrderObserver* observer) {
    observers_.erase(std::remove(observers_.begin(), observers_.end(), observer), observers_.end());
}

void KitchenService::setNextTicketNumber(int next) {
    if (next < 1) throw InvalidDataException("số phiếu bếp kế tiếp phải >= 1");
    if (next - 1 > ticketSeq_) ticketSeq_ = next - 1;
}

KitchenTicket KitchenService::submit(Order& order) {
    if (order.status() != Order::Status::Open) throw InvalidOrderException("order đã thanh toán, không gửi bếp");
    const std::vector<const OrderLine*> unsent = order.unsentLines();
    if (unsent.empty()) throw InvalidOrderException("không có món mới để gửi bếp");

    // (2) dựng phiếu + gom nguyên liệu cần dùng (chưa đụng tới kho/order)
    std::vector<TicketLine> ticketLines;
    std::vector<IngredientRequirement> requirements;
    for (const OrderLine* line : unsent) {
        ticketLines.push_back({line->item().name(), line->quantity()});
        for (const auto& req : line->item().ingredients()) {
            requirements.push_back({req.name, req.quantity * line->quantity()});
        }
    }
    KitchenTicket ticket(padded("K", ticketSeq_ + 1, 4), order.id(), order.tableIds(), ticketLines);

    // (3) trừ kho: thiếu nguyên liệu thì ném OutOfIngredientException mà chưa đổi gì
    inventory_.consume(requirements);

    // (4) từ đây không còn bước nào ném lỗi
    order.markUnsentLinesSent();
    ++ticketSeq_;

    // (5) thông báo cho các observer, lỗi của observer chỉ được ghi lại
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
