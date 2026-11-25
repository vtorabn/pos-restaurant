#pragma once
// OrderLine / Order. Order là giá trị sao chép được (Rule of Zero, Bài 3): các dòng giữ con trỏ KHÔNG sở hữu
// tới MenuItem do Menu sở hữu. Nhờ sao chép rẻ, OrderService dùng "copy-and-swap" cho gộp/tách bàn (Bài 7).
#include <string>
#include <vector>

#include "MenuItem.h"
#include "Money.h"

const int kMaxLineQuantity = 99;

class OrderLine {
public:
    OrderLine(const MenuItem& item, int quantity);  // quantity trong [1,99]; chốt đơn giá tại thời điểm gọi
    OrderLine(const MenuItem& item, int quantity, Money unitPrice, std::string option, bool sent);
    const MenuItem& item() const { return *item_; }
    const std::string& itemId() const { return item_->id(); }
    int quantity() const { return quantity_; }
    Money unitPrice() const { return unitPrice_; }
    Money lineTotal() const { return unitPrice_ * quantity_; }
    bool sent() const { return sent_; }
    const std::string& option() const { return option_; }

    void addQuantity(int extra);  // lỗi thì không đổi gì
    void reduceQuantity(int amount);
    void markSent() { sent_ = true; }

private:
    const MenuItem* item_;  // không sở hữu
    int quantity_;
    Money unitPrice_;       // đơn giá chốt: đổi giá menu sau đó không ảnh hưởng order
    bool sent_ = false;
    std::string option_;
};

class Order {
public:
    enum class Status { Open, Paid };

    Order(std::string id, std::string tableId);

    const std::string& id() const { return id_; }
    const std::vector<std::string>& tableIds() const { return tableIds_; }
    Status status() const { return status_; }
    const std::vector<OrderLine>& lines() const { return lines_; }
    bool empty() const { return lines_.empty(); }

    // Gọi món: gộp vào dòng CHƯA gửi bếp cùng món & cùng đơn giá; ngược lại tạo dòng mới.
    void addLine(const MenuItem& item, int quantity);
    void addLine(const MenuItem& item, int quantity, Money unitPrice, const std::string& option);
    void addRestoredLine(const MenuItem& item, int quantity, Money unitPrice, const std::string& option, bool sent);
    void addRestoredTable(const std::string& tableId);
    void reduceLine(const std::string& itemId, int quantity, const std::string& option = "");
    // Xóa các dòng chưa gửi bếp của món. Món đã gửi bếp không được xóa.
    void removeLine(const std::string& itemId);

    Money subtotal() const;
    std::vector<const OrderLine*> unsentLines() const;
    void markUnsentLinesSent();
    bool allLinesSent() const;

    void markPaid();  // Open -> Paid, ngược lại InvalidOrderException

    // Dùng cho gộp/tách bàn (luôn gọi trên BẢN SAO của order).
    void mergeFrom(const Order& other);
    std::vector<OrderLine> extractLines(const std::vector<std::string>& itemIds);  // lấy các dòng ra; thiếu món -> NotFoundException
    void adoptLines(const std::vector<OrderLine>& lines);

private:
    void ensureOpen() const;
    void insertLine(const OrderLine& line);
    bool hasItem(const std::string& itemId) const;

    std::string id_;
    std::vector<std::string> tableIds_;
    std::vector<OrderLine> lines_;
    Status status_ = Status::Open;
};
