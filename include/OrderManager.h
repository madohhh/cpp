#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "FareRules.h"
#include "HolidayCalendar.h"
#include "SeatStock.h"
#include "linked_list.hpp"

namespace train {

struct SalesStatistics {
    std::size_t orderCount = 0;
    long long totalRevenueCents = 0;
    long long totalTickets = 0;
    long long totalSeatsUsed = 0;
    std::array<std::size_t, kSeatClassCount> seatCounts{};
    std::array<std::size_t, kPassengerTypeCount> passengerCounts{};
};

class OrderManager {
public:
    OrderManager(SeatStock& stock, const HolidayCalendar& calendar);

    const LinkedList<Order>& orders() const noexcept;
    std::vector<Order> snapshot() const;
    void replaceAll(std::vector<Order> loadedOrders);

    bool create(
        const std::string& passengerName,
        int birthDate,
        int referenceDate,
        SeatClass seat,
        DayType dayType,
        TicketType ticketType,
        int quantity,
        Order& createdOrder,
        std::string& message
    );

    bool refund(const std::string& orderId, std::string& message);

    const Order* findById(const std::string& orderId) const;
    std::vector<Order> findByName(const std::string& keyword) const;
    bool sortByAmount(bool descending, std::string& message);
    SalesStatistics statistics() const;
    DayType classifyDate(int date) const noexcept;

private:
    std::string nextOrderId();
    static int parseOrderNumber(const std::string& orderId) noexcept;

    SeatStock& stock_;
    const HolidayCalendar& calendar_;
    LinkedList<Order> orders_;
    int nextOrderNumber_ = 1;
};

}  // namespace train
