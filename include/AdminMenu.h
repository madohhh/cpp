#pragma once

#include <functional>

class OrderManager;
class SeatStock;

// 管理员功能：查看订单、销售统计、补充余票、按金额排序查看。
class AdminMenu {
public:
    AdminMenu(OrderManager& orders, SeatStock& stock,
              std::function<void()> onDataChanged = {});

    void run();

private:
    void listAll() const;
    void showStats() const;
    void replenishStock();
    void sortByAmount() const;

    OrderManager& orders_;
    SeatStock& stock_;
    std::function<void()> onDataChanged_;
};
