#pragma once

#include "linked_list.hpp"
#include "park.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace park {

struct SalesStatistics {
    std::size_t order_count = 0;
    double total_revenue = 0.0;
    double average_price = 0.0;
    std::array<std::size_t, kTicketTypeCount> ticket_counts{};
};

class ParkTicketSystem {
public:
    explicit ParkTicketSystem(
        std::string stock_path = "data/stock.csv",
        std::string order_path = "data/orders.csv",
        std::string holiday_path = "data/holidays.txt"
    );

    const LinkedList<Order>& orders() const noexcept;
    const Inventory& inventory() const noexcept;
    const std::string& stock_path() const noexcept;
    const std::string& order_path() const noexcept;
    const std::string& holiday_path() const noexcept;
    std::size_t holiday_count() const noexcept;
    bool has_holiday_config() const noexcept;

    bool load_data(std::string& message);
    bool save_data(std::string& message);
    bool initialize_default_data(std::string& message);

    const Order* find_by_id(int id) const;
    std::vector<Order> find_by_visitor_name(const std::string& keyword) const;

    bool create_order(
        const std::string& visitor_name,
        const Date& birth_date,
        const Date& visit_date,
        SpecialRequest special,
        int& created_id,
        std::string& message
    );
    bool update_order(
        int id,
        const std::string& visitor_name,
        const Date& birth_date,
        const Date& visit_date,
        SpecialRequest special,
        std::string& message
    );
    bool remove_order(int id, std::string& message);
    bool add_stock(TicketType ticket, int quantity, std::string& message);
    bool sort_by_price(std::string& message);
    SalesStatistics statistics() const;

private:
    bool load_inventory(std::string& message);
    bool load_holidays(std::string& message);
    bool load_orders(std::string& message);
    bool save_inventory(std::string& message);
    bool save_orders(std::string& message);
    bool validate_order_input(
        const std::string& visitor_name,
        const Date& birth_date,
        const Date& visit_date,
        std::string& message
    ) const;

    std::string stock_path_;
    std::string order_path_;
    std::string holiday_path_;
    LinkedList<Order> orders_;
    Inventory inventory_;
    HolidayCalendar custom_holidays_;
    bool holiday_config_loaded_ = false;
    int next_order_id_ = 100001;
};

}  // namespace park
