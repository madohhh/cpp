// ============================================================
// 高铁票务系统：单文件 C++ 版
// 由 rail.hpp / rail.cpp / rail_system.hpp / rail_system.cpp / menu 合并而成。
// 编译：g++ -std=c++17 -O2 rail_system_all.cpp -o rail_system_all.exe
// ============================================================

// ---------------- rail.hpp ----------------

#include <array>
#include <string>
#include <vector>

namespace rail {

// 高铁票务模型：
//   - 座位等级：二等座、一等座、商务座
//   - 乘客类型：儿童、学生、成人、老年、优待
//   - 票的类型：单程、往返
//   - 日期类型：平日、周末/暑运、春运/法定节假日
// 原游乐园代码里的“婴幼儿票、儿童票、老年票、残障票、二日票”混在一起，
// 这里改为“座位等级 + 乘客类型 + 单程/往返”的组合。
constexpr int kSeatClassCount = 3;
constexpr int kDayTypeCount = 3;
constexpr int kTicketTypeCount = 2;
constexpr int kPassengerTypeCount = 5;

// 一次最多购买 9 张；5 张及以上享受团体折扣
constexpr int kMaxQuantity = 9;
constexpr int kGroupThreshold = 5;
constexpr int kGroupPercent = 95;

struct Date {
    int year = 0;
    int month = 0;
    int day = 0;
};

bool operator==(const Date& left, const Date& right) noexcept;
bool operator<(const Date& left, const Date& right) noexcept;

using HolidayCalendar = std::vector<Date>;

enum class DayType {
    Normal,       // 平日
    Peak,         // 周末/暑运
    SpecialPeak   // 春运/法定节假日
};

enum class SeatClass {
    Second,       // 二等座
    First,        // 一等座
    Business      // 商务座
};

enum class PassengerType {
    Child,        // 儿童票：出行当天未满 12 岁，5 折
    Student,      // 学生票：12~24 岁，8 折
    Adult,        // 成人票：25~59 岁，原价
    Senior,       // 老年票：60 岁及以上，7 折
    Preferential  // 优待票：残疾军人、消防救援人员等，5 折
};

enum class TicketType {
    OneWay,       // 单程票
    RoundTrip     // 往返票（原游乐园代码的 TwoDay 二日票改为往返票）
};

enum class SpecialRequest {
    None,
    Preferential  // 选择优待票
};

struct TicketSelection {
    SeatClass seat = SeatClass::Second;
    PassengerType passenger = PassengerType::Adult;
    DayType day = DayType::Normal;
    TicketType ticket = TicketType::OneWay;
    double unit_price = 0.0;   // 单张最终票价（往返票为单张往返总价）
    double total_price = 0.0;  // 订单应付总额（含团体折扣）
    int quantity = 1;          // 购票数量
    int seats_required = 1;    // 本订单占用座位数
};

constexpr int kMaxInventory = 1000000;

struct Inventory {
    std::array<int, kSeatClassCount> available{};

    int count(SeatClass seat) const;
    bool take(SeatClass seat, int seats);
    void restore(SeatClass seat, int seats);
    bool replenish(SeatClass seat, int seats, std::string& error);
};

// 日期与年龄
bool parse_date(const std::string& text, Date& date, std::string& error);
std::string format_date(const Date& date);
int calculate_age(const Date& birth_date, const Date& visit_date);

// 日期类型：自定义节假日 > 内置节假日 > 周末/暑运 > 平日
DayType classify_day(const Date& visit_date,
                     const HolidayCalendar& custom_holidays);

// 票价：座位等级、日期类型、乘客类型、单程/往返
double ticket_price(SeatClass seat, DayType day, PassengerType passenger,
                    TicketType ticket);

// 往返票价格：单程折后价 × 2 × 0.90
double round_trip_price(double one_way_price);

// 订单总额：单张价格 × 数量；5 张及以上再打 95 折
double order_total_price(double unit_price, int quantity);

// 根据出生日期、出行日期、座位等级、票种、特殊需求、数量生成购票方案
bool select_ticket(const Date& birth_date, const Date& visit_date,
                   SeatClass seat, TicketType ticket, SpecialRequest special,
                   TicketSelection& selection, std::string& error,
                   const HolidayCalendar& custom_holidays,
                   int quantity = 1);

// 名称与 CSV/配置键
const char* seat_class_name(SeatClass seat);
const char* seat_class_key(SeatClass seat);
const char* passenger_type_name(PassengerType passenger);
const char* passenger_type_key(PassengerType passenger);
const char* ticket_type_name(TicketType ticket);
const char* ticket_type_key(TicketType ticket);
const char* day_type_name(DayType day);
const char* day_type_key(DayType day);

bool parse_seat_class(const std::string& text, SeatClass& seat);
bool parse_passenger_type(const std::string& text, PassengerType& passenger);
bool parse_ticket_type(const std::string& text, TicketType& ticket);
bool parse_day_type(const std::string& text, DayType& day);

// 默认余票：三个座位等级各 100 张
Inventory default_inventory();

}  // namespace rail

// ---------------- text_utils.hpp ----------------

#include <cctype>
#include <charconv>
#include <climits>
#include <string>
#include <vector>

// 与原项目 text_utils.hpp 中使用的 internal::trim 保持同名。
// 如果原工程已有 text_utils.hpp，可以直接沿用原来的文件。
namespace internal {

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

inline bool parseInt(const std::string& text, int& value) {
    std::string s = trim(text);
    if (s.empty()) {
        return false;
    }
    bool negative = false;
    std::size_t start = 0;
    if (s[0] == '+' || s[0] == '-') {
        negative = (s[0] == '-');
        start = 1;
    }
    if (start >= s.size()) {
        return false;
    }
    long long parsed = 0;
    const char* first = s.data() + start;
    const char* last = s.data() + s.size();
    auto result = std::from_chars(first, last, parsed);
    if (result.ec != std::errc() || result.ptr != last) {
        return false;
    }
    if (negative) {
        parsed = -parsed;
    }
    if (parsed < static_cast<long long>(INT_MIN) ||
        parsed > static_cast<long long>(INT_MAX)) {
        return false;
    }
    value = static_cast<int>(parsed);
    return true;
}

// 按英文逗号切分一行 CSV；姓名等字段已在录入时禁止英文逗号。
inline std::vector<std::string> split_csv(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    for (char ch : line) {
        if (ch == ',') {
            fields.push_back(field);
            field.clear();
        } else {
            field += ch;
        }
    }
    fields.push_back(field);
    return fields;
}

}  // namespace internal

// ---------------- rail.cpp ----------------

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <exception>
#include <sstream>

namespace rail {
namespace {

// 行：平日、周末/暑运、春运/法定节假日
// 列：二等座、一等座、商务座
// 基础票价：460 / 760 / 1420 元；
// 周末/暑运上浮 10%，春运/法定节假日上浮 25%。
constexpr std::array<std::array<double, kSeatClassCount>, kDayTypeCount>
    kPriceTable{{
        {{460.0, 760.0, 1420.0}},
        {{506.0, 836.0, 1562.0}},
        {{575.0, 950.0, 1775.0}}
    }};

constexpr std::array<const char*, kSeatClassCount> kSeatNames{{
    "二等座", "一等座", "商务座"
}};

constexpr std::array<const char*, kSeatClassCount> kSeatKeys{{
    "second", "first", "business"
}};

constexpr std::array<const char*, kPassengerTypeCount> kPassengerNames{{
    "儿童票", "学生票", "成人票", "老年票", "优待票"
}};

constexpr std::array<const char*, kPassengerTypeCount> kPassengerKeys{{
    "child", "student", "adult", "senior", "preferential"
}};

constexpr std::array<const char*, kTicketTypeCount> kTicketNames{{
    "单程票", "往返票"
}};

constexpr std::array<const char*, kTicketTypeCount> kTicketKeys{{
    "one_way", "round_trip"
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

// 0 = 星期日，6 = 星期六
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

// 金额保留到分，避免 0.8、0.9、0.95 等折扣出现浮点尾差
double round_cents(double value) {
    return std::round(value * 100.0) / 100.0;
}

double passenger_factor(PassengerType passenger) {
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
    std::string digits = internal::trim(text);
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
    try {
        parsed.year = std::stoi(digits.substr(0, 4));
        parsed.month = std::stoi(digits.substr(4, 2));
        parsed.day = std::stoi(digits.substr(6, 2));
    } catch (const std::exception&) {
        error = "日期无效，请检查年月日。";
        return false;
    }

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

DayType classify_day(const Date& visit_date,
                     const HolidayCalendar& custom_holidays) {
    // 自定义节假日：春运、临时法定节假日等，优先级最高
    if (std::find(custom_holidays.begin(), custom_holidays.end(), visit_date) !=
        custom_holidays.end()) {
        return DayType::SpecialPeak;
    }

    // 内置法定节假日
    const bool may_day_holiday =
        visit_date.month == 5 && visit_date.day >= 1 && visit_date.day <= 5;
    const bool national_day_holiday =
        visit_date.month == 10 && visit_date.day >= 1 && visit_date.day <= 7;
    if (may_day_holiday || national_day_holiday) {
        return DayType::SpecialPeak;
    }

    const int weekday = day_of_week(visit_date);
    const bool weekend = weekday == 0 || weekday == 6;
    // 高铁暑运一般覆盖 7、8 月
    const bool summer_peak =
        visit_date.month >= 7 && visit_date.month <= 8;
    return weekend || summer_peak ? DayType::Peak : DayType::Normal;
}

double ticket_price(SeatClass seat, DayType day, PassengerType passenger,
                    TicketType ticket) {
    const double base =
        kPriceTable[static_cast<std::size_t>(day)]
                   [static_cast<std::size_t>(seat)];
    const double single = round_cents(base * passenger_factor(passenger));
    if (ticket == TicketType::RoundTrip) {
        // 往返票总价 = 单程折后价 × 2 × 0.90
        return round_trip_price(single);
    }
    return single;
}

double round_trip_price(double one_way_price) {
    return round_cents(one_way_price * 2.0 * 0.90);
}

double order_total_price(double unit_price, int quantity) {
    if (quantity <= 0) {
        return 0.0;
    }
    double total = round_cents(unit_price * quantity);
    if (quantity >= kGroupThreshold) {
        total = round_cents(total * kGroupPercent / 100.0);
    }
    return total;
}

bool select_ticket(const Date& birth_date, const Date& visit_date,
                   SeatClass seat, TicketType ticket, SpecialRequest special,
                   TicketSelection& selection, std::string& error,
                   const HolidayCalendar& custom_holidays,
                   int quantity) {
    error.clear();
    if (visit_date < birth_date) {
        error = "出行日期不能早于出生日期。";
        return false;
    }
    if (quantity < 1 || quantity > kMaxQuantity) {
        error = "购票数量必须是 1~" + std::to_string(kMaxQuantity) + " 张。";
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
    selection.seat = seat;
    selection.passenger = passenger;
    selection.day = day;
    selection.ticket = ticket;
    selection.unit_price = ticket_price(seat, day, passenger, ticket);
    selection.quantity = quantity;
    selection.total_price = order_total_price(selection.unit_price, quantity);
    selection.seats_required =
        quantity * ((ticket == TicketType::RoundTrip) ? 2 : 1);
    return true;
}

const char* seat_class_name(SeatClass seat) {
    return kSeatNames[static_cast<std::size_t>(seat)];
}

const char* seat_class_key(SeatClass seat) {
    return kSeatKeys[static_cast<std::size_t>(seat)];
}

const char* passenger_type_name(PassengerType passenger) {
    return kPassengerNames[static_cast<std::size_t>(passenger)];
}

const char* passenger_type_key(PassengerType passenger) {
    return kPassengerKeys[static_cast<std::size_t>(passenger)];
}

const char* ticket_type_name(TicketType ticket) {
    return kTicketNames[static_cast<std::size_t>(ticket)];
}

const char* ticket_type_key(TicketType ticket) {
    return kTicketKeys[static_cast<std::size_t>(ticket)];
}

const char* day_type_name(DayType day) {
    switch (day) {
        case DayType::Normal:
            return "平日";
        case DayType::Peak:
            return "周末/暑运";
        case DayType::SpecialPeak:
            return "春运/法定节假日";
    }
    return "未知";
}

const char* day_type_key(DayType day) {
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

bool parse_seat_class(const std::string& text, SeatClass& seat) {
    const std::string value = internal::trim(text);
    for (std::size_t index = 0; index < kSeatClassCount; ++index) {
        if (value == kSeatKeys[index] || value == kSeatNames[index]) {
            seat = static_cast<SeatClass>(index);
            return true;
        }
    }
    return false;
}

bool parse_passenger_type(const std::string& text, PassengerType& passenger) {
    const std::string value = internal::trim(text);
    for (std::size_t index = 0; index < kPassengerTypeCount; ++index) {
        if (value == kPassengerKeys[index] || value == kPassengerNames[index]) {
            passenger = static_cast<PassengerType>(index);
            return true;
        }
    }
    return false;
}

bool parse_ticket_type(const std::string& text, TicketType& ticket) {
    const std::string value = internal::trim(text);
    for (std::size_t index = 0; index < kTicketTypeCount; ++index) {
        if (value == kTicketKeys[index] || value == kTicketNames[index]) {
            ticket = static_cast<TicketType>(index);
            return true;
        }
    }
    // 兼容旧游乐园数据：原来的二日票改为往返票
    if (value == "two_day" || value == "二日票" || value == "两日票") {
        ticket = TicketType::RoundTrip;
        return true;
    }
    return false;
}

bool parse_day_type(const std::string& text, DayType& day) {
    const std::string value = internal::trim(text);
    for (std::size_t index = 0; index < kDayTypeCount; ++index) {
        const DayType candidate = static_cast<DayType>(index);
        if (value == day_type_key(candidate) || value == day_type_name(candidate)) {
            day = candidate;
            return true;
        }
    }
    if (value == "周末" || value == "暑运") {
        day = DayType::Peak;
        return true;
    }
    if (value == "节假日" || value == "春运" || value == "法定节假日") {
        day = DayType::SpecialPeak;
        return true;
    }
    return false;
}

int Inventory::count(SeatClass seat) const {
    const int index = static_cast<int>(seat);
    if (index < 0 || index >= kSeatClassCount) {
        return 0;
    }
    return available[static_cast<std::size_t>(index)];
}

bool Inventory::take(SeatClass seat, int seats) {
    const int index = static_cast<int>(seat);
    if (index < 0 || index >= kSeatClassCount || seats <= 0 ||
        available[static_cast<std::size_t>(index)] < seats) {
        return false;
    }
    available[static_cast<std::size_t>(index)] -= seats;
    return true;
}

void Inventory::restore(SeatClass seat, int seats) {
    const int index = static_cast<int>(seat);
    if (index < 0 || index >= kSeatClassCount || seats <= 0) {
        return;
    }
    available[static_cast<std::size_t>(index)] =
        std::min(available[static_cast<std::size_t>(index)] + seats,
                 kMaxInventory);
}

bool Inventory::replenish(SeatClass seat, int seats, std::string& error) {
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
    if (available[static_cast<std::size_t>(index)] > kMaxInventory - seats) {
        error = "补充后余票超过上限。";
        return false;
    }
    available[static_cast<std::size_t>(index)] += seats;
    return true;
}

Inventory default_inventory() {
    Inventory inventory;
    inventory.available.fill(100);
    return inventory;
}

}  // namespace rail

// ---------------- rail_system.hpp ----------------

#include <array>
#include <cstddef>
#include <string>
#include <vector>


namespace rail {

// 高铁场景下的一张订单：
// 一条订单可以包含同一乘客类型的多张票；往返票每张占用 2 个座位。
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
    double average_price = 0.0;       // 平均每张票的价格
    std::array<int, kSeatClassCount> seat_counts{};
    std::array<int, kPassengerTypeCount> passenger_counts{};
};

// 原 ParkTicketSystem 的高铁版：
// 保留订单增删改查、库存、节假日、CSV 保存、排序和统计的结构，
// 把游乐园票种改成“座位等级 + 乘客类型 + 单程/往返 + 数量”。
class RailTicketSystem {
public:
    RailTicketSystem(std::string stock_path, std::string order_path,
                     std::string holiday_path);

    const std::vector<TicketOrder>& orders() const noexcept;
    const Inventory& inventory() const noexcept;
    const std::string& stock_path() const noexcept;
    const std::string& order_path() const noexcept;
    const std::string& holiday_path() const noexcept;
    std::size_t holiday_count() const noexcept;
    bool has_holiday_config() const noexcept;

    bool load_data(std::string& message);
    bool save_data(std::string& message);
    bool initialize_default_data(std::string& message);

    const TicketOrder* find_by_id(int id) const;
    std::vector<TicketOrder> find_by_passenger_name(
        const std::string& keyword) const;
    // 兼容原游乐园代码中的命名
    std::vector<TicketOrder> find_by_visitor_name(
        const std::string& keyword) const;

    bool create_order(const std::string& passenger_name,
                      const Date& birth_date, const Date& travel_date,
                      SeatClass seat, TicketType ticket,
                      SpecialRequest special, int quantity,
                      int& created_id, std::string& message);
    bool update_order(int id, const std::string& passenger_name,
                      const Date& birth_date, const Date& travel_date,
                      SeatClass seat, TicketType ticket,
                      SpecialRequest special, int quantity,
                      std::string& message);
    bool remove_order(int id, std::string& message);
    bool add_stock(SeatClass seat, int quantity, std::string& message);
    bool sort_by_price(std::string& message);
    SalesStatistics statistics() const;

private:
    bool load_inventory(std::string& message);
    bool load_holidays(std::string& message);
    bool load_orders(std::string& message);
    bool save_inventory(std::string& message);
    bool save_orders(std::string& message);
    bool validate_order_input(const std::string& passenger_name,
                              const Date& birth_date,
                              const Date& travel_date,
                              std::string& message) const;

    std::string stock_path_;
    std::string order_path_;
    std::string holiday_path_;
    Inventory inventory_;
    std::vector<TicketOrder> orders_;
    HolidayCalendar custom_holidays_;
    bool holiday_config_loaded_ = false;
    int next_order_id_ = 100001;
};

}  // namespace rail

// ---------------- rail_system.cpp ----------------

#include <algorithm>
#include <cmath>
#include <exception>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <utility>

namespace rail {
namespace {

constexpr const char* kStockHeader = "seat_class,available";
constexpr const char* kOrderHeader =
    "id,passenger_name,birth_date,travel_date,seat_class,passenger_type,"
    "ticket_type,quantity,seats_used,day_type,unit_price,total_price";

bool parse_positive_int(const std::string& text, int& value) {
    if (!internal::parseInt(text, value)) {
        return false;
    }
    return value > 0;
}

bool parse_price(const std::string& text, double& price) {
    try {
        const std::string normalized = internal::trim(text);
        std::size_t consumed = 0;
        price = std::stod(normalized, &consumed);
        return consumed == normalized.size() && std::isfinite(price) &&
               price >= 0.0;
    } catch (const std::exception&) {
        return false;
    }
}

std::string strip_bom(const std::string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        return line.substr(3);
    }
    return line;
}

}  // namespace

RailTicketSystem::RailTicketSystem(std::string stock_path,
                                   std::string order_path,
                                   std::string holiday_path)
    : stock_path_(std::move(stock_path)),
      order_path_(std::move(order_path)),
      holiday_path_(std::move(holiday_path)),
      inventory_(default_inventory()) {}

const std::vector<TicketOrder>& RailTicketSystem::orders() const noexcept {
    return orders_;
}

const Inventory& RailTicketSystem::inventory() const noexcept {
    return inventory_;
}

const std::string& RailTicketSystem::stock_path() const noexcept {
    return stock_path_;
}

const std::string& RailTicketSystem::order_path() const noexcept {
    return order_path_;
}

const std::string& RailTicketSystem::holiday_path() const noexcept {
    return holiday_path_;
}

std::size_t RailTicketSystem::holiday_count() const noexcept {
    return custom_holidays_.size();
}

bool RailTicketSystem::has_holiday_config() const noexcept {
    return holiday_config_loaded_;
}

bool RailTicketSystem::load_data(std::string& message) {
    const Inventory original_inventory = inventory_;
    const std::vector<TicketOrder> original_orders = orders_;
    const HolidayCalendar original_holidays = custom_holidays_;
    const bool original_holiday_state = holiday_config_loaded_;
    const int original_next_id = next_order_id_;

    if (!load_inventory(message) || !load_holidays(message) ||
        !load_orders(message)) {
        inventory_ = original_inventory;
        orders_ = original_orders;
        custom_holidays_ = original_holidays;
        holiday_config_loaded_ = original_holiday_state;
        next_order_id_ = original_next_id;
        return false;
    }
    message = holiday_config_loaded_
        ? "数据加载成功，已加载 " + std::to_string(custom_holidays_.size()) +
              " 个自定义节假日。"
        : "数据加载成功，未找到节假日配置，使用内置节假日规则。";
    return true;
}

bool RailTicketSystem::save_data(std::string& message) {
    std::string inventory_message;
    if (!save_inventory(inventory_message)) {
        message = inventory_message;
        return false;
    }
    if (!save_orders(message)) {
        return false;
    }
    message = "库存和订单保存成功。";
    return true;
}

bool RailTicketSystem::initialize_default_data(std::string& message) {
    orders_.clear();
    inventory_ = default_inventory();
    next_order_id_ = 100001;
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
    const std::string& keyword) const {
    std::vector<TicketOrder> result;
    for (const TicketOrder& order : orders_) {
        if (order.passenger_name.find(keyword) != std::string::npos) {
            result.push_back(order);
        }
    }
    return result;
}

std::vector<TicketOrder> RailTicketSystem::find_by_visitor_name(
    const std::string& keyword) const {
    return find_by_passenger_name(keyword);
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
    std::string& message) {
    if (!validate_order_input(passenger_name, birth_date, travel_date, message)) {
        return false;
    }

    TicketSelection selection;
    if (!select_ticket(birth_date, travel_date, seat, ticket, special,
                       selection, message, custom_holidays_, quantity)) {
        return false;
    }

    const std::size_t seat_index = static_cast<std::size_t>(seat);
    if (inventory_.available[seat_index] < selection.seats_required) {
        message = "创建失败：" + std::string(seat_class_name(seat)) +
                  "余票不足，需要 " + std::to_string(selection.seats_required) +
                  " 个座位。";
        return false;
    }
    if (!inventory_.take(seat, selection.seats_required)) {
        message = "创建失败：" + std::string(seat_class_name(seat)) + "库存不足。";
        return false;
    }

    TicketOrder order;
    order.id = next_order_id_++;
    order.passenger_name = internal::trim(passenger_name);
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
        --next_order_id_;
        message = "创建失败，数据无法保存：" + save_message;
        return false;
    }

    std::ostringstream result;
    result << "创建成功：订单号 " << order.id
           << "，乘客类型 " << passenger_type_name(order.passenger)
           << "，座位 " << seat_class_name(order.seat)
           << "，票种 " << ticket_type_name(order.ticket)
           << "，数量 " << order.quantity
           << "，日期 " << day_type_name(order.day_type)
           << "，合计 " << std::fixed << std::setprecision(2)
           << order.total_price << " 元。";
    message = result.str();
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
    std::string& message) {
    auto it = std::find_if(orders_.begin(), orders_.end(),
                           [id](const TicketOrder& order) {
                               return order.id == id;
                           });
    if (it == orders_.end()) {
        message = "修改失败：未找到订单号 " + std::to_string(id) + "。";
        return false;
    }
    if (!validate_order_input(passenger_name, birth_date, travel_date, message)) {
        return false;
    }

    TicketSelection selection;
    if (!select_ticket(birth_date, travel_date, seat, ticket, special,
                       selection, message, custom_holidays_, quantity)) {
        return false;
    }

    const TicketOrder original = *it;
    const Inventory original_inventory = inventory_;

    inventory_.restore(original.seat, original.seats_used);
    if (!inventory_.take(seat, selection.seats_required)) {
        inventory_ = original_inventory;
        message = "修改失败：" + std::string(seat_class_name(seat)) +
                  "余票不足。";
        return false;
    }

    it->passenger_name = internal::trim(passenger_name);
    it->birth_date = birth_date;
    it->travel_date = travel_date;
    it->age = calculate_age(birth_date, travel_date);
    it->seat = seat;
    it->passenger = selection.passenger;
    it->ticket = ticket;
    it->quantity = quantity;
    it->seats_used = selection.seats_required;
    it->day_type = selection.day;
    it->unit_price = selection.unit_price;
    it->total_price = selection.total_price;

    std::string save_message;
    if (!save_data(save_message)) {
        *it = original;
        inventory_ = original_inventory;
        message = "修改失败，数据无法保存：" + save_message;
        return false;
    }

    message = "修改成功：订单号 " + std::to_string(id) + " 已重新计算票价。";
    return true;
}

bool RailTicketSystem::remove_order(int id, std::string& message) {
    auto it = std::find_if(orders_.begin(), orders_.end(),
                           [id](const TicketOrder& order) {
                               return order.id == id;
                           });
    if (it == orders_.end()) {
        message = "删除失败：未找到订单号 " + std::to_string(id) + "。";
        return false;
    }

    const std::size_t index = static_cast<std::size_t>(it - orders_.begin());
    const TicketOrder original = *it;
    const Inventory original_inventory = inventory_;
    orders_.erase(it);
    inventory_.restore(original.seat, original.seats_used);

    std::string save_message;
    if (!save_data(save_message)) {
        orders_.insert(orders_.begin() + static_cast<std::ptrdiff_t>(index),
                       original);
        inventory_ = original_inventory;
        message = "删除失败，数据无法保存：" + save_message;
        return false;
    }

    message = "删除成功：订单号 " + std::to_string(id) +
              "，对应座位库存已恢复。";
    return true;
}

bool RailTicketSystem::add_stock(SeatClass seat, int quantity,
                                 std::string& message) {
    if (quantity <= 0) {
        message = "补票失败：补充数量必须大于 0。";
        return false;
    }

    const Inventory original_inventory = inventory_;
    std::string error;
    if (!inventory_.replenish(seat, quantity, error)) {
        message = "补票失败：" + error;
        return false;
    }

    std::string save_message;
    if (!save_inventory(save_message)) {
        inventory_ = original_inventory;
        message = "补票失败，库存无法保存：" + save_message;
        return false;
    }

    message = std::string(seat_class_name(seat)) + " 补充成功，共增加 " +
              std::to_string(quantity) + " 个座位。";
    return true;
}

bool RailTicketSystem::sort_by_price(std::string& message) {
    if (orders_.empty()) {
        message = "排序失败：当前没有订单。";
        return false;
    }

    std::sort(orders_.begin(), orders_.end(),
              [](const TicketOrder& left, const TicketOrder& right) {
                  if (left.total_price == right.total_price) {
                      return left.id < right.id;
                  }
                  return left.total_price < right.total_price;
              });
    if (!save_orders(message)) {
        return false;
    }
    message = "订单已按订单总价升序排列并保存。";
    return true;
}

SalesStatistics RailTicketSystem::statistics() const {
    SalesStatistics result;
    result.order_count = static_cast<int>(orders_.size());
    for (const TicketOrder& order : orders_) {
        result.ticket_count += order.quantity;
        result.total_revenue += order.total_price;
        result.seat_counts[static_cast<std::size_t>(order.seat)] += order.quantity;
        result.passenger_counts[static_cast<std::size_t>(order.passenger)] +=
            order.quantity;
    }
    if (result.ticket_count > 0) {
        result.average_price =
            result.total_revenue / static_cast<double>(result.ticket_count);
    }
    return result;
}

bool RailTicketSystem::load_inventory(std::string& message) {
    std::ifstream input(stock_path_);
    if (!input) {
        message = "库存文件不存在：" + stock_path_;
        return false;
    }

    Inventory loaded;
    loaded.available.fill(-1);
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line_number == 1) {
            line = strip_bom(line);
        }
        if (internal::trim(line).empty() ||
            internal::trim(line).front() == '#') {
            continue;
        }
        const auto fields = internal::split_csv(line);
        if (!fields.empty() && internal::trim(fields[0]) == "seat_class") {
            continue;
        }
        if (fields.size() != 2) {
            message = "库存文件第 " + std::to_string(line_number) +
                      " 行格式错误。";
            return false;
        }

        SeatClass seat = SeatClass::Second;
        if (!parse_seat_class(fields[0], seat)) {
            message = "库存文件包含未知座位等级：" + fields[0];
            return false;
        }
        int quantity = 0;
        if (!internal::parseInt(fields[1], quantity) || quantity < 0) {
            message = "库存数量必须是非负整数。";
            return false;
        }
        const std::size_t index = static_cast<std::size_t>(seat);
        if (loaded.available[index] >= 0) {
            message = "库存文件包含重复座位等级：" + fields[0];
            return false;
        }
        loaded.available[index] = quantity;
    }

    for (int quantity : loaded.available) {
        if (quantity < 0) {
            message = "库存文件必须包含全部 3 个座位等级。";
            return false;
        }
    }
    inventory_ = loaded;
    return true;
}

bool RailTicketSystem::load_holidays(std::string& message) {
    std::ifstream input(holiday_path_);
    if (!input) {
        custom_holidays_.clear();
        holiday_config_loaded_ = false;
        message = "未找到节假日配置：" + holiday_path_;
        return true;
    }

    HolidayCalendar loaded;
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line_number == 1) {
            line = strip_bom(line);
        }
        if (internal::trim(line).empty() ||
            internal::trim(line).front() == '#') {
            continue;
        }

        Date holiday;
        std::string date_error;
        if (!parse_date(line, holiday, date_error)) {
            message = "节假日文件第 " + std::to_string(line_number) +
                      " 行无效：" + date_error;
            return false;
        }
        if (std::find(loaded.begin(), loaded.end(), holiday) == loaded.end()) {
            loaded.push_back(holiday);
        }
    }

    custom_holidays_ = std::move(loaded);
    holiday_config_loaded_ = true;
    return true;
}

bool RailTicketSystem::load_orders(std::string& message) {
    std::ifstream input(order_path_);
    if (!input) {
        message = "订单文件不存在：" + order_path_;
        return false;
    }

    std::vector<TicketOrder> loaded;
    int highest_id = 100000;
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line_number == 1) {
            line = strip_bom(line);
        }
        if (internal::trim(line).empty() ||
            internal::trim(line).front() == '#') {
            continue;
        }
        const auto fields = internal::split_csv(line);
        if (!fields.empty() && internal::trim(fields[0]) == "id") {
            continue;
        }
        if (fields.size() != 12) {
            message = "订单文件第 " + std::to_string(line_number) +
                      " 行应包含 12 个字段。";
            return false;
        }

        TicketOrder order;
        if (!parse_positive_int(fields[0], order.id)) {
            message = "订单文件第 " + std::to_string(line_number) +
                      " 行订单号无效。";
            return false;
        }
        order.passenger_name = internal::trim(fields[1]);
        std::string date_error;
        if (!parse_date(fields[2], order.birth_date, date_error) ||
            !parse_date(fields[3], order.travel_date, date_error) ||
            !parse_seat_class(fields[4], order.seat) ||
            !parse_passenger_type(fields[5], order.passenger) ||
            !parse_ticket_type(fields[6], order.ticket)) {
            message = "订单文件第 " + std::to_string(line_number) +
                      " 行数据无效：" + date_error;
            return false;
        }
        if (!parse_positive_int(fields[7], order.quantity) ||
            !parse_positive_int(fields[8], order.seats_used) ||
            !parse_day_type(fields[9], order.day_type) ||
            !parse_price(fields[10], order.unit_price) ||
            !parse_price(fields[11], order.total_price)) {
            message = "订单文件第 " + std::to_string(line_number) +
                      " 行数量或价格无效。";
            return false;
        }
        if (!validate_order_input(order.passenger_name, order.birth_date,
                                  order.travel_date, message)) {
            return false;
        }

        const SpecialRequest special =
            order.passenger == PassengerType::Preferential
                ? SpecialRequest::Preferential
                : SpecialRequest::None;
        TicketSelection selection;
        std::string policy_error;
        if (!select_ticket(order.birth_date, order.travel_date, order.seat,
                           order.ticket, special, selection, policy_error,
                           custom_holidays_, order.quantity) ||
            selection.passenger != order.passenger) {
            message = "订单文件第 " + std::to_string(line_number) +
                      " 行乘客类型与年龄不一致或数据无效：" + policy_error;
            return false;
        }

        // 节假日配置是权威数据：加载旧订单时重算日期类型和票价。
        order.age = calculate_age(order.birth_date, order.travel_date);
        order.day_type = selection.day;
        order.unit_price = selection.unit_price;
        order.total_price = selection.total_price;
        order.seats_used = selection.seats_required;

        if (std::find_if(loaded.begin(), loaded.end(),
                         [&order](const TicketOrder& item) {
                             return item.id == order.id;
                         }) != loaded.end()) {
            message = "订单文件第 " + std::to_string(line_number) +
                      " 行订单号重复。";
            return false;
        }

        highest_id = std::max(highest_id, order.id);
        loaded.push_back(order);
    }

    orders_ = std::move(loaded);
    next_order_id_ = highest_id + 1;
    return true;
}

bool RailTicketSystem::save_inventory(std::string& message) {
    std::ofstream output(stock_path_, std::ios::trunc);
    if (!output) {
        message = "库存保存失败：" + stock_path_;
        return false;
    }

    output << kStockHeader << '\n';
    for (std::size_t index = 0; index < kSeatClassCount; ++index) {
        output << seat_class_key(static_cast<SeatClass>(index)) << ','
               << inventory_.available[index] << '\n';
    }
    output.flush();
    if (!output) {
        message = "库存写入失败：" + stock_path_;
        return false;
    }
    return true;
}

bool RailTicketSystem::save_orders(std::string& message) {
    std::ofstream output(order_path_, std::ios::trunc);
    if (!output) {
        message = "订单保存失败：" + order_path_;
        return false;
    }

    output << kOrderHeader << '\n' << std::fixed << std::setprecision(2);
    for (const TicketOrder& order : orders_) {
        output << order.id << ',' << order.passenger_name << ','
               << format_date(order.birth_date) << ','
               << format_date(order.travel_date) << ','
               << seat_class_key(order.seat) << ','
               << passenger_type_key(order.passenger) << ','
               << ticket_type_key(order.ticket) << ','
               << order.quantity << ',' << order.seats_used << ','
               << day_type_key(order.day_type) << ','
               << order.unit_price << ',' << order.total_price << '\n';
    }
    output.flush();
    if (!output) {
        message = "订单写入失败：" + order_path_;
        return false;
    }
    return true;
}

bool RailTicketSystem::validate_order_input(
    const std::string& passenger_name,
    const Date& birth_date,
    const Date& travel_date,
    std::string& message) const {
    const std::string normalized_name = internal::trim(passenger_name);
    if (normalized_name.empty()) {
        message = "校验失败：乘客姓名不能为空。";
        return false;
    }
    if (normalized_name.size() > 40 ||
        normalized_name.find(',') != std::string::npos) {
        message = "校验失败：姓名最多 40 个字符且不能包含英文逗号。";
        return false;
    }
    if (travel_date < birth_date) {
        message = "校验失败：出行日期不能早于出生日期。";
        return false;
    }
    return true;
}

}  // namespace rail

// ---------------- rail_system_menu.cpp ----------------

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace {

void menu_printSeparator(char ch, int width) {
    std::cout << std::string(static_cast<std::size_t>(width), ch) << '\n';
}

void menu_printTitle(const std::string& title) {
    menu_printSeparator('=', 72);
    std::cout << title << '\n';
    menu_printSeparator('=', 72);
}

bool menu_readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt << std::flush;
    if (!std::getline(std::cin, out)) {
        out.clear();
        return false;
    }
    out = internal::trim(out);
    return true;
}

bool menu_readInt(const std::string& prompt, int& out) {
    for (;;) {
        std::string line;
        if (!menu_readLine(prompt, line)) {
            return false;
        }
        if (internal::parseInt(line, out)) {
            return true;
        }
        std::cout << "输入无效，请输入整数。\n";
    }
}

bool menu_readYesNo(const std::string& prompt, bool& out) {
    for (;;) {
        std::string line;
        if (!menu_readLine(prompt, line)) {
            return false;
        }
        if (line == "y" || line == "Y" || line == "yes" || line == "YES" ||
            line == "是") {
            out = true;
            return true;
        }
        if (line == "n" || line == "N" || line == "no" || line == "NO" ||
            line == "否") {
            out = false;
            return true;
        }
        std::cout << "请输入 y 或 n。\n";
    }
}

void menu_pause() {
    std::cout << "\n按回车键继续...";
    std::string ignored;
    std::getline(std::cin, ignored);
}

std::string menu_money(double value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2) << value;
    return stream.str();
}

void menu_printOrder(const rail::TicketOrder& order) {
    std::cout << "订单号：" << order.id << '\n';
    std::cout << "乘客：" << order.passenger_name
              << "    出生：" << rail::format_date(order.birth_date)
              << "    出行：" << rail::format_date(order.travel_date) << "（"
              << rail::day_type_name(order.day_type) << "）\n";
    std::cout << "座位：" << rail::seat_class_name(order.seat)
              << "    乘客类型：" << rail::passenger_type_name(order.passenger)
              << "    票种：" << rail::ticket_type_name(order.ticket)
              << "    数量：" << order.quantity
              << "    占用座位：" << order.seats_used << '\n';
    std::cout << "单价：" << menu_money(order.unit_price)
              << " 元    合计：" << menu_money(order.total_price) << " 元\n";
}

void menu_queryFare(const rail::RailTicketSystem& system) {
    menu_printTitle("查询票价");
    int seatChoice = 0;
    std::cout << "座位等级：1.二等座  2.一等座  3.商务座\n";
    if (!menu_readInt("请选择（1-3）：", seatChoice)) {
        return;
    }
    if (seatChoice < 1 || seatChoice > rail::kSeatClassCount) {
        std::cout << "座位等级无效。\n";
        return;
    }
    const rail::SeatClass seat =
        static_cast<rail::SeatClass>(seatChoice - 1);
    std::cout << "\n" << rail::seat_class_name(seat) << "：\n";
    for (int day = 0; day < rail::kDayTypeCount; ++day) {
        const rail::DayType dayType = static_cast<rail::DayType>(day);
        std::cout << rail::day_type_name(dayType) << "：";
        for (int passenger = 0; passenger < rail::kPassengerTypeCount;
             ++passenger) {
            const rail::PassengerType passengerType =
                static_cast<rail::PassengerType>(passenger);
            std::cout << rail::passenger_type_name(passengerType) << " "
                      << menu_money(rail::ticket_price(
                             seat, dayType, passengerType,
                             rail::TicketType::OneWay))
                      << " 元";
            if (passenger + 1 < rail::kPassengerTypeCount) {
                std::cout << " | ";
            }
        }
        std::cout << '\n';
    }
    std::cout << "当前余票："
              << system.inventory().available[static_cast<std::size_t>(seat)]
              << " 个座位\n";
}

}  // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::error_code ec;
    std::filesystem::create_directories("data", ec);

    rail::RailTicketSystem system(
        "data/stock.csv", "data/orders.csv", "data/holidays.txt");
    std::string message;
    if (!system.load_data(message)) {
        std::cout << "数据加载失败：" << message << '\n';
        bool initialize = false;
        if (!menu_readYesNo("是否初始化默认数据？(y/n)：", initialize) ||
            !initialize) {
            return 0;
        }
        if (!system.initialize_default_data(message)) {
            std::cout << "初始化失败：" << message << '\n';
            return 1;
        }
        std::cout << "已初始化默认数据。\n";
    } else {
        std::cout << message << '\n';
    }

    for (;;) {
        menu_printTitle("高铁票务系统");
        std::cout << "1. 查询票价\n"
                  << "2. 购票\n"
                  << "3. 查看全部订单\n"
                  << "4. 查询订单\n"
                  << "5. 修改订单\n"
                  << "6. 删除订单\n"
                  << "7. 补充余票\n"
                  << "8. 按总价排序\n"
                  << "9. 统计\n"
                  << "0. 保存并退出\n";

        int choice = 0;
        if (!menu_readInt("请选择：", choice)) {
            break;
        }

        if (choice == 0) {
            if (system.save_data(message)) {
                std::cout << "数据已保存。\n";
            } else {
                std::cout << message << '\n';
            }
            break;
        }

        if (choice == 1) {
            menu_queryFare(system);
            menu_pause();
            continue;
        }

        if (choice == 2) {
            menu_printTitle("购票");
            std::string name;
            std::string birthText;
            std::string travelText;
            rail::Date birthDate;
            rail::Date travelDate;
            std::string error;
            if (!menu_readLine("请输入乘客姓名：", name)) {
                continue;
            }
            if (!menu_readLine("请输入出生日期（YYYYMMDD）：", birthText)) {
                continue;
            }
            if (!rail::parse_date(birthText, birthDate, error)) {
                std::cout << "购票失败：" << error << '\n';
                menu_pause();
                continue;
            }
            if (!menu_readLine("请输入出行日期（YYYYMMDD）：", travelText)) {
                continue;
            }
            if (!rail::parse_date(travelText, travelDate, error)) {
                std::cout << "购票失败：" << error << '\n';
                menu_pause();
                continue;
            }

            int seatChoice = 0;
            std::cout << "座位等级：1.二等座  2.一等座  3.商务座\n";
            if (!menu_readInt("请选择（1-3）：", seatChoice) ||
                seatChoice < 1 || seatChoice > rail::kSeatClassCount) {
                std::cout << "购票失败：座位等级无效。\n";
                menu_pause();
                continue;
            }
            int ticketChoice = 0;
            std::cout << "票的类型：1.单程票  2.往返票\n";
            if (!menu_readInt("请选择（1-2）：", ticketChoice) ||
                ticketChoice < 1 || ticketChoice > rail::kTicketTypeCount) {
                std::cout << "购票失败：票的类型无效。\n";
                menu_pause();
                continue;
            }
            int quantity = 0;
            if (!menu_readInt("购票数量（1-9）：", quantity) ||
                quantity < 1 || quantity > rail::kMaxQuantity) {
                std::cout << "购票失败：购票数量无效。\n";
                menu_pause();
                continue;
            }
            int specialChoice = 0;
            if (!menu_readInt("是否优待票（0=否，1=是）：", specialChoice) ||
                (specialChoice != 0 && specialChoice != 1)) {
                std::cout << "购票失败：特殊需求无效。\n";
                menu_pause();
                continue;
            }

            int createdId = 0;
            if (!system.create_order(
                    name, birthDate, travelDate,
                    static_cast<rail::SeatClass>(seatChoice - 1),
                    static_cast<rail::TicketType>(ticketChoice - 1),
                    specialChoice == 1 ? rail::SpecialRequest::Preferential
                                       : rail::SpecialRequest::None,
                    quantity, createdId, error)) {
                std::cout << "购票失败：" << error << '\n';
            } else {
                std::cout << error << '\n';
                const rail::TicketOrder* order = system.find_by_id(createdId);
                if (order != nullptr) {
                    menu_printOrder(*order);
                }
            }
            menu_pause();
            continue;
        }

        if (choice == 3) {
            menu_printTitle("全部订单");
            if (system.orders().empty()) {
                std::cout << "暂无订单。\n";
            } else {
                for (const rail::TicketOrder& order : system.orders()) {
                    menu_printSeparator('-', 72);
                    menu_printOrder(order);
                }
            }
            menu_pause();
            continue;
        }

        if (choice == 4) {
            menu_printTitle("查询订单");
            std::string keyword;
            if (!menu_readLine("请输入订单号或乘客姓名：", keyword)) {
                continue;
            }
            int id = 0;
            if (internal::parseInt(keyword, id)) {
                if (const rail::TicketOrder* order = system.find_by_id(id)) {
                    menu_printOrder(*order);
                    menu_pause();
                    continue;
                }
            }
            const auto found = system.find_by_passenger_name(keyword);
            if (found.empty()) {
                std::cout << "未找到匹配的订单。\n";
            } else {
                for (const rail::TicketOrder& order : found) {
                    menu_printSeparator('-', 72);
                    menu_printOrder(order);
                }
            }
            menu_pause();
            continue;
        }

        if (choice == 5) {
            menu_printTitle("修改订单");
            int id = 0;
            if (!menu_readInt("请输入要修改的订单号：", id)) {
                continue;
            }
            const rail::TicketOrder* current = system.find_by_id(id);
            if (current == nullptr) {
                std::cout << "未找到订单号：" << id << '\n';
                menu_pause();
                continue;
            }
            std::cout << "当前订单：\n";
            menu_printOrder(*current);

            std::string name;
            std::string birthText;
            std::string travelText;
            rail::Date birthDate;
            rail::Date travelDate;
            std::string error;
            if (!menu_readLine("新姓名（直接回车保持不变）：", name)) {
                continue;
            }
            if (name.empty()) {
                name = current->passenger_name;
            }
            if (!menu_readLine("新出生日期（0=保持不变）：", birthText)) {
                continue;
            }
            if (birthText != "0") {
                if (!rail::parse_date(birthText, birthDate, error)) {
                    std::cout << "修改失败：" << error << '\n';
                    menu_pause();
                    continue;
                }
            } else {
                birthDate = current->birth_date;
            }
            if (!menu_readLine("新出行日期（0=保持不变）：", travelText)) {
                continue;
            }
            if (travelText != "0") {
                if (!rail::parse_date(travelText, travelDate, error)) {
                    std::cout << "修改失败：" << error << '\n';
                    menu_pause();
                    continue;
                }
            } else {
                travelDate = current->travel_date;
            }

            int seatChoice = 0;
            std::cout << "座位等级：1.二等座  2.一等座  3.商务座\n";
            if (!menu_readInt("请选择（1-3，0=保持不变）：", seatChoice)) {
                continue;
            }
            rail::SeatClass seat = current->seat;
            if (seatChoice != 0) {
                if (seatChoice < 1 || seatChoice > rail::kSeatClassCount) {
                    std::cout << "修改失败：座位等级无效。\n";
                    menu_pause();
                    continue;
                }
                seat = static_cast<rail::SeatClass>(seatChoice - 1);
            }

            int ticketChoice = 0;
            std::cout << "票的类型：1.单程票  2.往返票\n";
            if (!menu_readInt("请选择（1-2，0=保持不变）：", ticketChoice)) {
                continue;
            }
            rail::TicketType ticket = current->ticket;
            if (ticketChoice != 0) {
                if (ticketChoice < 1 || ticketChoice > rail::kTicketTypeCount) {
                    std::cout << "修改失败：票的类型无效。\n";
                    menu_pause();
                    continue;
                }
                ticket = static_cast<rail::TicketType>(ticketChoice - 1);
            }

            int quantity = 0;
            if (!menu_readInt("购票数量（0=保持不变）：", quantity)) {
                continue;
            }
            if (quantity == 0) {
                quantity = current->quantity;
            }
            int specialChoice = 0;
            if (!menu_readInt("是否优待票（0=否，1=是，2=保持不变）：",
                              specialChoice)) {
                continue;
            }
            rail::SpecialRequest special =
                current->passenger == rail::PassengerType::Preferential
                    ? rail::SpecialRequest::Preferential
                    : rail::SpecialRequest::None;
            if (specialChoice == 0) {
                special = rail::SpecialRequest::None;
            } else if (specialChoice == 1) {
                special = rail::SpecialRequest::Preferential;
            } else if (specialChoice != 2) {
                std::cout << "修改失败：特殊需求无效。\n";
                menu_pause();
                continue;
            }

            if (!system.update_order(
                    id, name, birthDate, travelDate, seat, ticket, special,
                    quantity, error)) {
                std::cout << "修改失败：" << error << '\n';
            } else {
                std::cout << error << '\n';
            }
            menu_pause();
            continue;
        }

        if (choice == 6) {
            menu_printTitle("删除订单");
            int id = 0;
            if (!menu_readInt("请输入要删除的订单号：", id)) {
                continue;
            }
            const rail::TicketOrder* current = system.find_by_id(id);
            if (current == nullptr) {
                std::cout << "未找到订单号：" << id << '\n';
                menu_pause();
                continue;
            }
            menu_printOrder(*current);
            bool confirmed = false;
            if (!menu_readYesNo("确认删除并恢复余票？(y/n)：", confirmed)) {
                continue;
            }
            if (!confirmed) {
                std::cout << "已取消删除。\n";
                menu_pause();
                continue;
            }
            std::string error;
            if (!system.remove_order(id, error)) {
                std::cout << "删除失败：" << error << '\n';
            } else {
                std::cout << error << '\n';
            }
            menu_pause();
            continue;
        }

        if (choice == 7) {
            menu_printTitle("补充余票");
            int seatChoice = 0;
            std::cout << "座位等级：1.二等座  2.一等座  3.商务座\n";
            if (!menu_readInt("请选择（1-3）：", seatChoice) ||
                seatChoice < 1 || seatChoice > rail::kSeatClassCount) {
                std::cout << "补充失败：座位等级无效。\n";
                menu_pause();
                continue;
            }
            int quantity = 0;
            if (!menu_readInt("请输入补充数量：", quantity)) {
                continue;
            }
            std::string error;
            if (!system.add_stock(
                    static_cast<rail::SeatClass>(seatChoice - 1), quantity,
                    error)) {
                std::cout << "补充失败：" << error << '\n';
            } else {
                std::cout << error << '\n';
            }
            menu_pause();
            continue;
        }

        if (choice == 8) {
            std::string message;
            if (!system.sort_by_price(message)) {
                std::cout << "排序失败：" << message << '\n';
            } else {
                std::cout << message << '\n';
                for (const rail::TicketOrder& order : system.orders()) {
                    menu_printSeparator('-', 72);
                    menu_printOrder(order);
                }
            }
            menu_pause();
            continue;
        }

        if (choice == 9) {
            menu_printTitle("统计");
            const rail::SalesStatistics stats = system.statistics();
            std::cout << "订单数：" << stats.order_count << '\n';
            std::cout << "票数：" << stats.ticket_count << '\n';
            std::cout << "总销售额：" << menu_money(stats.total_revenue)
                      << " 元\n";
            std::cout << "平均票价：" << menu_money(stats.average_price)
                      << " 元\n";
            for (int i = 0; i < rail::kSeatClassCount; ++i) {
                std::cout << rail::seat_class_name(
                                 static_cast<rail::SeatClass>(i))
                          << "票数："
                          << stats.seat_counts[static_cast<std::size_t>(i)]
                          << '\n';
            }
            for (int i = 0; i < rail::kPassengerTypeCount; ++i) {
                std::cout << rail::passenger_type_name(
                                 static_cast<rail::PassengerType>(i))
                          << "票数："
                          << stats.passenger_counts[static_cast<std::size_t>(i)]
                          << '\n';
            }
            menu_pause();
            continue;
        }

        std::cout << "无效选项，请重新输入。\n";
    }

    return 0;
}
