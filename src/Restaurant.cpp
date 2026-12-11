#include "Restaurant.h"
#include "Exceptions.h"
#include "Util.h"

Restaurant::Restaurant() {
    attach(&kitchen_);
    attach(&log_);
}

Table& Restaurant::table(const std::string& id) {
    for (auto& t : tables_)
        if (t.getId() == id) return t;
    throw NotFound("Không có bàn mã " + id);
}

Order& Restaurant::order(const std::string& tableId) {
    auto it = orders_.find(tableId);
    if (it == orders_.end()) throw NotFound("Bàn " + tableId + " chưa có order (hãy mở bàn trước)");
    return it->second;
}

void Restaurant::openTable(const std::string& tableId, int guests) {
    table(tableId).open(guests);
    orders_.emplace(tableId, Order{makeCode("O", nextOrderId_++), tableId});
    log_.add("Mở bàn " + tableId + " cho " + std::to_string(guests) + " khách");
}

void Restaurant::addItem(const std::string& tableId, const std::string& itemId, int qty) {
    if (qty <= 0 || qty > 1000) throw InvalidInput("Số lượng mỗi lần gọi phải từ 1 đến 1.000");
    Order& target = order(tableId);
    const MenuItem& item = menu_.get(itemId);
    if (item.getRecipe().empty()) throw InvalidInput("Món " + itemId + " chưa khai báo nguyên liệu");

    std::map<std::string, int> required;
    for (const auto& entry : orders_)
        for (const auto& line : entry.second.getLines()) {
            if (line.cooked) continue;
            const MenuItem* oldItem = menu_.find(line.itemId);
            if (!oldItem) throw NotFound("Món " + line.itemId + " không còn trong thực đơn");
            for (const auto& ingredient : oldItem->getRecipe())
                required[ingredient.first] += ingredient.second * line.qty;
        }
    for (const auto& ingredient : item.getRecipe())
        required[ingredient.first] += ingredient.second * qty;

    inventory_.checkAvailable(required);
    target.addLine(item, qty);
}

void Restaurant::sendToKitchen(const std::string& tableId) {
    Order& o = order(tableId);
    std::vector<OrderLine> fresh = o.markSent();
    if (fresh.empty()) throw InvalidInput("Không có món mới nào để gửi bếp");
    for (IOrderObserver* ob : observers_) ob->onOrderSent(o, fresh);
}

void Restaurant::closeEmptyTable(const std::string& tableId) {
    if (!order(tableId).getLines().empty()) throw InvalidInput("Bàn đã có món, hãy thanh toán thay vì đóng bàn");
    orders_.erase(tableId);
    table(tableId).close();
    log_.add("Đóng bàn " + tableId + " (chưa gọi món)");
}

Ticket Restaurant::cookNext() {
    if (kitchen_.pending().empty()) throw NotFound("Bếp không còn phiếu nào đang chờ");
    const Ticket& next = kitchen_.pending().front();
    bool found = false;
    for (const auto& entry : orders_)
        for (const auto& line : entry.second.getLines())
            if (line.originOrderId == next.orderId && line.lineId == next.lineId) found = true;
    if (!found) throw NotFound("Phiếu bếp không còn order tương ứng");

    Ticket ticket = kitchen_.cookNext(inventory_, menu_);
    for (auto& entry : orders_)
        if (entry.second.markCooked(ticket.orderId, ticket.lineId)) break;
    return ticket;
}

void Restaurant::mergeTables(const std::string& from, const std::string& to) {
    if (from == to) throw InvalidInput("Phải chọn hai bàn khác nhau");
    Order& src = order(from);
    Order& dest = order(to);
    Table& sourceTable = table(from);
    Table& targetTable = table(to);
    if (!sourceTable.occupied() || !targetTable.occupied())
        throw InvalidInput("Cả hai bàn phải đang có khách mới gộp được");

    dest.mergeFrom(src);
    targetTable.mergeGuests(sourceTable);
    kitchen_.moveTable(from, to);
    orders_.erase(from);
    sourceTable.close();
    log_.add("Gộp bàn " + from + " vào bàn " + to);
}

void Restaurant::splitTable(const std::string& from, const std::string& to, int guests,
                            const std::set<std::string>& items) {
    if (from == to) throw InvalidInput("Phải chọn hai bàn khác nhau");
    Table& sourceTable = table(from);
    Table& targetTable = table(to);
    Order& sourceOrder = order(from);

    if (targetTable.occupied() || orders_.count(to) > 0) throw TableOccupied(to);
    if (sourceTable.getCapacity() != sourceTable.getBaseCapacity())
        throw InvalidInput("Chỉ tách trực tiếp từ một bàn đơn, không tách cụm bàn đã gộp");
    if (guests <= 0 || guests >= sourceTable.getGuests())
        throw InvalidInput("Số khách chuyển đi phải nhỏ hơn số khách đang ở bàn nguồn");
    if (items.empty()) throw InvalidInput("Hãy chọn ít nhất một món để chuyển");

    for (const auto& itemId : items)
        if (!sourceOrder.hasUnsentItem(itemId))
            throw InvalidInput("Không có món " + itemId + " chưa gửi bếp để chuyển");

    targetTable.open(guests);
    orders_.emplace(to, Order{makeCode("O", nextOrderId_++), to});
    for (const auto& itemId : items) sourceOrder.moveUnsentTo(order(to), itemId);
    sourceTable.removeGuests(guests);
    log_.add("Tách " + std::to_string(guests) + " khách từ " + from + " sang " + to);
}

Bill Restaurant::checkout(const std::string& tableId, const std::string& promo) {
    Order& current = order(tableId);
    if (!current.allCooked()) throw InvalidInput("Chưa thể thanh toán: hãy gửi bếp và đợi tất cả món hoàn thành");
    Bill b = billing_.checkout(current, promo);
    orders_.erase(tableId);
    table(tableId).close();
    log_.add("Thanh toán bàn " + tableId + ": " + b.total.str());
    return b;
}

void Restaurant::loadAll(const std::string& dir) {
    std::vector<Table> loaded;
    std::set<std::string> ids;
    for (const auto& f : readCsv(dir + "/tables.csv", 2)) {
        if (!ids.insert(f[0]).second) throw FileError("Mã bàn bị trùng: " + f[0]);
        loaded.push_back(Table{f[0], parseNumber<int>(f[1])});
    }
    if (loaded.empty()) throw FileError("Danh sách bàn không được để trống");
    menu_.load(dir + "/menu.csv");
    inventory_.load(dir + "/inventory.csv");
    billing_.load(dir + "/bills.csv");
    tables_ = loaded;
}
