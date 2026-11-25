#include "Order.h"

#include <algorithm>
#include <numeric>

#include "Exceptions.h"

OrderLine::OrderLine(const MenuItem& item, int quantity)
    : OrderLine(item, quantity, item.price(), "", false) {}

OrderLine::OrderLine(const MenuItem& item, int quantity, Money unitPrice, std::string option, bool sent)
    : item_(&item), quantity_(quantity), unitPrice_(unitPrice), sent_(sent), option_(std::move(option)) {
    if (quantity < 1 || quantity > kMaxLineQuantity) {
        throw InvalidOrderException("số lượng phải trong [1," + std::to_string(kMaxLineQuantity) + "], nhận " +
                                    std::to_string(quantity));
    }
    if (unitPrice.vnd() < 0) throw InvalidOrderException("đơn giá không hợp lệ");
}

void OrderLine::addQuantity(int extra) {
    if (extra < 1 || quantity_ + extra > kMaxLineQuantity) {
        throw InvalidOrderException("tổng số lượng món " + itemId() + " vượt " + std::to_string(kMaxLineQuantity));
    }
    quantity_ += extra;
}

void OrderLine::reduceQuantity(int amount) {
    if (amount < 1 || amount > quantity_) {
        throw InvalidOrderException("số lượng cần giảm phải trong [1," + std::to_string(quantity_) + "]");
    }
    quantity_ -= amount;
}

Order::Order(std::string id, std::string tableId) : id_(std::move(id)), tableIds_{tableId} {
    if (id_.empty() || tableId.empty()) throw InvalidOrderException("order cần mã order và mã bàn");
}

void Order::ensureOpen() const {
    if (status_ != Status::Open) throw InvalidOrderException("order " + id_ + " đã thanh toán");
}

bool Order::hasItem(const std::string& itemId) const {
    for (const OrderLine& l : lines_) {
        if (l.itemId() == itemId) return true;
    }
    return false;
}

void Order::insertLine(const OrderLine& line) {
    if (!line.sent()) {
        // Chỉ cộng dồn nếu món, đơn giá và cỡ đồ uống giống nhau.
        const auto it = std::find_if(lines_.begin(), lines_.end(), [&](const OrderLine& l) {
            return !l.sent() && l.itemId() == line.itemId() && l.unitPrice() == line.unitPrice() &&
                   l.option() == line.option();
        });
        if (it != lines_.end()) {
            it->addQuantity(line.quantity());
            return;
        }
    }
    lines_.push_back(line);
}

void Order::addLine(const MenuItem& item, int quantity) {
    ensureOpen();
    insertLine(OrderLine(item, quantity));
}

void Order::addLine(const MenuItem& item, int quantity, Money unitPrice, const std::string& option) {
    ensureOpen();
    insertLine(OrderLine(item, quantity, unitPrice, option, false));
}

void Order::addRestoredLine(const MenuItem& item, int quantity, Money unitPrice,
                            const std::string& option, bool sent) {
    ensureOpen();
    lines_.push_back(OrderLine(item, quantity, unitPrice, option, sent));
}

void Order::addRestoredTable(const std::string& tableId) {
    ensureOpen();
    if (tableId.empty()) throw InvalidOrderException("mã bàn khôi phục rỗng");
    if (std::find(tableIds_.begin(), tableIds_.end(), tableId) == tableIds_.end()) {
        tableIds_.push_back(tableId);
    }
}

void Order::reduceLine(const std::string& itemId, int quantity, const std::string& option) {
    ensureOpen();
    bool foundSentLine = false;
    for (auto it = lines_.begin(); it != lines_.end(); ++it) {
        if (it->itemId() != itemId || it->option() != option) continue;
        if (it->sent()) {
            foundSentLine = true;
            continue;
        }
        if (quantity < 1 || quantity > it->quantity()) {
            throw InvalidOrderException("số lượng cần giảm không hợp lệ");
        }
        if (quantity == it->quantity()) lines_.erase(it);
        else it->reduceQuantity(quantity);
        return;
    }
    if (foundSentLine) throw InvalidOrderException("món " + itemId + " đã gửi bếp, không thể giảm số lượng");
    throw NotFoundException("món chưa gửi bếp trong order", itemId);
}

void Order::removeLine(const std::string& itemId) {
    ensureOpen();
    if (!hasItem(itemId)) throw NotFoundException("món trong order", itemId);
    const auto removable = [&](const OrderLine& l) { return l.itemId() == itemId && !l.sent(); };
    if (std::find_if(lines_.begin(), lines_.end(), removable) == lines_.end()) {
        throw InvalidOrderException("món " + itemId + " đã gửi bếp, không thể xóa");
    }
    lines_.erase(std::remove_if(lines_.begin(), lines_.end(), removable), lines_.end());  // remove-erase (Bài 9)
}

Money Order::subtotal() const {
    return std::accumulate(lines_.begin(), lines_.end(), Money(),
                           [](Money acc, const OrderLine& l) { return acc + l.lineTotal(); });
}

std::vector<const OrderLine*> Order::unsentLines() const {
    std::vector<const OrderLine*> result;
    for (const OrderLine& l : lines_) {
        if (!l.sent()) result.push_back(&l);
    }
    return result;
}

void Order::markUnsentLinesSent() {
    for (OrderLine& l : lines_) l.markSent();
}

bool Order::allLinesSent() const {
    return std::count_if(lines_.begin(), lines_.end(), [](const OrderLine& l) { return !l.sent(); }) == 0;
}

void Order::markPaid() {
    ensureOpen();
    status_ = Status::Paid;
}

void Order::mergeFrom(const Order& other) {
    ensureOpen();
    if (other.status_ != Status::Open) throw InvalidOrderException("không thể gộp order đã thanh toán");
    for (const OrderLine& l : other.lines_) insertLine(l);
    for (const std::string& t : other.tableIds_) {
        if (std::find(tableIds_.begin(), tableIds_.end(), t) == tableIds_.end()) tableIds_.push_back(t);
    }
}

std::vector<OrderLine> Order::extractLines(const std::vector<std::string>& itemIds) {
    ensureOpen();
    for (const std::string& id : itemIds) {
        if (!hasItem(id)) throw NotFoundException("món trong order", id);
    }
    std::vector<OrderLine> kept;
    std::vector<OrderLine> moved;
    for (const OrderLine& l : lines_) {
        if (std::find(itemIds.begin(), itemIds.end(), l.itemId()) != itemIds.end()) {
            moved.push_back(l);
        } else {
            kept.push_back(l);
        }
    }
    lines_ = kept;
    return moved;
}

void Order::adoptLines(const std::vector<OrderLine>& lines) {
    ensureOpen();
    for (const OrderLine& l : lines) insertLine(l);
}
