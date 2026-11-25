#pragma once
// Bill: hóa đơn BẤT BIẾN, chụp lại tên/giá/số lượng tại thời điểm thanh toán
// (không phụ thuộc Menu sau này). Bất biến: tổng = tạm tính - giảm giá, giảm giá <= tạm tính.
#include <string>
#include <vector>

#include "Money.h"

class BillLine {
public:
    BillLine(std::string itemId, std::string itemName, int quantity, Money unitPrice);
    const std::string& itemId() const { return itemId_; }
    const std::string& itemName() const { return itemName_; }
    int quantity() const { return quantity_; }
    Money unitPrice() const { return unitPrice_; }
    Money total() const { return unitPrice_ * quantity_; }

private:
    std::string itemId_;
    std::string itemName_;
    int quantity_;
    Money unitPrice_;
};

class Bill {
public:
    Bill(std::string id, std::string orderId, std::vector<std::string> tableIds, std::vector<BillLine> lines,
         std::string promoCode, Money discount);

    const std::string& id() const { return id_; }
    const std::string& orderId() const { return orderId_; }
    const std::vector<std::string>& tableIds() const { return tableIds_; }
    const std::vector<BillLine>& lines() const { return lines_; }
    const std::string& promoCode() const { return promoCode_; }  // rỗng nếu không dùng
    Money subtotal() const;
    Money discount() const { return discount_; }
    Money total() const;

    std::string toString() const;  // nội dung in ra console

private:
    std::string id_;
    std::string orderId_;
    std::vector<std::string> tableIds_;
    std::vector<BillLine> lines_;
    std::string promoCode_;
    Money discount_;
};
