#include "Order.h"

#include <algorithm>
#include <numeric>

#include "Exceptions.h"

namespace pos {

OrderLine::OrderLine(const MenuItem& item, int quantity)
    : item_(&item), quantity_(quantity), unitPrice_(item.price()) {
    if (quantity < 1 || quantity > kMaxLineQuantity) {
        throw InvalidOrderException("số lượng phải trong [1," + std::to_string(kMaxLineQuantity) + "], nhận " +
                                    std::to_string(quantity));
    }
}

void OrderLine::addQuantity(int extra) {
    if (extra < 1 || quantity_ + extra > kMaxLineQuantity) {
        throw InvalidOrderException("tổng số lượng món " + itemId() + " vượt " + std::to_string(kMaxLineQuantity));
    }
    quantity_ += extra;
}

Order::Order(std::string id, std::string tableId) : id_(std::move(id)), tableIds_{std::move(tableId)} {
    if (id_.empty() || tableIds_.front().empty()) throw InvalidOrderException("order cần mã order và mã bàn");
}

void Order::ensureOpen() const {
    if (status_ != Status::Open) throw InvalidOrderException("order " + id_ + " đã thanh toán");
}

void Order::insertLine(OrderLine line) {
    if (!line.sent()) {
        const auto it = std::find_if(lines_.begin(), lines_.end(), [&](const OrderLine& l) {
            return !l.sent() && l.itemId() == line.itemId() && l.unitPrice() == line.unitPrice();
        });
        if (it != lines_.end()) {
            it->addQuantity(line.quantity());
            return;
        }
    }
    lines_.push_back(std::move(line));
}

void Order::addLine(const MenuItem& item, int quantity) {
    ensureOpen();
    insertLine(OrderLine(item, quantity));
}

void Order::removeLine(const std::string& itemId) {
    ensureOpen();
    const auto isTarget = [&](const OrderLine& l) { return l.itemId() == itemId; };
    const auto isRemovable = [&](const OrderLine& l) { return isTarget(l) && !l.sent(); };
    if (!std::any_of(lines_.begin(), lines_.end(), isTarget)) throw NotFoundException("món trong order", itemId);
    if (!std::any_of(lines_.begin(), lines_.end(), isRemovable)) {
        throw InvalidOrderException("món " + itemId + " đã gửi bếp, không thể xóa");
    }
    lines_.erase(std::remove_if(lines_.begin(), lines_.end(), isRemovable), lines_.end());
}

Money Order::subtotal() const {
    return std::accumulate(lines_.begin(), lines_.end(), Money{},
                           [](Money acc, const OrderLine& l) { return acc + l.lineTotal(); });
}

std::vector<const OrderLine*> Order::unsentLines() const {
    std::vector<const OrderLine*> result;
    for (const OrderLine& l : lines_) {
        if (!l.sent()) result.push_back(&l);
    }
    return result;
}

void Order::markUnsentLinesSent() noexcept {
    for (OrderLine& l : lines_) l.markSent();
}

bool Order::allLinesSent() const noexcept {
    return std::all_of(lines_.begin(), lines_.end(), [](const OrderLine& l) { return l.sent(); });
}

void Order::markPaid() {
    ensureOpen();
    status_ = Status::Paid;
}

void Order::addTable(const std::string& tableId) {
    if (std::find(tableIds_.begin(), tableIds_.end(), tableId) == tableIds_.end()) tableIds_.push_back(tableId);
}

void Order::mergeFrom(const Order& other) {
    ensureOpen();
    if (other.status_ != Status::Open) throw InvalidOrderException("không thể gộp order đã thanh toán");
    for (const OrderLine& l : other.lines_) insertLine(l);
    for (const std::string& t : other.tableIds_) addTable(t);
}

std::vector<OrderLine> Order::extractLines(const std::vector<std::string>& itemIds) {
    ensureOpen();
    const auto has = [&](const std::string& id) {
        return std::any_of(lines_.begin(), lines_.end(), [&](const OrderLine& l) { return l.itemId() == id; });
    };
    for (const std::string& id : itemIds) {
        if (!has(id)) throw NotFoundException("món trong order", id);
    }
    const auto selected = [&](const OrderLine& l) {
        return std::find(itemIds.begin(), itemIds.end(), l.itemId()) != itemIds.end();
    };
    const auto mid = std::stable_partition(lines_.begin(), lines_.end(),
                                           [&](const OrderLine& l) { return !selected(l); });
    std::vector<OrderLine> extracted(std::make_move_iterator(mid), std::make_move_iterator(lines_.end()));
    lines_.erase(mid, lines_.end());
    return extracted;
}

void Order::adoptLines(std::vector<OrderLine> lines) {
    ensureOpen();
    for (OrderLine& l : lines) insertLine(std::move(l));
}

}  
