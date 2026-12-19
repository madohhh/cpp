#define RAIL_SYSTEM_CORE_ONLY 1
#include "../src/RailSystemUI.cpp"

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

rail::Date date(int year, int month, int day) {
    return {year, month, day};
}

}  // namespace

int main() {
    const std::string stock = "rail_ui_test_stock.csv";
    const std::string orders = "rail_ui_test_orders.csv";
    const std::string holidays = "rail_ui_test_holidays.csv";
    std::remove(stock.c_str());
    std::remove(orders.c_str());
    std::remove(holidays.c_str());

    rail::RailTicketSystem system(stock, orders, holidays);
    std::string message;
    expect(system.initialize_default_data(message),
           "default UI core data should initialize");

    {
        std::ofstream out(holidays, std::ios::binary | std::ios::trunc);
        out << "date\n2026-12-25\n";
    }
    expect(system.load_data(message), "holiday configuration should reload");
    expect(system.holiday_count() == 1, "one custom holiday should be loaded");

    int order_id = 0;
    expect(system.create_order(
               "张\"三",
               date(1990, 1, 1),
               date(2026, 12, 25),
               rail::SeatClass::Second,
               rail::TicketType::OneWay,
               rail::SpecialRequest::None,
               1,
               order_id,
               message
           ),
           "order with quote in name should be created");
    expect(order_id == 100001, "first UI core order id should be 100001");
    const rail::TicketOrder* created = system.find_by_id(order_id);
    expect(created != nullptr &&
               created->day_type == rail::DayType::SpecialPeak &&
               std::abs(created->total_price - 575.0) < 0.001,
           "custom holiday should use special peak fare");

    {
        std::ofstream stock_out(stock, std::ios::app);
        stock_out << "bad,row\n";
        std::ofstream orders_out(orders, std::ios::app);
        orders_out << "bad,order,row\n";
        std::ofstream holidays_out(holidays, std::ios::app);
        holidays_out << "not-a-date\n";
    }
    rail::RailTicketSystem loaded(stock, orders, holidays);
    expect(loaded.load_data(message),
           "invalid rows should be skipped while valid data loads");
    expect(loaded.holiday_count() == 1,
           "invalid holiday row should not remove valid holiday");
    const rail::TicketOrder* reloaded = loaded.find_by_id(order_id);
    expect(reloaded != nullptr && reloaded->passenger_name == "张\"三",
           "quoted CSV passenger name should be preserved");

    expect(loaded.remove_holiday(date(2026, 12, 25), message),
           "removing custom holiday should succeed");
    reloaded = loaded.find_by_id(order_id);
    expect(reloaded != nullptr &&
               reloaded->day_type == rail::DayType::Normal &&
               std::abs(reloaded->total_price - 460.0) < 0.001,
           "removing holiday should recalculate existing order");

    expect(!loaded.add_stock(rail::SeatClass::First, 0, message),
           "zero stock replenishment should fail");
    expect(loaded.add_stock(rail::SeatClass::First, 5, message) &&
               loaded.inventory().count(rail::SeatClass::First) == 105,
           "stock replenishment should update inventory");

    expect(loaded.remove_order(order_id, message),
           "refund should succeed");
    expect(loaded.orders().empty() &&
               loaded.inventory().count(rail::SeatClass::Second) == 100,
           "refund should restore inventory");

    std::remove(stock.c_str());
    std::remove(orders.c_str());
    std::remove(holidays.c_str());

    if (failures == 0) {
        std::cout << "All RailSystemUI core tests passed.\n";
        return 0;
    }
    std::cerr << failures << " assertion(s) failed.\n";
    return 1;
}
