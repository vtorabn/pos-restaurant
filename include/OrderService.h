#pragma once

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

namespace pos {

class OrderService {
public:
    using PersistFn = std::function<void(const Bill&)>;
    using ClockFn = std::function<std::string()>;

    OrderService(const Menu& menu, TableManager& tables, const BillingService& billing, ClockFn clock = {});

    // UC1
    Order& openTable(const std::string& tableId);
    // UC2
    void addItem(const std::string& tableId, const std::string& itemId, int quantity);
    void removeLine(const std::string& tableId, const std::string& itemId);
    Order& orderOf(const std::string& tableId);
    const Order& orderOf(const std::string& tableId) const;
    // UC4
    void mergeTables(const std::string& sourceTable, const std::string& targetTable);
    void splitLines(const std::string& sourceTable, const std::string& targetTable,
                    const std::vector<std::string>& itemIds);
    // UC5: lập Bill -> persist(bill) -> commit. persist ném => trạng thái không đổi.
    Bill checkout(const std::string& tableId, const IPromotion* promotion, const PersistFn& persist = {});

    void setNextBillNumber(int next);  // để số hóa đơn không trùng giữa các lần chạy
    std::size_t openOrderCount() const noexcept;

private:
    const std::string& orderIdOf(const std::string& tableId) const;  // NotFound / InvalidOrder
    Order& orderRef(const std::string& tableId) { return orders_.at(orderIdOf(tableId)); }
    std::string nextOrderId() const;

    const Menu& menu_;
    TableManager& tables_;
    const BillingService& billing_;
    ClockFn clock_;
    std::map<std::string, Order> orders_;               // orderId -> Order
    std::map<std::string, std::string> tableToOrder_;   // tableId -> orderId (chỉ bàn đang dùng/đã gộp)
    int orderSeq_ = 0;
    int billSeq_ = 0;
};

}  
