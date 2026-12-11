#include "Order.h"
#include <algorithm>
#include <numeric>
#include "Exceptions.h"

void Order::addLine(const MenuItem& item, int qty) {
    if (qty <= 0) throw InvalidInput("Số lượng phải lớn hơn 0");
    auto it = std::find_if(lines.begin(), lines.end(), [&](const OrderLine& l) { return l.itemId == item.getId() && !l.sent; });
    if (it != lines.end()) it->qty += qty;
    else {
        OrderLine line{item.getId(), item.getName(), item.unitPrice(), qty, false, false, id, nextLineId++};
        lines.push_back(line);
    }
}

Money Order::subtotal() const {
    return std::accumulate(lines.begin(), lines.end(), Money{}, [](Money s, const OrderLine& l) { return s + l.total(); });
}

std::vector<OrderLine> Order::markSent() {
    std::vector<OrderLine> fresh;
    for (auto& l : lines)
        if (!l.sent) { l.sent = true; fresh.push_back(l); }
    return fresh;
}

void Order::mergeFrom(const Order& other) {
    // Giữ từng dòng riêng để không mất mã dòng và trạng thái bếp khi gộp bàn.
    for (const auto& l : other.lines) lines.push_back(l);
}

bool Order::allCooked() const {
    if (lines.empty()) return false;
    for (const auto& l : lines)
        if (!l.sent || !l.cooked) return false;
    return true;
}

bool Order::hasUnsentItem(const std::string& itemId) const {
    for (const auto& line : lines)
        if (line.itemId == itemId && !line.sent) return true;
    return false;
}

void Order::moveUnsentTo(Order& target, const std::string& itemId) {
    if (!hasUnsentItem(itemId)) throw InvalidInput("Không có món chưa gửi bếp để chuyển");
    for (auto it = lines.begin(); it != lines.end();) {
        if (it->itemId == itemId && !it->sent) {
            OrderLine moved = *it;
            moved.originOrderId = target.id;
            moved.lineId = target.nextLineId++;
            target.lines.push_back(moved);
            it = lines.erase(it);
        } else {
            ++it;
        }
    }
}

bool Order::markCooked(const std::string& sourceOrderId, int sourceLineId) {
    for (auto& l : lines) {
        if (l.originOrderId == sourceOrderId && l.lineId == sourceLineId) {
            l.cooked = true;
            return true;
        }
    }
    return false;
}
