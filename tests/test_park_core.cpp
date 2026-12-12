#include "park_system.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

namespace {

int failures = 0;

void expect(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++failures;
    }
}

park::Date make_date(int year, int month, int day) {
    return {year, month, day};
}

void test_date_and_policy() {
    park::Date date;
    std::string error;
    expect(park::parse_date("2024-02-29", date, error), "leap day should be valid");
    expect(!park::parse_date("2023-02-29", date, error), "invalid leap day should fail");
    expect(!park::parse_date("2026-04-31", date, error), "invalid month day should fail");

    expect(park::classify_day(make_date(2026, 10, 1)) ==
               park::DayType::SpecialPeak,
           "National Day should be special peak");
    expect(park::classify_day(make_date(2026, 12, 5)) == park::DayType::Peak,
           "Saturday should be peak");
    expect(park::classify_day(make_date(2026, 12, 7)) ==
               park::DayType::Normal,
           "Monday outside summer should be normal");

    const park::HolidayCalendar holidays{make_date(2026, 12, 25)};
    expect(park::classify_day(make_date(2026, 12, 25), holidays) ==
               park::DayType::SpecialPeak,
           "custom holiday should be special peak");
    expect(park::classify_day(make_date(2026, 12, 25)) ==
               park::DayType::Normal,
           "date should remain normal without custom configuration");

    park::TicketSelection selection;
    expect(park::select_ticket(
               make_date(2018, 5, 20),
               make_date(2026, 12, 5),
               park::SpecialRequest::None,
               selection,
               error
           ),
           "child ticket should be selected");
    expect(selection.ticket == park::TicketType::Child,
           "age 8 should map to child ticket");
    expect(selection.price == 449.0, "weekend child price should be 449");

    expect(park::select_ticket(
               make_date(1966, 12, 5),
               make_date(2026, 12, 5),
               park::SpecialRequest::None,
               selection,
               error
           ) &&
               selection.ticket == park::TicketType::Elder,
           "age 60 should map to elder ticket");

    expect(park::select_ticket(
               make_date(1996, 1, 1),
               make_date(2026, 12, 25),
               park::SpecialRequest::None,
               selection,
               error,
               holidays
           ),
           "custom holiday ticket should be selected");
    expect(selection.day == park::DayType::SpecialPeak &&
               selection.price == 799.0,
           "custom holiday should use special peak pricing");
}

void test_order_lifecycle() {
    const std::string stock_path = "park_test_stock.csv";
    const std::string order_path = "park_test_orders.csv";
    const std::string holiday_path = "park_test_holidays.txt";
    std::remove(stock_path.c_str());
    std::remove(order_path.c_str());
    std::remove(holiday_path.c_str());

    {
        std::ofstream holidays(holiday_path, std::ios::trunc);
        holidays << "20260101\n2026-12-25\n";
    }

    park::ParkTicketSystem system(stock_path, order_path, holiday_path);
    std::string message;
    expect(system.initialize_default_data(message),
           "default data should be created");
    expect(system.load_data(message), "default files and holidays should load");
    expect(system.holiday_count() == 2, "two custom holidays should load");

    int first_id = 0;
    expect(system.create_order(
               "游客甲",
               make_date(1996, 1, 1),
               make_date(2026, 12, 5),
               park::SpecialRequest::None,
               first_id,
               message
           ),
           "first order should be created");
    expect(first_id == 100001, "first order id should be 100001");
    expect(system.inventory().available[0] == 99,
           "standard inventory should decrease");

    int second_id = 0;
    expect(system.create_order(
               "游客甲",
               make_date(1996, 1, 1),
               make_date(2026, 12, 5),
               park::SpecialRequest::Disabled,
               second_id,
               message
           ),
           "duplicate visitor name should still create a distinct order");
    expect(second_id == 100002, "second order id should be unique");
    expect(system.find_by_visitor_name("游客甲").size() == 2,
           "name query should return both orders");

    expect(system.remove_order(first_id, message),
           "order deletion should succeed");
    expect(system.inventory().available[0] == 100,
           "deleting order should restore standard inventory");

    expect(system.update_order(
               second_id,
               "游客乙",
               make_date(1996, 1, 1),
               make_date(2026, 12, 5),
               park::SpecialRequest::TwoDay,
               message
           ),
           "order update should succeed");
    const park::Order* updated = system.find_by_id(second_id);
    expect(updated != nullptr, "updated order should remain available");
    if (updated != nullptr) {
        expect(updated->ticket_type == park::TicketType::TwoDay,
               "updated order should use two-day ticket");
        expect(updated->final_price == 539.0,
               "updated weekend two-day price should be 539");
    }
    expect(system.inventory().available[3] == 100,
           "old disabled inventory should be restored");
    expect(system.inventory().available[5] == 99,
           "new two-day inventory should be deducted");

    expect(system.add_stock(park::TicketType::Child, 5, message),
           "stock replenishment should succeed");
    expect(system.inventory().available[1] == 105,
           "stock replenishment should increase inventory");

    const auto stats = system.statistics();
    expect(stats.order_count == 1, "statistics should count remaining order");
    expect(std::abs(stats.total_revenue - 539.0) < 0.001,
           "statistics revenue should match order price");

    park::ParkTicketSystem loaded(stock_path, order_path, holiday_path);
    expect(loaded.load_data(message), "saved data should load");
    expect(loaded.orders().size() == 1, "loaded order count should match");
    expect(loaded.inventory().available[1] == 105,
           "loaded stock should match");

    {
        std::ofstream stock(stock_path, std::ios::trunc);
        stock << "ticket_type,available\nstandard,1\nchild,999\nelder,1\n"
                 "disabled,1\ninfant,1\ntwo_day,1\n";
        std::ofstream orders(order_path, std::ios::trunc);
        orders << "id,visitor_name,birth_date,visit_date,ticket_type,day_type,final_price\n"
                  "bad,data\n";
    }
    expect(!loaded.load_data(message),
           "mismatched stock and malformed order files should fail together");
    expect(loaded.inventory().available[1] == 105,
           "failed load should restore original inventory");
    expect(loaded.orders().size() == 1,
           "failed load should restore original orders");

    expect(loaded.save_data(message), "valid in-memory data should be saved again");
    int third_id = 0;
    expect(loaded.create_order(
               "游客丙",
               make_date(2000, 1, 1),
               make_date(2026, 1, 1),
               park::SpecialRequest::None,
               third_id,
               message
           ),
           "new order after loading should succeed");
    expect(third_id == 100003, "next order id should continue after loaded maximum");
    const park::Order* holiday_order = loaded.find_by_id(third_id);
    expect(holiday_order != nullptr &&
               holiday_order->day_type == park::DayType::SpecialPeak &&
               holiday_order->final_price == 799.0,
           "configured holiday should affect a new order");

    {
        std::ofstream holidays(holiday_path, std::ios::trunc);
        holidays << "20261207\n";
    }
    expect(loaded.load_data(message),
           "updated holiday configuration should reload");
    holiday_order = loaded.find_by_id(third_id);
    expect(holiday_order != nullptr &&
               holiday_order->day_type == park::DayType::Normal &&
               holiday_order->final_price == 475.0,
           "holiday removal should recalculate an existing order");

    {
        std::ofstream holidays(holiday_path, std::ios::trunc);
        holidays << "not-a-date\n";
    }
    expect(!loaded.load_data(message),
           "invalid holiday configuration should fail loading");
    expect(loaded.holiday_count() == 1,
           "failed holiday reload should preserve the previous calendar");

    std::remove(holiday_path.c_str());
    expect(loaded.load_data(message),
           "missing holiday file should fall back to built-in rules");
    expect(!loaded.has_holiday_config() && loaded.holiday_count() == 0,
           "missing holiday file should clear custom configuration");

    std::remove(stock_path.c_str());
    std::remove(order_path.c_str());
}

}  // namespace

int main() {
    test_date_and_policy();
    test_order_lifecycle();

    if (failures == 0) {
        std::cout << "All park core tests passed.\n";
        return 0;
    }
    std::cerr << failures << " assertion(s) failed.\n";
    return 1;
}
