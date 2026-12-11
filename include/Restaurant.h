#pragma once
#include <map>
#include <set>
#include <string>
#include <vector>
#include "Billing.h"
#include "Inventory.h"
#include "Kitchen.h"
#include "Menu.h"
#include "Observer.h"
#include "Order.h"

// Facade + Subject của Observer: điều phối nghiệp vụ nhà hàng.
class Restaurant {
    Menu menu_;
    Inventory inventory_;
    Kitchen kitchen_;
    ActivityLog log_;
    Billing billing_;
    std::vector<Table> tables_;
    std::map<std::string, Order> orders_;
    std::vector<IOrderObserver*> observers_;
    int nextOrderId_{1};
public:
    Restaurant();
    Menu& menu() { return menu_; }
    Inventory& inventory() { return inventory_; }
    const Kitchen& kitchen() const { return kitchen_; }
    ActivityLog& log() { return log_; }
    Billing& billing() { return billing_; }
    std::vector<Table>& tables() { return tables_; }

    void attach(IOrderObserver* o) { observers_.push_back(o); }
    Table& table(const std::string& id);
    bool hasOrder(const std::string& tableId) const { return orders_.count(tableId) > 0; }
    Order& order(const std::string& tableId);
    void openTable(const std::string& tableId, int guests);
    void addItem(const std::string& tableId, const std::string& itemId, int qty);
    void sendToKitchen(const std::string& tableId);
    void closeEmptyTable(const std::string& tableId);  // đóng bàn chưa gọi món nào
    Ticket cookNext();
    void mergeTables(const std::string& from, const std::string& to);
    void splitTable(const std::string& from, const std::string& to, int guests, const std::set<std::string>& items);
    Bill checkout(const std::string& tableId, const std::string& promo);
    void loadAll(const std::string& dir);
};
