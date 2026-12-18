// ============================================================
//  高铁票务系统（单文件跨平台版）
//  - 业务逻辑：rail namespace
//  - Windows：Win32 GUI
//  - macOS/Linux：终端 UI
//  - 数据文件：data/stock.csv, data/orders.csv, data/holidays.csv
//
//  构建：
//    cmake -S . -B build
//    cmake --build build --config Release
//
//  测试构建时可定义 RAIL_TICKET_NO_UI，只编译业务核心。
// ============================================================

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <climits>
#include <cmath>
#include <cstddef>
#include <ctime>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace rail {

constexpr int kSeatClassCount = 3;
constexpr int kDayTypeCount = 3;
constexpr int kTicketTypeCount = 2;
constexpr int kPassengerTypeCount = 5;

constexpr int kMaxQuantity = 9;
constexpr int kGroupThreshold = 5;
constexpr int kGroupPercent = 95;
constexpr int kRoundTripPercent = 90;
constexpr int kMaxInventory = 1000000;

struct Date {
    int year = 0;
    int month = 0;
    int day = 0;
};

bool operator==(const Date& left, const Date& right) noexcept;
bool operator<(const Date& left, const Date& right) noexcept;

using HolidayCalendar = std::vector<Date>;

enum class DayType {
    Normal,
    Peak,
    SpecialPeak
};

enum class SeatClass {
    Second,
    First,
    Business
};

enum class PassengerType {
    Child,
    Student,
    Adult,
    Senior,
    Preferential
};

enum class TicketType {
    OneWay,
    RoundTrip
};

enum class SpecialRequest {
    None,
    Preferential
};

struct TicketSelection {
    SeatClass seat = SeatClass::Second;
    PassengerType passenger = PassengerType::Adult;
    DayType day = DayType::Normal;
    TicketType ticket = TicketType::OneWay;
    int quantity = 1;
    int seats_required = 1;
    double base_price = 0.0;
    double day_price = 0.0;
    double single_price = 0.0;
    double unit_price = 0.0;
    double total_price = 0.0;
    bool group_discount = false;
};

struct Inventory {
    std::array<int, kSeatClassCount> available{};

    int count(SeatClass seat) const noexcept {
        const int index = static_cast<int>(seat);
        if (index < 0 || index >= kSeatClassCount) return 0;
        return available[static_cast<std::size_t>(index)];
    }

    bool take(SeatClass seat, int seats) noexcept {
        const int index = static_cast<int>(seat);
        if (index < 0 || index >= kSeatClassCount || seats <= 0 ||
            available[static_cast<std::size_t>(index)] < seats) {
            return false;
        }
        available[static_cast<std::size_t>(index)] -= seats;
        return true;
    }

    bool restore(SeatClass seat, int seats) noexcept {
        const int index = static_cast<int>(seat);
        if (index < 0 || index >= kSeatClassCount || seats <= 0) {
            return false;
        }
        int& value = available[static_cast<std::size_t>(index)];
        if (value > kMaxInventory - seats) {
            return false;
        }
        value += seats;
        return true;
    }

    bool replenish(SeatClass seat, int seats, std::string& error) {
        error.clear();
        const int index = static_cast<int>(seat);
        if (index < 0 || index >= kSeatClassCount) {
            error = "座位等级无效。";
            return false;
        }
        if (seats <= 0) {
            error = "补充数量必须是正整数。";
            return false;
        }
        int& value = available[static_cast<std::size_t>(index)];
        if (value > kMaxInventory - seats) {
            error = "补充后余票超过系统上限。";
            return false;
        }
        value += seats;
        return true;
    }
};

struct TicketOrder {
    int id = 0;
    std::string passenger_name;
    Date birth_date;
    Date travel_date;
    int age = 0;
    SeatClass seat = SeatClass::Second;
    PassengerType passenger = PassengerType::Adult;
    TicketType ticket = TicketType::OneWay;
    int quantity = 1;
    int seats_used = 1;
    DayType day_type = DayType::Normal;
    double unit_price = 0.0;
    double total_price = 0.0;
};

struct SalesStatistics {
    int order_count = 0;
    int ticket_count = 0;
    double total_revenue = 0.0;
    double average_price = 0.0;
    std::array<int, kSeatClassCount> seat_counts{};
    std::array<int, kPassengerTypeCount> passenger_counts{};
};

bool is_leap_year(int year) noexcept;
bool is_valid_date(const Date& date) noexcept;
bool parse_date(const std::string& text, Date& date, std::string& error);
std::string format_date(const Date& date);
int calculate_age(const Date& birth_date, const Date& visit_date) noexcept;
Date today_date() noexcept;

DayType classify_day(
    const Date& visit_date,
    const HolidayCalendar& custom_holidays
) noexcept;

double base_fare(SeatClass seat) noexcept;
double passenger_factor(PassengerType passenger) noexcept;
double ticket_price(
    SeatClass seat,
    DayType day,
    PassengerType passenger,
    TicketType ticket
) noexcept;
double round_trip_price(double single_fare) noexcept;
double order_total_price(double unit_price, int quantity) noexcept;

bool select_ticket(
    const Date& birth_date,
    const Date& visit_date,
    SeatClass seat,
    TicketType ticket,
    SpecialRequest special,
    int quantity,
    TicketSelection& selection,
    std::string& error,
    const HolidayCalendar& custom_holidays
);

const char* seat_class_name(SeatClass seat) noexcept;
const char* seat_class_key(SeatClass seat) noexcept;
const char* passenger_type_name(PassengerType passenger) noexcept;
const char* passenger_type_key(PassengerType passenger) noexcept;
const char* ticket_type_name(TicketType ticket) noexcept;
const char* ticket_type_key(TicketType ticket) noexcept;
const char* day_type_name(DayType day) noexcept;
const char* day_type_key(DayType day) noexcept;

bool parse_seat_class(const std::string& text, SeatClass& seat);
bool parse_passenger_type(const std::string& text, PassengerType& passenger);
bool parse_ticket_type(const std::string& text, TicketType& ticket);
bool parse_day_type(const std::string& text, DayType& day);

Inventory default_inventory() noexcept;
std::string format_money(double value);

class RailTicketSystem {
public:
    RailTicketSystem(
        std::string stock_path,
        std::string order_path,
        std::string holiday_path
    );

    const std::vector<TicketOrder>& orders() const noexcept { return orders_; }
    const Inventory& inventory() const noexcept { return inventory_; }
    const std::string& stock_path() const noexcept { return stock_path_; }
    const std::string& order_path() const noexcept { return order_path_; }
    const std::string& holiday_path() const noexcept { return holiday_path_; }
    const HolidayCalendar& holidays() const noexcept { return holidays_; }
    std::size_t holiday_count() const noexcept { return holidays_.size(); }
    bool has_holiday_config() const noexcept { return holiday_loaded_; }

    bool load_data(std::string& message);
    bool save_data(std::string& message);
    bool initialize_default_data(std::string& message);

    const TicketOrder* find_by_id(int id) const;
    std::vector<TicketOrder> find_by_passenger_name(
        const std::string& keyword
    ) const;

    bool create_order(
        const std::string& passenger_name,
        const Date& birth_date,
        const Date& travel_date,
        SeatClass seat,
        TicketType ticket,
        SpecialRequest special,
        int quantity,
        int& created_id,
        std::string& message
    );

    bool update_order(
        int id,
        const std::string& passenger_name,
        const Date& birth_date,
        const Date& travel_date,
        SeatClass seat,
        TicketType ticket,
        SpecialRequest special,
        int quantity,
        std::string& message
    );

    bool remove_order(int id, std::string& message);
    bool add_stock(SeatClass seat, int quantity, std::string& message);
    bool sort_by_price(std::string& message);
    SalesStatistics statistics() const;

    bool add_holiday(const Date& date, std::string& message);
    bool remove_holiday(const Date& date, std::string& message);
    bool recalculate_orders(int& changed, std::string& message);

private:
    bool load_inventory(std::string& message);
    bool load_holidays(std::string& message);
    bool load_orders(std::string& message);
    bool save_inventory(std::string& message);
    bool save_orders(std::string& message);
    bool save_holidays(std::string& message);
    bool validate_order_input(
        const std::string& passenger_name,
        const Date& birth_date,
        const Date& travel_date,
        std::string& message
    ) const;

    std::string stock_path_;
    std::string order_path_;
    std::string holiday_path_;
    Inventory inventory_;
    std::vector<TicketOrder> orders_;
    HolidayCalendar holidays_;
    bool holiday_loaded_ = false;
    int next_id_ = 100001;
    int skipped_rows_ = 0;
};

namespace detail {

inline std::string trim(const std::string& text) {
    std::size_t begin = 0;
    while (begin < text.size() &&
           std::isspace(static_cast<unsigned char>(text[begin])) != 0) {
        ++begin;
    }
    std::size_t end = text.size();
    while (end > begin &&
           std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
        --end;
    }
    return text.substr(begin, end - begin);
}

inline bool parse_int(const std::string& input, int& value) {
    const std::string text = trim(input);
    if (text.empty()) {
        return false;
    }

    bool negative = false;
    std::size_t start = 0;
    if (text[0] == '+' || text[0] == '-') {
        negative = text[0] == '-';
        start = 1;
    }
    if (start >= text.size()) {
        return false;
    }

    long long parsed = 0;
    const char* first = text.data() + start;
    const char* last = text.data() + text.size();
    const auto result = std::from_chars(first, last, parsed);
    if (result.ec != std::errc{} || result.ptr != last) {
        return false;
    }
    if (negative) {
        parsed = -parsed;
    }
    if (parsed < INT_MIN || parsed > INT_MAX) {
        return false;
    }
    value = static_cast<int>(parsed);
    return true;
}

inline bool parse_price(const std::string& input, double& value) {
    const std::string text = trim(input);
    if (text.empty()) {
        return false;
    }
    try {
        std::size_t consumed = 0;
        const double parsed = std::stod(text, &consumed);
        if (consumed != text.size() || !std::isfinite(parsed) ||
            parsed < 0.0 || parsed > 100000000.0) {
            return false;
        }
        value = std::round(parsed * 100.0) / 100.0;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

inline std::string strip_bom(const std::string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        return line.substr(3);
    }
    return line;
}

inline std::string escape_csv(const std::string& field) {
    if (field.find_first_of(",\"\r\n") == std::string::npos) {
        return field;
    }
    std::string escaped = "\"";
    for (char ch : field) {
        if (ch == '"') {
            escaped += "\"\"";
        } else {
            escaped += ch;
        }
    }
    escaped += '"';
    return escaped;
}

inline bool parse_csv_line(
    const std::string& line,
    std::vector<std::string>& fields
) {
    fields.clear();
    std::string field;
    bool in_quotes = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (in_quotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field += '"';
                    ++i;
                } else {
                    in_quotes = false;
                }
            } else {
                field += ch;
            }
        } else if (ch == '"') {
            in_quotes = true;
        } else if (ch == ',') {
            fields.push_back(field);
            field.clear();
        } else {
            field += ch;
        }
    }

    if (in_quotes) {
        return false;
    }
    fields.push_back(field);
    return true;
}

inline bool empty_or_comment(const std::string& line) {
    const std::string text = trim(line);
    return text.empty() || text.front() == '#';
}

}  // namespace detail

bool operator==(const Date& left, const Date& right) noexcept {
    return left.year == right.year && left.month == right.month &&
           left.day == right.day;
}

bool operator<(const Date& left, const Date& right) noexcept {
    if (left.year != right.year) return left.year < right.year;
    if (left.month != right.month) return left.month < right.month;
    return left.day < right.day;
}

bool is_leap_year(int year) noexcept {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

namespace {

int days_in_month(int year, int month) noexcept {
    static constexpr std::array<int, 12> kDays{
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    return kDays[static_cast<std::size_t>(month - 1)];
}

int day_of_week(const Date& date) noexcept {
    static constexpr std::array<int, 12> kOffsets{
        0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4
    };
    int year = date.year;
    if (date.month < 3) {
        --year;
    }
    return (
        year + year / 4 - year / 100 + year / 400 +
        kOffsets[static_cast<std::size_t>(date.month - 1)] + date.day
    ) % 7;
}

double apply_percent(double value, int percent) noexcept {
    return std::round(value * percent) / 100.0;
}

double day_multiplier(DayType day) noexcept {
    switch (day) {
        case DayType::Normal:
            return 1.0;
        case DayType::Peak:
            return 1.10;
        case DayType::SpecialPeak:
            return 1.25;
    }
    return 1.0;
}

constexpr std::array<const char*, kSeatClassCount> kSeatNames{
    "二等座", "一等座", "商务座"
};
constexpr std::array<const char*, kSeatClassCount> kSeatKeys{
    "second", "first", "business"
};
constexpr std::array<const char*, kPassengerTypeCount> kPassengerNames{
    "儿童票", "学生票", "成人票", "老年票", "优待票"
};
constexpr std::array<const char*, kPassengerTypeCount> kPassengerKeys{
    "child", "student", "adult", "senior", "preferential"
};
constexpr std::array<const char*, kTicketTypeCount> kTicketNames{
    "单程票", "往返票"
};
constexpr std::array<const char*, kTicketTypeCount> kTicketKeys{
    "one_way", "round_trip"
};
constexpr std::array<const char*, kDayTypeCount> kDayNames{
    "平日", "周末/暑运", "春运/法定节假日"
};
constexpr std::array<const char*, kDayTypeCount> kDayKeys{
    "normal", "peak", "special_peak"
};

}  // namespace

bool is_valid_date(const Date& date) noexcept {
    return date.year >= 1900 && date.year <= 2100 &&
           date.month >= 1 && date.month <= 12 &&
           date.day >= 1 &&
           date.day <= days_in_month(date.year, date.month);
}

bool parse_date(const std::string& text, Date& date, std::string& error) {
    std::string normalized = detail::trim(text);
    if (normalized.size() == 10 && normalized[4] == '-' &&
        normalized[7] == '-') {
        normalized.erase(7, 1);
        normalized.erase(4, 1);
    }
    if (normalized.size() != 8) {
        error = "日期必须使用 YYYY-MM-DD 或 YYYYMMDD 格式。";
        return false;
    }
    for (char ch : normalized) {
        if (ch < '0' || ch > '9') {
            error = "日期只能包含数字和标准分隔符。";
            return false;
        }
    }

    Date parsed;
    parsed.year = std::stoi(normalized.substr(0, 4));
    parsed.month = std::stoi(normalized.substr(4, 2));
    parsed.day = std::stoi(normalized.substr(6, 2));
    if (!is_valid_date(parsed)) {
        error = "日期无效，请检查年月日。";
        return false;
    }
    date = parsed;
    error.clear();
    return true;
}

std::string format_date(const Date& date) {
    std::ostringstream stream;
    stream << std::setfill('0') << std::setw(4) << date.year << '-'
           << std::setw(2) << date.month << '-'
           << std::setw(2) << date.day;
    return stream.str();
}

int calculate_age(const Date& birth_date, const Date& visit_date) noexcept {
    if (!is_valid_date(birth_date) || !is_valid_date(visit_date) ||
        visit_date < birth_date) {
        return -1;
    }
    int age = visit_date.year - birth_date.year;
    if (visit_date.month < birth_date.month ||
        (visit_date.month == birth_date.month &&
         visit_date.day < birth_date.day)) {
        --age;
    }
    return age;
}

Date today_date() noexcept {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _MSC_VER
    if (localtime_s(&local, &now) != 0) {
        return {1970, 1, 1};
    }
#else
    const std::tm* pointer = std::localtime(&now);
    if (pointer == nullptr) {
        return {1970, 1, 1};
    }
    local = *pointer;
#endif
    return {local.tm_year + 1900, local.tm_mon + 1, local.tm_mday};
}

DayType classify_day(
    const Date& visit_date,
    const HolidayCalendar& custom_holidays
) noexcept {
    if (!is_valid_date(visit_date)) {
        return DayType::Normal;
    }
    if (std::find(
            custom_holidays.begin(),
            custom_holidays.end(),
            visit_date
        ) != custom_holidays.end()) {
        return DayType::SpecialPeak;
    }

    const bool may_day =
        visit_date.month == 5 && visit_date.day >= 1 &&
        visit_date.day <= 5;
    const bool national_day =
        visit_date.month == 10 && visit_date.day >= 1 &&
        visit_date.day <= 7;
    if (may_day || national_day) {
        return DayType::SpecialPeak;
    }

    const int weekday = day_of_week(visit_date);
    const bool weekend = weekday == 0 || weekday == 6;
    const bool summer = visit_date.month >= 7 && visit_date.month <= 8;
    return (weekend || summer) ? DayType::Peak : DayType::Normal;
}

double base_fare(SeatClass seat) noexcept {
    switch (seat) {
        case SeatClass::Second:
            return 460.0;
        case SeatClass::First:
            return 760.0;
        case SeatClass::Business:
            return 1420.0;
    }
    return 0.0;
}

double passenger_factor(PassengerType passenger) noexcept {
    switch (passenger) {
        case PassengerType::Child:
            return 0.5;
        case PassengerType::Student:
            return 0.8;
        case PassengerType::Adult:
            return 1.0;
        case PassengerType::Senior:
            return 0.7;
        case PassengerType::Preferential:
            return 0.5;
    }
    return 1.0;
}

double round_trip_price(double single_fare) noexcept {
    return apply_percent(single_fare * 2.0, kRoundTripPercent);
}

double order_total_price(double unit_price, int quantity) noexcept {
    if (quantity <= 0) {
        return 0.0;
    }
    double total = apply_percent(unit_price * quantity, 100);
    if (quantity >= kGroupThreshold) {
        total = apply_percent(total, kGroupPercent);
    }
    return total;
}

double ticket_price(
    SeatClass seat,
    DayType day,
    PassengerType passenger,
    TicketType ticket
) noexcept {
    const double day_price = apply_percent(
        base_fare(seat) * day_multiplier(day),
        100
    );
    const double single = apply_percent(
        day_price * passenger_factor(passenger),
        100
    );
    return ticket == TicketType::RoundTrip
        ? round_trip_price(single)
        : single;
}

bool select_ticket(
    const Date& birth_date,
    const Date& visit_date,
    SeatClass seat,
    TicketType ticket,
    SpecialRequest special,
    int quantity,
    TicketSelection& selection,
    std::string& error,
    const HolidayCalendar& custom_holidays
) {
    error.clear();
    if (!is_valid_date(birth_date) || !is_valid_date(visit_date)) {
        error = "出生日期或出行日期无效。";
        return false;
    }
    if (visit_date < birth_date) {
        error = "出行日期不能早于出生日期。";
        return false;
    }
    if (quantity < 1 || quantity > kMaxQuantity) {
        error = "购票数量必须是 1~" + std::to_string(kMaxQuantity) + " 张。";
        return false;
    }
    if (static_cast<int>(seat) < 0 || static_cast<int>(seat) >= kSeatClassCount ||
        static_cast<int>(ticket) < 0 ||
        static_cast<int>(ticket) >= kTicketTypeCount) {
        error = "座位等级或票种无效。";
        return false;
    }

    const int age = calculate_age(birth_date, visit_date);
    if (age < 0 || age > 120) {
        error = "乘客年龄必须在 0 到 120 岁之间。";
        return false;
    }

    PassengerType passenger = PassengerType::Adult;
    if (special == SpecialRequest::Preferential) {
        passenger = PassengerType::Preferential;
    } else if (age < 12) {
        passenger = PassengerType::Child;
    } else if (age <= 24) {
        passenger = PassengerType::Student;
    } else if (age >= 60) {
        passenger = PassengerType::Senior;
    }

    const DayType day = classify_day(visit_date, custom_holidays);
    const double base_price_value = base_fare(seat);
    const double day_price_value = apply_percent(
        base_price_value * day_multiplier(day),
        100
    );
    const double single_price_value = apply_percent(
        day_price_value * passenger_factor(passenger),
        100
    );
    const double unit_price_value =
        ticket == TicketType::RoundTrip
            ? round_trip_price(single_price_value)
            : single_price_value;

    selection.seat = seat;
    selection.passenger = passenger;
    selection.day = day;
    selection.ticket = ticket;
    selection.quantity = quantity;
    selection.base_price = base_price_value;
    selection.day_price = day_price_value;
    selection.single_price = single_price_value;
    selection.unit_price = unit_price_value;
    selection.total_price = order_total_price(unit_price_value, quantity);
    selection.group_discount = quantity >= kGroupThreshold;
    selection.seats_required =
        quantity * (ticket == TicketType::RoundTrip ? 2 : 1);
    return true;
}

const char* seat_class_name(SeatClass seat) noexcept {
    const int index = static_cast<int>(seat);
    return index >= 0 && index < kSeatClassCount
        ? kSeatNames[static_cast<std::size_t>(index)]
        : "未知座位";
}

const char* seat_class_key(SeatClass seat) noexcept {
    const int index = static_cast<int>(seat);
    return index >= 0 && index < kSeatClassCount
        ? kSeatKeys[static_cast<std::size_t>(index)]
        : "unknown";
}

const char* passenger_type_name(PassengerType passenger) noexcept {
    const int index = static_cast<int>(passenger);
    return index >= 0 && index < kPassengerTypeCount
        ? kPassengerNames[static_cast<std::size_t>(index)]
        : "未知乘客";
}

const char* passenger_type_key(PassengerType passenger) noexcept {
    const int index = static_cast<int>(passenger);
    return index >= 0 && index < kPassengerTypeCount
        ? kPassengerKeys[static_cast<std::size_t>(index)]
        : "unknown";
}

const char* ticket_type_name(TicketType ticket) noexcept {
    const int index = static_cast<int>(ticket);
    return index >= 0 && index < kTicketTypeCount
        ? kTicketNames[static_cast<std::size_t>(index)]
        : "未知票种";
}

const char* ticket_type_key(TicketType ticket) noexcept {
    const int index = static_cast<int>(ticket);
    return index >= 0 && index < kTicketTypeCount
        ? kTicketKeys[static_cast<std::size_t>(index)]
        : "unknown";
}

const char* day_type_name(DayType day) noexcept {
    const int index = static_cast<int>(day);
    return index >= 0 && index < kDayTypeCount
        ? kDayNames[static_cast<std::size_t>(index)]
        : "未知日期";
}

const char* day_type_key(DayType day) noexcept {
    const int index = static_cast<int>(day);
    return index >= 0 && index < kDayTypeCount
        ? kDayKeys[static_cast<std::size_t>(index)]
        : "unknown";
}

bool parse_seat_class(const std::string& text, SeatClass& seat) {
    const std::string value = detail::trim(text);
    for (int i = 0; i < kSeatClassCount; ++i) {
        const std::size_t index = static_cast<std::size_t>(i);
        if (value == kSeatKeys[index] || value == kSeatNames[index]) {
            seat = static_cast<SeatClass>(i);
            return true;
        }
    }
    return false;
}

bool parse_passenger_type(
    const std::string& text,
    PassengerType& passenger
) {
    const std::string value = detail::trim(text);
    for (int i = 0; i < kPassengerTypeCount; ++i) {
        const std::size_t index = static_cast<std::size_t>(i);
        if (value == kPassengerKeys[index] || value == kPassengerNames[index]) {
            passenger = static_cast<PassengerType>(i);
            return true;
        }
    }
    return false;
}

bool parse_ticket_type(const std::string& text, TicketType& ticket) {
    const std::string value = detail::trim(text);
    for (int i = 0; i < kTicketTypeCount; ++i) {
        const std::size_t index = static_cast<std::size_t>(i);
        if (value == kTicketKeys[index] || value == kTicketNames[index]) {
            ticket = static_cast<TicketType>(i);
            return true;
        }
    }
    if (value == "two_day" || value == "二日票" || value == "两日票") {
        ticket = TicketType::RoundTrip;
        return true;
    }
    return false;
}

bool parse_day_type(const std::string& text, DayType& day) {
    const std::string value = detail::trim(text);
    for (int i = 0; i < kDayTypeCount; ++i) {
        const auto candidate = static_cast<DayType>(i);
        if (value == day_type_key(candidate) ||
            value == day_type_name(candidate)) {
            day = candidate;
            return true;
        }
    }
    if (value == "周末" || value == "暑运") {
        day = DayType::Peak;
        return true;
    }
    if (value == "节假日" || value == "春运" ||
        value == "法定节假日") {
        day = DayType::SpecialPeak;
        return true;
    }
    return false;
}

Inventory default_inventory() noexcept {
    Inventory inventory;
    inventory.available.fill(100);
    return inventory;
}

std::string format_money(double value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2) << value;
    return stream.str();
}

RailTicketSystem::RailTicketSystem(
    std::string stock_path,
    std::string order_path,
    std::string holiday_path
)
    : stock_path_(std::move(stock_path)),
      order_path_(std::move(order_path)),
      holiday_path_(std::move(holiday_path)),
      inventory_(default_inventory()) {}

bool RailTicketSystem::load_data(std::string& message) {
    const Inventory original_inventory = inventory_;
    const std::vector<TicketOrder> original_orders = orders_;
    const HolidayCalendar original_holidays = holidays_;
    const bool original_holiday_state = holiday_loaded_;
    const int original_next_id = next_id_;

    skipped_rows_ = 0;
    if (!load_inventory(message) || !load_holidays(message) ||
        !load_orders(message)) {
        inventory_ = original_inventory;
        orders_ = original_orders;
        holidays_ = original_holidays;
        holiday_loaded_ = original_holiday_state;
        next_id_ = original_next_id;
        return false;
    }

    std::ostringstream result;
    result << "数据加载成功：" << orders_.size() << " 条订单，"
           << holidays_.size() << " 个自定义高峰日";
    if (skipped_rows_ > 0) {
        result << "，跳过 " << skipped_rows_ << " 行无效数据";
    }
    result << "。";
    message = result.str();
    return true;
}

bool RailTicketSystem::save_data(std::string& message) {
    std::string part;
    if (!save_inventory(part)) {
        message = part;
        return false;
    }
    if (!save_orders(part)) {
        message = part;
        return false;
    }
    if (!save_holidays(part)) {
        message = part;
        return false;
    }
    message = "全部数据已保存。";
    return true;
}

bool RailTicketSystem::initialize_default_data(std::string& message) {
    orders_.clear();
    inventory_ = default_inventory();
    holidays_.clear();
    holiday_loaded_ = true;
    next_id_ = 100001;
    skipped_rows_ = 0;
    return save_data(message);
}

const TicketOrder* RailTicketSystem::find_by_id(int id) const {
    for (const TicketOrder& order : orders_) {
        if (order.id == id) {
            return &order;
        }
    }
    return nullptr;
}

std::vector<TicketOrder> RailTicketSystem::find_by_passenger_name(
    const std::string& keyword
) const {
    const std::string normalized = detail::trim(keyword);
    std::vector<TicketOrder> result;
    if (normalized.empty()) {
        return result;
    }
    for (const TicketOrder& order : orders_) {
        if (order.passenger_name.find(normalized) != std::string::npos) {
            result.push_back(order);
        }
    }
    return result;
}

bool RailTicketSystem::validate_order_input(
    const std::string& passenger_name,
    const Date& birth_date,
    const Date& travel_date,
    std::string& message
) const {
    const std::string name = detail::trim(passenger_name);
    if (name.empty()) {
        message = "乘客姓名不能为空。";
        return false;
    }
    if (name.size() > 120) {
        message = "乘客姓名过长。";
        return false;
    }
    if (!is_valid_date(birth_date) || !is_valid_date(travel_date)) {
        message = "出生日期或出行日期无效。";
        return false;
    }
    if (travel_date < birth_date) {
        message = "出行日期不能早于出生日期。";
        return false;
    }
    return true;
}

bool RailTicketSystem::create_order(
    const std::string& passenger_name,
    const Date& birth_date,
    const Date& travel_date,
    SeatClass seat,
    TicketType ticket,
    SpecialRequest special,
    int quantity,
    int& created_id,
    std::string& message
) {
    if (!validate_order_input(
            passenger_name,
            birth_date,
            travel_date,
            message
        )) {
        return false;
    }

    TicketSelection selection;
    if (!select_ticket(
            birth_date,
            travel_date,
            seat,
            ticket,
            special,
            quantity,
            selection,
            message,
            holidays_
        )) {
        return false;
    }

    if (inventory_.count(seat) < selection.seats_required) {
        message = "创建失败：" + std::string(seat_class_name(seat)) +
                  "余票不足，需要 " +
                  std::to_string(selection.seats_required) +
                  " 个座位。";
        return false;
    }
    if (!inventory_.take(seat, selection.seats_required)) {
        message = "创建失败：库存扣减失败。";
        return false;
    }

    TicketOrder order;
    order.id = next_id_++;
    order.passenger_name = detail::trim(passenger_name);
    order.birth_date = birth_date;
    order.travel_date = travel_date;
    order.age = calculate_age(birth_date, travel_date);
    order.seat = seat;
    order.passenger = selection.passenger;
    order.ticket = ticket;
    order.quantity = quantity;
    order.seats_used = selection.seats_required;
    order.day_type = selection.day;
    order.unit_price = selection.unit_price;
    order.total_price = selection.total_price;
    orders_.push_back(order);
    created_id = order.id;

    std::string save_message;
    if (!save_data(save_message)) {
        orders_.pop_back();
        inventory_.restore(seat, order.seats_used);
        --next_id_;
        message = "创建失败，数据无法保存：" + save_message;
        return false;
    }

    message = "购票成功：订单号 " + std::to_string(order.id) +
              "，应付 " + format_money(order.total_price) + " 元。";
    return true;
}

bool RailTicketSystem::update_order(
    int id,
    const std::string& passenger_name,
    const Date& birth_date,
    const Date& travel_date,
    SeatClass seat,
    TicketType ticket,
    SpecialRequest special,
    int quantity,
    std::string& message
) {
    auto iterator = std::find_if(
        orders_.begin(),
        orders_.end(),
        [id](const TicketOrder& order) { return order.id == id; }
    );
    if (iterator == orders_.end()) {
        message = "修改失败：未找到订单号 " + std::to_string(id) + "。";
        return false;
    }
    if (!validate_order_input(
            passenger_name,
            birth_date,
            travel_date,
            message
        )) {
        return false;
    }

    TicketSelection selection;
    if (!select_ticket(
            birth_date,
            travel_date,
            seat,
            ticket,
            special,
            quantity,
            selection,
            message,
            holidays_
        )) {
        return false;
    }

    const TicketOrder original = *iterator;
    const Inventory original_inventory = inventory_;
    if (!inventory_.restore(original.seat, original.seats_used) ||
        !inventory_.take(seat, selection.seats_required)) {
        inventory_ = original_inventory;
        message = "修改失败：" + std::string(seat_class_name(seat)) +
                  "余票不足。";
        return false;
    }

    iterator->passenger_name = detail::trim(passenger_name);
    iterator->birth_date = birth_date;
    iterator->travel_date = travel_date;
    iterator->age = calculate_age(birth_date, travel_date);
    iterator->seat = seat;
    iterator->passenger = selection.passenger;
    iterator->ticket = ticket;
    iterator->quantity = quantity;
    iterator->seats_used = selection.seats_required;
    iterator->day_type = selection.day;
    iterator->unit_price = selection.unit_price;
    iterator->total_price = selection.total_price;

    std::string save_message;
    if (!save_data(save_message)) {
        *iterator = original;
        inventory_ = original_inventory;
        message = "修改失败，数据无法保存：" + save_message;
        return false;
    }
    message = "订单号 " + std::to_string(id) + " 修改成功。";
    return true;
}

bool RailTicketSystem::remove_order(int id, std::string& message) {
    auto iterator = std::find_if(
        orders_.begin(),
        orders_.end(),
        [id](const TicketOrder& order) { return order.id == id; }
    );
    if (iterator == orders_.end()) {
        message = "删除失败：未找到订单号 " + std::to_string(id) + "。";
        return false;
    }

    const std::size_t index =
        static_cast<std::size_t>(iterator - orders_.begin());
    const TicketOrder original = *iterator;
    const Inventory original_inventory = inventory_;
    orders_.erase(iterator);
    if (!inventory_.restore(original.seat, original.seats_used)) {
        orders_.insert(orders_.begin() + static_cast<std::ptrdiff_t>(index),
                       original);
        inventory_ = original_inventory;
        message = "删除失败：余票恢复失败。";
        return false;
    }

    std::string save_message;
    if (!save_data(save_message)) {
        orders_.insert(orders_.begin() + static_cast<std::ptrdiff_t>(index),
                       original);
        inventory_ = original_inventory;
        message = "删除失败，数据无法保存：" + save_message;
        return false;
    }
    message = "退票成功：订单号 " + std::to_string(id) +
              "，已恢复 " + std::to_string(original.seats_used) +
              " 个座位。";
    return true;
}

bool RailTicketSystem::add_stock(
    SeatClass seat,
    int quantity,
    std::string& message
) {
    const Inventory original_inventory = inventory_;
    if (!inventory_.replenish(seat, quantity, message)) {
        message = "补票失败：" + message;
        return false;
    }
    std::string save_message;
    if (!save_inventory(save_message)) {
        inventory_ = original_inventory;
        message = "补票失败，数据无法保存：" + save_message;
        return false;
    }
    message = std::string(seat_class_name(seat)) + " 补充成功，当前余票 " +
              std::to_string(inventory_.count(seat)) + "。";
    return true;
}

bool RailTicketSystem::sort_by_price(std::string& message) {
    if (orders_.empty()) {
        message = "当前没有订单，无法排序。";
        return false;
    }

    const std::vector<TicketOrder> original = orders_;
    std::sort(
        orders_.begin(),
        orders_.end(),
        [](const TicketOrder& left, const TicketOrder& right) {
            if (std::fabs(left.total_price - right.total_price) < 0.005) {
                return left.id < right.id;
            }
            return left.total_price < right.total_price;
        }
    );

    std::string save_message;
    if (!save_orders(save_message)) {
        orders_ = original;
        message = "排序失败，数据无法保存：" + save_message;
        return false;
    }
    message = "订单已按总价升序排列。";
    return true;
}

SalesStatistics RailTicketSystem::statistics() const {
    SalesStatistics result;
    result.order_count = static_cast<int>(orders_.size());
    for (const TicketOrder& order : orders_) {
        result.ticket_count += order.quantity;
        result.total_revenue += order.total_price;
        const int seat_index = static_cast<int>(order.seat);
        const int passenger_index = static_cast<int>(order.passenger);
        if (seat_index >= 0 && seat_index < kSeatClassCount) {
            result.seat_counts[static_cast<std::size_t>(seat_index)] +=
                order.quantity;
        }
        if (passenger_index >= 0 &&
            passenger_index < kPassengerTypeCount) {
            result.passenger_counts[
                static_cast<std::size_t>(passenger_index)
            ] += order.quantity;
        }
    }
    if (result.ticket_count > 0) {
        result.average_price =
            result.total_revenue / static_cast<double>(result.ticket_count);
    }
    return result;
}

bool RailTicketSystem::load_inventory(std::string& message) {
    std::ifstream input(stock_path_, std::ios::binary);
    if (!input) {
        message = "无法打开库存文件：" + stock_path_;
        return false;
    }

    Inventory loaded = default_inventory();
    std::array<bool, kSeatClassCount> seen{};
    std::string line;
    int line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;
        if (line_number == 1) {
            line = detail::strip_bom(line);
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (detail::empty_or_comment(line)) {
            continue;
        }

        std::vector<std::string> fields;
        if (!detail::parse_csv_line(line, fields) || fields.size() != 2) {
            ++skipped_rows_;
            continue;
        }
        const std::string first = detail::trim(fields[0]);
        if (first == "seat_class" || first == "seatClass") {
            continue;
        }

        SeatClass seat = SeatClass::Second;
        int quantity = 0;
        if (!parse_seat_class(first, seat) ||
            !detail::parse_int(fields[1], quantity) ||
            quantity < 0 || quantity > kMaxInventory) {
            ++skipped_rows_;
            continue;
        }
        const std::size_t index = static_cast<std::size_t>(seat);
        if (seen[index]) {
            ++skipped_rows_;
            continue;
        }
        seen[index] = true;
        loaded.available[index] = quantity;
    }

    inventory_ = loaded;
    return true;
}

bool RailTicketSystem::load_holidays(std::string& message) {
    std::ifstream input(holiday_path_, std::ios::binary);
    if (!input) {
        holidays_.clear();
        holiday_loaded_ = false;
        message = "未找到自定义高峰日文件，使用内置规则。";
        return true;
    }

    HolidayCalendar loaded;
    std::string line;
    int line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        if (line_number == 1) {
            line = detail::strip_bom(line);
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) {
            line.erase(comment);
        }
        if (detail::trim(line).empty()) {
            continue;
        }

        std::vector<std::string> fields;
        if (!detail::parse_csv_line(line, fields) || fields.empty()) {
            ++skipped_rows_;
            continue;
        }
        const std::string text = detail::trim(fields[0]);
        if (text == "date" || text == "日期") {
            continue;
        }

        Date date;
        std::string error;
        if (!parse_date(text, date, error)) {
            ++skipped_rows_;
            continue;
        }
        if (std::find(loaded.begin(), loaded.end(), date) == loaded.end()) {
            loaded.push_back(date);
        }
    }
    std::sort(loaded.begin(), loaded.end());
    holidays_ = std::move(loaded);
    holiday_loaded_ = true;
    return true;
}

bool RailTicketSystem::load_orders(std::string& message) {
    std::ifstream input(order_path_, std::ios::binary);
    if (!input) {
        message = "无法打开订单文件：" + order_path_;
        return false;
    }

    std::vector<TicketOrder> loaded;
    int highest_id = 100000;
    std::string line;
    int line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;
        if (line_number == 1) {
            line = detail::strip_bom(line);
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (detail::empty_or_comment(line)) {
            continue;
        }

        std::vector<std::string> fields;
        if (!detail::parse_csv_line(line, fields) || fields.size() != 12) {
            ++skipped_rows_;
            continue;
        }
        if (detail::trim(fields[0]) == "id") {
            continue;
        }

        TicketOrder order;
        std::string error;
        if (!detail::parse_int(fields[0], order.id) || order.id <= 0) {
            ++skipped_rows_;
            continue;
        }
        order.passenger_name = detail::trim(fields[1]);
        if (!parse_date(fields[2], order.birth_date, error) ||
            !parse_date(fields[3], order.travel_date, error) ||
            !parse_seat_class(fields[4], order.seat) ||
            !parse_passenger_type(fields[5], order.passenger) ||
            !parse_ticket_type(fields[6], order.ticket) ||
            !detail::parse_int(fields[7], order.quantity) ||
            !detail::parse_int(fields[8], order.seats_used) ||
            !parse_day_type(fields[9], order.day_type) ||
            !detail::parse_price(fields[10], order.unit_price) ||
            !detail::parse_price(fields[11], order.total_price) ||
            !validate_order_input(
                order.passenger_name,
                order.birth_date,
                order.travel_date,
                error
            )) {
            ++skipped_rows_;
            continue;
        }

        const SpecialRequest special =
            order.passenger == PassengerType::Preferential
                ? SpecialRequest::Preferential
                : SpecialRequest::None;
        TicketSelection selection;
        if (!select_ticket(
                order.birth_date,
                order.travel_date,
                order.seat,
                order.ticket,
                special,
                order.quantity,
                selection,
                error,
                holidays_
            ) || selection.passenger != order.passenger) {
            ++skipped_rows_;
            continue;
        }

        if (std::find_if(
                loaded.begin(),
                loaded.end(),
                [&order](const TicketOrder& item) {
                    return item.id == order.id;
                }
            ) != loaded.end()) {
            ++skipped_rows_;
            continue;
        }

        order.age = calculate_age(order.birth_date, order.travel_date);
        order.day_type = selection.day;
        order.seats_used = selection.seats_required;
        order.unit_price = selection.unit_price;
        order.total_price = selection.total_price;
        highest_id = std::max(highest_id, order.id);
        loaded.push_back(std::move(order));
    }

    orders_ = std::move(loaded);
    next_id_ = highest_id + 1;
    return true;
}

bool RailTicketSystem::save_inventory(std::string& message) {
    std::ofstream output(
        stock_path_,
        std::ios::binary | std::ios::trunc
    );
    if (!output) {
        message = "库存保存失败：" + stock_path_;
        return false;
    }

    output << "\xEF\xBB\xBF" "seat_class,available\n";
    for (int i = 0; i < kSeatClassCount; ++i) {
        output << seat_class_key(static_cast<SeatClass>(i)) << ','
               << inventory_.available[static_cast<std::size_t>(i)] << '\n';
    }
    if (!output) {
        message = "库存写入失败。";
        return false;
    }
    return true;
}

bool RailTicketSystem::save_orders(std::string& message) {
    std::ofstream output(
        order_path_,
        std::ios::binary | std::ios::trunc
    );
    if (!output) {
        message = "订单保存失败：" + order_path_;
        return false;
    }

    output << "\xEF\xBB\xBF" "id,passenger_name,birth_date,travel_date,"
              "seat_class,passenger_type,ticket_type,quantity,seats_used,"
              "day_type,unit_price,total_price\n";
    for (const TicketOrder& order : orders_) {
        output << order.id << ','
               << detail::escape_csv(order.passenger_name) << ','
               << format_date(order.birth_date) << ','
               << format_date(order.travel_date) << ','
               << seat_class_key(order.seat) << ','
               << passenger_type_key(order.passenger) << ','
               << ticket_type_key(order.ticket) << ','
               << order.quantity << ','
               << order.seats_used << ','
               << day_type_key(order.day_type) << ','
               << format_money(order.unit_price) << ','
               << format_money(order.total_price) << '\n';
    }
    if (!output) {
        message = "订单写入失败。";
        return false;
    }
    return true;
}

bool RailTicketSystem::save_holidays(std::string& message) {
    std::ofstream output(
        holiday_path_,
        std::ios::binary | std::ios::trunc
    );
    if (!output) {
        message = "自定义高峰日保存失败：" + holiday_path_;
        return false;
    }

    output << "\xEF\xBB\xBF" "date\n";
    for (const Date& date : holidays_) {
        output << format_date(date) << '\n';
    }
    if (!output) {
        message = "自定义高峰日写入失败。";
        return false;
    }
    return true;
}

bool RailTicketSystem::add_holiday(
    const Date& date,
    std::string& message
) {
    if (!is_valid_date(date)) {
        message = "日期无效。";
        return false;
    }
    if (std::find(holidays_.begin(), holidays_.end(), date) !=
        holidays_.end()) {
        message = format_date(date) + " 已在自定义高峰日列表中。";
        return false;
    }

    const HolidayCalendar original = holidays_;
    holidays_.push_back(date);
    std::sort(holidays_.begin(), holidays_.end());
    std::string save_message;
    if (!save_holidays(save_message)) {
        holidays_ = original;
        message = "添加失败：" + save_message;
        return false;
    }

    message = "已将 " + format_date(date) + " 设为高峰日。";
    int changed = 0;
    std::string recalc_message;
    if (!recalculate_orders(changed, recalc_message)) {
        message += " 但订单重算失败：" + recalc_message;
        return false;
    }
    if (changed > 0) {
        message += " 已重算 " + std::to_string(changed) + " 条订单。";
    }
    holiday_loaded_ = true;
    return true;
}

bool RailTicketSystem::remove_holiday(
    const Date& date,
    std::string& message
) {
    auto iterator = std::find(holidays_.begin(), holidays_.end(), date);
    if (iterator == holidays_.end()) {
        message = format_date(date) + " 不在自定义高峰日列表中。";
        return false;
    }

    const HolidayCalendar original = holidays_;
    holidays_.erase(iterator);
    std::string save_message;
    if (!save_holidays(save_message)) {
        holidays_ = original;
        message = "删除失败：" + save_message;
        return false;
    }

    message = "已将 " + format_date(date) + " 移出自定义高峰日。";
    int changed = 0;
    std::string recalc_message;
    if (!recalculate_orders(changed, recalc_message)) {
        message += " 但订单重算失败：" + recalc_message;
        return false;
    }
    if (changed > 0) {
        message += " 已重算 " + std::to_string(changed) + " 条订单。";
    }
    return true;
}

bool RailTicketSystem::recalculate_orders(
    int& changed,
    std::string& message
) {
    changed = 0;
    bool dirty = false;
    for (TicketOrder& order : orders_) {
        const SpecialRequest special =
            order.passenger == PassengerType::Preferential
                ? SpecialRequest::Preferential
                : SpecialRequest::None;
        TicketSelection selection;
        std::string error;
        if (!select_ticket(
                order.birth_date,
                order.travel_date,
                order.seat,
                order.ticket,
                special,
                order.quantity,
                selection,
                error,
                holidays_
            )) {
            message = "重算订单 " + std::to_string(order.id) +
                      " 失败：" + error;
            return false;
        }
        if (selection.day != order.day_type ||
            std::fabs(selection.unit_price - order.unit_price) >= 0.005 ||
            std::fabs(selection.total_price - order.total_price) >= 0.005) {
            ++changed;
            dirty = true;
        }
        order.day_type = selection.day;
        order.seats_used = selection.seats_required;
        order.unit_price = selection.unit_price;
        order.total_price = selection.total_price;
    }

    if (dirty) {
        std::string save_message;
        if (!save_orders(save_message)) {
            message = "订单重算后保存失败：" + save_message;
            return false;
        }
    }
    message = "订单票价重算完成。";
    return true;
}

}  // namespace rail

// ============================================================
//  UI 与入口
// ============================================================

#ifndef RAIL_TICKET_NO_UI

#if defined(_WIN32)

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>

#ifdef _MSC_VER
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#endif

namespace win_ui {

using namespace rail;

std::wstring to_wide(const std::string& text) {
    if (text.empty()) return L"";
    const int length = MultiByteToWideChar(
        CP_UTF8,
        0,
        text.data(),
        static_cast<int>(text.size()),
        nullptr,
        0
    );
    if (length <= 0) return L"";
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(
        CP_UTF8,
        0,
        text.data(),
        static_cast<int>(text.size()),
        &result[0],
        length
    );
    return result;
}

std::string from_wide(const std::wstring& text) {
    if (text.empty()) return "";
    const int length = WideCharToMultiByte(
        CP_UTF8,
        0,
        text.data(),
        static_cast<int>(text.size()),
        nullptr,
        0,
        nullptr,
        nullptr
    );
    if (length <= 0) return "";
    std::string result(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(
        CP_UTF8,
        0,
        text.data(),
        static_cast<int>(text.size()),
        &result[0],
        length,
        nullptr,
        nullptr
    );
    return result;
}

std::string get_text(HWND handle) {
    const int length = GetWindowTextLengthW(handle);
    if (length <= 0) return "";
    std::wstring text(static_cast<std::size_t>(length) + 1, L'\0');
    GetWindowTextW(handle, &text[0], length + 1);
    text.resize(static_cast<std::size_t>(length));
    return from_wide(text);
}

void set_text(HWND handle, const std::string& text) {
    SetWindowTextW(handle, to_wide(text).c_str());
}

std::string money(double value) {
    return rail::format_money(value);
}

void show_error(HWND parent, const std::string& message) {
    MessageBoxW(
        parent,
        to_wide(message).c_str(),
        L"错误",
        MB_OK | MB_ICONERROR
    );
}

void show_info(HWND parent, const std::string& message) {
    MessageBoxW(
        parent,
        to_wide(message).c_str(),
        L"提示",
        MB_OK | MB_ICONINFORMATION
    );
}

bool confirm(HWND parent, const std::string& message) {
    return MessageBoxW(
        parent,
        to_wide(message).c_str(),
        L"确认",
        MB_YESNO | MB_ICONQUESTION
    ) == IDYES;
}

class ModalDialog {
public:
    virtual ~ModalDialog() = default;

    bool DoModal(
        HWND parent,
        const wchar_t* title,
        int width,
        int height
    ) {
        parent_ = parent;
        WNDCLASSW window_class{};
        window_class.lpfnWndProc = static_proc;
        window_class.hInstance = GetModuleHandleW(nullptr);
        window_class.lpszClassName = L"RailTicketModalDialog";
        window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        window_class.hbrBackground =
            reinterpret_cast<HBRUSH>(
                static_cast<INT_PTR>(COLOR_BTNFACE) + 1
            );
        RegisterClassW(&window_class);

        RECT parent_rect{};
        GetWindowRect(parent, &parent_rect);
        const int x = (parent_rect.left + parent_rect.right - width) / 2;
        const int y = (parent_rect.top + parent_rect.bottom - height) / 2;

        window_ = CreateWindowExW(
            WS_EX_DLGMODALFRAME,
            L"RailTicketModalDialog",
            title,
            WS_POPUP | WS_CAPTION | WS_SYSMENU,
            x,
            y,
            width,
            height,
            parent,
            nullptr,
            GetModuleHandleW(nullptr),
            this
        );
        if (!window_) {
            return false;
        }

        create_controls();
        EnableWindow(parent, FALSE);
        ShowWindow(window_, SW_SHOW);
        UpdateWindow(window_);

        MSG message{};
        while (!done_) {
            const BOOL result = GetMessageW(&message, nullptr, 0, 0);
            if (result <= 0) {
                break;
            }
            if (message.message == WM_KEYDOWN &&
                message.wParam == VK_ESCAPE) {
                on_cancel();
                end_dialog(false);
                break;
            }
            if (!IsDialogMessageW(window_, &message)) {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
        }

        EnableWindow(parent, TRUE);
        SetForegroundWindow(parent);
        DestroyWindow(window_);
        return accepted_;
    }

protected:
    virtual void create_controls() = 0;
    virtual void on_ok() {}
    virtual void on_cancel() {}
    virtual LRESULT on_extra(UINT, WPARAM, LPARAM) { return 0; }

    void end_dialog(bool accepted) {
        accepted_ = accepted;
        done_ = true;
    }

    HWND handle() const { return window_; }
    HWND parent_handle() const { return parent_; }

    HWND make_static(
        const wchar_t* text,
        int x,
        int y,
        int width,
        int height,
        int id = -1
    ) {
        return CreateWindowExW(
            0,
            L"STATIC",
            text,
            WS_CHILD | WS_VISIBLE,
            x,
            y,
            width,
            height,
            window_,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr),
            nullptr
        );
    }

    HWND make_edit(
        const wchar_t* text,
        int x,
        int y,
        int width,
        int height,
        int id
    ) {
        return CreateWindowExW(
            WS_EX_CLIENTEDGE,
            L"EDIT",
            text,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
            x,
            y,
            width,
            height,
            window_,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr),
            nullptr
        );
    }

    HWND make_button(
        const wchar_t* text,
        int x,
        int y,
        int width,
        int height,
        int id
    ) {
        return CreateWindowExW(
            0,
            L"BUTTON",
            text,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            x,
            y,
            width,
            height,
            window_,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr),
            nullptr
        );
    }

    HWND make_combo(
        int x,
        int y,
        int width,
        int height,
        int id
    ) {
        return CreateWindowExW(
            WS_EX_CLIENTEDGE,
            L"COMBOBOX",
            L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST |
                WS_VSCROLL,
            x,
            y,
            width,
            height,
            window_,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr),
            nullptr
        );
    }

    HWND make_check(
        const wchar_t* text,
        int x,
        int y,
        int width,
        int height,
        int id
    ) {
        return CreateWindowExW(
            0,
            L"BUTTON",
            text,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
            x,
            y,
            width,
            height,
            window_,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr),
            nullptr
        );
    }

private:
    HWND window_ = nullptr;
    HWND parent_ = nullptr;
    bool done_ = false;
    bool accepted_ = false;

    static LRESULT CALLBACK static_proc(
        HWND window,
        UINT message,
        WPARAM w_param,
        LPARAM l_param
    ) {
        if (message == WM_NCCREATE) {
            const auto* create =
                reinterpret_cast<const CREATESTRUCTW*>(l_param);
            SetWindowLongPtrW(
                window,
                GWLP_USERDATA,
                reinterpret_cast<LONG_PTR>(create->lpCreateParams)
            );
        }

        auto* dialog = reinterpret_cast<ModalDialog*>(
            GetWindowLongPtrW(window, GWLP_USERDATA)
        );
        if (dialog == nullptr) {
            return DefWindowProcW(window, message, w_param, l_param);
        }

        switch (message) {
            case WM_COMMAND:
                if (LOWORD(w_param) == IDOK) {
                    dialog->on_ok();
                    return 0;
                }
                if (LOWORD(w_param) == IDCANCEL) {
                    dialog->on_cancel();
                    dialog->end_dialog(false);
                    return 0;
                }
                break;
            case WM_CLOSE:
                dialog->on_cancel();
                dialog->end_dialog(false);
                return 0;
            default:
                break;
        }

        const LRESULT extra =
            dialog->on_extra(message, w_param, l_param);
        if (extra != 0) {
            return extra;
        }
        return DefWindowProcW(window, message, w_param, l_param);
    }
};

class InputDialog : public ModalDialog {
public:
    void setup(const wchar_t* label, const std::wstring& initial) {
        label_ = label;
        value_ = initial;
    }

    std::wstring value_;

protected:
    void create_controls() override {
        make_static(label_.c_str(), 15, 20, 260, 20);
        edit_ = make_edit(value_.c_str(), 15, 45, 260, 24, 2001);
        make_button(L"确定", 195, 85, 80, 26, IDOK);
        make_button(L"取消", 110, 85, 80, 26, IDCANCEL);
        SetFocus(edit_);
    }

    void on_ok() override {
        wchar_t buffer[512]{};
        GetWindowTextW(edit_, buffer, 512);
        value_ = buffer;
        end_dialog(true);
    }

private:
    std::wstring label_;
    HWND edit_ = nullptr;
};

bool ask_string(
    HWND parent,
    const wchar_t* title,
    const wchar_t* label,
    std::wstring& output
) {
    InputDialog dialog;
    dialog.setup(label, output);
    if (!dialog.DoModal(parent, title, 300, 130)) {
        return false;
    }
    output = dialog.value_;
    return true;
}

struct AppState {
    RailTicketSystem* system = nullptr;
    HWND main_window = nullptr;
    HWND status = nullptr;
    HWND list = nullptr;
    HWND user_mode_button = nullptr;
    HWND admin_mode_button = nullptr;
    int mode = 1;
    std::vector<HWND> user_buttons;
    std::vector<HWND> admin_buttons;
    HFONT font = nullptr;
};

AppState state;

void setup_list_columns(
    const std::vector<std::pair<std::wstring, int>>& columns
) {
    ListView_DeleteAllItems(state.list);
    while (ListView_DeleteColumn(state.list, 0)) {
    }
    for (std::size_t i = 0; i < columns.size(); ++i) {
        LVCOLUMNW column{};
        column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        column.iSubItem = static_cast<int>(i);
        column.cx = columns[i].second;
        column.pszText = const_cast<wchar_t*>(columns[i].first.c_str());
        ListView_InsertColumn(state.list, static_cast<int>(i), &column);
    }
}

void add_row(const std::vector<std::wstring>& columns) {
    LVITEMW item{};
    item.mask = LVIF_TEXT;
    item.iItem = ListView_GetItemCount(state.list);
    item.pszText = const_cast<wchar_t*>(
        columns.empty() ? L"" : columns[0].c_str()
    );
    ListView_InsertItem(state.list, &item);
    for (std::size_t i = 1; i < columns.size(); ++i) {
        ListView_SetItemText(
            state.list,
            item.iItem,
            static_cast<int>(i),
            const_cast<wchar_t*>(columns[i].c_str())
        );
    }
}

void update_status() {
    if (state.system == nullptr) return;
    std::wostringstream stream;
    stream << L"余票：";
    for (int i = 0; i < kSeatClassCount; ++i) {
        if (i > 0) stream << L"  |  ";
        const auto seat = static_cast<SeatClass>(i);
        stream << to_wide(seat_class_name(seat)) << L" "
               << state.system->inventory().count(seat);
    }
    stream << L"    订单 " << state.system->orders().size()
           << L" 条，高峰日 " << state.system->holiday_count() << L" 个";
    SetWindowTextW(state.status, stream.str().c_str());
}

void show_user_buttons(bool visible) {
    for (HWND button : state.user_buttons) {
        ShowWindow(button, visible ? SW_SHOW : SW_HIDE);
    }
}

void show_admin_buttons(bool visible) {
    for (HWND button : state.admin_buttons) {
        ShowWindow(button, visible ? SW_SHOW : SW_HIDE);
    }
}

void set_order_columns(bool detailed) {
    if (detailed) {
        setup_list_columns({
            {L"订单号", 80},
            {L"乘客", 100},
            {L"出生日期", 100},
            {L"出行日期", 100},
            {L"座位", 70},
            {L"乘客类型", 80},
            {L"票种", 70},
            {L"数量", 50},
            {L"座位数", 60},
            {L"日期类型", 120},
            {L"单价", 90},
            {L"合计", 90}
        });
    } else {
        setup_list_columns({
            {L"订单号", 80},
            {L"乘客", 100},
            {L"出行日期", 100},
            {L"座位", 70},
            {L"乘客类型", 80},
            {L"票种", 70},
            {L"数量", 50},
            {L"单价", 90},
            {L"合计", 90}
        });
    }
}

void add_order_row(const TicketOrder& order, bool detailed) {
    if (detailed) {
        add_row({
            std::to_wstring(order.id),
            to_wide(order.passenger_name),
            to_wide(format_date(order.birth_date)),
            to_wide(format_date(order.travel_date)),
            to_wide(seat_class_name(order.seat)),
            to_wide(passenger_type_name(order.passenger)),
            to_wide(ticket_type_name(order.ticket)),
            std::to_wstring(order.quantity),
            std::to_wstring(order.seats_used),
            to_wide(day_type_name(order.day_type)),
            to_wide(money(order.unit_price)) + L" 元",
            to_wide(money(order.total_price)) + L" 元"
        });
    } else {
        add_row({
            std::to_wstring(order.id),
            to_wide(order.passenger_name),
            to_wide(format_date(order.travel_date)),
            to_wide(seat_class_name(order.seat)),
            to_wide(passenger_type_name(order.passenger)),
            to_wide(ticket_type_name(order.ticket)),
            std::to_wstring(order.quantity),
            to_wide(money(order.unit_price)) + L" 元",
            to_wide(money(order.total_price)) + L" 元"
        });
    }
}

void show_orders(
    const std::vector<TicketOrder>& orders,
    bool detailed,
    const std::wstring& empty_status
) {
    set_order_columns(detailed);
    double total = 0.0;
    int tickets = 0;
    for (const TicketOrder& order : orders) {
        add_order_row(order, detailed);
        total += order.total_price;
        tickets += order.quantity;
    }
    if (orders.empty()) {
        SetWindowTextW(state.status, empty_status.c_str());
    } else {
        const std::wstring summary =
            L"共 " + std::to_wstring(orders.size()) + L" 条订单、" +
            std::to_wstring(tickets) + L" 张票，合计 " +
            to_wide(money(total)) + L" 元";
        SetWindowTextW(state.status, summary.c_str());
    }
}

void do_query_fare() {
    setup_list_columns({
        {L"日期类型", 140},
        {L"座位等级", 90},
        {L"儿童票", 80},
        {L"学生票", 80},
        {L"成人票", 80},
        {L"老年票", 80},
        {L"优待票", 80}
    });
    for (int d = 0; d < kDayTypeCount; ++d) {
        const auto day = static_cast<DayType>(d);
        for (int s = 0; s < kSeatClassCount; ++s) {
            const auto seat = static_cast<SeatClass>(s);
            std::vector<std::wstring> row{
                to_wide(day_type_name(day)),
                to_wide(seat_class_name(seat))
            };
            for (int p = 0; p < kPassengerTypeCount; ++p) {
                const auto passenger = static_cast<PassengerType>(p);
                row.push_back(
                    to_wide(money(ticket_price(
                        seat,
                        day,
                        passenger,
                        TicketType::OneWay
                    ))) + L" 元"
                );
            }
            add_row(row);
        }
    }
    SetWindowTextW(
        state.status,
        L"表内为单程票价格；高峰日/节假日自动判定，5 张及以上享 95 折"
    );
}

void do_query_stock() {
    setup_list_columns({
        {L"项目", 170},
        {L"数量 / 说明", 260}
    });
    const Inventory& inventory = state.system->inventory();
    for (int i = 0; i < kSeatClassCount; ++i) {
        const auto seat = static_cast<SeatClass>(i);
        add_row({
            to_wide(seat_class_name(seat)),
            std::to_wstring(inventory.count(seat)) + L" 张"
        });
    }
    add_row({L"--- 自定义高峰日 ---", L""});
    if (state.system->holiday_count() == 0) {
        add_row({L"（无自定义高峰日）", L""});
    } else {
        for (const Date& date : state.system->holidays()) {
            add_row({
                to_wide(format_date(date)),
                to_wide(day_type_name(DayType::SpecialPeak))
            });
        }
    }
    SetWindowTextW(
        state.status,
        L"高峰日：自定义日期及 5 月 1-5 日、10 月 1-7 日；周末及 7-8 月按周末/暑运价"
    );
}

void do_my_orders() {
    std::wstring keyword;
    if (!ask_string(
            state.main_window,
            L"查询我的订单",
            L"乘客姓名（可包含部分）：",
            keyword
        )) {
        return;
    }
    if (keyword.empty()) return;
    const auto found = state.system->find_by_passenger_name(
        from_wide(keyword)
    );
    show_orders(found, false, L"未找到匹配订单。");
}

void do_all_orders() {
    show_orders(state.system->orders(), false, L"暂无订单。");
}

void do_query_order() {
    std::wstring keyword;
    if (!ask_string(
            state.main_window,
            L"查询订单",
            L"订单号或乘客姓名：",
            keyword
        )) {
        return;
    }
    if (keyword.empty()) return;
    const std::string text = from_wide(keyword);
    int id = 0;
    if (detail::parse_int(text, id)) {
        if (const TicketOrder* order = state.system->find_by_id(id)) {
            show_orders({*order}, true, L"");
            return;
        }
    }
    const auto found = state.system->find_by_passenger_name(text);
    show_orders(found, false, L"未找到匹配订单。");
}

void do_cancel_order() {
    std::wstring id_text;
    if (!ask_string(
            state.main_window,
            L"退票",
            L"订单号：",
            id_text
        )) {
        return;
    }
    int id = 0;
    if (!detail::parse_int(from_wide(id_text), id)) {
        show_error(state.main_window, "订单号无效。");
        return;
    }
    const TicketOrder* found = state.system->find_by_id(id);
    if (found == nullptr) {
        show_error(state.main_window, "未找到订单。");
        return;
    }
    const std::string passenger_name = found->passenger_name;
    std::ostringstream message;
    message << "确认退票？\n订单号：" << found->id
            << "\n乘客：" << found->passenger_name
            << "\n合计：" << money(found->total_price) << " 元";
    if (!confirm(state.main_window, message.str())) {
        return;
    }

    std::string result;
    if (!state.system->remove_order(id, result)) {
        show_error(state.main_window, result);
        return;
    }
    show_info(state.main_window, result);
    update_status();
    show_orders(
        state.system->find_by_passenger_name(passenger_name),
        false,
        L"该乘客暂无订单。"
    );
}

void do_delete_order() {
    std::wstring id_text;
    if (!ask_string(
            state.main_window,
            L"删除订单",
            L"订单号：",
            id_text
        )) {
        return;
    }
    int id = 0;
    if (!detail::parse_int(from_wide(id_text), id)) {
        show_error(state.main_window, "订单号无效。");
        return;
    }
    const TicketOrder* found = state.system->find_by_id(id);
    if (found == nullptr) {
        show_error(state.main_window, "未找到订单。");
        return;
    }
    if (!confirm(state.main_window, "确认删除该订单并恢复余票？")) {
        return;
    }

    std::string result;
    if (!state.system->remove_order(id, result)) {
        show_error(state.main_window, result);
        return;
    }
    show_info(state.main_window, result);
    update_status();
    do_all_orders();
}

void do_add_stock() {
    std::wstring seat_text;
    if (!ask_string(
            state.main_window,
            L"补充余票",
            L"座位等级（second/first/business 或 二等座/一等座/商务座）：",
            seat_text
        )) {
        return;
    }
    SeatClass seat = SeatClass::Second;
    if (!parse_seat_class(from_wide(seat_text), seat)) {
        show_error(state.main_window, "座位等级无效。");
        return;
    }

    std::wstring quantity_text;
    if (!ask_string(
            state.main_window,
            L"补充余票",
            L"补充数量：",
            quantity_text
        )) {
        return;
    }
    int quantity = 0;
    if (!detail::parse_int(from_wide(quantity_text), quantity)) {
        show_error(state.main_window, "数量无效。");
        return;
    }

    std::string result;
    if (!state.system->add_stock(seat, quantity, result)) {
        show_error(state.main_window, result);
        return;
    }
    show_info(state.main_window, result);
    update_status();
    do_query_stock();
}

void do_sort_orders() {
    std::string result;
    if (!state.system->sort_by_price(result)) {
        show_error(state.main_window, result);
        return;
    }
    show_info(state.main_window, result);
    do_all_orders();
}

void do_statistics() {
    const SalesStatistics stats = state.system->statistics();
    setup_list_columns({
        {L"项目", 210},
        {L"数值", 210}
    });
    if (stats.order_count == 0) {
        SetWindowTextW(state.status, L"暂无订单，无法统计。");
        return;
    }
    add_row({L"订单数", std::to_wstring(stats.order_count)});
    add_row({L"票数", std::to_wstring(stats.ticket_count)});
    add_row({
        L"总销售额",
        to_wide(money(stats.total_revenue)) + L" 元"
    });
    add_row({
        L"平均票价",
        to_wide(money(stats.average_price)) + L" 元"
    });
    add_row({L"--- 按座位等级 ---", L""});
    for (int i = 0; i < kSeatClassCount; ++i) {
        add_row({
            to_wide(seat_class_name(static_cast<SeatClass>(i))),
            std::to_wstring(stats.seat_counts[static_cast<std::size_t>(i)]) +
                L" 张"
        });
    }
    add_row({L"--- 按乘客类型 ---", L""});
    for (int i = 0; i < kPassengerTypeCount; ++i) {
        add_row({
            to_wide(passenger_type_name(
                static_cast<PassengerType>(i)
            )),
            std::to_wstring(
                stats.passenger_counts[static_cast<std::size_t>(i)]
            ) + L" 张"
        });
    }
    SetWindowTextW(
        state.status,
        L"统计基于当前全部订单，订单数为订单条数，票数为实际购票张数"
    );
}

class TicketDialog : public ModalDialog {
public:
    void setup_create() {
        update_ = false;
        existing_ = {};
    }

    void setup_update(const TicketOrder& order) {
        update_ = true;
        existing_ = order;
    }

    TicketOrder result_order_;
    std::string result_message_;

protected:
    void create_controls() override {
        int y = 12;
        make_static(
            update_ ? L"修改订单" : L"购票",
            15,
            y,
            360,
            20
        );
        y += 30;

        const std::wstring name_value = update_
            ? to_wide(existing_.passenger_name)
            : L"";
        const std::wstring birth_value = update_
            ? to_wide(format_date(existing_.birth_date))
            : L"1990-01-01";
        const std::wstring travel_value = update_
            ? to_wide(format_date(existing_.travel_date))
            : to_wide(format_date(today_date()));

        make_static(L"姓名：", 15, y, 90, 20);
        name_ = make_edit(name_value.c_str(), 110, y - 4, 300, 24, 2101);
        y += 32;

        make_static(L"出生日期（YYYY-MM-DD）：", 15, y, 170, 20);
        birth_ = make_edit(birth_value.c_str(), 190, y - 4, 220, 24, 2102);
        y += 32;

        make_static(L"出行日期（YYYY-MM-DD）：", 15, y, 170, 20);
        travel_ = make_edit(travel_value.c_str(), 190, y - 4, 220, 24, 2103);
        y += 32;

        make_static(L"座位等级：", 15, y, 90, 20);
        seat_ = make_combo(110, y - 4, 300, 200, 2104);
        for (int i = 0; i < kSeatClassCount; ++i) {
            const std::wstring item =
                to_wide(seat_class_name(static_cast<SeatClass>(i)));
            SendMessageW(
                seat_,
                CB_ADDSTRING,
                0,
                reinterpret_cast<LPARAM>(item.c_str())
            );
        }
        SendMessageW(
            seat_,
            CB_SETCURSEL,
            update_ ? static_cast<int>(existing_.seat) : 0,
            0
        );
        y += 32;

        make_static(L"票的类型：", 15, y, 90, 20);
        ticket_ = make_combo(110, y - 4, 300, 200, 2105);
        for (int i = 0; i < kTicketTypeCount; ++i) {
            const std::wstring item =
                to_wide(ticket_type_name(static_cast<TicketType>(i)));
            SendMessageW(
                ticket_,
                CB_ADDSTRING,
                0,
                reinterpret_cast<LPARAM>(item.c_str())
            );
        }
        SendMessageW(
            ticket_,
            CB_SETCURSEL,
            update_ ? static_cast<int>(existing_.ticket) : 0,
            0
        );
        y += 32;

        make_static(L"数量（1-9）：", 15, y, 100, 20);
        qty_ = make_edit(
            update_
                ? std::to_wstring(existing_.quantity).c_str()
                : L"1",
            120,
            y - 4,
            90,
            24,
            2106
        );
        y += 32;

        pref_ = make_check(
            L"优待票（残疾军人/消防救援人员等）",
            15,
            y,
            390,
            24,
            2107
        );
        if (update_ &&
            existing_.passenger == PassengerType::Preferential) {
            SendMessageW(pref_, BM_SETCHECK, BST_CHECKED, 0);
        }
        y += 30;

        make_static(
            L"提示：往返票占 2 个座位；5 张及以上订单总价享 95 折。",
            15,
            y,
            400,
            20
        );
        y += 30;

        make_button(L"确定", 220, y + 8, 80, 28, IDOK);
        make_button(L"取消", 120, y + 8, 80, 28, IDCANCEL);
        SetFocus(name_);
    }

    void on_ok() override {
        const std::string name = get_text(name_);
        if (detail::trim(name).empty()) {
            show_error(handle(), "乘客姓名不能为空。");
            return;
        }

        Date birth_date;
        Date travel_date;
        std::string error;
        if (!parse_date(get_text(birth_), birth_date, error)) {
            show_error(handle(), error);
            return;
        }
        if (!parse_date(get_text(travel_), travel_date, error)) {
            show_error(handle(), error);
            return;
        }

        const int seat_index = static_cast<int>(
            SendMessageW(seat_, CB_GETCURSEL, 0, 0)
        );
        const int ticket_index = static_cast<int>(
            SendMessageW(ticket_, CB_GETCURSEL, 0, 0)
        );
        if (seat_index < 0 || ticket_index < 0) {
            show_error(handle(), "请选择座位等级和票种。");
            return;
        }

        int quantity = 0;
        if (!detail::parse_int(get_text(qty_), quantity) ||
            quantity < 1 || quantity > kMaxQuantity) {
            show_error(handle(), "数量必须是 1~9。");
            return;
        }

        const SeatClass seat = static_cast<SeatClass>(seat_index);
        const TicketType ticket = static_cast<TicketType>(ticket_index);
        const SpecialRequest special =
            SendMessageW(pref_, BM_GETCHECK, 0, 0) == BST_CHECKED
                ? SpecialRequest::Preferential
                : SpecialRequest::None;

        TicketSelection selection;
        if (!select_ticket(
                birth_date,
                travel_date,
                seat,
                ticket,
                special,
                quantity,
                selection,
                error,
                state.system->holidays()
            )) {
            show_error(handle(), error);
            return;
        }

        std::ostringstream preview;
        preview << "请确认购票信息：\n"
                << "乘客：" << detail::trim(name) << "（出行时 "
                << calculate_age(birth_date, travel_date) << " 岁）\n"
                << "乘客类型：" << passenger_type_name(selection.passenger)
                << "\n座位等级：" << seat_class_name(seat)
                << "\n出行日期：" << format_date(travel_date)
                << "\n日期类型：" << day_type_name(selection.day)
                << "\n票种：" << ticket_type_name(ticket)
                << " × " << quantity << " 张\n"
                << "单程折后价：" << money(selection.single_price)
                << " 元\n"
                << "单张价格：" << money(selection.unit_price) << " 元\n";
        if (selection.group_discount) {
            preview << "团体折扣：总价 × " << kGroupPercent << "%\n";
        }
        preview << "应付金额：" << money(selection.total_price)
                << " 元\n占用座位：" << selection.seats_required << " 个";
        if (!confirm(handle(), preview.str())) {
            return;
        }

        int created_id = 0;
        std::string message;
        const bool success = update_
            ? state.system->update_order(
                  existing_.id,
                  name,
                  birth_date,
                  travel_date,
                  seat,
                  ticket,
                  special,
                  quantity,
                  message
              )
            : state.system->create_order(
                  name,
                  birth_date,
                  travel_date,
                  seat,
                  ticket,
                  special,
                  quantity,
                  created_id,
                  message
              );
        if (!success) {
            show_error(handle(), message);
            return;
        }

        result_message_ = message;
        const int result_id = update_ ? existing_.id : created_id;
        if (const TicketOrder* order = state.system->find_by_id(result_id)) {
            result_order_ = *order;
        }
        end_dialog(true);
    }

    void on_cancel() override {
        end_dialog(false);
    }

private:
    bool update_ = false;
    TicketOrder existing_;
    HWND name_ = nullptr;
    HWND birth_ = nullptr;
    HWND travel_ = nullptr;
    HWND seat_ = nullptr;
    HWND ticket_ = nullptr;
    HWND qty_ = nullptr;
    HWND pref_ = nullptr;
};

void do_buy_ticket(bool admin_mode) {
    TicketDialog dialog;
    dialog.setup_create();
    if (!dialog.DoModal(
            state.main_window,
            admin_mode ? L"管理端-代客下单" : L"购票",
            470,
            400
        )) {
        return;
    }
    show_info(state.main_window, dialog.result_message_);
    update_status();
    if (admin_mode) {
        do_all_orders();
    } else {
        show_orders(
            {dialog.result_order_},
            false,
            L"暂无订单。"
        );
    }
}

void do_update_order() {
    std::wstring id_text;
    if (!ask_string(
            state.main_window,
            L"修改订单",
            L"订单号：",
            id_text
        )) {
        return;
    }
    int id = 0;
    if (!detail::parse_int(from_wide(id_text), id)) {
        show_error(state.main_window, "订单号无效。");
        return;
    }
    const TicketOrder* found = state.system->find_by_id(id);
    if (found == nullptr) {
        show_error(state.main_window, "未找到订单。");
        return;
    }

    TicketDialog dialog;
    dialog.setup_update(*found);
    if (!dialog.DoModal(
            state.main_window,
            L"修改订单",
            470,
            400
        )) {
        return;
    }
    show_info(state.main_window, dialog.result_message_);
    update_status();
    do_all_orders();
}

constexpr int kHolidayListId = 2201;
constexpr int kHolidayEditId = 2202;
constexpr int kHolidayAddId = 2203;
constexpr int kHolidayDeleteId = 2204;

class HolidayDialog : public ModalDialog {
protected:
    void create_controls() override {
        make_static(L"自定义高峰日列表：", 15, 10, 200, 20);
        list_ = CreateWindowExW(
            WS_EX_CLIENTEDGE,
            WC_LISTVIEWW,
            L"",
            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL |
                LVS_SHOWSELALWAYS,
            15,
            35,
            380,
            240,
            handle(),
            reinterpret_cast<HMENU>(
                static_cast<INT_PTR>(kHolidayListId)
            ),
            GetModuleHandleW(nullptr),
            nullptr
        );
        ListView_SetExtendedListViewStyle(
            list_,
            LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES
        );
        LVCOLUMNW column{};
        column.mask = LVCF_TEXT | LVCF_WIDTH;
        column.cx = 330;
        column.pszText = const_cast<wchar_t*>(L"日期");
        ListView_InsertColumn(list_, 0, &column);

        make_static(
            L"日期（YYYY-MM-DD 或 YYYYMMDD）：",
            15,
            290,
            230,
            20
        );
        edit_ = make_edit(L"", 245, 286, 150, 24, kHolidayEditId);
        make_button(L"添加", 15, 325, 80, 28, kHolidayAddId);
        make_button(L"删除选中", 105, 325, 100, 28, kHolidayDeleteId);
        make_button(L"关闭", 310, 325, 85, 28, IDCANCEL);
        refresh_list();
    }

    LRESULT on_extra(UINT message, WPARAM w_param, LPARAM) override {
        if (message != WM_COMMAND) {
            return 0;
        }
        const int id = LOWORD(w_param);
        if (id == kHolidayAddId) {
            Date date;
            std::string error;
            if (!parse_date(get_text(edit_), date, error)) {
                show_error(handle(), error);
                return 0;
            }
            std::string result;
            if (!state.system->add_holiday(date, result)) {
                show_error(handle(), result);
            } else {
                show_info(handle(), result);
                SetWindowTextW(edit_, L"");
                refresh_list();
                update_status();
            }
            return 0;
        }
        if (id == kHolidayDeleteId) {
            const int selected = ListView_GetNextItem(
                list_,
                -1,
                LVNI_SELECTED
            );
            if (selected < 0) {
                show_error(handle(), "请先在列表中选择一项。");
                return 0;
            }

            wchar_t buffer[64]{};
            ListView_GetItemText(list_, selected, 0, buffer, 64);
            Date date;
            std::string error;
            if (!parse_date(from_wide(buffer), date, error)) {
                show_error(handle(), "所选日期无法解析：" + error);
                return 0;
            }

            std::string result;
            if (!state.system->remove_holiday(date, result)) {
                show_error(handle(), result);
            } else {
                show_info(handle(), result);
                refresh_list();
                update_status();
            }
            return 0;
        }
        return 0;
    }

private:
    void refresh_list() {
        ListView_DeleteAllItems(list_);
        for (const Date& date : state.system->holidays()) {
            const std::wstring text = to_wide(format_date(date));
            LVITEMW item{};
            item.mask = LVIF_TEXT;
            item.iItem = ListView_GetItemCount(list_);
            item.pszText = const_cast<wchar_t*>(text.c_str());
            ListView_InsertItem(list_, &item);
        }
    }

    HWND list_ = nullptr;
    HWND edit_ = nullptr;
};

void do_holiday_manage() {
    HolidayDialog dialog;
    dialog.DoModal(state.main_window, L"高峰日管理", 430, 405);
    update_status();
    if (state.mode == 1) {
        do_query_stock();
    } else {
        do_all_orders();
    }
}

void switch_mode(int mode) {
    state.mode = mode;
    show_user_buttons(mode == 1);
    show_admin_buttons(mode == 2);
    if (mode == 1) {
        do_query_stock();
    } else {
        do_all_orders();
    }
    update_status();
}

constexpr int kUserModeButton = 1001;
constexpr int kAdminModeButton = 1002;
constexpr int kFareButton = 1101;
constexpr int kStockButton = 1102;
constexpr int kBuyButton = 1103;
constexpr int kMyOrdersButton = 1104;
constexpr int kCancelButton = 1105;
constexpr int kAllOrdersButton = 1201;
constexpr int kQueryOrderButton = 1202;
constexpr int kAdminBuyButton = 1203;
constexpr int kUpdateButton = 1204;
constexpr int kDeleteButton = 1205;
constexpr int kAddStockButton = 1206;
constexpr int kSortButton = 1207;
constexpr int kStatisticsButton = 1208;
constexpr int kHolidayButton = 1209;
constexpr int kListControl = 1301;

LRESULT CALLBACK main_window_proc(
    HWND window,
    UINT message,
    WPARAM w_param,
    LPARAM l_param
) {
    switch (message) {
        case WM_CREATE: {
            state.main_window = window;
            state.font = CreateFontW(
                -14,
                0,
                0,
                0,
                FW_NORMAL,
                FALSE,
                FALSE,
                FALSE,
                DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE,
                L"Microsoft YaHei UI"
            );

            state.user_mode_button = CreateWindowExW(
                0,
                L"BUTTON",
                L"旅客端",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                10,
                10,
                120,
                32,
                window,
                reinterpret_cast<HMENU>(
                    static_cast<INT_PTR>(kUserModeButton)
                ),
                GetModuleHandleW(nullptr),
                nullptr
            );
            state.admin_mode_button = CreateWindowExW(
                0,
                L"BUTTON",
                L"管理端",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                140,
                10,
                120,
                32,
                window,
                reinterpret_cast<HMENU>(
                    static_cast<INT_PTR>(kAdminModeButton)
                ),
                GetModuleHandleW(nullptr),
                nullptr
            );
            SendMessageW(
                state.user_mode_button,
                WM_SETFONT,
                reinterpret_cast<WPARAM>(state.font),
                TRUE
            );
            SendMessageW(
                state.admin_mode_button,
                WM_SETFONT,
                reinterpret_cast<WPARAM>(state.font),
                TRUE
            );

            state.status = CreateWindowExW(
                0,
                L"STATIC",
                L"",
                WS_CHILD | WS_VISIBLE,
                280,
                16,
                730,
                22,
                window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(-1)),
                GetModuleHandleW(nullptr),
                nullptr
            );
            SendMessageW(
                state.status,
                WM_SETFONT,
                reinterpret_cast<WPARAM>(state.font),
                TRUE
            );

            state.list = CreateWindowExW(
                WS_EX_CLIENTEDGE,
                WC_LISTVIEWW,
                L"",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL |
                    LVS_SHOWSELALWAYS,
                220,
                50,
                800,
                600,
                window,
                reinterpret_cast<HMENU>(
                    static_cast<INT_PTR>(kListControl)
                ),
                GetModuleHandleW(nullptr),
                nullptr
            );
            ListView_SetExtendedListViewStyle(
                state.list,
                LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES
            );
            SendMessageW(
                state.list,
                WM_SETFONT,
                reinterpret_cast<WPARAM>(state.font),
                TRUE
            );

            auto make_button = [&](const wchar_t* text, int y, int id) {
                HWND button = CreateWindowExW(
                    0,
                    L"BUTTON",
                    text,
                    WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
                    10,
                    y,
                    195,
                    32,
                    window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                    GetModuleHandleW(nullptr),
                    nullptr
                );
                SendMessageW(
                    button,
                    WM_SETFONT,
                    reinterpret_cast<WPARAM>(state.font),
                    TRUE
                );
                return button;
            };

            state.user_buttons.push_back(
                make_button(L"查询票价", 50, kFareButton)
            );
            state.user_buttons.push_back(
                make_button(L"余票与高峰日", 90, kStockButton)
            );
            state.user_buttons.push_back(
                make_button(L"购票", 130, kBuyButton)
            );
            state.user_buttons.push_back(
                make_button(L"查询我的订单", 170, kMyOrdersButton)
            );
            state.user_buttons.push_back(
                make_button(L"退票", 210, kCancelButton)
            );

            state.admin_buttons.push_back(
                make_button(L"查询票价", 50, kFareButton)
            );
            state.admin_buttons.push_back(
                make_button(L"查看全部订单", 90, kAllOrdersButton)
            );
            state.admin_buttons.push_back(
                make_button(L"查询订单", 130, kQueryOrderButton)
            );
            state.admin_buttons.push_back(
                make_button(L"代客下单", 170, kAdminBuyButton)
            );
            state.admin_buttons.push_back(
                make_button(L"修改订单", 210, kUpdateButton)
            );
            state.admin_buttons.push_back(
                make_button(L"删除订单", 250, kDeleteButton)
            );
            state.admin_buttons.push_back(
                make_button(L"补充余票", 290, kAddStockButton)
            );
            state.admin_buttons.push_back(
                make_button(L"按总价排序", 330, kSortButton)
            );
            state.admin_buttons.push_back(
                make_button(L"统计", 370, kStatisticsButton)
            );
            state.admin_buttons.push_back(
                make_button(L"高峰日管理", 410, kHolidayButton)
            );

            show_user_buttons(false);
            show_admin_buttons(false);
            switch_mode(1);
            update_status();
            break;
        }
        case WM_SIZE: {
            const int width = LOWORD(l_param);
            const int height = HIWORD(l_param);
            if (state.list != nullptr) {
                MoveWindow(
                    state.list,
                    220,
                    50,
                    std::max(120, width - 230),
                    std::max(120, height - 60),
                    TRUE
                );
            }
            if (state.status != nullptr) {
                MoveWindow(
                    state.status,
                    280,
                    16,
                    std::max(120, width - 290),
                    22,
                    TRUE
                );
            }
            break;
        }
        case WM_COMMAND: {
            const int id = LOWORD(w_param);
            switch (id) {
                case kUserModeButton:
                    switch_mode(1);
                    break;
                case kAdminModeButton:
                    switch_mode(2);
                    break;
                case kFareButton:
                    do_query_fare();
                    break;
                case kStockButton:
                    do_query_stock();
                    break;
                case kBuyButton:
                    do_buy_ticket(false);
                    break;
                case kMyOrdersButton:
                    do_my_orders();
                    break;
                case kCancelButton:
                    do_cancel_order();
                    break;
                case kAllOrdersButton:
                    do_all_orders();
                    break;
                case kQueryOrderButton:
                    do_query_order();
                    break;
                case kAdminBuyButton:
                    do_buy_ticket(true);
                    break;
                case kUpdateButton:
                    do_update_order();
                    break;
                case kDeleteButton:
                    do_delete_order();
                    break;
                case kAddStockButton:
                    do_add_stock();
                    break;
                case kSortButton:
                    do_sort_orders();
                    break;
                case kStatisticsButton:
                    do_statistics();
                    break;
                case kHolidayButton:
                    do_holiday_manage();
                    break;
                default:
                    break;
            }
            update_status();
            break;
        }
        case WM_DESTROY:
            if (state.font != nullptr) {
                DeleteObject(state.font);
                state.font = nullptr;
            }
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProcW(window, message, w_param, l_param);
    }
    return 0;
}

}  // namespace win_ui

int WINAPI WinMain(
    HINSTANCE instance,
    HINSTANCE,
    LPSTR,
    int show_command
) {
    INITCOMMONCONTROLSEX common_controls{
        sizeof(INITCOMMONCONTROLSEX),
        ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES
    };
    InitCommonControlsEx(&common_controls);

    wchar_t module_path[MAX_PATH]{};
    if (GetModuleFileNameW(nullptr, module_path, MAX_PATH) > 0) {
        std::error_code error;
        std::filesystem::current_path(
            std::filesystem::path(module_path).parent_path(),
            error
        );
    }

    std::error_code error;
    std::filesystem::create_directories("data", error);

    rail::RailTicketSystem system(
        "data/stock.csv",
        "data/orders.csv",
        "data/holidays.csv"
    );
    win_ui::state.system = &system;

    std::string message;
    if (!system.load_data(message)) {
        const std::string prompt =
            "数据加载失败：" + message +
            "\n是否初始化默认数据（余票各 100、订单清空）？";
        if (MessageBoxW(
                nullptr,
                win_ui::to_wide(prompt).c_str(),
                L"高铁票务系统",
                MB_YESNO | MB_ICONQUESTION
            ) != IDYES) {
            return 0;
        }
        if (!system.initialize_default_data(message)) {
            MessageBoxW(
                nullptr,
                win_ui::to_wide(message).c_str(),
                L"初始化失败",
                MB_OK | MB_ICONERROR
            );
            return 1;
        }
    }

    WNDCLASSW window_class{};
    window_class.lpfnWndProc = win_ui::main_window_proc;
    window_class.hInstance = instance;
    window_class.lpszClassName = L"RailTicketMainWindow";
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.hbrBackground =
        reinterpret_cast<HBRUSH>(
            static_cast<INT_PTR>(COLOR_BTNFACE) + 1
        );
    RegisterClassW(&window_class);

    HWND window = CreateWindowExW(
        0,
        L"RailTicketMainWindow",
        L"高铁票务系统",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1040,
        700,
        nullptr,
        nullptr,
        instance,
        nullptr
    );
    if (window == nullptr) {
        return 1;
    }

    ShowWindow(window, show_command);
    UpdateWindow(window);

    MSG message_loop{};
    while (GetMessageW(&message_loop, nullptr, 0, 0) > 0) {
        TranslateMessage(&message_loop);
        DispatchMessageW(&message_loop);
    }
    return static_cast<int>(message_loop.wParam);
}

#else

namespace terminal_ui {

using namespace rail;

void print_title(const std::string& title) {
    std::cout << "\n========================================\n"
              << "        " << title << '\n'
              << "========================================\n";
}

bool read_line(const std::string& prompt, std::string& value) {
    std::cout << prompt << std::flush;
    std::string input;
    if (!std::getline(std::cin, input)) {
        return false;
    }
    value = detail::trim(input);
    return true;
}

bool read_int(
    const std::string& prompt,
    int minimum,
    int maximum,
    int& value
) {
    while (true) {
        std::string text;
        if (!read_line(prompt, text)) {
            return false;
        }
        int parsed = 0;
        if (detail::parse_int(text, parsed) &&
            parsed >= minimum && parsed <= maximum) {
            value = parsed;
            return true;
        }
        std::cout << "输入无效，请输入 " << minimum << " 到 " << maximum
                  << " 之间的整数。\n";
    }
}

bool read_yes_no(const std::string& prompt, bool& accepted) {
    while (true) {
        std::string text;
        if (!read_line(prompt + "（y/n）：", text)) {
            return false;
        }
        if (text == "y" || text == "Y" || text == "yes" ||
            text == "YES") {
            accepted = true;
            return true;
        }
        if (text == "n" || text == "N" || text == "no" ||
            text == "NO") {
            accepted = false;
            return true;
        }
        std::cout << "请输入 y 或 n。\n";
    }
}

bool read_required_text(const std::string& label, std::string& value) {
    while (true) {
        if (!read_line(label + "：", value)) {
            return false;
        }
        if (!value.empty()) {
            return true;
        }
        std::cout << "该项不能为空，请重新输入。\n";
    }
}

bool read_date(
    const std::string& label,
    Date& date,
    bool allow_empty = false
) {
    while (true) {
        std::string text;
        if (!read_line(label + "（YYYY-MM-DD）：", text)) {
            return false;
        }
        if (text.empty() && allow_empty) {
            return true;
        }
        std::string error;
        if (parse_date(text, date, error)) {
            return true;
        }
        std::cout << error << '\n';
    }
}

SeatClass seat_from_choice(int choice) {
    return static_cast<SeatClass>(choice - 1);
}

TicketType ticket_from_choice(int choice) {
    return static_cast<TicketType>(choice - 1);
}

void print_stock(const RailTicketSystem& system) {
    std::cout << "\n当前余票：\n";
    for (int i = 0; i < kSeatClassCount; ++i) {
        const auto seat = static_cast<SeatClass>(i);
        std::cout << "  " << i + 1 << ". " << seat_class_name(seat)
                  << "：" << system.inventory().count(seat) << " 张\n";
    }
    std::cout << "当前订单 " << system.orders().size()
              << " 条，自定义高峰日 " << system.holiday_count() << " 个。\n";
}

void print_holidays(const RailTicketSystem& system) {
    if (system.holidays().empty()) {
        std::cout << "  暂无自定义高峰日。\n";
        return;
    }
    for (const Date& date : system.holidays()) {
        std::cout << "  " << format_date(date) << "（"
                  << day_type_name(DayType::SpecialPeak) << "）\n";
    }
}

void print_order_header() {
    std::cout << "订单号 | 乘客 | 出生日期 | 出行日期 | 座位 | 乘客类型 | "
                 "票种 | 数量 | 座位数 | 日期类型 | 单价 | 合计\n";
    std::cout << std::string(120, '-') << '\n';
}

void print_order(const TicketOrder& order) {
    std::cout << order.id << " | " << order.passenger_name << " | "
              << format_date(order.birth_date) << " | "
              << format_date(order.travel_date) << " | "
              << seat_class_name(order.seat) << " | "
              << passenger_type_name(order.passenger) << " | "
              << ticket_type_name(order.ticket) << " | "
              << order.quantity << " | " << order.seats_used << " | "
              << day_type_name(order.day_type) << " | "
              << format_money(order.unit_price) << " | "
              << format_money(order.total_price) << '\n';
}

void print_orders(
    const std::vector<TicketOrder>& orders,
    const std::string& empty_message
) {
    if (orders.empty()) {
        std::cout << empty_message << '\n';
        return;
    }
    print_order_header();
    for (const TicketOrder& order : orders) {
        print_order(order);
    }
}

void query_fare() {
    print_title("查询票价（单程）");
    std::cout << "1. 二等座\n"
              << "2. 一等座\n"
              << "3. 商务座\n"
              << "0. 全部座位等级\n";
    int choice = 0;
    if (!read_int("请选择座位等级：", 0, 3, choice)) {
        return;
    }

    std::cout << "\n日期类型 | 座位 | 儿童票 | 学生票 | 成人票 | 老年票 | "
                 "优待票\n";
    std::cout << std::string(86, '-') << '\n';
    for (int d = 0; d < kDayTypeCount; ++d) {
        const auto day = static_cast<DayType>(d);
        const int first_seat = choice == 0 ? 0 : choice - 1;
        const int last_seat = choice == 0 ? kSeatClassCount - 1 : choice - 1;
        for (int s = first_seat; s <= last_seat; ++s) {
            const auto seat = static_cast<SeatClass>(s);
            std::cout << day_type_name(day) << " | "
                      << seat_class_name(seat);
            for (int p = 0; p < kPassengerTypeCount; ++p) {
                const auto passenger = static_cast<PassengerType>(p);
                std::cout << " | "
                          << format_money(
                                 ticket_price(
                                     seat,
                                     day,
                                     passenger,
                                     TicketType::OneWay
                                 )
                             );
            }
            std::cout << " 元\n";
        }
    }
    std::cout << "说明：节假日为自定义高峰日及 5 月 1-5 日、"
                 "10 月 1-7 日；周末及 7-8 月为周末/暑运价。\n";
}

bool preview_selection(
    const TicketSelection& selection,
    int age
) {
    std::cout << "\n---------- 购票试算 ----------\n"
              << "乘客年龄：" << age << " 岁\n"
              << "乘客类型：" << passenger_type_name(selection.passenger)
              << '\n'
              << "座位等级：" << seat_class_name(selection.seat) << '\n'
              << "日期类型：" << day_type_name(selection.day) << '\n'
              << "票种：" << ticket_type_name(selection.ticket) << '\n'
              << "数量：" << selection.quantity << " 张\n"
              << "基础票价：" << format_money(selection.base_price) << " 元\n"
              << "日期调整后票价：" << format_money(selection.day_price)
              << " 元\n"
              << "单程折后价：" << format_money(selection.single_price)
              << " 元\n"
              << "单张价格：" << format_money(selection.unit_price)
              << " 元\n";
    if (selection.group_discount) {
        std::cout << "团体折扣：5 张及以上，总价 × " << kGroupPercent
                  << "%\n";
    }
    std::cout << "应付金额：" << format_money(selection.total_price)
              << " 元\n"
              << "占用座位：" << selection.seats_required << " 个\n"
              << "------------------------------\n";

    bool accepted = false;
    return read_yes_no("确认下单吗？", accepted) && accepted;
}

bool buy_ticket(RailTicketSystem& system, bool admin_mode) {
    std::string name;
    if (!read_required_text("乘客姓名", name)) {
        return false;
    }
    Date birth_date;
    Date travel_date = today_date();
    if (!read_date("出生日期", birth_date)) {
        return false;
    }
    if (!read_date("出行日期", travel_date)) {
        return false;
    }

    print_stock(system);
    int seat_choice = 0;
    if (!read_int("座位等级（1-3）：", 1, 3, seat_choice)) {
        return false;
    }
    int ticket_choice = 0;
    if (!read_int("票种（1=单程票，2=往返票）：", 1, 2, ticket_choice)) {
        return false;
    }
    int quantity = 0;
    if (!read_int("数量（1-9）：", 1, kMaxQuantity, quantity)) {
        return false;
    }
    bool preferential = false;
    if (!read_yes_no("是否优待票（残疾军人/消防救援人员等）？",
                     preferential)) {
        return false;
    }

    const auto seat = seat_from_choice(seat_choice);
    const auto ticket = ticket_from_choice(ticket_choice);
    const auto special = preferential
        ? SpecialRequest::Preferential
        : SpecialRequest::None;

    TicketSelection selection;
    std::string error;
    if (!select_ticket(
            birth_date,
            travel_date,
            seat,
            ticket,
            special,
            quantity,
            selection,
            error,
            system.holidays()
        )) {
        std::cout << "计算失败：" << error << '\n';
        return true;
    }
    if (!preview_selection(
            selection,
            calculate_age(birth_date, travel_date)
        )) {
        std::cout << "已取消下单。\n";
        return true;
    }

    int created_id = 0;
    std::string message;
    if (!system.create_order(
            name,
            birth_date,
            travel_date,
            seat,
            ticket,
            special,
            quantity,
            created_id,
            message
        )) {
        std::cout << message << '\n';
        return true;
    }
    std::cout << message << '\n';

    const TicketOrder* created = system.find_by_id(created_id);
    if (created != nullptr) {
        if (admin_mode) {
            print_orders({*created}, "");
        } else {
            std::cout << "本次订单摘要：\n";
            print_orders({*created}, "");
        }
    }
    return true;
}

bool query_my_orders(const RailTicketSystem& system) {
    std::string name;
    if (!read_required_text("乘客姓名（可包含部分）", name)) {
        return false;
    }
    print_orders(
        system.find_by_passenger_name(name),
        "未找到匹配订单。"
    );
    return true;
}

bool query_all_orders(const RailTicketSystem& system) {
    print_orders(system.orders(), "暂无订单。");
    return true;
}

bool query_order(const RailTicketSystem& system) {
    std::string keyword;
    if (!read_required_text("订单号或乘客姓名", keyword)) {
        return false;
    }
    int id = 0;
    if (detail::parse_int(keyword, id)) {
        const TicketOrder* found = system.find_by_id(id);
        if (found != nullptr) {
            print_orders({*found}, "");
            return true;
        }
    }
    print_orders(
        system.find_by_passenger_name(keyword),
        "未找到匹配订单。"
    );
    return true;
}

bool refund_order(RailTicketSystem& system) {
    std::string id_text;
    if (!read_required_text("订单号", id_text)) {
        return false;
    }
    int id = 0;
    if (!detail::parse_int(id_text, id)) {
        std::cout << "订单号无效。\n";
        return true;
    }
    const TicketOrder* found = system.find_by_id(id);
    if (found == nullptr) {
        std::cout << "未找到订单号 " << id << "。\n";
        return true;
    }
    print_order_header();
    print_order(*found);
    bool accepted = false;
    if (!read_yes_no("确认退票并恢复余票吗？", accepted)) {
        return false;
    }
    if (!accepted) {
        std::cout << "已取消退票。\n";
        return true;
    }
    std::string message;
    system.remove_order(id, message);
    std::cout << message << '\n';
    return true;
}

bool update_order(RailTicketSystem& system) {
    std::string id_text;
    if (!read_required_text("要修改的订单号", id_text)) {
        return false;
    }
    int id = 0;
    if (!detail::parse_int(id_text, id)) {
        std::cout << "订单号无效。\n";
        return true;
    }
    const TicketOrder* found = system.find_by_id(id);
    if (found == nullptr) {
        std::cout << "未找到订单号 " << id << "。\n";
        return true;
    }
    const TicketOrder original = *found;
    std::cout << "当前订单：\n";
    print_order_header();
    print_order(original);
    std::cout << "直接回车表示保留原值。\n";

    std::string name;
    if (!read_line("乘客姓名 [" + original.passenger_name + "]：", name)) {
        return false;
    }
    if (name.empty()) name = original.passenger_name;

    Date birth_date = original.birth_date;
    if (!read_date("出生日期（回车保留）", birth_date, true)) {
        return false;
    }
    Date travel_date = original.travel_date;
    if (!read_date("出行日期（回车保留）", travel_date, true)) {
        return false;
    }

    int seat_choice = 0;
    if (!read_int("座位等级（0=保留，1=二等座，2=一等座，3=商务座）：",
                  0, 3, seat_choice)) {
        return false;
    }
    const SeatClass seat = seat_choice == 0
        ? original.seat
        : static_cast<SeatClass>(seat_choice - 1);

    int ticket_choice = 0;
    if (!read_int("票种（0=保留，1=单程票，2=往返票）：",
                  0, 2, ticket_choice)) {
        return false;
    }
    const TicketType ticket = ticket_choice == 0
        ? original.ticket
        : static_cast<TicketType>(ticket_choice - 1);

    int quantity = original.quantity;
    if (!read_int("数量（0=保留，1-9）：", 0, kMaxQuantity, quantity)) {
        return false;
    }
    if (quantity == 0) quantity = original.quantity;

    int pref_choice = 0;
    if (!read_int(
            "优待票（0=保留，1=是，2=否）：", 0, 2, pref_choice)) {
        return false;
    }
    SpecialRequest special =
        original.passenger == PassengerType::Preferential
            ? SpecialRequest::Preferential
            : SpecialRequest::None;
    if (pref_choice == 1) special = SpecialRequest::Preferential;
    if (pref_choice == 2) special = SpecialRequest::None;

    std::string message;
    system.update_order(
        id,
        name,
        birth_date,
        travel_date,
        seat,
        ticket,
        special,
        quantity,
        message
    );
    std::cout << message << '\n';
    return true;
}

bool add_stock(RailTicketSystem& system) {
    print_stock(system);
    int seat_choice = 0;
    if (!read_int("座位等级（1-3）：", 1, 3, seat_choice)) {
        return false;
    }
    int quantity = 0;
    if (!read_int("补充数量：", 1, kMaxInventory, quantity)) {
        return false;
    }
    std::string message;
    system.add_stock(seat_from_choice(seat_choice), quantity, message);
    std::cout << message << '\n';
    return true;
}

bool sort_orders(RailTicketSystem& system) {
    std::string message;
    system.sort_by_price(message);
    std::cout << message << '\n';
    print_orders(system.orders(), "");
    return true;
}

bool show_statistics(const RailTicketSystem& system) {
    const SalesStatistics stats = system.statistics();
    if (stats.order_count == 0) {
        std::cout << "暂无订单，无法统计。\n";
        return true;
    }

    std::cout << "\n订单数：" << stats.order_count << '\n'
              << "票数：" << stats.ticket_count << '\n'
              << "总销售额：" << format_money(stats.total_revenue) << " 元\n"
              << "平均票价：" << format_money(stats.average_price) << " 元\n";
    std::cout << "\n按座位等级：\n";
    for (int i = 0; i < kSeatClassCount; ++i) {
        std::cout << "  "
                  << seat_class_name(static_cast<SeatClass>(i)) << "："
                  << stats.seat_counts[static_cast<std::size_t>(i)]
                  << " 张\n";
    }
    std::cout << "按乘客类型：\n";
    for (int i = 0; i < kPassengerTypeCount; ++i) {
        std::cout << "  "
                  << passenger_type_name(static_cast<PassengerType>(i))
                  << "："
                  << stats.passenger_counts[static_cast<std::size_t>(i)]
                  << " 张\n";
    }
    return true;
}

bool holiday_menu(RailTicketSystem& system) {
    while (true) {
        print_title("自定义高峰日管理");
        std::cout << "高峰日按春运/法定节假日价（基础价上浮 25%）计算。\n";
        print_holidays(system);
        std::cout << "\n1. 添加高峰日\n"
                  << "2. 删除高峰日\n"
                  << "0. 返回\n";
        int choice = 0;
        if (!read_int("请选择：", 0, 2, choice)) {
            return false;
        }
        if (choice == 0) {
            return true;
        }
        Date date;
        if (!read_date(
                choice == 1 ? "要添加的日期" : "要删除的日期",
                date
            )) {
            return false;
        }
        std::string message;
        if (choice == 1) {
            system.add_holiday(date, message);
        } else {
            system.remove_holiday(date, message);
        }
        std::cout << message << '\n';
    }
}

bool user_menu(RailTicketSystem& system) {
    while (true) {
        print_title("旅客端");
        print_stock(system);
        std::cout << "\n1. 查询票价\n"
                  << "2. 余票与高峰日\n"
                  << "3. 购票\n"
                  << "4. 查询我的订单\n"
                  << "5. 退票\n"
                  << "0. 返回主菜单\n";
        int choice = 0;
        if (!read_int("请选择：", 0, 5, choice)) {
            return false;
        }
        switch (choice) {
            case 0:
                return true;
            case 1:
                query_fare();
                break;
            case 2:
                print_stock(system);
                std::cout << "自定义高峰日：\n";
                print_holidays(system);
                break;
            case 3:
                if (!buy_ticket(system, false)) return false;
                break;
            case 4:
                if (!query_my_orders(system)) return false;
                break;
            case 5:
                if (!refund_order(system)) return false;
                break;
        }
    }
}

bool admin_menu(RailTicketSystem& system) {
    while (true) {
        print_title("管理端");
        print_stock(system);
        std::cout << "\n1. 查询票价\n"
                  << "2. 查看全部订单\n"
                  << "3. 查询订单\n"
                  << "4. 代客下单\n"
                  << "5. 修改订单\n"
                  << "6. 删除订单\n"
                  << "7. 补充余票\n"
                  << "8. 按总价排序\n"
                  << "9. 统计\n"
                  << "10. 高峰日管理\n"
                  << "0. 返回主菜单\n";
        int choice = 0;
        if (!read_int("请选择：", 0, 10, choice)) {
            return false;
        }
        bool continue_reading = true;
        switch (choice) {
            case 0:
                return true;
            case 1:
                query_fare();
                break;
            case 2:
                query_all_orders(system);
                break;
            case 3:
                continue_reading = query_order(system);
                break;
            case 4:
                continue_reading = buy_ticket(system, true);
                break;
            case 5:
                continue_reading = update_order(system);
                break;
            case 6:
                continue_reading = refund_order(system);
                break;
            case 7:
                continue_reading = add_stock(system);
                break;
            case 8:
                continue_reading = sort_orders(system);
                break;
            case 9:
                continue_reading = show_statistics(system);
                break;
            case 10:
                continue_reading = holiday_menu(system);
                break;
        }
        if (!continue_reading) {
            return false;
        }
    }
}

std::string default_data_directory(const char* executable) {
    std::error_code error;
    const std::filesystem::path executable_path =
        std::filesystem::absolute(executable, error);
    std::filesystem::path candidate;
    if (!error && !executable_path.empty()) {
        candidate = executable_path.parent_path() / "data";
    } else {
        candidate = std::filesystem::current_path(error) / "data";
    }

    if (!std::filesystem::exists(candidate, error) &&
        std::filesystem::exists(
            std::filesystem::current_path(error) / "data",
            error
        )) {
        candidate = std::filesystem::current_path(error) / "data";
    }
    return candidate.lexically_normal().string();
}

}  // namespace terminal_ui

int main(int argc, char* argv[]) {
    using namespace rail;

    bool check_mode = false;
    std::string data_directory;
    if (argc >= 2 && std::string(argv[1]) == "--check") {
        check_mode = true;
        if (argc >= 3) {
            data_directory = argv[2];
        }
    } else if (argc >= 2) {
        data_directory = argv[1];
    }
    if (data_directory.empty()) {
        data_directory = terminal_ui::default_data_directory(
            argc > 0 ? argv[0] : nullptr
        );
    }

    if (!check_mode) {
        std::error_code error;
        std::filesystem::create_directories(data_directory, error);
        if (error) {
            std::cerr << "无法创建数据目录：" << error.message() << '\n';
            return 1;
        }
    }

    RailTicketSystem system(
        (std::filesystem::path(data_directory) / "stock.csv").string(),
        (std::filesystem::path(data_directory) / "orders.csv").string(),
        (std::filesystem::path(data_directory) / "holidays.csv").string()
    );

    std::string message;
    if (!system.load_data(message)) {
        if (check_mode) {
            std::cerr << "数据校验失败：" << message << '\n';
            return 1;
        }
        std::cout << "数据加载失败：" << message << '\n';
        bool initialize = false;
        if (!terminal_ui::read_yes_no(
                "是否初始化默认数据（余票各 100、订单清空）？",
                initialize
            ) ||
            !initialize) {
            return 1;
        }
        if (!system.initialize_default_data(message)) {
            std::cerr << "初始化失败：" << message << '\n';
            return 1;
        }
        std::cout << "已初始化默认数据。\n";
    } else {
        std::cout << message << '\n';
    }

    if (check_mode) {
        std::cout << "校验成功：" << system.orders().size()
                  << " 条订单。\n";
        return 0;
    }

    while (true) {
        terminal_ui::print_title("高铁票务系统");
        terminal_ui::print_stock(system);
        std::cout << "\n1. 旅客端\n"
                  << "2. 管理端\n"
                  << "0. 退出\n";
        int choice = 0;
        if (!terminal_ui::read_int("请选择：", 0, 2, choice)) {
            break;
        }
        if (choice == 0) {
            break;
        }
        if (choice == 1) {
            if (!terminal_ui::user_menu(system)) break;
        } else {
            if (!terminal_ui::admin_menu(system)) break;
        }
    }

    std::cout << "所有改动均已即时保存，感谢使用。\n";
    return 0;
}

#endif  // _WIN32

#endif  // RAIL_TICKET_NO_UI
