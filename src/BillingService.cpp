#include "BillingService.h"

#include "Exceptions.h"

namespace pos {

Bill BillingService::createBill(const Order& order, const IPromotion* promotion, const std::string& billId,
                                const std::string& timestamp) const {
    if (order.empty()) throw InvalidOrderException("order rỗng, không thể lập hóa đơn");
    std::vector<BillLine> lines;
    lines.reserve(order.lines().size());
    for (const OrderLine& l : order.lines()) {
        lines.emplace_back(l.itemId(), l.item().name(), l.quantity(), l.unitPrice());
    }
    Money discount;
    std::string code;
    if (promotion != nullptr) {
        discount = promotion->discount(order);
        code = promotion->code();
        if (discount > order.subtotal()) {
            throw InvalidPromotionException("khuyến mãi " + code + " giảm vượt tạm tính (vi phạm hợp đồng IPromotion)");
        }
    }
    return Bill(billId, timestamp, order.id(), order.tableIds(), std::move(lines), std::move(code), discount);
}

}  
