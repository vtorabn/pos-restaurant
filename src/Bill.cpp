#include "Bill.h"

#include <numeric>
#include <sstream>

#include "Exceptions.h"
#include "Order.h"

BillLine::BillLine(std::string itemId, std::string itemName, int quantity, Money unitPrice)
    : itemId_(std::move(itemId)), itemName_(std::move(itemName)), quantity_(quantity), unitPrice_(unitPrice) {
    if (itemId_.empty() || itemName_.empty()) throw InvalidDataException("dòng hóa đơn thiếu mã/tên món");
    if (quantity_ < 1 || quantity_ > kMaxLineQuantity) throw InvalidDataException("số lượng dòng hóa đơn ngoài miền");
}

Bill::Bill(std::string id, std::string orderId, std::vector<std::string> tableIds, std::vector<BillLine> lines,
           std::string promoCode, Money discount)
    : id_(std::move(id)), orderId_(std::move(orderId)), tableIds_(std::move(tableIds)),
      lines_(std::move(lines)), promoCode_(std::move(promoCode)), discount_(discount) {
    if (id_.empty()) throw InvalidDataException("hóa đơn thiếu mã");
    if (lines_.empty()) throw InvalidDataException("hóa đơn phải có ít nhất một dòng");
    if (tableIds_.empty()) throw InvalidDataException("hóa đơn thiếu bàn");
    if (discount_ > subtotal()) throw InvalidPromotionException("giảm giá vượt tạm tính");
}

Money Bill::subtotal() const {
    return std::accumulate(lines_.begin(), lines_.end(), Money(),
                           [](Money acc, const BillLine& l) { return acc + l.total(); });
}

Money Bill::total() const { return subtotal() - discount_; }

std::string Bill::toString() const {
    std::ostringstream os;
    os << "=========== HÓA ĐƠN " << id_ << " ===========\n";
    os << "Order: " << orderId_ << "   Bàn:";
    for (const auto& t : tableIds_) os << ' ' << t;
    os << '\n';
    for (const BillLine& l : lines_) {
        os << "  " << l.itemName() << " (" << l.itemId() << ") x" << l.quantity() << " @ " << l.unitPrice()
           << " = " << l.total() << '\n';
    }
    os << "Tạm tính : " << subtotal() << '\n';
    if (promoCode_.empty()) {
        os << "Giảm giá : " << discount_ << '\n';
    } else if (discount_.vnd() == 0) {
        os << "Khuyến mãi: " << promoCode_ << " không được áp dụng (chưa đạt điều kiện)\n";
        os << "Giảm giá : 0 VND\n";
    } else {
        os << "Giảm giá : " << discount_ << "  [" << promoCode_ << "]\n";
    }
    os << "TỔNG CỘNG: " << total() << '\n';
    return os.str();
}
