#include <algorithm>
#include <sstream>

#include "Exceptions.h"
#include "IPromotion.h"
#include "StringUtil.h"

static void requireCode(const std::string& code) {
    if (trim(code).empty()) throw InvalidPromotionException("mã khuyến mãi rỗng");
}

// ---- PercentPromotion ----
PercentPromotion::PercentPromotion(std::string code, int percent) : code_(std::move(code)), percent_(percent) {
    requireCode(code_);
    if (percent_ < 1 || percent_ > 100) throw InvalidPromotionException("phần trăm giảm phải trong [1,100]");
}

std::string PercentPromotion::describe() const {
    return code_ + ": giảm " + std::to_string(percent_) + "% tạm tính (làm tròn xuống)";
}

Money PercentPromotion::discount(const Order& order) const { return order.subtotal().percentFloor(percent_); }

// ---- FixedAmountPromotion ----
FixedAmountPromotion::FixedAmountPromotion(std::string code, Money amount, Money minSpend)
    : code_(std::move(code)), amount_(amount), minSpend_(minSpend) {
    requireCode(code_);
    if (amount_.vnd() == 0) throw InvalidPromotionException("số tiền giảm phải > 0");
}

std::string FixedAmountPromotion::describe() const {
    std::ostringstream os;
    os << code_ << ": giảm " << amount_ << " cho hóa đơn từ " << minSpend_;
    return os.str();
}

Money FixedAmountPromotion::discount(const Order& order) const {
    const Money subtotal = order.subtotal();
    if (subtotal < minSpend_) return Money(0);
    return std::min(amount_, subtotal);  // không bao giờ giảm quá tạm tính
}

// ---- BuyNGetOnePromotion ----
BuyNGetOnePromotion::BuyNGetOnePromotion(std::string code, std::string itemId, int buyCount)
    : code_(std::move(code)), itemId_(std::move(itemId)), buyCount_(buyCount) {
    requireCode(code_);
    if (trim(itemId_).empty()) throw InvalidPromotionException("thiếu mã món áp dụng");
    if (buyCount_ < 1 || buyCount_ > 10) throw InvalidPromotionException("N phải trong [1,10]");
}

std::string BuyNGetOnePromotion::describe() const {
    return code_ + ": mua " + std::to_string(buyCount_) + " tặng 1 món " + itemId_;
}

Money BuyNGetOnePromotion::discount(const Order& order) const {
    Money total;
    for (const OrderLine& line : order.lines()) {
        if (line.itemId() != itemId_) continue;
        const int freeUnits = line.quantity() / (buyCount_ + 1);
        total += line.unitPrice() * freeUnits;
    }
    return total;
}
