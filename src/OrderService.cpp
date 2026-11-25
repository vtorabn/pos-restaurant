#include "OrderService.h"

#include <algorithm>

#include "Exceptions.h"
#include "StringUtil.h"

static void requireOccupied(const Table& table) {
    if (table.status() != TableStatus::Occupied) {
        throw InvalidOrderException("bàn " + table.id() + " phải đang dùng (hiện: " + toString(table.status()) + ")");
    }
}

OrderService::OrderService(const Menu& menu, TableManager& tables, const BillingService& billing)
    : menu_(menu), tables_(tables), billing_(billing) {}

Order* OrderService::findOpenOrder(const std::string& tableId) {
    for (auto& [id, order] : orders_) {
        if (order.status() != Order::Status::Open) continue;
        const std::vector<std::string>& ids = order.tableIds();
        if (std::find(ids.begin(), ids.end(), tableId) != ids.end()) return &order;
    }
    return nullptr;
}

Order& OrderService::orderOf(const std::string& tableId) {
    Order* order = findOpenOrder(tableId);
    if (order == nullptr) {
        tables_.get(tableId);  // bàn không tồn tại -> NotFoundException
        throw InvalidOrderException("bàn " + tableId + " chưa mở, chưa có order");
    }
    return *order;
}

std::size_t OrderService::openOrderCount() const {
    std::size_t n = 0;
    for (const auto& [id, order] : orders_) {
        if (order.status() == Order::Status::Open) ++n;
    }
    return n;
}

void OrderService::setNextOrderNumber(int next) {
    if (next < 1) throw InvalidDataException("số order kế tiếp phải >= 1");
    if (next - 1 > orderSeq_) orderSeq_ = next - 1;
}

void OrderService::setNextBillNumber(int next) {
    if (next < 1) throw InvalidDataException("số hóa đơn kế tiếp phải >= 1");
    billSeq_ = next - 1;
}

std::vector<Order> OrderService::openOrders() const {
    std::vector<Order> result;
    for (const auto& entry : orders_) {
        if (entry.second.status() == Order::Status::Open) result.push_back(entry.second);
    }
    return result;
}

void OrderService::restoreOpenOrder(const Order& order) {
    if (orders_.contains(order.id())) throw InvalidDataException("order khôi phục bị trùng mã");
    if (order.tableIds().empty()) throw InvalidDataException("order khôi phục thiếu bàn");

    for (std::size_t i = 0; i < order.tableIds().size(); ++i) {
        Table& table = tables_.get(order.tableIds()[i]);
        if (table.status() != TableStatus::Free) throw InvalidDataException("bàn khôi phục bị trùng: " + table.id());
        table.occupy();
        if (i > 0) table.markMerged();
    }
    orders_.insert({order.id(), order});

    if (order.id().size() > 1 && order.id()[0] == 'O') {
        const int number = parseInt(order.id().substr(1), "mã order");
        setNextOrderNumber(number + 1);
    }
}

// ---------------- UC1 ----------------
Order& OrderService::openTable(const std::string& tableId) {
    Table& table = tables_.get(tableId);
    const std::string orderId = padded("O", orderSeq_ + 1, 4);
    Order order(orderId, tableId);
    table.occupy();  // bàn không trống -> TableOccupiedException, chưa đổi gì
    orders_.insert({orderId, order});
    ++orderSeq_;
    return orders_.at(orderId);
}

// ---------------- UC2 ----------------
void OrderService::addItem(const std::string& tableId, const std::string& itemId, int quantity,
                           const std::string& drinkSize) {
    Order& order = orderOf(tableId);
    const MenuItem& item = menu_.get(itemId);
    if (item.kind() == ItemKind::Drink) {
        const Drink& drink = static_cast<const Drink&>(item);
        const DrinkSize size = drinkSize.empty() ? drink.size() : parseDrinkSize(drinkSize);
        order.addLine(item, quantity, drink.basePrice() + sizeSurcharge(size), toString(size));
    } else {
        if (!drinkSize.empty()) throw InvalidOrderException("chỉ đồ uống mới có lựa chọn cỡ");
        order.addLine(item, quantity);
    }
}

void OrderService::removeLine(const std::string& tableId, const std::string& itemId) {
    orderOf(tableId).removeLine(itemId);
}

void OrderService::removeQuantity(const std::string& tableId, const std::string& itemId, int quantity,
                                  const std::string& drinkSize) {
    orderOf(tableId).reduceLine(itemId, quantity, drinkSize);
}

// ---------------- UC4: gộp ----------------
void OrderService::mergeTables(const std::string& sourceTable, const std::string& targetTable) {
    if (sourceTable == targetTable) throw InvalidOrderException("không thể gộp bàn với chính nó");
    Table& srcTable = tables_.get(sourceTable);
    Table& dstTable = tables_.get(targetTable);
    requireOccupied(srcTable);
    requireOccupied(dstTable);
    Order& srcOrder = orderOf(sourceTable);
    Order& dstOrder = orderOf(targetTable);

    // Bước 1: làm thử trên BẢN SAO (các bước này có thể ném lỗi, nhưng bản gốc chưa bị đụng tới)
    Order mergedOrder = dstOrder;
    mergedOrder.mergeFrom(srcOrder);
    Table mergedTable = srcTable;
    mergedTable.markMerged();

    // Bước 2: mọi thứ đã thành công -> chỉ còn các phép gán, không có kiểm tra nào nữa
    const std::string srcOrderId = srcOrder.id();
    dstOrder = mergedOrder;
    srcTable = mergedTable;
    orders_.erase(srcOrderId);  // order nguồn đã nằm trong order đích
}

// ---------------- UC4: tách ----------------
void OrderService::splitLines(const std::string& sourceTable, const std::string& targetTable,
                              const std::vector<std::string>& itemIds) {
    if (sourceTable == targetTable) throw InvalidOrderException("không thể tách sang chính bàn đó");
    if (itemIds.empty()) throw InvalidOrderException("chưa chọn món để tách");
    Table& srcTable = tables_.get(sourceTable);
    Table& dstTable = tables_.get(targetTable);
    requireOccupied(srcTable);
    if (dstTable.status() != TableStatus::Free) throw TableOccupiedException(targetTable);
    Order& srcOrder = orderOf(sourceTable);

    // Bước 1: làm thử trên bản sao
    Order srcCopy = srcOrder;
    const std::vector<OrderLine> moved = srcCopy.extractLines(itemIds);  // thiếu món -> NotFoundException
    if (srcCopy.empty()) throw InvalidOrderException("tách hết món sẽ làm bàn nguồn rỗng; hãy dùng gộp/thanh toán");
    Table dstCopy = dstTable;
    dstCopy.occupy();
    const std::string newId = padded("O", orderSeq_ + 1, 4);
    Order newOrder(newId, targetTable);
    newOrder.adoptLines(moved);

    // Bước 2: gán lại
    srcOrder = srcCopy;
    dstTable = dstCopy;
    orders_.insert({newId, newOrder});
    ++orderSeq_;
}

// ---------------- UC5: xem trước hóa đơn ----------------
Bill OrderService::previewCheckout(const std::string& tableId, const IPromotion* promotion) const {
    const Order* found = nullptr;
    for (const auto& entry : orders_) {
        if (entry.second.status() != Order::Status::Open) continue;
        const auto& ids = entry.second.tableIds();
        if (std::find(ids.begin(), ids.end(), tableId) != ids.end()) {
            found = &entry.second;
            break;
        }
    }
    if (found == nullptr) {
        tables_.get(tableId);
        throw InvalidOrderException("bàn " + tableId + " chưa mở, chưa có order");
    }
    const Order& order = *found;
    if (order.empty()) throw InvalidOrderException("order rỗng, không có gì để thanh toán");
    if (!order.allLinesSent()) throw InvalidOrderException("còn món chưa gửi bếp, hãy gửi bếp trước khi thanh toán");
    for (const std::string& t : order.tableIds()) {
        if (tables_.get(t).status() == TableStatus::Free) {
            throw InvalidOrderException("bàn " + t + " của order đang ở trạng thái Trống");
        }
    }
    return billing_.createBill(order, promotion, padded("B", billSeq_ + 1, 4));
}

// ---------------- UC5: thanh toán ----------------
Bill OrderService::checkout(const std::string& tableId, const IPromotion* promotion, const PersistFn& persist) {
    Order& order = orderOf(tableId);
    if (order.empty()) throw InvalidOrderException("order rỗng, không có gì để thanh toán");
    if (!order.allLinesSent()) throw InvalidOrderException("còn món chưa gửi bếp, hãy gửi bếp trước khi thanh toán");
    for (const std::string& t : order.tableIds()) {
        if (tables_.get(t).status() == TableStatus::Free) {
            throw InvalidOrderException("bàn " + t + " của order đang ở trạng thái Trống");
        }
    }

    // Lập hóa đơn rồi ghi file: ném lỗi ở đây thì CHƯA có gì thay đổi.
    Bill bill = billing_.createBill(order, promotion, padded("B", billSeq_ + 1, 4));
    if (persist) persist(bill);

    // Đến đây mới đổi trạng thái (các bàn đã được kiểm tra không phải Trống nên release() không ném lỗi).
    for (const std::string& t : order.tableIds()) tables_.get(t).release();
    order.markPaid();
    ++billSeq_;
    return bill;
}
