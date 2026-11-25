#include "test_utils.hpp"

#include <iostream>
#include <memory>
#include <vector>

static int g_testTotal = 0;
static int g_testFailed = 0;

void check(bool condition, const std::string& description) {
    ++g_testTotal;
    if (!condition) {
        ++g_testFailed;
        std::cout << "  [FAIL] " << description << '\n';
    }
}

int finishTest(const std::string& name) {
    std::cout << "== " << name << '\n';
    std::cout << "Tổng: " << g_testTotal << " kiểm tra, " << g_testFailed << " thất bại\n";
    if (g_testFailed == 0) {
        std::cout << "TẤT CẢ TEST ĐẠT\n";
        return 0;
    }
    std::cout << "CÓ TEST THẤT BẠI\n";
    return 1;
}

Menu makeMenu() {
    Menu menu;
    menu.add(std::make_unique<Food>("F01", "Pho bo", Money(55000), 0, 8,
                                   std::vector<IngredientRequirement>{{"banh pho", 1}, {"thit bo", 1}}));
    menu.add(std::make_unique<Food>("F02", "Bun cha", Money(50000), 1, 10,
                                   std::vector<IngredientRequirement>{{"bun", 1}}));
    menu.add(std::make_unique<Drink>("D01", "Tra da", Money(5000), DrinkSize::S,
                                    std::vector<IngredientRequirement>{{"tra", 1}}));
    menu.add(std::make_unique<Drink>("D02", "Ca phe", Money(25000), DrinkSize::M,
                                    std::vector<IngredientRequirement>{{"ca phe", 1}}));
    menu.add(std::make_unique<Combo>("C01", "Combo pho ca phe",
                                    std::vector<const MenuItem*>{menu.find("F01"), menu.find("D02")}, 10));
    return menu;
}

TableManager makeTables() {
    TableManager tables;
    tables.add(Table("T01", 2));
    tables.add(Table("T02", 2));
    tables.add(Table("T03", 4));
    tables.add(Table("T04", 6));
    return tables;
}

Inventory makeInventory() {
    Inventory inventory;
    inventory.setStock("banh pho", 10);
    inventory.setStock("thit bo", 10);
    inventory.setStock("bun", 3);
    inventory.setStock("tra", 10);
    inventory.setStock("ca phe", 10);
    return inventory;
}

ChangingPriceItem::ChangingPriceItem() : MenuItem("X01", "Mon doi gia"), price_(10000) {}
ItemKind ChangingPriceItem::kind() const { return ItemKind::Food; }
Money ChangingPriceItem::price() const { return Money(price_); }
std::vector<IngredientRequirement> ChangingPriceItem::ingredients() const { return {}; }
std::string ChangingPriceItem::describe() const { return "X01"; }
void ChangingPriceItem::setPrice(long long value) { price_ = value; }

void CountingObserver::onTicketSent(const KitchenTicket&) { ++count; }
void ThrowingObserver::onTicketSent(const KitchenTicket&) { throw std::runtime_error("observer hong"); }
