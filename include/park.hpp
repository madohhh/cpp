#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace park {

enum class TicketType {
    Standard = 0,
    Child,
    Elder,
    Disabled,
    Infant,
    TwoDay
};

constexpr std::size_t kTicketTypeCount = 6;

enum class DayType {
    Normal = 0,
    Peak,
    SpecialPeak
};

enum class SpecialRequest {
    None = 0,
    Disabled = 1,
    TwoDay = 2
};

struct Date {
    int year = 0;
    int month = 0;
    int day = 0;
};

struct TicketSelection {
    TicketType ticket = TicketType::Standard;
    DayType day = DayType::Normal;
    double price = 0.0;
};

struct Order {
    int id = 0;
    std::string visitor_name;
    Date birth_date;
    Date visit_date;
    TicketType ticket_type = TicketType::Standard;
    DayType day_type = DayType::Normal;
    double final_price = 0.0;
};

struct Inventory {
    std::array<int, kTicketTypeCount> available{};
};

using HolidayCalendar = std::vector<Date>;

bool operator==(const Date& left, const Date& right) noexcept;
bool operator<(const Date& left, const Date& right) noexcept;

bool parse_date(const std::string& text, Date& date, std::string& error);
std::string format_date(const Date& date);
int calculate_age(const Date& birth_date, const Date& visit_date);
DayType classify_day(
    const Date& visit_date,
    const HolidayCalendar& custom_holidays = {}
);

double ticket_price(TicketType ticket, DayType day);
bool select_ticket(
    const Date& birth_date,
    const Date& visit_date,
    SpecialRequest special,
    TicketSelection& selection,
    std::string& error,
    const HolidayCalendar& custom_holidays = {}
);

std::string ticket_type_name(TicketType ticket);
std::string ticket_type_key(TicketType ticket);
std::string day_type_name(DayType day);
std::string day_type_key(DayType day);

bool parse_ticket_type(const std::string& text, TicketType& ticket);
bool parse_day_type(const std::string& text, DayType& day);

Inventory default_inventory();

}  // namespace park
