// ============================================================
//  高铁票务系统 · 控制台单文件版
//  旅客端（原 ConsoleApplication1.cpp）与管理端（原 ConsoleApplication2.cpp）
//  合并为一个程序：启动时选身份，两边共用同一套 CSV 数据。
//
//    data/stock.csv      余票存量      seat_class,available
//    data/orders.csv     订单          12 个字段，旅客购票即时写入
//    data/holidays.csv   自定义高峰日  date，一行一个
//
//  「高峰日」= 自定义节假日，列入后按春运/法定节假日价（基础价上浮 25%）计费；
//  改动会立即写回 CSV，并重算已有订单的票价。
//
//  编译：
//    g++ -std=c++17 -O2 rail_ticket_system.cpp -o rail_ticket_system
//    cl /std:c++17 /utf-8 /EHsc rail_ticket_system.cpp
//
//  注意：源文件请按 UTF-8 保存（MSVC 需 /utf-8），否则中文会乱码。
// ============================================================

#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifdef _WIN32
#include <windows.h>
#endif

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <climits>
#include <cmath>
#include <cstddef>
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
            }
            else {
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
            kPriceTable{ {
                { { 460.0, 760.0, 1420.0 } },
                { { 506.0, 836.0, 1562.0 } },
                { { 575.0, 950.0, 1775.0 } }
            } };

        constexpr std::array<const char*, kSeatClassCount> kSeatNames{ {
            "二等座", "一等座", "商务座"
        } };

        constexpr std::array<const char*, kSeatClassCount> kSeatKeys{ {
            "second", "first", "business"
        } };

        constexpr std::array<const char*, kPassengerTypeCount> kPassengerNames{ {
            "儿童票", "学生票", "成人票", "老年票", "优待票"
        } };

        constexpr std::array<const char*, kPassengerTypeCount> kPassengerKeys{ {
            "child", "student", "adult", "senior", "preferential"
        } };

        constexpr std::array<const char*, kTicketTypeCount> kTicketNames{ {
            "单程票", "往返票"
        } };

        constexpr std::array<const char*, kTicketTypeCount> kTicketKeys{ {
            "one_way", "round_trip"
        } };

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
        }
        catch (const std::exception&) {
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
        }
        else if (age < 12) {
            passenger = PassengerType::Child;
        }
        else if (age <= 24) {
            passenger = PassengerType::Student;
        }
        else if (age >= 60) {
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
        const HolidayCalendar& holidays() const noexcept;

        // 高峰日（自定义节假日）：列入后按 SpecialPeak 计价，改动会立即写回 CSV
        bool add_holiday(const Date& date, std::string& message);
        bool remove_holiday(const Date& date, std::string& message);
        // 高峰日变动后，按新规则重算已有订单的日期类型与票价
        bool recalculate_orders(int& changed, std::string& message);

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
        bool save_holidays(std::string& message);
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
        constexpr const char* kHolidayHeader = "date";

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
            }
            catch (const std::exception&) {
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
        inventory_(default_inventory()) {
    }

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
        std::string save_message;
        if (!save_inventory(save_message)) {
            message = save_message;
            return false;
        }
        if (!save_orders(save_message)) {
            message = save_message;
            return false;
        }
        if (!save_holidays(save_message)) {
            message = save_message;
            return false;
        }
        message = "余票、订单和高峰日配置已保存。";
        return true;
    }

    bool RailTicketSystem::initialize_default_data(std::string& message) {
        orders_.clear();
        inventory_ = default_inventory();
        custom_holidays_.clear();
        holiday_config_loaded_ = true;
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
            message = "未找到高峰日配置：" + holiday_path_;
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

            // CSV：第一列是日期，后面可以再跟一列说明文字（程序只取第一列）
            const auto fields = internal::split_csv(line);
            const std::string date_text = internal::trim(fields[0]);
            if (date_text == "date" || date_text == "日期") {
                continue;
            }

            Date holiday;
            std::string date_error;
            if (!parse_date(date_text, holiday, date_error)) {
                message = "高峰日文件第 " + std::to_string(line_number) +
                    " 行无效：" + date_error;
                return false;
            }
            if (std::find(loaded.begin(), loaded.end(), holiday) == loaded.end()) {
                loaded.push_back(holiday);
            }
        }

        std::sort(loaded.begin(), loaded.end());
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

    const HolidayCalendar& RailTicketSystem::holidays() const noexcept {
        return custom_holidays_;
    }

    bool RailTicketSystem::add_holiday(const Date& date, std::string& message) {
        if (std::find(custom_holidays_.begin(), custom_holidays_.end(), date) !=
            custom_holidays_.end()) {
            message = format_date(date) + " 已经是高峰日了。";
            return false;
        }

        const HolidayCalendar original = custom_holidays_;
        custom_holidays_.push_back(date);
        std::sort(custom_holidays_.begin(), custom_holidays_.end());

        std::string save_message;
        if (!save_holidays(save_message)) {
            custom_holidays_ = original;
            message = "添加失败：" + save_message;
            return false;
        }

        message = "已把 " + format_date(date) + " 设为高峰日，按节假日价计费。";
        int changed = 0;
        std::string recalc_message;
        if (!recalculate_orders(changed, recalc_message)) {
            message += " 但重算订单失败：" + recalc_message;
            return true;
        }
        if (changed > 0) {
            message += " 已重算 " + std::to_string(changed) + " 条订单的票价。";
        }
        return true;
    }

    bool RailTicketSystem::remove_holiday(const Date& date, std::string& message) {
        auto it = std::find(custom_holidays_.begin(), custom_holidays_.end(), date);
        if (it == custom_holidays_.end()) {
            message = format_date(date) + " 不在高峰日列表里。";
            return false;
        }

        const HolidayCalendar original = custom_holidays_;
        custom_holidays_.erase(it);

        std::string save_message;
        if (!save_holidays(save_message)) {
            custom_holidays_ = original;
            message = "删除失败：" + save_message;
            return false;
        }

        message = "已把 " + format_date(date) + " 移出高峰日。";
        int changed = 0;
        std::string recalc_message;
        if (!recalculate_orders(changed, recalc_message)) {
            message += " 但重算订单失败：" + recalc_message;
            return true;
        }
        if (changed > 0) {
            message += " 已重算 " + std::to_string(changed) + " 条订单的票价。";
        }
        return true;
    }

    bool RailTicketSystem::recalculate_orders(int& changed, std::string& message) {
        changed = 0;
        bool order_changed = false;
        for (TicketOrder& order : orders_) {
            const SpecialRequest special =
                order.passenger == PassengerType::Preferential
                ? SpecialRequest::Preferential
                : SpecialRequest::None;

            TicketSelection selection;
            std::string policy_error;
            if (!select_ticket(order.birth_date, order.travel_date, order.seat,
                order.ticket, special, selection, policy_error,
                custom_holidays_, order.quantity)) {
                message = "重算订单 " + std::to_string(order.id) + " 失败：" +
                    policy_error;
                return false;
            }

            if (selection.day != order.day_type ||
                selection.unit_price != order.unit_price ||
                selection.total_price != order.total_price) {
                ++changed;
                order_changed = true;
            }
            order.day_type = selection.day;
            order.unit_price = selection.unit_price;
            order.total_price = selection.total_price;
            order.seats_used = selection.seats_required;
        }

        if (order_changed) {
            std::string save_message;
            if (!save_orders(save_message)) {
                message = save_message;
                return false;
            }
        }
        message = "订单票价已按最新高峰日规则重算。";
        return true;
    }

    bool RailTicketSystem::save_holidays(std::string& message) {
        std::ofstream output(holiday_path_, std::ios::trunc);
        if (!output) {
            message = "高峰日保存失败：" + holiday_path_;
            return false;
        }
        output << kHolidayHeader << '\n';
        for (const Date& holiday : custom_holidays_) {
            output << format_date(holiday) << '\n';
        }
        output.flush();
        if (!output) {
            message = "高峰日写入失败：" + holiday_path_;
            return false;
        }
        return true;
    }

}  // namespace rail
// ============================================================
//  控制台交互层
//  启动时选身份：旅客端 / 管理端，两边共用同一份 CSV 数据。
// ============================================================

namespace {

    // ---------- 输入输出小工具 ----------
    void print_separator(char ch, int width) {
        std::cout << std::string(static_cast<std::size_t>(width), ch) << '\n';
    }

    void print_title(const std::string& title) {
        print_separator('=', 60);
        std::cout << title << '\n';
        print_separator('=', 60);
    }

    void pause() {
        std::cout << "\n按回车键继续...";
        std::string ignored;
        std::getline(std::cin, ignored);
    }

    bool read_line(const std::string& prompt, std::string& out) {
        std::cout << prompt << std::flush;
        if (!std::getline(std::cin, out)) {
            out.clear();
            return false;
        }
        out = internal::trim(out);
        return true;
    }

    bool read_int(const std::string& prompt, int& out) {
        for (;;) {
            std::string line;
            if (!read_line(prompt, line)) {
                return false;
            }
            if (internal::parseInt(line, out)) {
                return true;
            }
            std::cout << "输入无效，请输入整数。\n";
        }
    }

    bool read_yes_no(const std::string& prompt, bool& out) {
        for (;;) {
            std::string line;
            if (!read_line(prompt, line)) {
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

    bool read_date(const std::string& prompt, rail::Date& date) {
        std::string text;
        std::string error;
        if (!read_line(prompt, text)) {
            return false;
        }
        if (!rail::parse_date(text, date, error)) {
            std::cout << "日期无效：" << error << '\n';
            return false;
        }
        return true;
    }

    bool read_seat(rail::SeatClass& seat) {
        std::cout << "座位等级：1.二等座  2.一等座  3.商务座\n";
        int choice = 0;
        if (!read_int("请选择（1-3）：", choice)) {
            return false;
        }
        if (choice < 1 || choice > rail::kSeatClassCount) {
            std::cout << "座位等级无效。\n";
            return false;
        }
        seat = static_cast<rail::SeatClass>(choice - 1);
        return true;
    }

    bool read_ticket(rail::TicketType& ticket) {
        std::cout << "票的类型：1.单程票  2.往返票\n";
        int choice = 0;
        if (!read_int("请选择（1-2）：", choice)) {
            return false;
        }
        if (choice < 1 || choice > rail::kTicketTypeCount) {
            std::cout << "票的类型无效。\n";
            return false;
        }
        ticket = static_cast<rail::TicketType>(choice - 1);
        return true;
    }

    std::string money(double value) {
        std::ostringstream stream;
        stream << std::fixed << std::setprecision(2) << value;
        return stream.str();
    }

    // ---------- 信息展示 ----------
    void print_order(const rail::TicketOrder& order) {
        std::cout << "订单号：" << order.id << '\n';
        std::cout << "  乘客：" << order.passenger_name
            << "    出生：" << rail::format_date(order.birth_date)
            << "    出行：" << rail::format_date(order.travel_date)
            << "（" << rail::day_type_name(order.day_type) << "）\n";
        std::cout << "  座位：" << rail::seat_class_name(order.seat)
            << "    乘客类型：" << rail::passenger_type_name(order.passenger)
            << "    票种：" << rail::ticket_type_name(order.ticket)
            << "    数量：" << order.quantity
            << "    占用座位：" << order.seats_used << '\n';
        std::cout << "  单价：" << money(order.unit_price)
            << " 元    合计：" << money(order.total_price) << " 元\n";
    }

    void print_stock(const rail::RailTicketSystem& system) {
        const rail::Inventory& inventory = system.inventory();
        std::cout << "余票：";
        for (int index = 0; index < rail::kSeatClassCount; ++index) {
            if (index > 0) {
                std::cout << "    ";
            }
            std::cout << rail::seat_class_name(static_cast<rail::SeatClass>(index))
                << " " << inventory.available[static_cast<std::size_t>(index)]
                << " 个";
        }
        std::cout << '\n';
    }

    void print_holidays(const rail::RailTicketSystem& system) {
        const rail::HolidayCalendar& holidays = system.holidays();
        if (holidays.empty()) {
            std::cout << "当前没有自定义高峰日，只用内置规则：\n"
                << "  周末、7-8 月暑运 → 周末/暑运价；5/1-5/5、10/1-10/7 → 节假日价。\n";
            return;
        }
        std::cout << "共 " << holidays.size() << " 个自定义高峰日（按节假日价计费）：\n";
        for (std::size_t index = 0; index < holidays.size(); ++index) {
            std::cout << "  " << (index + 1) << ". " << rail::format_date(holidays[index]) << '\n';
        }
    }

    // ---------- 查询票价 ----------
    void query_fare(const rail::RailTicketSystem& system) {
        print_title("查询票价");
        rail::SeatClass seat = rail::SeatClass::Second;
        if (!read_seat(seat)) {
            return;
        }

        std::cout << "\n" << rail::seat_class_name(seat)
            << " 单程票价格（单位：元）\n";
        for (int day = 0; day < rail::kDayTypeCount; ++day) {
            const rail::DayType day_type = static_cast<rail::DayType>(day);
            std::cout << "  " << rail::day_type_name(day_type) << "：\n    ";
            for (int type = 0; type < rail::kPassengerTypeCount; ++type) {
                const rail::PassengerType passenger =
                    static_cast<rail::PassengerType>(type);
                std::cout << rail::passenger_type_name(passenger) << " "
                    << money(rail::ticket_price(seat, day_type, passenger,
                        rail::TicketType::OneWay)) << " 元";
                if (type + 1 < rail::kPassengerTypeCount) {
                    std::cout << "  |  ";
                }
            }
            std::cout << '\n';
        }
        std::cout << "\n往返票 = 单程折后价 × 2 × 90%；5 张及以上再享 95% 团体折扣。\n";
        print_stock(system);
    }

    // ---------- 购票（旅客端与管理端共用） ----------
    void book_ticket(rail::RailTicketSystem& system) {
        print_title("购票");

        std::string name;
        if (!read_line("乘客姓名：", name)) {
            return;
        }
        if (name.empty()) {
            std::cout << "乘客姓名不能为空。\n";
            return;
        }

        rail::Date birth_date;
        if (!read_date("出生日期（YYYYMMDD 或 YYYY-MM-DD）：", birth_date)) {
            return;
        }
        rail::Date travel_date;
        if (!read_date("出行日期（YYYYMMDD 或 YYYY-MM-DD）：", travel_date)) {
            return;
        }

        rail::SeatClass seat = rail::SeatClass::Second;
        if (!read_seat(seat)) {
            return;
        }
        rail::TicketType ticket = rail::TicketType::OneWay;
        if (!read_ticket(ticket)) {
            return;
        }

        int quantity = 0;
        if (!read_int("购票数量（1-9）：", quantity)) {
            return;
        }
        if (quantity < 1 || quantity > rail::kMaxQuantity) {
            std::cout << "购票数量无效。\n";
            return;
        }

        bool preferential = false;
        if (!read_yes_no("是否优待票（残疾军人/消防救援人员等）？(y/n)：",
            preferential)) {
            return;
        }
        const rail::SpecialRequest special = preferential
            ? rail::SpecialRequest::Preferential
            : rail::SpecialRequest::None;

        // 先试算给用户看，再决定是否落单
        rail::TicketSelection preview;
        std::string error;
        if (!rail::select_ticket(birth_date, travel_date, seat, ticket, special,
            preview, error, system.holidays(), quantity)) {
            std::cout << "试算失败：" << error << '\n';
            return;
        }

        std::cout << "\n购票方案：\n"
            << "  乘客类型：" << rail::passenger_type_name(preview.passenger)
            << "（出行当天 " << rail::calculate_age(birth_date, travel_date) << " 岁）\n"
            << "  座位等级：" << rail::seat_class_name(preview.seat) << '\n'
            << "  日期类型：" << rail::day_type_name(preview.day) << '\n'
            << "  票的类型：" << rail::ticket_type_name(preview.ticket) << '\n'
            << "  购票数量：" << preview.quantity << " 张    占用座位 "
            << preview.seats_required << " 个\n"
            << "  单张票价：" << money(preview.unit_price) << " 元\n";
        if (preview.quantity >= rail::kGroupThreshold) {
            std::cout << "  团体折扣：总价 × " << rail::kGroupPercent << "%\n";
        }
        std::cout << "  应付总额：" << money(preview.total_price) << " 元\n";
        print_stock(system);

        bool confirmed = false;
        if (!read_yes_no("\n确认购买并写入订单？(y/n)：", confirmed)) {
            return;
        }
        if (!confirmed) {
            std::cout << "已取消购票。\n";
            return;
        }

        int created_id = 0;
        if (!system.create_order(name, birth_date, travel_date, seat, ticket,
            special, quantity, created_id, error)) {
            std::cout << "购票失败：" << error << '\n';
            return;
        }

        std::cout << "\n" << error << '\n';  // 成功时这里是订单摘要
        const rail::TicketOrder* order = system.find_by_id(created_id);
        if (order != nullptr) {
            print_separator('-', 60);
            print_order(*order);
            print_separator('-', 60);
        }
        std::cout << "订单已写入 " << system.order_path() << '\n';
        print_stock(system);
    }

    // ---------- 旅客端 ----------
    void list_my_orders(const rail::RailTicketSystem& system) {
        print_title("查询我的订单");
        std::string keyword;
        if (!read_line("请输入姓名（直接回车返回）：", keyword)) {
            return;
        }
        if (keyword.empty()) {
            return;
        }

        const std::vector<rail::TicketOrder> found =
            system.find_by_passenger_name(keyword);
        if (found.empty()) {
            std::cout << "没有查到“" << keyword << "”的订单。\n";
            return;
        }

        double total = 0.0;
        int tickets = 0;
        for (const rail::TicketOrder& order : found) {
            print_separator('-', 60);
            print_order(order);
            total += order.total_price;
            tickets += order.quantity;
        }
        print_separator('-', 60);
        std::cout << "共 " << found.size() << " 条订单、" << tickets
            << " 张票，合计 " << money(total) << " 元。\n";
    }

    void cancel_my_order(rail::RailTicketSystem& system) {
        print_title("退票");
        int id = 0;
        if (!read_int("要退的订单号：", id)) {
            return;
        }
        const rail::TicketOrder* order = system.find_by_id(id);
        if (order == nullptr) {
            std::cout << "未找到订单号 " << id << "。\n";
            return;
        }
        print_order(*order);
        bool confirmed = false;
        if (!read_yes_no("确认退票？座位会退回余票。(y/n)：", confirmed)) {
            return;
        }
        if (!confirmed) {
            std::cout << "已取消退票。\n";
            return;
        }
        std::string message;
        system.remove_order(id, message);
        std::cout << message << '\n';
        print_stock(system);
    }

    void user_menu(rail::RailTicketSystem& system) {
        for (;;) {
            print_title("旅客端");
            std::cout << "1. 查询票价\n"
                << "2. 查询余票与高峰日\n"
                << "3. 购票\n"
                << "4. 查询我的订单\n"
                << "5. 退票\n"
                << "0. 返回主菜单\n";

            int choice = 0;
            if (!read_int("请选择：", choice)) {
                return;
            }
            switch (choice) {
            case 0:
                return;
            case 1:
                query_fare(system);
                pause();
                break;
            case 2:
                print_title("余票与高峰日");
                print_stock(system);
                std::cout << '\n';
                print_holidays(system);
                pause();
                break;
            case 3:
                book_ticket(system);
                pause();
                break;
            case 4:
                list_my_orders(system);
                pause();
                break;
            case 5:
                cancel_my_order(system);
                pause();
                break;
            default:
                std::cout << "无效选项，请重新输入。\n";
                break;
            }
        }
    }

    // ---------- 管理端 ----------
    void list_all_orders(const rail::RailTicketSystem& system) {
        print_title("全部订单");
        if (system.orders().empty()) {
            std::cout << "暂无订单。\n";
            return;
        }
        double total = 0.0;
        for (const rail::TicketOrder& order : system.orders()) {
            print_separator('-', 60);
            print_order(order);
            total += order.total_price;
        }
        print_separator('-', 60);
        std::cout << "共 " << system.orders().size() << " 条订单，合计 "
            << money(total) << " 元。\n";
    }

    void query_order(const rail::RailTicketSystem& system) {
        print_title("查询订单");
        std::string keyword;
        if (!read_line("订单号或乘客姓名：", keyword)) {
            return;
        }
        if (keyword.empty()) {
            return;
        }

        int id = 0;
        if (internal::parseInt(keyword, id)) {
            if (const rail::TicketOrder* order = system.find_by_id(id)) {
                print_order(*order);
                return;
            }
        }

        const std::vector<rail::TicketOrder> found =
            system.find_by_passenger_name(keyword);
        if (found.empty()) {
            std::cout << "未找到匹配的订单。\n";
            return;
        }
        for (const rail::TicketOrder& order : found) {
            print_separator('-', 60);
            print_order(order);
        }
    }

    void update_order(rail::RailTicketSystem& system) {
        print_title("修改订单");
        int id = 0;
        if (!read_int("要修改的订单号：", id)) {
            return;
        }
        const rail::TicketOrder* current = system.find_by_id(id);
        if (current == nullptr) {
            std::cout << "未找到订单号 " << id << "。\n";
            return;
        }
        std::cout << "当前订单：\n";
        print_order(*current);

        std::string name;
        if (!read_line("\n新姓名（直接回车保持不变）：", name)) {
            return;
        }
        if (name.empty()) {
            name = current->passenger_name;
        }

        rail::Date birth_date = current->birth_date;
        std::string text;
        if (!read_line("新出生日期（0=保持不变）：", text)) {
            return;
        }
        if (text != "0" && !text.empty()) {
            std::string error;
            if (!rail::parse_date(text, birth_date, error)) {
                std::cout << "修改失败：" << error << '\n';
                return;
            }
        }

        rail::Date travel_date = current->travel_date;
        if (!read_line("新出行日期（0=保持不变）：", text)) {
            return;
        }
        if (text != "0" && !text.empty()) {
            std::string error;
            if (!rail::parse_date(text, travel_date, error)) {
                std::cout << "修改失败：" << error << '\n';
                return;
            }
        }

        rail::SeatClass seat = current->seat;
        std::cout << "座位等级：1.二等座  2.一等座  3.商务座\n";
        int choice = 0;
        if (!read_int("请选择（0=保持不变）：", choice)) {
            return;
        }
        if (choice != 0) {
            if (choice < 1 || choice > rail::kSeatClassCount) {
                std::cout << "修改失败：座位等级无效。\n";
                return;
            }
            seat = static_cast<rail::SeatClass>(choice - 1);
        }

        rail::TicketType ticket = current->ticket;
        std::cout << "票的类型：1.单程票  2.往返票\n";
        if (!read_int("请选择（0=保持不变）：", choice)) {
            return;
        }
        if (choice != 0) {
            if (choice < 1 || choice > rail::kTicketTypeCount) {
                std::cout << "修改失败：票的类型无效。\n";
                return;
            }
            ticket = static_cast<rail::TicketType>(choice - 1);
        }

        int quantity = current->quantity;
        if (!read_int("购票数量（0=保持不变）：", choice)) {
            return;
        }
        if (choice != 0) {
            quantity = choice;
        }

        rail::SpecialRequest special =
            current->passenger == rail::PassengerType::Preferential
            ? rail::SpecialRequest::Preferential
            : rail::SpecialRequest::None;
        std::cout << "优待票：0=否  1=是  2=保持不变\n";
        if (!read_int("请选择（0/1/2）：", choice)) {
            return;
        }
        if (choice == 0) {
            special = rail::SpecialRequest::None;
        }
        else if (choice == 1) {
            special = rail::SpecialRequest::Preferential;
        }
        else if (choice != 2) {
            std::cout << "修改失败：优待票选项无效。\n";
            return;
        }

        std::string message;
        if (!system.update_order(id, name, birth_date, travel_date, seat, ticket,
            special, quantity, message)) {
            std::cout << message << '\n';
            return;
        }
        std::cout << message << '\n';
        if (const rail::TicketOrder* updated = system.find_by_id(id)) {
            print_order(*updated);
        }
    }

    void remove_order(rail::RailTicketSystem& system) {
        print_title("删除订单");
        int id = 0;
        if (!read_int("要删除的订单号：", id)) {
            return;
        }
        const rail::TicketOrder* current = system.find_by_id(id);
        if (current == nullptr) {
            std::cout << "未找到订单号 " << id << "。\n";
            return;
        }
        print_order(*current);

        bool confirmed = false;
        if (!read_yes_no("确认删除并恢复余票？(y/n)：", confirmed)) {
            return;
        }
        if (!confirmed) {
            std::cout << "已取消删除。\n";
            return;
        }
        std::string message;
        system.remove_order(id, message);
        std::cout << message << '\n';
        print_stock(system);
    }

    void add_stock(rail::RailTicketSystem& system) {
        print_title("补充余票");
        rail::SeatClass seat = rail::SeatClass::Second;
        if (!read_seat(seat)) {
            return;
        }
        int quantity = 0;
        if (!read_int("补充数量：", quantity)) {
            return;
        }
        std::string message;
        system.add_stock(seat, quantity, message);
        std::cout << message << '\n';
        print_stock(system);
    }

    void sort_orders(rail::RailTicketSystem& system) {
        std::string message;
        if (!system.sort_by_price(message)) {
            std::cout << "排序失败：" << message << '\n';
            return;
        }
        std::cout << message << '\n';
        list_all_orders(system);
    }

    void show_statistics(const rail::RailTicketSystem& system) {
        print_title("统计");
        const rail::SalesStatistics stats = system.statistics();
        std::cout << "订单数：" << stats.order_count << '\n'
            << "票数：" << stats.ticket_count << '\n'
            << "总销售额：" << money(stats.total_revenue) << " 元\n"
            << "平均票价：" << money(stats.average_price) << " 元\n";
        std::cout << "\n按座位等级：\n";
        for (int index = 0; index < rail::kSeatClassCount; ++index) {
            std::cout << "  " << rail::seat_class_name(static_cast<rail::SeatClass>(index))
                << "：" << stats.seat_counts[static_cast<std::size_t>(index)]
                << " 张\n";
        }
        std::cout << "按乘客类型：\n";
        for (int index = 0; index < rail::kPassengerTypeCount; ++index) {
            std::cout << "  " << rail::passenger_type_name(
                static_cast<rail::PassengerType>(index))
                << "：" << stats.passenger_counts[static_cast<std::size_t>(index)]
                << " 张\n";
        }
        print_stock(system);
    }

    // ---------- 高峰日管理 ----------
    void holiday_menu(rail::RailTicketSystem& system) {
        for (;;) {
            print_title("高峰日（自定义节假日）管理");
            std::cout << "列入高峰日的日期按“春运/法定节假日”计价（基础价上浮 25%）；\n"
                << "改完会立刻写回 holidays.csv，并重算已有订单的票价。\n\n"
                << "1. 查看当前高峰日\n"
                << "2. 添加高峰日\n"
                << "3. 删除高峰日\n"
                << "0. 返回\n";

            int choice = 0;
            if (!read_int("请选择：", choice)) {
                return;
            }
            if (choice == 0) {
                return;
            }

            if (choice == 1) {
                print_holidays(system);
                pause();
                continue;
            }

            if (choice == 2) {
                rail::Date date;
                if (!read_date("要设为高峰日的日期（YYYYMMDD 或 YYYY-MM-DD）：", date)) {
                    pause();
                    continue;
                }
                std::string message;
                system.add_holiday(date, message);
                std::cout << message << '\n';
                pause();
                continue;
            }

            if (choice == 3) {
                rail::Date date;
                if (!read_date("要移出高峰日的日期（YYYYMMDD 或 YYYY-MM-DD）：", date)) {
                    pause();
                    continue;
                }
                std::string message;
                system.remove_holiday(date, message);
                std::cout << message << '\n';
                pause();
                continue;
            }

            std::cout << "无效选项，请重新输入。\n";
        }
    }

    void admin_menu(rail::RailTicketSystem& system) {
        for (;;) {
            print_title("管理端");
            std::cout << "1. 查询票价\n"
                << "2. 查看全部订单\n"
                << "3. 查询订单\n"
                << "4. 购票（代客下单）\n"
                << "5. 修改订单\n"
                << "6. 删除订单\n"
                << "7. 补充余票\n"
                << "8. 按总价排序\n"
                << "9. 统计\n"
                << "10. 高峰日管理\n"
                << "0. 返回主菜单\n";

            int choice = 0;
            if (!read_int("请选择：", choice)) {
                return;
            }
            switch (choice) {
            case 0:
                return;
            case 1:
                query_fare(system);
                pause();
                break;
            case 2:
                list_all_orders(system);
                pause();
                break;
            case 3:
                query_order(system);
                pause();
                break;
            case 4:
                book_ticket(system);
                pause();
                break;
            case 5:
                update_order(system);
                pause();
                break;
            case 6:
                remove_order(system);
                pause();
                break;
            case 7:
                add_stock(system);
                pause();
                break;
            case 8:
                sort_orders(system);
                pause();
                break;
            case 9:
                show_statistics(system);
                pause();
                break;
            case 10:
                holiday_menu(system);
                break;
            default:
                std::cout << "无效选项，请重新输入。\n";
                break;
            }
        }
    }

}  // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::error_code error_code;
    std::filesystem::create_directories("data", error_code);

    rail::RailTicketSystem system("data/stock.csv", "data/orders.csv",
        "data/holidays.csv");

    std::string message;
    if (!system.load_data(message)) {
        std::cout << "数据加载失败：" << message << '\n';
        bool initialize = false;
        if (!read_yes_no("是否初始化默认数据（余票各 100、订单清空）？(y/n)：",
            initialize)) {
            return 0;
        }
        if (!initialize) {
            return 0;
        }
        if (!system.initialize_default_data(message)) {
            std::cout << "初始化失败：" << message << '\n';
            return 1;
        }
        std::cout << "已初始化默认数据。\n";
    }
    else {
        std::cout << message << '\n';
    }

    std::cout << "\n数据文件：\n"
        << "  余票存量：" << system.stock_path() << "（seat_class,available）\n"
        << "  订单：" << system.order_path() << "（12 个字段）\n"
        << "  高峰日：" << system.holiday_path() << "（date，一行一个）\n\n";
    print_stock(system);
    std::cout << "当前订单 " << system.orders().size() << " 条，高峰日 "
        << system.holiday_count() << " 个。\n";

    for (;;) {
        print_title("高铁票务系统");
        std::cout << "1. 旅客端\n"
            << "2. 管理端\n"
            << "0. 退出\n";

        int choice = 0;
        if (!read_int("\n请选择：", choice)) {
            break;
        }
        if (choice == 0) {
            std::cout << "所有改动都已即时写入 CSV，直接退出。\n";
            break;
        }
        if (choice == 1) {
            user_menu(system);
            continue;
        }
        if (choice == 2) {
            admin_menu(system);
            continue;
        }
        std::cout << "无效选项，请重新输入。\n";
    }

    return 0;
}
