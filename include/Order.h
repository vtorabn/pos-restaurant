#pragma once

#include <string>
#include <vector>

#include "MenuItem.h"
#include "Money.h"

namespace pos {

inline constexpr int kMaxLineQuantity = 99;

class OrderLine {
public:
    OrderLine(const MenuItem& item, int quantity);  // quantity trong [1,99]; chốt đơn giá tại thời điểm gọi
    const MenuItem& item() const noexcept { return *item_; }
    const std::string& itemId() const noexcept { return item_->id(); }
    int quantity() const noexcept { return quantity_; }
    Money unitPrice() const noexcept { return unitPrice_; }
    Money lineTotal() const { return unitPrice_ * quantity_; }
    bool sent() const noexcept { return sent_; }

    void addQuantity(int extra);       // bảo đảm mạnh: lỗi thì không đổi
    void markSent() noexcept { sent_ = true; }

private:
    const MenuItem* item_;  // không sở hữu
    int quantity_;
    Money unitPrice_;       // đơn giá chốt: đổi giá menu sau đó không ảnh hưởng order
    bool sent_ = false;
};

class Order {
public:
    enum class Status { Open, Paid };

    Order(std::string id, std::string tableId);

    const std::string& id() const noexcept { return id_; }
    const std::vector<std::string>& tableIds() const noexcept { return tableIds_; }
    Status status() const noexcept { return status_; }
    const std::vector<OrderLine>& lines() const noexcept { return lines_; }
    bool empty() const noexcept { return lines_.empty(); }

    // Gọi món: gộp vào dòng CHƯA gửi bếp cùng món & cùng đơn giá; ngược lại tạo dòng mới.
    void addLine(const MenuItem& item, int quantity);
    // Xóa các dòng chưa gửi bếp của món. Món đã gửi bếp không được xóa.
    void removeLine(const std::string& itemId);

    Money subtotal() const;
    std::vector<const OrderLine*> unsentLines() const;
    void markUnsentLinesSent() noexcept;  // bước COMMIT của gửi bếp: không ném
    bool allLinesSent() const noexcept;

    void markPaid();                      // Open -> Paid, ngược lại InvalidOrderException
    void addTable(const std::string& tableId);

    // Dùng cho gộp/tách (gọi trên BẢN SAO). Bảo đảm cơ bản.
    void mergeFrom(const Order& other);
    std::vector<OrderLine> extractLines(const std::vector<std::string>& itemIds);  // NotFoundException nếu thiếu
    void adoptLines(std::vector<OrderLine> lines);

private:
    void ensureOpen() const;
    void insertLine(OrderLine line);

    std::string id_;
    std::vector<std::string> tableIds_;
    std::vector<OrderLine> lines_;
    Status status_ = Status::Open;
};

}  
