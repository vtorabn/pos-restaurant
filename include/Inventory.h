#pragma once
#include <map>
#include <string>
#include <vector>

#include "MenuItem.h"

// Tồn kho nguyên liệu. consume() đảm bảo "hoặc trừ đủ tất cả, hoặc không trừ gì" (strong guarantee, Bài 7).
class Inventory {
public:
    void setStock(const std::string& name, int quantity);  // quantity >= 0
    int stock(const std::string& name) const;              // 0 nếu chưa có
    const std::map<std::string, int>& all() const { return stock_; }

    // Gộp yêu cầu trùng tên, kiểm tra TOÀN BỘ trước rồi mới trừ.
    // Thiếu -> OutOfIngredientException (nguyên liệu thiếu đầu tiên theo thứ tự tên); kho không đổi.
    void consume(const std::vector<IngredientRequirement>& requirements);

private:
    std::map<std::string, int> stock_;
};
