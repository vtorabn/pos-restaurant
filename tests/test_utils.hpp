#pragma once

#include <string>

#include "Bill.h"
#include "Exceptions.h"
#include "Inventory.h"
#include "IOrderObserver.h"
#include "KitchenTicket.h"
#include "Menu.h"
#include "MenuItem.h"
#include "Money.h"
#include "Order.h"
#include "Staff.h"
#include "Table.h"

void check(bool condition, const std::string& description);
int finishTest(const std::string& name);

Menu makeMenu();
TableManager makeTables();
Inventory makeInventory();

class ChangingPriceItem final : public MenuItem {
public:
    ChangingPriceItem();
    ItemKind kind() const override;
    Money price() const override;
    std::vector<IngredientRequirement> ingredients() const override;
    std::string describe() const override;
    void setPrice(long long value);

private:
    long long price_;
};

class CountingObserver final : public IOrderObserver {
public:
    void onTicketSent(const KitchenTicket& ticket) override;
    int count = 0;
};

class ThrowingObserver final : public IOrderObserver {
public:
    void onTicketSent(const KitchenTicket& ticket) override;
};
