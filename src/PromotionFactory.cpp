#include "PromotionFactory.h"

#include "Exceptions.h"
#include "StringUtil.h"

std::unique_ptr<IPromotion> PromotionFactory::create(const std::string& type, const std::string& code,
                                                     long long param1, long long param2,
                                                     const std::string& itemId) {
    const std::string kind = toLower(trim(type));
    if (kind == "percent") {
        if (param1 < 1 || param1 > 100) throw InvalidPromotionException("phần trăm giảm phải trong [1,100]");
        return std::make_unique<PercentPromotion>(code, param1);
    }
    if (kind == "fixed") {
        if (param1 < 0 || param2 < 0) throw InvalidPromotionException("số tiền không được âm");
        return std::make_unique<FixedAmountPromotion>(code, Money(param1), Money(param2));
    }
    if (kind == "buynget1") {
        if (param1 < 1 || param1 > 10) throw InvalidPromotionException("N phải trong [1,10]");
        return std::make_unique<BuyNGetOnePromotion>(code, itemId, param1);
    }
    throw InvalidPromotionException("loại khuyến mãi lạ: '" + type + "'");
}

void PromotionFactory::add(const std::string& type, const std::string& code, long long param1, long long param2,
                           const std::string& itemId) {
    if (trim(code).empty()) throw InvalidPromotionException("mã khuyến mãi rỗng");
    if (promotions_.contains(code)) throw InvalidPromotionException("mã khuyến mãi trùng: " + code);
    // Dựng trước rồi mới lưu: nếu dựng lỗi thì promotions_ không bị đổi.
    std::unique_ptr<IPromotion> promotion = create(type, code, param1, param2, itemId);
    promotions_[code] = std::move(promotion);
}

const IPromotion& PromotionFactory::get(const std::string& code) const {
    const auto it = promotions_.find(code);
    if (it == promotions_.end()) throw InvalidPromotionException("mã không tồn tại: '" + code + "'");
    return *it->second;
}

std::vector<std::string> PromotionFactory::codes() const {
    std::vector<std::string> result;
    for (const auto& [code, promotion] : promotions_) result.push_back(code);
    return result;
}
