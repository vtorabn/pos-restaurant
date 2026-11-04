#pragma once
#include <map>
#include <string>
#include <vector>

#include "MenuItem.h"

namespace pos {

// Tồn kho nguyên liệu. consume() đảm bảo MẠNH: hoặc trừ đủ tất cả, hoặc không trừ gì.
class Inventory {
public:
    void setStock(const std::string& name, int quantity);  // quantity >= 0
    int stock(const std::string& name) const noexcept;     // 0 nếu chưa có
    const std::map<std::string, int>& all() const noexcept { return stock_; }

    // Gộp yêu cầu trùng tên, kiểm tra TOÀN BỘ trước rồi mới trừ.
    // Thiếu -> OutOfIngredientException (nguyên liệu thiếu đầu tiên theo thứ tự tên); kho không đổi.
    void consume(const std::vector<IngredientRequirement>& requirements);

private:
    std::map<std::string, int> stock_;
};

}  // namespace pos
