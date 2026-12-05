#include "park.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <sstream>

namespace park {
namespace {

constexpr std::array<std::array<double, kTicketTypeCount>, 3> kPriceTable{{
    {{475.0, 356.0, 356.0, 356.0, 0.0, 428.0}},
    {{599.0, 449.0, 449.0, 449.0, 0.0, 539.0}},
    {{799.0, 599.0, 599.0, 599.0, 0.0, 719.0}}
}};

constexpr std::array<const char*, kTicketTypeCount> kTicketNames{{
    "标准票", "儿童票", "老年票", "残障票", "婴幼儿票", "二日票"
}};

constexpr std::array<const char*, kTicketTypeCount> kTicketKeys{{
    "standard", "child", "elder", "disabled", "infant", "two_day"
}};

bool is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int days_in_month(int year, int month) {
    constexpr std::array<int, 12> days{
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    return days[static_cast<std::size_t>(month - 1)];
}

// Sakamoto's algorithm returns 0 for Sunday and 6 for Saturday.
int day_of_week(const Date& date) {
    static constexpr std::array<int, 12> offsets{
        0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4
    };
    int year = date.year;
    if (date.month < 3) {
        --year;
    }
    return (
        year + year / 4 - year / 100 + year / 400 +
        offsets[static_cast<std::size_t>(date.month - 1)] + date.day
    ) % 7;
}

std::string trim(const std::string& text) {
    const auto first = std::find_if_not(text.begin(), text.end(), [](unsigned char character) {
        return std::isspace(character) != 0;
    });
    if (first == text.end()) {
        return "";
    }
    const auto last = std::find_if_not(text.rbegin(), text.rend(), [](unsigned char character) {
        return std::isspace(character) != 0;
    }).base();
    return std::string(first, last);
}

}  // namespace

bool operator==(const Date& left, const Date& right) noexcept {
    return left.year == right.year && left.month == right.month &&
           left.day == right.day;
}

bool operator<(const Date& left, const Date& right) noexcept {
    if (left.year != right.year) {
        return left.year < right.year;
    }
    if (left.month != right.month) {
        return left.month < right.month;
    }
    return left.day < right.day;
}

bool parse_date(const std::string& text, Date& date, std::string& error) {
    std::string digits = trim(text);
    if (digits.size() == 10 && digits[4] == '-' && digits[7] == '-') {
        digits.erase(7, 1);
        digits.erase(4, 1);
    }
    if (digits.size() != 8 ||
        !std::all_of(digits.begin(), digits.end(), [](unsigned char character) {
            return std::isdigit(character) != 0;
        })) {
        error = "日期必须使用 YYYY-MM-DD 或 YYYYMMDD 格式。";
        return false;
    }

    Date parsed;
    parsed.year = std::stoi(digits.substr(0, 4));
    parsed.month = std::stoi(digits.substr(4, 2));
    parsed.day = std::stoi(digits.substr(6, 2));

    if (parsed.year < 1900 || parsed.year > 2100 || parsed.month < 1 ||
        parsed.month > 12 || parsed.day < 1 ||
        parsed.day > days_in_month(parsed.year, parsed.month)) {
        error = "日期无效，请检查年月日。";
        return false;
    }

    date = parsed;
    return true;
}

std::string format_date(const Date& date) {
    std::ostringstream stream;
    stream.fill('0');
    stream.width(4);
    stream << date.year << '-';
    stream.width(2);
    stream << date.month << '-';
    stream.width(2);
    stream << date.day;
    return stream.str();
}

int calculate_age(const Date& birth_date, const Date& visit_date) {
    int age = visit_date.year - birth_date.year;
    if (visit_date.month < birth_date.month ||
        (visit_date.month == birth_date.month &&
         visit_date.day < birth_date.day)) {
        --age;
    }
    return age;
}

DayType classify_day(const Date& visit_date) {
    const bool may_day_holiday =
        visit_date.month == 5 && visit_date.day >= 1 && visit_date.day <= 5;
    const bool national_day_holiday =
        visit_date.month == 10 && visit_date.day >= 1 && visit_date.day <= 7;
    if (may_day_holiday || national_day_holiday) {
        return DayType::SpecialPeak;
    }

    const int weekday = day_of_week(visit_date);
    const bool weekend = weekday == 0 || weekday == 6;
    const bool summer_peak =
        visit_date.month >= 6 && visit_date.month <= 8;
    return weekend || summer_peak ? DayType::Peak : DayType::Normal;
}

double ticket_price(TicketType ticket, DayType day) {
    return kPriceTable[static_cast<std::size_t>(day)]
                      [static_cast<std::size_t>(ticket)];
}

bool select_ticket(
    const Date& birth_date,
    const Date& visit_date,
    SpecialRequest special,
    TicketSelection& selection,
    std::string& error
) {
    if (visit_date < birth_date) {
        error = "入园日期不能早于出生日期。";
        return false;
    }

    const int age = calculate_age(birth_date, visit_date);
    if (age < 0 || age > 120) {
        error = "游客年龄必须在 0 到 120 岁之间。";
        return false;
    }

    TicketType ticket = TicketType::Standard;
    if (special == SpecialRequest::TwoDay) {
        ticket = TicketType::TwoDay;
    } else if (special == SpecialRequest::Disabled) {
        ticket = TicketType::Disabled;
    } else if (age < 3) {
        ticket = TicketType::Infant;
    } else if (age <= 11) {
        ticket = TicketType::Child;
    } else if (age >= 60) {
        ticket = TicketType::Elder;
    }

    const DayType day = classify_day(visit_date);
    selection = {ticket, day, ticket_price(ticket, day)};
    return true;
}

std::string ticket_type_name(TicketType ticket) {
    return kTicketNames[static_cast<std::size_t>(ticket)];
}

std::string ticket_type_key(TicketType ticket) {
    return kTicketKeys[static_cast<std::size_t>(ticket)];
}

std::string day_type_name(DayType day) {
    switch (day) {
        case DayType::Normal:
            return "常规日";
        case DayType::Peak:
            return "高峰日";
        case DayType::SpecialPeak:
            return "特别高峰日";
    }
    return "未知";
}

std::string day_type_key(DayType day) {
    switch (day) {
        case DayType::Normal:
            return "normal";
        case DayType::Peak:
            return "peak";
        case DayType::SpecialPeak:
            return "special_peak";
    }
    return "unknown";
}

bool parse_ticket_type(const std::string& text, TicketType& ticket) {
    for (std::size_t index = 0; index < kTicketTypeCount; ++index) {
        if (trim(text) == kTicketKeys[index]) {
            ticket = static_cast<TicketType>(index);
            return true;
        }
    }
    return false;
}

bool parse_day_type(const std::string& text, DayType& day) {
    if (trim(text) == "normal") {
        day = DayType::Normal;
        return true;
    }
    if (trim(text) == "peak") {
        day = DayType::Peak;
        return true;
    }
    if (trim(text) == "special_peak") {
        day = DayType::SpecialPeak;
        return true;
    }
    return false;
}

Inventory default_inventory() {
    Inventory inventory;
    inventory.available.fill(100);
    return inventory;
}

}  // namespace park
