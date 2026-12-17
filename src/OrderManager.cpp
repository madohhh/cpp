#include "OrderManager.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

#include "DateUtils.h"
#include "TextUtils.h"

namespace train {

OrderManager::OrderManager(SeatStock& stock, const HolidayCalendar& calendar)
    : stock_(stock), calendar_(calendar) {}

const LinkedList<Order>& OrderManager::orders() const noexcept {
    return orders_;
}

std::vector<Order> OrderManager::snapshot() const {
    std::vector<Order> result;
    result.reserve(orders_.size());
    orders_.for_each([&result](const Order& order) {
        result.push_back(order);
    });
    return result;
}

void OrderManager::replaceAll(std::vector<Order> loadedOrders) {
    orders_.clear();
    int maximumOrderNumber = 0;
    for (const Order& order : loadedOrders) {
        orders_.push_back(order);
        maximumOrderNumber =
            std::max(maximumOrderNumber, parseOrderNumber(order.id));
    }
    nextOrderNumber_ = maximumOrderNumber + 1;
}

bool OrderManager::create(
    const std::string& passengerName,
    int birthDate,
    int referenceDate,
    SeatClass seat,
    DayType dayType,
    TicketType ticketType,
    int quantity,
    Order& createdOrder,
    std::string& message
) {
    const std::string name = TextUtils::trim(passengerName);
    if (name.empty()) {
        message = "购票失败：乘客姓名不能为空。";
        return false;
    }
    if (name.size() > 40) {
        message = "购票失败：乘客姓名不能超过 40 个字节。";
        return false;
    }
    if (!DateUtils::isValidDate8(birthDate)) {
        message = "购票失败：出生日期无效。";
        return false;
    }
    if (!DateUtils::isValidDate8(referenceDate) || birthDate > referenceDate) {
        message = "购票失败：出生日期不能晚于当前日期。";
        return false;
    }
    if (quantity < 1 || quantity > FareRules::kMaxQuantity) {
        message = "购票失败：购票数量必须在 1 到 " +
                  std::to_string(FareRules::kMaxQuantity) + " 张之间。";
        return false;
    }
    if (static_cast<std::size_t>(seat) >= kSeatClassCount ||
        static_cast<std::size_t>(dayType) >= kDayTypeCount ||
        static_cast<std::size_t>(ticketType) >= kTicketTypeCount) {
        message = "购票失败：票务参数无效。";
        return false;
    }

    const int age = DateUtils::calcAge(birthDate, referenceDate);
    if (age < FareRules::kMinAge || age > FareRules::kMaxAge) {
        message = "购票失败：乘客年龄必须在 0 到 120 岁之间。";
        return false;
    }

    const PassengerType passengerType =
        FareRules::passengerTypeFromAge(age);
    const FareBreakdown fare = FareRules::calculateFare(
        seat, dayType, passengerType, ticketType, quantity
    );
    if (!stock_.take(seat, fare.seatsUsed)) {
        message = "购票失败：" + seatClassName(seat) + "余票不足，需要 " +
                  std::to_string(fare.seatsUsed) + " 个座位，当前仅剩 " +
                  std::to_string(stock_.count(seat)) + " 个。";
        return false;
    }

    Order order;
    order.id = nextOrderId();
    order.passengerName = name;
    order.birthDate = birthDate;
    order.age = age;
    order.passengerType = passengerType;
    order.seat = seat;
    order.dayType = dayType;
    order.ticketType = ticketType;
    order.quantity = quantity;
    order.seatsUsed = fare.seatsUsed;
    order.unitPriceCents = fare.unitPriceCents;
    order.totalCents = fare.totalCents;
    orders_.push_back(order);

    createdOrder = order;
    message = "购票成功：订单号 " + order.id + "。";
    return true;
}

bool OrderManager::refund(const std::string& orderId, std::string& message) {
    const Order* found = findById(orderId);
    if (found == nullptr) {
        message = "退票失败：未找到订单号 " + orderId + "。";
        return false;
    }

    const Order original = *found;
    if (!stock_.restore(original.seat, original.seatsUsed)) {
        message = "退票失败：余票恢复超出系统上限。";
        return false;
    }

    orders_.remove_if([&orderId](const Order& order) {
        return order.id == orderId;
    });
    message = "退票成功：订单号 " + orderId + "，已恢复 " +
              std::to_string(original.seatsUsed) + " 个" +
              seatClassName(original.seat) + "座位。";
    return true;
}

const Order* OrderManager::findById(const std::string& orderId) const {
    return orders_.find_if([&orderId](const Order& order) {
        return order.id == orderId;
    });
}

std::vector<Order> OrderManager::findByName(const std::string& keyword) const {
    const std::string normalized = TextUtils::trim(keyword);
    std::vector<Order> result;
    if (normalized.empty()) {
        return result;
    }

    orders_.for_each([&result, &normalized](const Order& order) {
        if (order.passengerName.find(normalized) != std::string::npos) {
            result.push_back(order);
        }
    });
    return result;
}

bool OrderManager::sortByAmount(bool descending, std::string& message) {
    if (orders_.empty()) {
        message = "当前没有订单，无法排序。";
        return false;
    }

    orders_.sort([descending](const Order& left, const Order& right) {
        if (left.totalCents != right.totalCents) {
            return descending
                ? left.totalCents > right.totalCents
                : left.totalCents < right.totalCents;
        }
        return left.id < right.id;
    });
    message = descending
        ? "订单已按应付金额从高到低排列。"
        : "订单已按应付金额从低到高排列。";
    return true;
}

SalesStatistics OrderManager::statistics() const {
    SalesStatistics result;
    result.orderCount = orders_.size();
    orders_.for_each([&result](const Order& order) {
        result.totalRevenueCents += order.totalCents;
        result.totalTickets += order.quantity;
        result.totalSeatsUsed += order.seatsUsed;
        if (static_cast<std::size_t>(order.seat) < kSeatClassCount) {
            ++result.seatCounts[static_cast<std::size_t>(order.seat)];
        }
        if (static_cast<std::size_t>(order.passengerType) <
            kPassengerTypeCount) {
            ++result.passengerCounts[
                static_cast<std::size_t>(order.passengerType)
            ];
        }
    });
    return result;
}

DayType OrderManager::classifyDate(int date) const noexcept {
    return calendar_.classify(date);
}

std::string OrderManager::nextOrderId() {
    std::ostringstream stream;
    stream << 'T' << std::setw(8) << std::setfill('0') << nextOrderNumber_;
    ++nextOrderNumber_;
    return stream.str();
}

int OrderManager::parseOrderNumber(const std::string& orderId) noexcept {
    if (orderId.size() < 2 || orderId.front() != 'T') {
        return 0;
    }
    int number = 0;
    if (!TextUtils::parseInt(orderId.substr(1), number)) {
        return 0;
    }
    return number;
}

}  // namespace train
