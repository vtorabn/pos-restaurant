#pragma once
#include "KitchenTicket.h"

namespace pos {

// Observer: giao diện hẹp (ISP) chỉ có một sự kiện "đã gửi bếp".
class IOrderObserver {
public:
    virtual ~IOrderObserver() = default;
    virtual void onTicketSent(const KitchenTicket& ticket) = 0;
};

}  // namespace pos
