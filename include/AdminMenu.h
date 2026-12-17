#pragma once

#include <functional>

#include "OrderManager.h"
#include "SeatStock.h"

namespace train {

class AdminMenu {
public:
    AdminMenu(
        OrderManager& orders,
        SeatStock& stock,
        std::function<void()> onDataChanged = {}
    );

    void run();

private:
    bool listAll() const;
    bool searchOrders() const;
    bool showStatistics() const;
    bool replenishStock();
    bool sortByAmount();

    OrderManager& orders_;
    SeatStock& stock_;
    std::function<void()> onDataChanged_;
};

}  // namespace train
