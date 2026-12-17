#include <string>
#include <vector>

#include "HolidayCalendar.h"
#include "OrderManager.h"
#include "TestFramework.h"

TEST_CASE(order_create_and_stock) {
    train::SeatStock stock;
    train::HolidayCalendar calendar;
    train::OrderManager orders(stock, calendar);

    train::Order created;
    std::string message;
    CHECK(orders.create(
        "张晨",
        20060101,
        20261217,
        train::SeatClass::Second,
        train::DayType::Weekday,
        train::TicketType::OneWay,
        2,
        created,
        message
    ));
    CHECK_EQ(created.id, std::string("T00000001"));
    CHECK_EQ(created.age, 20);
    CHECK(created.passengerType == train::PassengerType::Student);
    CHECK_EQ(created.unitPriceCents, 37500LL);
    CHECK_EQ(created.totalCents, 75000LL);
    CHECK_EQ(created.seatsUsed, 2);
    CHECK_EQ(stock.count(train::SeatClass::Second), 298);
    CHECK_EQ(orders.orders().size(), static_cast<std::size_t>(1));
}

TEST_CASE(order_same_name_and_refund) {
    train::SeatStock stock;
    train::HolidayCalendar calendar;
    train::OrderManager orders(stock, calendar);

    train::Order first;
    train::Order second;
    std::string message;
    CHECK(orders.create(
        "张晨", 20060101, 20261217,
        train::SeatClass::Second, train::DayType::Weekday,
        train::TicketType::OneWay, 1, first, message
    ));
    CHECK(orders.create(
        "张晨", 20060101, 20261217,
        train::SeatClass::Second, train::DayType::Weekday,
        train::TicketType::RoundTrip, 1, second, message
    ));

    CHECK_EQ(first.id, std::string("T00000001"));
    CHECK_EQ(second.id, std::string("T00000002"));
    CHECK_EQ(orders.findByName("张").size(), static_cast<std::size_t>(2));
    CHECK_EQ(stock.count(train::SeatClass::Second), 297);

    CHECK(orders.refund(first.id, message));
    CHECK(orders.findById(first.id) == nullptr);
    CHECK_EQ(stock.count(train::SeatClass::Second), 298);
}

TEST_CASE(order_insufficient_stock) {
    train::SeatStock stock;
    CHECK(stock.setCount(train::SeatClass::Business, 1));
    train::HolidayCalendar calendar;
    train::OrderManager orders(stock, calendar);

    train::Order created;
    std::string message;
    CHECK(!orders.create(
        "李雨桐", 20120520, 20261217,
        train::SeatClass::Business, train::DayType::Weekday,
        train::TicketType::RoundTrip, 1, created, message
    ));
    CHECK(message.find("余票不足") != std::string::npos);
    CHECK_EQ(stock.count(train::SeatClass::Business), 1);
    CHECK(orders.orders().empty());
}

TEST_CASE(order_continue_ids_after_load) {
    train::SeatStock stock;
    train::HolidayCalendar calendar;
    train::OrderManager orders(stock, calendar);

    train::Order loaded;
    loaded.id = "T00000007";
    loaded.passengerName = "历史乘客";
    loaded.birthDate = 20000101;
    loaded.age = 26;
    loaded.passengerType = train::PassengerType::Adult;
    loaded.seat = train::SeatClass::Second;
    loaded.dayType = train::DayType::Weekday;
    loaded.ticketType = train::TicketType::OneWay;
    loaded.quantity = 1;
    loaded.seatsUsed = 1;
    loaded.unitPriceCents = 50000;
    loaded.totalCents = 50000;
    orders.replaceAll({loaded});

    train::Order created;
    std::string message;
    CHECK(orders.create(
        "新乘客", 20000101, 20261217,
        train::SeatClass::Second, train::DayType::Weekday,
        train::TicketType::OneWay, 1, created, message
    ));
    CHECK_EQ(created.id, std::string("T00000008"));
}

TEST_CASE(order_statistics_and_sort) {
    train::SeatStock stock;
    train::HolidayCalendar calendar;
    train::OrderManager orders(stock, calendar);

    train::Order first;
    train::Order second;
    train::Order third;
    std::string message;
    CHECK(orders.create(
        "成人", 20000101, 20261217,
        train::SeatClass::Second, train::DayType::Weekday,
        train::TicketType::OneWay, 1, first, message
    ));
    CHECK(orders.create(
        "学生", 20060101, 20261217,
        train::SeatClass::First, train::DayType::Weekday,
        train::TicketType::OneWay, 1, second, message
    ));
    CHECK(orders.create(
        "儿童", 20180101, 20261217,
        train::SeatClass::Second, train::DayType::Weekday,
        train::TicketType::OneWay, 2, third, message
    ));

    const train::SalesStatistics stats = orders.statistics();
    CHECK_EQ(stats.orderCount, static_cast<std::size_t>(3));
    CHECK_EQ(stats.totalTickets, 4LL);
    CHECK_EQ(stats.totalRevenueCents, 160000LL);
    CHECK_EQ(stats.seatCounts[0], static_cast<std::size_t>(2));
    CHECK_EQ(stats.passengerCounts[2], static_cast<std::size_t>(1));

    CHECK(orders.sortByAmount(true, message));
    const std::vector<train::Order> sorted = orders.snapshot();
    CHECK_EQ(sorted[0].id, second.id);
    CHECK_EQ(sorted[1].id, first.id);
    CHECK_EQ(sorted[2].id, third.id);
}

TEST_CASE(order_validation) {
    train::SeatStock stock;
    train::HolidayCalendar calendar;
    train::OrderManager orders(stock, calendar);
    train::Order created;
    std::string message;

    CHECK(!orders.create(
        "", 20000101, 20261217,
        train::SeatClass::Second, train::DayType::Weekday,
        train::TicketType::OneWay, 1, created, message
    ));
    CHECK(!orders.create(
        "姓名超过四十个字节姓名超过四十个字节姓名超过四十个字节姓名超过四十个字节",
        20000101, 20261217,
        train::SeatClass::Second, train::DayType::Weekday,
        train::TicketType::OneWay, 1, created, message
    ));
    CHECK(!orders.create(
        "未来出生", 20270101, 20261217,
        train::SeatClass::Second, train::DayType::Weekday,
        train::TicketType::OneWay, 1, created, message
    ));
    CHECK(!orders.create(
        "数量错误", 20000101, 20261217,
        train::SeatClass::Second, train::DayType::Weekday,
        train::TicketType::OneWay, 0, created, message
    ));
    CHECK(orders.orders().empty());
}
