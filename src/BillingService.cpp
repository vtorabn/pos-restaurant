#include "BillingService.h"

#include "Exceptions.h"

Bill BillingService::createBill(const Order& order, const IPromotion* promotion, const std::string& billId) const {
    if (order.empty()) throw InvalidOrderException("order rỗng, không thể lập hóa đơn");
    std::vector<BillLine> lines;
    for (const OrderLine& l : order.lines()) {
        std::string itemName = l.item().name();
        if (!l.option().empty()) itemName += " (cỡ " + l.option() + ")";
        lines.push_back(BillLine(l.itemId(), itemName, l.quantity(), l.unitPrice()));
    }
    Money discount;
    std::string code;
    if (promotion != nullptr) {
        discount = promotion->discount(order);  // gọi ảo: mỗi loại khuyến mãi tự tính theo cách của nó
        code = promotion->code();
        if (discount > order.subtotal()) {
            throw InvalidPromotionException("khuyến mãi " + code + " giảm vượt tạm tính (vi phạm hợp đồng IPromotion)");
        }
    }
    return Bill(billId, order.id(), order.tableIds(), lines, code, discount);
}
