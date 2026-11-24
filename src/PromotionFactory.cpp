#include "PromotionFactory.h"

#include <limits>
#include <stdexcept>

#include "Exceptions.h"
#include "StringUtil.h"

namespace pos {

namespace {
Money toMoney(std::int64_t v, const char* what) {
    if (v < 0) throw InvalidPromotionException(std::string(what) + " không được âm");
    return Money(v);
}
int toInt(std::int64_t v, const char* what) {
    if (v < std::numeric_limits<int>::min() || v > std::numeric_limits<int>::max()) {
        throw InvalidPromotionException(std::string(what) + " ngoài miền");
    }
    return static_cast<int>(v);
}
}  // namespace

PromotionFactory::PromotionFactory() {
    registerType("PERCENT", [](const PromotionSpec& s) {
        return std::make_unique<PercentPromotion>(s.code, toInt(s.param1, "phần trăm"));
    });
    registerType("FIXED", [](const PromotionSpec& s) {
        return std::make_unique<FixedAmountPromotion>(s.code, toMoney(s.param1, "số tiền giảm"),
                                                      toMoney(s.param2, "mức chi tối thiểu"));
    });
    registerType("BUYNGET1", [](const PromotionSpec& s) {
        return std::make_unique<BuyNGetOnePromotion>(s.code, s.itemId, toInt(s.param1, "N"));
    });
}

void PromotionFactory::registerType(const std::string& type, Creator creator) {
    const std::string key = util::toLowerAscii(util::trim(type));
    if (key.empty() || !creator) throw std::logic_error("registerType: loại hoặc creator rỗng");
    if (!creators_.emplace(key, std::move(creator)).second) {
        throw std::logic_error("registerType: loại khuyến mãi '" + type + "' đã được đăng ký");
    }
}

std::unique_ptr<IPromotion> PromotionFactory::build(const PromotionSpec& spec) const {
    const auto it = creators_.find(util::toLowerAscii(util::trim(spec.type)));
    if (it == creators_.end())
        throw InvalidPromotionException("loại khuyến mãi lạ: '" + spec.type + "'");
    return it->second(spec);
}

void PromotionFactory::addDefinition(PromotionSpec spec) {
    if (util::trim(spec.code).empty()) throw InvalidPromotionException("mã khuyến mãi rỗng");
    if (definitions_.contains(spec.code))
        throw InvalidPromotionException("mã khuyến mãi trùng: " + spec.code);
    (void)build(spec);  // dựng thử để phát hiện tham số sai ngay khi nạp
    definitions_.emplace(spec.code, std::move(spec));
}

std::unique_ptr<IPromotion> PromotionFactory::create(const std::string& code) const {
    const auto it = definitions_.find(code);
    if (it == definitions_.end())
        throw InvalidPromotionException("mã không tồn tại: '" + code + "'");
    return build(it->second);
}

std::vector<std::string> PromotionFactory::codes() const {
    std::vector<std::string> result;
    for (const auto& [code, spec] : definitions_)
        result.push_back(code);
    return result;
}

}  // namespace pos
