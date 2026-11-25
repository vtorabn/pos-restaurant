#pragma once
// OrderService: điều phối UC1, UC2, UC4, UC5. Sở hữu các Order; chỉ tham chiếu (không sở hữu) Menu, TableManager,
// BillingService.
// Gộp/tách bàn/thanh toán đều theo mẫu "làm thử trên BẢN SAO -> xong hết mới gán lại" (copy-and-swap, Bài 7):
// nếu có lỗi thì order và bàn giữ nguyên trạng thái ban đầu.
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "Bill.h"
#include "BillingService.h"
#include "IPromotion.h"
#include "Menu.h"
#include "Order.h"
#include "Table.h"

class OrderService {
public:
    using PersistFn = std::function<void(const Bill&)>;  // hàm ghi hóa đơn (Bài 9: std::function)

    OrderService(const Menu& menu, TableManager& tables, const BillingService& billing);

    // UC1
    Order& openTable(const std::string& tableId);
    // UC2
    void addItem(const std::string& tableId, const std::string& itemId, int quantity,
                 const std::string& drinkSize = "");
    void removeLine(const std::string& tableId, const std::string& itemId);
    void removeQuantity(const std::string& tableId, const std::string& itemId, int quantity,
                        const std::string& drinkSize = "");
    Order& orderOf(const std::string& tableId);  // order đang mở của bàn (kể cả bàn đã được gộp vào bàn khác)
    // UC4
    void mergeTables(const std::string& sourceTable, const std::string& targetTable);
    void splitLines(const std::string& sourceTable, const std::string& targetTable,
                    const std::vector<std::string>& itemIds);
    // UC5: lập Bill -> ghi (persist) -> mới đổi trạng thái. persist ném lỗi => trạng thái không đổi.
    Bill previewCheckout(const std::string& tableId, const IPromotion* promotion) const;
    Bill checkout(const std::string& tableId, const IPromotion* promotion, const PersistFn& persist = nullptr);

    std::vector<Order> openOrders() const;
    void restoreOpenOrder(const Order& order);
    int nextOrderNumber() const { return orderSeq_ + 1; }
    void setNextOrderNumber(int next);
    void setNextBillNumber(int next);  // để số hóa đơn không trùng giữa các lần chạy
    std::size_t openOrderCount() const;

private:
    Order* findOpenOrder(const std::string& tableId);  // nullptr nếu bàn không thuộc order đang mở nào

    const Menu& menu_;
    TableManager& tables_;
    const BillingService& billing_;
    std::map<std::string, Order> orders_;  // orderId -> Order
    int orderSeq_ = 0;
    int billSeq_ = 0;
};
