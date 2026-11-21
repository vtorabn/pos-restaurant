#pragma once
// Factory dựng IPromotion từ mã khuyến mãi. Bảng đăng ký type -> creator (OCP).
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "IPromotion.h"

namespace pos {

struct PromotionSpec {
    std::string type;       // PERCENT | FIXED | BUYNGET1
    std::string code;
    std::int64_t param1 = 0;  // PERCENT: %; FIXED: số tiền; BUYNGET1: N
    std::int64_t param2 = 0;  // FIXED: mức chi tối thiểu
    std::string itemId;       // BUYNGET1: mã món
};

class PromotionFactory {
public:
    using Creator = std::function<std::unique_ptr<IPromotion>(const PromotionSpec&)>;

    PromotionFactory();  // đăng ký sẵn 3 loại

    void registerType(const std::string& type, Creator creator);  // trùng -> std::logic_error
    // Kiểm tra spec bằng cách dựng thử; mã trùng hoặc tham số sai -> InvalidPromotionException.
    void addDefinition(PromotionSpec spec);
    std::unique_ptr<IPromotion> create(const std::string& code) const;  // mã lạ -> InvalidPromotionException
    std::vector<std::string> codes() const;

private:
    std::unique_ptr<IPromotion> build(const PromotionSpec& spec) const;

    std::map<std::string, Creator> creators_;
    std::map<std::string, PromotionSpec> definitions_;
};

}  // namespace pos
