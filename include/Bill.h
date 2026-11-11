#pragma once

#include <string>
#include <vector>

#include "Money.h"

namespace pos {

class BillLine {
public:
    BillLine(std::string itemId, std::string itemName, int quantity, Money unitPrice);
    const std::string& itemId() const noexcept { return itemId_; }
    const std::string& itemName() const noexcept { return itemName_; }
    int quantity() const noexcept { return quantity_; }
    Money unitPrice() const noexcept { return unitPrice_; }
    Money total() const { return unitPrice_ * quantity_; }

private:
    std::string itemId_;
    std::string itemName_;
    int quantity_;
    Money unitPrice_;
};

class Bill {
public:
    Bill(std::string id, std::string timestamp, std::string orderId, std::vector<std::string> tableIds,
         std::vector<BillLine> lines, std::string promoCode, Money discount);

    const std::string& id() const noexcept { return id_; }
    const std::string& timestamp() const noexcept { return timestamp_; }
    const std::string& orderId() const noexcept { return orderId_; }
    const std::vector<std::string>& tableIds() const noexcept { return tableIds_; }
    const std::vector<BillLine>& lines() const noexcept { return lines_; }
    const std::string& promoCode() const noexcept { return promoCode_; }  // rỗng nếu không dùng
    Money subtotal() const;
    Money discount() const noexcept { return discount_; }
    Money total() const;

    std::string toString() const;  // nội dung in ra console

private:
    std::string id_;
    std::string timestamp_;
    std::string orderId_;
    std::vector<std::string> tableIds_;
    std::vector<BillLine> lines_;
    std::string promoCode_;
    Money discount_;
};

}  // namespace pos
