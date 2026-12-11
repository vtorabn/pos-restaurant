#pragma once
#include <string>
#include <vector>
#include "MenuItem.h"
#include "Exceptions.h"
#include "Money.h"
#include "Util.h"

struct OrderLine {
    std::string itemId;
    std::string name;
    Money unitPrice;  // chốt giá tại lúc gọi món
    int qty;
    bool sent{false};    // đã gửi xuống bếp chưa
    bool cooked{false};  // bếp đã nấu xong chưa
    std::string originOrderId;
    int lineId{0};
    OrderLine(const std::string& itemId, const std::string& name, Money unitPrice, int qty,
              bool sent = false, bool cooked = false,
              const std::string& originOrderId = "", int lineId = 0)
        : itemId{itemId}, name{name}, unitPrice{unitPrice}, qty{qty}, sent{sent},
          cooked{cooked}, originOrderId{originOrderId}, lineId{lineId} {}
    Money total() const { return qty * unitPrice; }
};

class Order {
    std::string id, tableId;
    std::vector<OrderLine> lines;
    int nextLineId{1};
public:
    Order(const std::string& id, const std::string& tableId) : id{id}, tableId{tableId} {}
    const std::string& getId() const { return id; }
    const std::string& getTableId() const { return tableId; }
    const std::vector<OrderLine>& getLines() const { return lines; }
    void addLine(const MenuItem& item, int qty);
    Money subtotal() const;
    std::vector<OrderLine> markSent();      // trả về các dòng vừa được gửi
    void mergeFrom(const Order& other);
    bool allCooked() const;
    bool hasUnsentItem(const std::string& itemId) const;
    void moveUnsentTo(Order& target, const std::string& itemId);
    bool markCooked(const std::string& originOrderId, int lineId);
};

class Table {
    std::string id;
    int capacity, baseCapacity, guests{0};
public:
    Table(const std::string& id, int capacity) : id{id}, capacity{capacity}, baseCapacity{capacity} {
        checkPrefix(id, 'T');
        if (capacity <= 0) throw InvalidInput("Sức chứa bàn phải lớn hơn 0");
    }
    const std::string& getId() const { return id; }
    int getCapacity() const { return capacity; }
    int getBaseCapacity() const { return baseCapacity; }
    int getGuests() const { return guests; }
    bool occupied() const { return guests > 0; }
    void open(int g) {
        if (occupied()) throw TableOccupied(id);
        if (g <= 0 || g > capacity) throw InvalidInput("Số khách không hợp lệ (bàn chứa tối đa " + std::to_string(capacity) + ")");
        guests = g;
    }
    void mergeGuests(const Table& other) {
        if (!occupied() || !other.occupied()) throw InvalidInput("Cả hai bàn phải đang có khách mới gộp được");
        guests += other.guests;
        capacity += other.capacity;
    }
    void removeGuests(int count) {
        if (count <= 0 || count >= guests) throw InvalidInput("Số khách chuyển đi không hợp lệ");
        guests -= count;
    }
    void close() { guests = 0; capacity = baseCapacity; }
};
