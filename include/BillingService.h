#pragma once
#include <string>

#include "Bill.h"
#include "IPromotion.h"
#include "Order.h"

// Lập Bill từ Order (không sửa Order). Phụ thuộc vào trừu tượng IPromotion, không phụ thuộc lớp con (DIP, Bài 10).
class BillingService {
public:
    // promotion == nullptr: không giảm giá. Giảm giá vượt tạm tính -> InvalidPromotionException.
    Bill createBill(const Order& order, const IPromotion* promotion, const std::string& billId) const;
};
