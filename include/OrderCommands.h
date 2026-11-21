#pragma once
#include "CommandRegistry.h"
#include "OrderService.h"
#include "PromotionFactory.h"
#include "Table.h"

namespace pos {

// Lệnh console cho bàn, order, gộp/tách, thanh toán (UC1, UC2, UC4, UC5).
class OrderCommands {
public:
    OrderCommands(OrderService& orders, const TableManager& tables, const PromotionFactory& promotions,
                  OrderService::PersistFn persist)
        : orders_(orders), tables_(tables), promotions_(promotions), persist_(std::move(persist)) {}
    void registerOn(CommandRegistry& registry);

private:
    OrderService& orders_;
    const TableManager& tables_;
    const PromotionFactory& promotions_;
    OrderService::PersistFn persist_;
};

}  // namespace pos
