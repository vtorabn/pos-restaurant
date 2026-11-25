#pragma once
#include "KitchenTicket.h"

// Observer (Bài 10): giao diện hẹp (ISP) chỉ có một sự kiện "đã gửi bếp".
class IOrderObserver {
public:
    virtual ~IOrderObserver() = default;
    virtual void onTicketSent(const KitchenTicket& ticket) = 0;
};
