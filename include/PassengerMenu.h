#pragma once

#include <functional>

#include "OrderManager.h"
#include "SeatStock.h"

namespace train {

class PassengerMenu {
public:
    PassengerMenu(
        OrderManager& orders,
        SeatStock& stock,
        std::function<void()> onDataChanged = {}
    );

    void run();

private:
    bool queryFare();
    bool buyTicket();
    bool queryOrders();
    bool refundTicket();
    bool lookupDayType();
    void notifyDataChanged() const;

    OrderManager& orders_;
    SeatStock& stock_;
    std::function<void()> onDataChanged_;
};

}  // namespace train
