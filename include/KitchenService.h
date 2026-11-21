#pragma once
#include <string>
#include <vector>

#include "IOrderObserver.h"
#include "Inventory.h"
#include "KitchenTicket.h"
#include "Order.h"

namespace pos {

// UC3 - Gửi món xuống bếp. Nguồn sự kiện của Observer; observer KHÔNG thuộc sở hữu của service.
class KitchenService {
public:
    explicit KitchenService(Inventory& inventory) : inventory_(inventory) {}

    void attach(IOrderObserver* observer);   // nullptr hoặc trùng -> bỏ qua / InvalidDataException
    void detach(IOrderObserver* observer) noexcept;

    // Thứ tự: (1) kiểm tra, (2) dựng phiếu, (3) trừ kho (mạnh), (4) đánh dấu đã gửi (noexcept),
    // (5) thông báo observer. Lỗi ở (1)-(3) => kho và order giữ nguyên.
    // Lỗi của observer ở (5) bị cô lập: ghi vào lastObserverErrors(), KHÔNG hoàn tác nghiệp vụ.
    KitchenTicket submit(Order& order);

    const std::vector<std::string>& lastObserverErrors() const noexcept { return observerErrors_; }
    int ticketsIssued() const noexcept { return ticketSeq_; }

private:
    Inventory& inventory_;
    std::vector<IOrderObserver*> observers_;  // không sở hữu
    std::vector<std::string> observerErrors_;
    int ticketSeq_ = 0;
};

}  // namespace pos
