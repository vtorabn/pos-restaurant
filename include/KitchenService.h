#pragma once
#include <string>
#include <vector>

#include "IOrderObserver.h"
#include "Inventory.h"
#include "KitchenTicket.h"
#include "Order.h"

// UC3 - Gửi món xuống bếp. Là nguồn sự kiện (Subject) của mẫu Observer; observer KHÔNG thuộc sở hữu của service.
class KitchenService {
public:
    explicit KitchenService(Inventory& inventory) : inventory_(inventory) {}

    void attach(IOrderObserver* observer);  // nullptr -> InvalidDataException; gắn trùng -> bỏ qua
    void detach(IOrderObserver* observer);

    // Thứ tự: (1) kiểm tra, (2) dựng phiếu, (3) trừ kho, (4) đánh dấu đã gửi, (5) thông báo observer.
    // Lỗi ở (1)-(3) => kho và order giữ nguyên.
    // Lỗi của observer ở (5) bị cô lập: ghi vào lastObserverErrors(), KHÔNG hoàn tác nghiệp vụ.
    KitchenTicket submit(Order& order);

    const std::vector<std::string>& lastObserverErrors() const { return observerErrors_; }
    int ticketsIssued() const { return ticketSeq_; }
    int nextTicketNumber() const { return ticketSeq_ + 1; }
    void setNextTicketNumber(int next);

private:
    Inventory& inventory_;
    std::vector<IOrderObserver*> observers_;  // không sở hữu
    std::vector<std::string> observerErrors_;
    int ticketSeq_ = 0;
};
