#pragma once
// Factory (Bài 10): dựng IPromotion từ loại + tham số; đồng thời giữ các khuyến mãi đã nạp theo mã.
// Thêm loại khuyến mãi mới = viết lớp con IPromotion + thêm một nhánh `if` trong create().
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "IPromotion.h"

class PromotionFactory {
public:
    // type: PERCENT | FIXED | BUYNGET1 (không phân biệt hoa/thường).
    //   PERCENT : param1 = % giảm            FIXED : param1 = số tiền giảm, param2 = mức chi tối thiểu
    //   BUYNGET1: param1 = N, itemId = mã món
    // Loại lạ, tham số sai, mã rỗng hoặc mã trùng -> InvalidPromotionException.
    void add(const std::string& type, const std::string& code, long long param1, long long param2,
             const std::string& itemId);

    const IPromotion& get(const std::string& code) const;  // mã không tồn tại -> InvalidPromotionException
    std::vector<std::string> codes() const;                 // theo thứ tự mã

private:
    static std::unique_ptr<IPromotion> create(const std::string& type, const std::string& code, long long param1,
                                              long long param2, const std::string& itemId);

    std::map<std::string, std::unique_ptr<IPromotion>> promotions_;
};
