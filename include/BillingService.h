#pragma once
#include <string>

#include "Bill.h"
#include "IPromotion.h"
#include "Order.h"

namespace pos {

class BillingService {
public:
    Bill createBill(const Order& order, const IPromotion* promotion, const std::string& billId,
                    const std::string& timestamp) const;
};

}  
