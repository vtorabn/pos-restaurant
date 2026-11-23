#pragma once
#include "CommandRegistry.h"
#include "Inventory.h"
#include "KitchenService.h"
#include "OrderService.h"
#include "Staff.h"

namespace pos {

// Lệnh console cho bếp (UC3): gửi bếp, xem/lấy phiếu của đầu bếp, xem tồn kho.
class KitchenCommands {
public:
    KitchenCommands(KitchenService& kitchen, OrderService& orders, Chef& chef, const Inventory& inventory)
        : kitchen_(kitchen), orders_(orders), chef_(chef), inventory_(inventory) {}
    void registerOn(CommandRegistry& registry);

private:
    KitchenService& kitchen_;
    OrderService& orders_;
    Chef& chef_;
    const Inventory& inventory_;
};

}  // namespace pos
