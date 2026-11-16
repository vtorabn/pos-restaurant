#include "OrderService.h"

#include <chrono>
#include <ctime>
#include <iterator>

#include "Exceptions.h"
#include "StringUtil.h"

namespace pos {

namespace {

std::string systemTimestamp() {
    const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm{};
    localtime_r(&now, &tm);
    char buffer[32];
    std::strftime(buffer, sizeof buffer, "%Y-%m-%d %H:%M:%S", &tm);
    return buffer;
}

void requireOccupied(const Table& table) {
    if (table.status() != TableStatus::Occupied) {
        throw InvalidOrderException("bàn " + table.id() + " phải đang dùng (hiện: " + toString(table.status()) + ")");
    }
}

}  // namespace

OrderService::OrderService(const Menu& menu, TableManager& tables, const BillingService& billing, ClockFn clock)
    : menu_(menu), tables_(tables), billing_(billing), clock_(clock ? std::move(clock) : ClockFn(systemTimestamp)) {}

std::string OrderService::nextOrderId() const { return util::padded("O", orderSeq_ + 1, 4); }

const std::string& OrderService::orderIdOf(const std::string& tableId) const {
    const auto mapping = tableToOrder_.find(tableId);
    if (mapping == tableToOrder_.end()) {
        (void)tables_.get(tableId);  // bàn không tồn tại -> NotFoundException
        throw InvalidOrderException("bàn " + tableId + " chưa mở, chưa có order");
    }
    return mapping->second;
}

Order& OrderService::orderOf(const std::string& tableId) { return orderRef(tableId); }
const Order& OrderService::orderOf(const std::string& tableId) const { return orders_.at(orderIdOf(tableId)); }

std::size_t OrderService::openOrderCount() const noexcept {
    std::size_t n = 0;
    for (const auto& [id, order] : orders_) n += (order.status() == Order::Status::Open) ? 1 : 0;
    return n;
}

void OrderService::setNextBillNumber(int next) {
    if (next < 1) throw InvalidDataException("số hóa đơn kế tiếp phải >= 1");
    billSeq_ = next - 1;
}

// ---------------- UC1 ----------------
Order& OrderService::openTable(const std::string& tableId) {
    Table& table = tables_.get(tableId);
    Table probe = table;
    probe.occupy();  // kiểm tra trước: bàn không trống -> TableOccupiedException, chưa đổi gì

    const std::string orderId = nextOrderId();
    const auto [orderIt, inserted] = orders_.emplace(orderId, Order(orderId, tableId));
    (void)inserted;
    try {
        tableToOrder_.emplace(tableId, orderId);
    } catch (...) {
        orders_.erase(orderIt);
        throw;
    }
    table.occupy();  // đã kiểm tra bằng probe nên không ném
    ++orderSeq_;
    return orderIt->second;
}

// ---------------- UC2 ----------------
void OrderService::addItem(const std::string& tableId, const std::string& itemId, int quantity) {
    Order& order = orderRef(tableId);
    order.addLine(menu_.get(itemId), quantity);
}

void OrderService::removeLine(const std::string& tableId, const std::string& itemId) {
    orderRef(tableId).removeLine(itemId);
}

// ---------------- UC4: gộp ----------------
void OrderService::mergeTables(const std::string& sourceTable, const std::string& targetTable) {
    if (sourceTable == targetTable) throw InvalidOrderException("không thể gộp bàn với chính nó");
    Table& src = tables_.get(sourceTable);
    Table& dst = tables_.get(targetTable);
    requireOccupied(src);
    requireOccupied(dst);
    Order& srcOrder = orderRef(sourceTable);
    Order& dstOrder = orderRef(targetTable);

    // --- Pha chuẩn bị: chỉ làm trên bản sao (có thể ném) ---
    Order merged = dstOrder;
    merged.mergeFrom(srcOrder);
    Table srcCopy = src;
    srcCopy.markMerged();

    const std::string dstOrderId = dstOrder.id();
    const std::string srcOrderId = srcOrder.id();
    // Mọi bàn của order nguồn (kể cả bàn đã gộp trước đó) sẽ trỏ về order đích.
    std::vector<std::map<std::string, std::string>::iterator> remapIts;
    std::vector<std::string> newValues;
    for (const std::string& t : srcOrder.tableIds()) {
        remapIts.push_back(tableToOrder_.find(t));
        newValues.push_back(dstOrderId);
    }
    const auto srcOrderIt = orders_.find(srcOrderId);

    // --- Pha commit: chỉ swap/erase, không ném ---
    std::swap(dstOrder, merged);
    std::swap(src, srcCopy);
    for (std::size_t i = 0; i < remapIts.size(); ++i) remapIts[i]->second.swap(newValues[i]);
    orders_.erase(srcOrderIt);
}

// ---------------- UC4: tách ----------------
void OrderService::splitLines(const std::string& sourceTable, const std::string& targetTable,
                              const std::vector<std::string>& itemIds) {
    if (sourceTable == targetTable) throw InvalidOrderException("không thể tách sang chính bàn đó");
    if (itemIds.empty()) throw InvalidOrderException("chưa chọn món để tách");
    Table& src = tables_.get(sourceTable);
    Table& dst = tables_.get(targetTable);
    requireOccupied(src);
    if (dst.status() != TableStatus::Free) throw TableOccupiedException(targetTable);
    Order& srcOrder = orderRef(sourceTable);

    // --- Pha chuẩn bị trên bản sao ---
    Order srcCopy = srcOrder;
    std::vector<OrderLine> moved = srcCopy.extractLines(itemIds);  // NotFoundException nếu thiếu món
    if (srcCopy.empty()) throw InvalidOrderException("tách hết món sẽ làm bàn nguồn rỗng; hãy dùng gộp/thanh toán");
    Table dstCopy = dst;
    dstCopy.occupy();
    const std::string newId = nextOrderId();
    Order newOrder(newId, targetTable);
    newOrder.adoptLines(std::move(moved));

    // --- Commit: hai thao tác có thể ném (cấp phát) đặt trước, có hoàn tác ---
    const auto [newIt, inserted] = orders_.emplace(newId, std::move(newOrder));
    (void)inserted;
    try {
        tableToOrder_.emplace(targetTable, newId);
    } catch (...) {
        orders_.erase(newIt);
        throw;
    }
    std::swap(srcOrder, srcCopy);  // từ đây chỉ còn thao tác không ném
    std::swap(dst, dstCopy);
    ++orderSeq_;
}

// ---------------- UC5: thanh toán ----------------
Bill OrderService::checkout(const std::string& tableId, const IPromotion* promotion, const PersistFn& persist) {
    Order& order = orderRef(tableId);
    if (order.status() != Order::Status::Open) throw InvalidOrderException("order đã thanh toán");
    if (order.empty()) throw InvalidOrderException("order rỗng, không có gì để thanh toán");
    if (!order.allLinesSent()) throw InvalidOrderException("còn món chưa gửi bếp, hãy gửi bếp trước khi thanh toán");

    // Mọi bàn thuộc order phải ở trạng thái hợp lệ trước khi commit (để release() không thể ném).
    std::vector<Table*> orderTables;
    std::vector<std::map<std::string, std::string>::iterator> mappingIts;
    for (const std::string& t : order.tableIds()) {
        Table& table = tables_.get(t);
        if (table.status() == TableStatus::Free) throw InvalidOrderException("bàn " + t + " của order đang ở trạng thái Trống");
        orderTables.push_back(&table);
        mappingIts.push_back(tableToOrder_.find(t));
    }

    // Lập hóa đơn (hàm thuần) rồi ghi bền: ném ở đây thì CHƯA có gì thay đổi.
    Bill bill = billing_.createBill(order, promotion, util::padded("B", billSeq_ + 1, 4), clock_());
    if (persist) persist(bill);

    // --- Commit: không ném ---
    for (Table* table : orderTables) table->release();
    order.markPaid();
    for (const auto it : mappingIts) {
        if (it != tableToOrder_.end()) tableToOrder_.erase(it);
    }
    ++billSeq_;
    return bill;
}

}
