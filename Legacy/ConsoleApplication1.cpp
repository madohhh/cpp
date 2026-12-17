// ============================================================
// 高铁票务模块：单文件 C++ 版
// 由 rail.hpp / text_utils.hpp / rail.cpp / rail_demo.cpp 合并而成。
// 编译：g++ -std=c++17 -O2 rail_all.cpp -o rail_all.exe
// ============================================================

// ---------------- rail.hpp ----------------
#define NOMINMAX
#include <windows.h>
#include <limits>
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

    struct Inventory {
        std::array<int, kSeatClassCount> available{};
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
#include <string>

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

    Inventory default_inventory() {
        Inventory inventory;
        inventory.available.fill(100);
        return inventory;
    }

}  // namespace rail

// ---------------- rail_demo.cpp ----------------

#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

    int read_choice(const std::string& prompt) {
        int value = 0;
        for (;;) {
            std::cout << prompt << std::flush;
            if (!(std::cin >> value)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "输入无效，请输入整数。\n";
                continue;
            }
            return value;
        }
    }

    std::string money(double value) {
        std::ostringstream stream;
        stream << std::fixed << std::setprecision(2) << value;
        return stream.str();
    }

}  // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    rail::HolidayCalendar custom_holidays;
    rail::Inventory inventory = rail::default_inventory();

    while (true) {
        std::cout << "\n========== 高铁购票模块演示 ==========\n"
            << "1. 查询票价\n"
            << "2. 购票试算\n"
            << "0. 退出\n";
        const int choice = read_choice("请选择：");
        if (choice == 0) {
            break;
        }

        if (choice == 1) {
            const int seat_choice = read_choice(
                "座位等级（1=二等座，2=一等座，3=商务座）：");
            if (seat_choice < 1 || seat_choice > rail::kSeatClassCount) {
                std::cout << "座位等级无效。\n";
                continue;
            }
            const rail::SeatClass seat =
                static_cast<rail::SeatClass>(seat_choice - 1);

            const auto one_way = [&](rail::DayType day, rail::PassengerType passenger) {
                return money(rail::ticket_price(seat, day, passenger,
                    rail::TicketType::OneWay));
                };
            std::cout << "\n" << rail::seat_class_name(seat) << "：\n";
            std::cout << "平日：成人 " << one_way(rail::DayType::Normal, rail::PassengerType::Adult)
                << " | 儿童 " << one_way(rail::DayType::Normal, rail::PassengerType::Child)
                << " | 学生 " << one_way(rail::DayType::Normal, rail::PassengerType::Student)
                << " | 老年 " << one_way(rail::DayType::Normal, rail::PassengerType::Senior)
                << "\n";
            std::cout << "周末/暑运：成人 " << one_way(rail::DayType::Peak, rail::PassengerType::Adult)
                << " | 儿童 " << one_way(rail::DayType::Peak, rail::PassengerType::Child)
                << " | 学生 " << one_way(rail::DayType::Peak, rail::PassengerType::Student)
                << " | 老年 " << one_way(rail::DayType::Peak, rail::PassengerType::Senior)
                << "\n";
            std::cout << "春运/法定节假日：成人 " << one_way(rail::DayType::SpecialPeak, rail::PassengerType::Adult)
                << " | 儿童 " << one_way(rail::DayType::SpecialPeak, rail::PassengerType::Child)
                << " | 学生 " << one_way(rail::DayType::SpecialPeak, rail::PassengerType::Student)
                << " | 老年 " << one_way(rail::DayType::SpecialPeak, rail::PassengerType::Senior)
                << "\n";
            std::cout << "优待票（残疾军人/消防救援人员）：平日 "
                << one_way(rail::DayType::Normal, rail::PassengerType::Preferential)
                << " | 周末/暑运 "
                << one_way(rail::DayType::Peak, rail::PassengerType::Preferential)
                << " | 节假日 "
                << one_way(rail::DayType::SpecialPeak, rail::PassengerType::Preferential)
                << "\n";
            std::cout << "余票：" << inventory.available[static_cast<std::size_t>(seat)]
                << " 个座位\n";
            continue;
        }

        if (choice == 2) {
            std::string birth_text;
            std::string visit_text;
            rail::Date birth_date;
            rail::Date visit_date;
            std::string error;

            std::cout << "出生日期（YYYYMMDD）：";
            std::cin >> birth_text;
            if (!rail::parse_date(birth_text, birth_date, error)) {
                std::cout << error << '\n';
                continue;
            }

            std::cout << "出行日期（YYYYMMDD）：";
            std::cin >> visit_text;
            if (!rail::parse_date(visit_text, visit_date, error)) {
                std::cout << error << '\n';
                continue;
            }

            const int seat_choice = read_choice(
                "座位等级（1=二等座，2=一等座，3=商务座）：");
            if (seat_choice < 1 || seat_choice > rail::kSeatClassCount) {
                std::cout << "座位等级无效。\n";
                continue;
            }
            const rail::SeatClass seat =
                static_cast<rail::SeatClass>(seat_choice - 1);

            const int ticket_choice =
                read_choice("票的类型（1=单程票，2=往返票）：");
            if (ticket_choice < 1 || ticket_choice > rail::kTicketTypeCount) {
                std::cout << "票的类型无效。\n";
                continue;
            }
            const rail::TicketType ticket = static_cast<rail::TicketType>(
                ticket_choice - 1);

            const int quantity = read_choice("购票数量（1-9）：");
            if (quantity < 1 || quantity > rail::kMaxQuantity) {
                std::cout << "购票数量无效。\n";
                continue;
            }

            const int special_choice =
                read_choice("是否优待票（0=否，1=残疾军人/消防救援人员等）：");
            const rail::SpecialRequest special =
                special_choice == 1 ? rail::SpecialRequest::Preferential
                : rail::SpecialRequest::None;

            rail::TicketSelection selection;
            if (!rail::select_ticket(birth_date, visit_date, seat, ticket,
                special, selection, error, custom_holidays,
                quantity)) {
                std::cout << "计算失败：" << error << '\n';
                continue;
            }

            const std::size_t seat_index =
                static_cast<std::size_t>(selection.seat);
            if (inventory.available[seat_index] < selection.seats_required) {
                std::cout << "余票不足：需要 " << selection.seats_required
                    << " 个座位，当前仅剩 "
                    << inventory.available[seat_index] << " 个。\n";
                continue;
            }

            inventory.available[seat_index] -= selection.seats_required;
            std::cout << "\n购票方案：\n"
                << "乘客类型：" << rail::passenger_type_name(selection.passenger)
                << "（出行时 " << rail::calculate_age(birth_date, visit_date)
                << " 岁）\n"
                << "座位等级：" << rail::seat_class_name(selection.seat) << "\n"
                << "日期类型：" << rail::day_type_name(selection.day) << "\n"
                << "票的类型：" << rail::ticket_type_name(selection.ticket) << "\n"
                << "购票数量：" << selection.quantity << " 张\n"
                << "单张价格：" << money(selection.unit_price) << " 元\n";
            if (selection.quantity >= rail::kGroupThreshold) {
                std::cout << "团体折扣：总价 × " << rail::kGroupPercent << "%\n";
            }
            std::cout << "应付总额：" << money(selection.total_price) << " 元\n"
                << "占用座位：" << selection.seats_required << " 个\n"
                << "购票后余票：" << inventory.available[seat_index]
                << " 个\n";
            continue;
        }

        std::cout << "无效选项，请重新输入。\n";
    }

    return 0;
}
