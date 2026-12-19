// ============================================================
//  高铁票务系统 · Win32 GUI + PNG贴图 + CSV列车时刻表 + 管理端密码
// ============================================================

#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifndef RAIL_SYSTEM_CORE_ONLY
#include <windows.h>
#include <commctrl.h>
#include <objidl.h>
#include <gdiplus.h>
#endif

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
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

#ifndef RAIL_SYSTEM_CORE_ONLY
#ifdef _MSC_VER
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "msimg32.lib")
#pragma comment(lib, "gdiplus.lib")
#endif
#endif

// ============================================================
//  按钮 ID 宏（必须在使用前定义）
// ============================================================
#ifndef RAIL_SYSTEM_CORE_ONLY
#define ID_BTN_USER_MODE   1001
#define ID_BTN_ADMIN_MODE  1002
#define ID_BTN_TIMETABLE   1003
#define ID_BTN_FONT_DOWN   1004
#define ID_BTN_FONT_UP     1005

#define ID_BTN_QFARE       1101
#define ID_BTN_QSTOCK      1102
#define ID_BTN_BUY         1103
#define ID_BTN_MYORDERS    1104
#define ID_BTN_CANCEL      1105

#define ID_BTN_ALLORDERS   1201
#define ID_BTN_QORDER      1202
#define ID_BTN_ADMINBUY    1203
#define ID_BTN_UPDATE      1204
#define ID_BTN_DELETE      1205
#define ID_BTN_ADDSTOCK    1206
#define ID_BTN_SORT        1207
#define ID_BTN_STATS       1208
#define ID_BTN_HOLIDAY     1209

#define ID_LISTVIEW        1301
#endif

// ============================================================
//  业务逻辑 rail
// ============================================================

namespace rail {

    constexpr int kSeatClassCount = 3;
    constexpr int kDayTypeCount = 3;
    constexpr int kTicketTypeCount = 2;
    constexpr int kPassengerTypeCount = 5;

    constexpr int kMaxQuantity = 9;
    constexpr int kGroupThreshold = 5;
    constexpr int kGroupPercent = 95;

    struct Date { int year = 0; int month = 0; int day = 0; };

    bool operator==(const Date& l, const Date& r) noexcept {
        return l.year == r.year && l.month == r.month && l.day == r.day;
    }
    bool operator<(const Date& l, const Date& r) noexcept {
        if (l.year != r.year) return l.year < r.year;
        if (l.month != r.month) return l.month < r.month;
        return l.day < r.day;
    }

    using HolidayCalendar = std::vector<Date>;

    enum class DayType { Normal, Peak, SpecialPeak };
    enum class SeatClass { Second, First, Business };
    enum class PassengerType { Child, Student, Adult, Senior, Preferential };
    enum class TicketType { OneWay, RoundTrip };
    enum class SpecialRequest { None, Preferential };

    struct TicketSelection {
        SeatClass seat = SeatClass::Second;
        PassengerType passenger = PassengerType::Adult;
        DayType day = DayType::Normal;
        TicketType ticket = TicketType::OneWay;
        double unit_price = 0.0;
        double total_price = 0.0;
        int quantity = 1;
        int seats_required = 1;
    };

    constexpr int kMaxInventory = 1000000;

    struct Inventory {
        std::array<int, kSeatClassCount> available{};
        int count(SeatClass s) const {
            int i = (int)s;
            if (i < 0 || i >= kSeatClassCount) return 0;
            return available[(size_t)i];
        }
        bool take(SeatClass s, int n) {
            int i = (int)s;
            if (i < 0 || i >= kSeatClassCount || n <= 0 ||
                available[(size_t)i] < n) return false;
            available[(size_t)i] -= n;
            return true;
        }
        void restore(SeatClass s, int n) {
            int i = (int)s;
            if (i < 0 || i >= kSeatClassCount || n <= 0) return;
            available[(size_t)i] = std::min(available[(size_t)i] + n, kMaxInventory);
        }
        bool replenish(SeatClass s, int n, std::string& err) {
            err.clear();
            int i = (int)s;
            if (i < 0 || i >= kSeatClassCount) { err = "座位等级无效。"; return false; }
            if (n <= 0) { err = "补充数量必须是正整数。"; return false; }
            if (available[(size_t)i] > kMaxInventory - n) {
                err = "补充后余票超过上限。"; return false;
            }
            available[(size_t)i] += n;
            return true;
        }
    };

    bool parse_date(const std::string&, Date&, std::string&);
    std::string format_date(const Date&);
    int calculate_age(const Date&, const Date&);
    DayType classify_day(const Date&, const HolidayCalendar&);
    double ticket_price(SeatClass, DayType, PassengerType, TicketType);
    double round_trip_price(double);
    double order_total_price(double, int);
    bool select_ticket(const Date&, const Date&, SeatClass, TicketType,
        SpecialRequest, TicketSelection&, std::string&,
        const HolidayCalendar&, int = 1);

    const char* seat_class_name(SeatClass);
    const char* seat_class_key(SeatClass);
    const char* passenger_type_name(PassengerType);
    const char* passenger_type_key(PassengerType);
    const char* ticket_type_name(TicketType);
    const char* ticket_type_key(TicketType);
    const char* day_type_name(DayType);
    const char* day_type_key(DayType);

    bool parse_seat_class(const std::string&, SeatClass&);
    bool parse_passenger_type(const std::string&, PassengerType&);
    bool parse_ticket_type(const std::string&, TicketType&);
    bool parse_day_type(const std::string&, DayType&);

    Inventory default_inventory();
}

namespace internal {

    inline std::string trim(const std::string& s) {
        size_t b = 0, e = s.size();
        while (b < e && std::isspace((unsigned char)s[b])) ++b;
        while (e > b && std::isspace((unsigned char)s[e - 1])) --e;
        return s.substr(b, e - b);
    }

    inline bool parseInt(const std::string& text, int& value) {
        std::string s = trim(text);
        if (s.empty()) return false;
        bool neg = false; size_t start = 0;
        if (s[0] == '+' || s[0] == '-') { neg = (s[0] == '-'); start = 1; }
        if (start >= s.size()) return false;
        long long p = 0;
        const char* f = s.data() + start;
        const char* l = s.data() + s.size();
        auto r = std::from_chars(f, l, p);
        if (r.ec != std::errc() || r.ptr != l) return false;
        if (neg) p = -p;
        if (p < INT_MIN || p > INT_MAX) return false;
        value = (int)p;
        return true;
    }

    inline std::vector<std::string> split_csv(const std::string& line) {
        std::vector<std::string> fields;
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
        if (in_quotes) return {};
        fields.push_back(field);
        return fields;
    }

    inline std::string escape_csv(const std::string& field) {
        if (field.find_first_of(",\"\r\n") == std::string::npos) {
            return field;
        }
        std::string escaped = "\"";
        for (char ch : field) {
            if (ch == '"') escaped += '"';
            escaped += ch;
        }
        escaped += '"';
        return escaped;
    }
}

namespace rail {
    namespace {
        constexpr std::array<std::array<double, kSeatClassCount>, kDayTypeCount>
            kPriceTable{ { { 460.0, 760.0, 1420.0 },
                          { 506.0, 836.0, 1562.0 },
                          { 575.0, 950.0, 1775.0 } } };

        constexpr std::array<const char*, kSeatClassCount> kSeatNames{ { "二等座","一等座","商务座" } };
        constexpr std::array<const char*, kSeatClassCount> kSeatKeys{ { "second","first","business" } };
        constexpr std::array<const char*, kPassengerTypeCount> kPassNames{ { "儿童票","学生票","成人票","老年票","优待票" } };
        constexpr std::array<const char*, kPassengerTypeCount> kPassKeys{ { "child","student","adult","senior","preferential" } };
        constexpr std::array<const char*, kTicketTypeCount> kTicketNames{ { "单程票","往返票" } };
        constexpr std::array<const char*, kTicketTypeCount> kTicketKeys{ { "one_way","round_trip" } };

        bool is_leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
        int days_in_month(int y, int m) {
            constexpr std::array<int, 12> d{ 31,28,31,30,31,30,31,31,30,31,30,31 };
            if (m == 2 && is_leap(y)) return 29;
            return d[(size_t)(m - 1)];
        }
        int day_of_week(const Date& dt) {
            static constexpr std::array<int, 12> o{ 0,3,2,5,0,3,5,1,4,6,2,4 };
            int y = dt.year; if (dt.month < 3) --y;
            return (y + y / 4 - y / 100 + y / 400 + o[(size_t)(dt.month - 1)] + dt.day) % 7;
        }
        double round_cents(double v) { return std::round(v * 100.0) / 100.0; }
        double passenger_factor(PassengerType p) {
            switch (p) {
            case PassengerType::Child: return 0.5;
            case PassengerType::Student: return 0.8;
            case PassengerType::Adult: return 1.0;
            case PassengerType::Senior: return 0.7;
            case PassengerType::Preferential: return 0.5;
            }
            return 1.0;
        }
    }

    bool parse_date(const std::string& text, Date& date, std::string& err) {
        std::string d = internal::trim(text);
        if (d.size() == 10 && d[4] == '-' && d[7] == '-') { d.erase(7, 1); d.erase(4, 1); }
        if (d.size() != 8 || !std::all_of(d.begin(), d.end(),
            [](unsigned char c) { return std::isdigit(c) != 0; })) {
            err = "日期必须使用 YYYY-MM-DD 或 YYYYMMDD 格式。"; return false;
        }
        Date p;
        try {
            p.year = std::stoi(d.substr(0, 4));
            p.month = std::stoi(d.substr(4, 2));
            p.day = std::stoi(d.substr(6, 2));
        }
        catch (...) { err = "日期无效。"; return false; }
        if (p.year < 1900 || p.year > 2100 || p.month < 1 || p.month > 12 ||
            p.day < 1 || p.day > days_in_month(p.year, p.month)) {
            err = "日期无效，请检查年月日。"; return false;
        }
        date = p; return true;
    }

    std::string format_date(const Date& d) {
        std::ostringstream s; s.fill('0');
        s.width(4); s << d.year << '-';
        s.width(2); s << d.month << '-';
        s.width(2); s << d.day;
        return s.str();
    }

    int calculate_age(const Date& b, const Date& v) {
        int a = v.year - b.year;
        if (v.month < b.month || (v.month == b.month && v.day < b.day)) --a;
        return a;
    }

    DayType classify_day(const Date& v, const HolidayCalendar& custom) {
        if (std::find(custom.begin(), custom.end(), v) != custom.end())
            return DayType::SpecialPeak;
        bool may = v.month == 5 && v.day >= 1 && v.day <= 5;
        bool nat = v.month == 10 && v.day >= 1 && v.day <= 7;
        if (may || nat) return DayType::SpecialPeak;
        int wd = day_of_week(v);
        bool wk = (wd == 0 || wd == 6);
        bool summer = v.month >= 7 && v.month <= 8;
        return (wk || summer) ? DayType::Peak : DayType::Normal;
    }

    double ticket_price(SeatClass s, DayType d, PassengerType p, TicketType t) {
        double base = kPriceTable[(size_t)d][(size_t)s];
        double single = round_cents(base * passenger_factor(p));
        if (t == TicketType::RoundTrip) return round_trip_price(single);
        return single;
    }

    double round_trip_price(double one) { return round_cents(one * 2.0 * 0.90); }

    double order_total_price(double unit, int q) {
        if (q <= 0) return 0.0;
        double t = round_cents(unit * q);
        if (q >= kGroupThreshold) t = round_cents(t * kGroupPercent / 100.0);
        return t;
    }

    bool select_ticket(const Date& b, const Date& v, SeatClass seat, TicketType ticket,
        SpecialRequest special, TicketSelection& sel, std::string& err,
        const HolidayCalendar& custom, int qty) {
        err.clear();
        if (v < b) { err = "出行日期不能早于出生日期。"; return false; }
        if (qty < 1 || qty > kMaxQuantity) {
            err = "购票数量必须是 1~" + std::to_string(kMaxQuantity) + " 张。"; return false;
        }
        int age = calculate_age(b, v);
        if (age < 0 || age > 120) { err = "乘客年龄必须在 0 到 120 岁之间。"; return false; }

        PassengerType p = PassengerType::Adult;
        if (special == SpecialRequest::Preferential) p = PassengerType::Preferential;
        else if (age < 12) p = PassengerType::Child;
        else if (age <= 24) p = PassengerType::Student;
        else if (age >= 60) p = PassengerType::Senior;

        DayType d = classify_day(v, custom);
        sel.seat = seat;
        sel.passenger = p;
        sel.day = d;
        sel.ticket = ticket;
        sel.unit_price = ticket_price(seat, d, p, ticket);
        sel.quantity = qty;
        sel.total_price = order_total_price(sel.unit_price, qty);
        sel.seats_required = qty * (ticket == TicketType::RoundTrip ? 2 : 1);
        return true;
    }

    const char* seat_class_name(SeatClass s) { return kSeatNames[(size_t)s]; }
    const char* seat_class_key(SeatClass s) { return kSeatKeys[(size_t)s]; }
    const char* passenger_type_name(PassengerType p) { return kPassNames[(size_t)p]; }
    const char* passenger_type_key(PassengerType p) { return kPassKeys[(size_t)p]; }
    const char* ticket_type_name(TicketType t) { return kTicketNames[(size_t)t]; }
    const char* ticket_type_key(TicketType t) { return kTicketKeys[(size_t)t]; }
    const char* day_type_name(DayType d) {
        switch (d) {
        case DayType::Normal: return "平日";
        case DayType::Peak: return "周末/暑运";
        case DayType::SpecialPeak: return "春运/法定节假日";
        }
        return "未知";
    }
    const char* day_type_key(DayType d) {
        switch (d) {
        case DayType::Normal: return "normal";
        case DayType::Peak: return "peak";
        case DayType::SpecialPeak: return "special_peak";
        }
        return "unknown";
    }

    bool parse_seat_class(const std::string& t, SeatClass& s) {
        std::string v = internal::trim(t);
        for (size_t i = 0; i < kSeatClassCount; ++i)
            if (v == kSeatKeys[i] || v == kSeatNames[i]) { s = (SeatClass)i; return true; }
        return false;
    }
    bool parse_passenger_type(const std::string& t, PassengerType& p) {
        std::string v = internal::trim(t);
        for (size_t i = 0; i < kPassengerTypeCount; ++i)
            if (v == kPassKeys[i] || v == kPassNames[i]) { p = (PassengerType)i; return true; }
        return false;
    }
    bool parse_ticket_type(const std::string& t, TicketType& tk) {
        std::string v = internal::trim(t);
        for (size_t i = 0; i < kTicketTypeCount; ++i)
            if (v == kTicketKeys[i] || v == kTicketNames[i]) { tk = (TicketType)i; return true; }
        if (v == "two_day" || v == "二日票" || v == "两日票") {
            tk = TicketType::RoundTrip; return true;
        }
        return false;
    }
    bool parse_day_type(const std::string& t, DayType& d) {
        std::string v = internal::trim(t);
        for (size_t i = 0; i < kDayTypeCount; ++i) {
            DayType c = (DayType)i;
            if (v == day_type_key(c) || v == day_type_name(c)) { d = c; return true; }
        }
        if (v == "周末" || v == "暑运") { d = DayType::Peak; return true; }
        if (v == "节假日" || v == "春运" || v == "法定节假日") { d = DayType::SpecialPeak; return true; }
        return false;
    }

    Inventory default_inventory() {
        Inventory inv; inv.available.fill(100); return inv;
    }
}

// ============================================================
//  rail_system
// ============================================================

namespace rail {

    struct TicketOrder {
        int id = 0;
        std::string passenger_name;
        Date birth_date, travel_date;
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

    class RailTicketSystem {
    public:
        RailTicketSystem(std::string s, std::string o, std::string h)
            : stock_(std::move(s)), order_(std::move(o)), holiday_(std::move(h)),
            inv_(default_inventory()) {
        }

        const std::vector<TicketOrder>& orders() const noexcept { return orders_; }
        const Inventory& inventory() const noexcept { return inv_; }
        const std::string& stock_path() const noexcept { return stock_; }
        const std::string& order_path() const noexcept { return order_; }
        const std::string& holiday_path() const noexcept { return holiday_; }
        const HolidayCalendar& holidays() const noexcept { return holidays_; }
        size_t holiday_count() const noexcept { return holidays_.size(); }
        bool has_holiday_config() const noexcept { return holiday_loaded_; }

        bool load_data(std::string& msg);
        bool save_data(std::string& msg);
        bool initialize_default_data(std::string& msg);

        const TicketOrder* find_by_id(int id) const {
            for (auto& o : orders_) if (o.id == id) return &o;
            return nullptr;
        }
        std::vector<TicketOrder> find_by_passenger_name(const std::string& k) const {
            std::vector<TicketOrder> r;
            for (auto& o : orders_)
                if (o.passenger_name.find(k) != std::string::npos) r.push_back(o);
            return r;
        }

        bool create_order(const std::string&, const Date&, const Date&, SeatClass,
            TicketType, SpecialRequest, int, int&, std::string&);
        bool update_order(int, const std::string&, const Date&, const Date&, SeatClass,
            TicketType, SpecialRequest, int, std::string&);
        bool remove_order(int, std::string&);
        bool add_stock(SeatClass, int, std::string&);
        bool sort_by_price(std::string&);
        SalesStatistics statistics() const;

        bool add_holiday(const Date&, std::string&);
        bool remove_holiday(const Date&, std::string&);
        bool recalculate_orders(int&, std::string&);

    private:
        bool load_inventory(std::string&);
        bool load_holidays(std::string&);
        bool load_orders(std::string&);
        bool save_inventory(std::string&);
        bool save_orders(std::string&);
        bool save_holidays(std::string&);
        bool validate_order_input(const std::string&, const Date&, const Date&, std::string&) const;

        std::string stock_, order_, holiday_;
        Inventory inv_;
        std::vector<TicketOrder> orders_;
        HolidayCalendar holidays_;
        bool holiday_loaded_ = false;
        int next_id_ = 100001;
    };

    namespace {
        constexpr const char* kStockHeader = "seat_class,available";
        constexpr const char* kOrderHeader =
            "id,passenger_name,birth_date,travel_date,seat_class,passenger_type,"
            "ticket_type,quantity,seats_used,day_type,unit_price,total_price";
        constexpr const char* kHolidayHeader = "date";

        bool parse_positive_int(const std::string& t, int& v) {
            if (!internal::parseInt(t, v)) return false;
            return v > 0;
        }
        bool parse_price(const std::string& t, double& p) {
            try {
                std::string n = internal::trim(t);
                size_t c = 0;
                p = std::stod(n, &c);
                return c == n.size() && std::isfinite(p) && p >= 0.0;
            }
            catch (...) { return false; }
        }
        std::string strip_bom(const std::string& line) {
            if (line.size() >= 3 &&
                (unsigned char)line[0] == 0xEF &&
                (unsigned char)line[1] == 0xBB &&
                (unsigned char)line[2] == 0xBF) return line.substr(3);
            return line;
        }
    }

    bool RailTicketSystem::load_data(std::string& msg) {
        Inventory oi = inv_; auto oo = orders_; auto oh = holidays_;
        bool ohl = holiday_loaded_; int oni = next_id_;
        if (!load_inventory(msg) || !load_holidays(msg) || !load_orders(msg)) {
            inv_ = oi; orders_ = oo; holidays_ = oh; holiday_loaded_ = ohl; next_id_ = oni;
            return false;
        }
        msg = holiday_loaded_
            ? "数据加载成功，已加载 " + std::to_string(holidays_.size()) + " 个自定义节假日。"
            : "数据加载成功，未找到节假日配置，使用内置规则。";
        return true;
    }

    bool RailTicketSystem::save_data(std::string& msg) {
        std::string m;
        if (!save_inventory(m)) { msg = m; return false; }
        if (!save_orders(m)) { msg = m; return false; }
        if (!save_holidays(m)) { msg = m; return false; }
        msg = "全部已保存。"; return true;
    }

    bool RailTicketSystem::initialize_default_data(std::string& msg) {
        orders_.clear(); inv_ = default_inventory();
        holidays_.clear(); holiday_loaded_ = true; next_id_ = 100001;
        return save_data(msg);
    }

    bool RailTicketSystem::create_order(
        const std::string& name, const Date& b, const Date& v,
        SeatClass seat, TicketType tk, SpecialRequest sp, int qty,
        int& created_id, std::string& msg) {
        if (!validate_order_input(name, b, v, msg)) return false;
        TicketSelection sel;
        if (!select_ticket(b, v, seat, tk, sp, sel, msg, holidays_, qty)) return false;
        if (inv_.available[(size_t)seat] < sel.seats_required) {
            msg = "创建失败：" + std::string(seat_class_name(seat)) + "余票不足。";
            return false;
        }
        if (!inv_.take(seat, sel.seats_required)) { msg = "库存不足。"; return false; }

        TicketOrder o;
        o.id = next_id_++;
        o.passenger_name = internal::trim(name);
        o.birth_date = b; o.travel_date = v;
        o.age = calculate_age(b, v);
        o.seat = seat; o.passenger = sel.passenger; o.ticket = tk;
        o.quantity = qty; o.seats_used = sel.seats_required;
        o.day_type = sel.day; o.unit_price = sel.unit_price; o.total_price = sel.total_price;
        orders_.push_back(o);
        created_id = o.id;

        std::string sm;
        if (!save_data(sm)) {
            orders_.pop_back(); inv_.restore(seat, o.seats_used); --next_id_;
            msg = "创建失败，无法保存：" + sm; return false;
        }
        std::ostringstream r;
        r << "创建成功：订单号 " << o.id << "，合计 " << std::fixed
            << std::setprecision(2) << o.total_price << " 元。";
        msg = r.str();
        return true;
    }

    bool RailTicketSystem::update_order(
        int id, const std::string& name, const Date& b, const Date& v,
        SeatClass seat, TicketType tk, SpecialRequest sp, int qty, std::string& msg) {
        auto it = std::find_if(orders_.begin(), orders_.end(),
            [id](const TicketOrder& o) { return o.id == id; });
        if (it == orders_.end()) { msg = "未找到订单号 " + std::to_string(id) + "。"; return false; }
        if (!validate_order_input(name, b, v, msg)) return false;

        TicketSelection sel;
        if (!select_ticket(b, v, seat, tk, sp, sel, msg, holidays_, qty)) return false;

        TicketOrder original = *it;
        Inventory oi = inv_;
        inv_.restore(original.seat, original.seats_used);
        if (!inv_.take(seat, sel.seats_required)) {
            inv_ = oi; msg = "余票不足。"; return false;
        }
        it->passenger_name = internal::trim(name);
        it->birth_date = b; it->travel_date = v;
        it->age = calculate_age(b, v);
        it->seat = seat; it->passenger = sel.passenger; it->ticket = tk;
        it->quantity = qty; it->seats_used = sel.seats_required;
        it->day_type = sel.day; it->unit_price = sel.unit_price; it->total_price = sel.total_price;

        std::string sm;
        if (!save_data(sm)) {
            *it = original; inv_ = oi; msg = "保存失败：" + sm; return false;
        }
        msg = "订单已修改。"; return true;
    }

    bool RailTicketSystem::remove_order(int id, std::string& msg) {
        auto it = std::find_if(orders_.begin(), orders_.end(),
            [id](const TicketOrder& o) { return o.id == id; });
        if (it == orders_.end()) { msg = "未找到订单号 " + std::to_string(id) + "。"; return false; }
        size_t idx = (size_t)(it - orders_.begin());
        TicketOrder original = *it;
        Inventory oi = inv_;
        orders_.erase(it);
        inv_.restore(original.seat, original.seats_used);
        std::string sm;
        if (!save_data(sm)) {
            orders_.insert(orders_.begin() + (ptrdiff_t)idx, original);
            inv_ = oi; msg = "保存失败：" + sm; return false;
        }
        msg = "退票成功，座位已退回余票。"; return true;
    }

    bool RailTicketSystem::add_stock(SeatClass seat, int qty, std::string& msg) {
        if (qty <= 0) { msg = "数量必须大于 0。"; return false; }
        Inventory oi = inv_;
        std::string err;
        if (!inv_.replenish(seat, qty, err)) { msg = "补票失败：" + err; return false; }
        std::string sm;
        if (!save_inventory(sm)) { inv_ = oi; msg = "保存失败：" + sm; return false; }
        msg = std::string(seat_class_name(seat)) + " 补票成功。"; return true;
    }

    bool RailTicketSystem::sort_by_price(std::string& msg) {
        if (orders_.empty()) { msg = "当前没有订单。"; return false; }
        std::sort(orders_.begin(), orders_.end(),
            [](const TicketOrder& a, const TicketOrder& b) {
                if (a.total_price == b.total_price) return a.id < b.id;
                return a.total_price < b.total_price;
            });
        if (!save_orders(msg)) return false;
        msg = "已按总价升序排列。"; return true;
    }

    SalesStatistics RailTicketSystem::statistics() const {
        SalesStatistics r;
        r.order_count = (int)orders_.size();
        for (auto& o : orders_) {
            r.ticket_count += o.quantity;
            r.total_revenue += o.total_price;
            r.seat_counts[(size_t)o.seat] += o.quantity;
            r.passenger_counts[(size_t)o.passenger] += o.quantity;
        }
        if (r.ticket_count > 0) r.average_price = r.total_revenue / r.ticket_count;
        return r;
    }

    bool RailTicketSystem::load_inventory(std::string& msg) {
        std::ifstream in(stock_);
        if (!in) { msg = "库存文件不存在：" + stock_; return false; }
        Inventory loaded = default_inventory();
        std::array<bool, kSeatClassCount> seen{};
        std::string line; size_t ln = 0;
        while (std::getline(in, line)) {
            ++ln;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (ln == 1) line = strip_bom(line);
            std::string t = internal::trim(line);
            if (t.empty() || t.front() == '#') continue;
            auto fs = internal::split_csv(line);
            if (!fs.empty() && internal::trim(fs[0]) == "seat_class") continue;
            if (fs.size() != 2) continue;
            SeatClass sc;
            if (!parse_seat_class(fs[0], sc)) continue;
            int q = 0;
            if (!internal::parseInt(fs[1], q) || q < 0 || q > kMaxInventory) continue;
            if (seen[(size_t)sc]) continue;
            seen[(size_t)sc] = true;
            loaded.available[(size_t)sc] = q;
        }
        inv_ = loaded; return true;
    }

    bool RailTicketSystem::load_holidays(std::string& msg) {
        (void)msg;
        std::ifstream in(holiday_);
        if (!in) { holidays_.clear(); holiday_loaded_ = false; return true; }
        HolidayCalendar loaded;
        std::string line; size_t ln = 0;
        while (std::getline(in, line)) {
            ++ln;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (ln == 1) line = strip_bom(line);
            std::string t = internal::trim(line);
            if (t.empty() || t.front() == '#') continue;
            auto fs = internal::split_csv(line);
            if (fs.empty()) continue;
            std::string ds = internal::trim(fs[0]);
            if (ds == "date" || ds == "日期") continue;
            Date h; std::string e;
            if (!parse_date(ds, h, e)) continue;
            if (std::find(loaded.begin(), loaded.end(), h) == loaded.end())
                loaded.push_back(h);
        }
        std::sort(loaded.begin(), loaded.end());
        holidays_ = std::move(loaded);
        holiday_loaded_ = true; return true;
    }

    bool RailTicketSystem::load_orders(std::string& msg) {
        std::ifstream in(order_);
        if (!in) { msg = "订单文件不存在：" + order_; return false; }
        std::vector<TicketOrder> loaded;
        int hi = 100000;
        std::string line; size_t ln = 0;
        while (std::getline(in, line)) {
            ++ln;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (ln == 1) line = strip_bom(line);
            std::string t = internal::trim(line);
            if (t.empty() || t.front() == '#') continue;
            auto fs = internal::split_csv(line);
            if (!fs.empty() && internal::trim(fs[0]) == "id") continue;
            if (fs.size() != 12) continue;
            TicketOrder o;
            if (!parse_positive_int(fs[0], o.id)) continue;
            o.passenger_name = internal::trim(fs[1]);
            std::string e;
            if (!parse_date(fs[2], o.birth_date, e) ||
                !parse_date(fs[3], o.travel_date, e) ||
                !parse_seat_class(fs[4], o.seat) ||
                !parse_passenger_type(fs[5], o.passenger) ||
                !parse_ticket_type(fs[6], o.ticket)) {
                continue;
            }
            if (!parse_positive_int(fs[7], o.quantity) ||
                !parse_positive_int(fs[8], o.seats_used) ||
                !parse_day_type(fs[9], o.day_type) ||
                !parse_price(fs[10], o.unit_price) ||
                !parse_price(fs[11], o.total_price)) {
                continue;
            }
            std::string validation_error;
            if (!validate_order_input(o.passenger_name, o.birth_date, o.travel_date,
                validation_error)) continue;
            SpecialRequest sp = (o.passenger == PassengerType::Preferential)
                ? SpecialRequest::Preferential : SpecialRequest::None;
            TicketSelection sel;
            std::string pe;
            if (!select_ticket(o.birth_date, o.travel_date, o.seat, o.ticket,
                sp, sel, pe, holidays_, o.quantity) || sel.passenger != o.passenger) {
                continue;
            }
            o.age = calculate_age(o.birth_date, o.travel_date);
            o.day_type = sel.day; o.unit_price = sel.unit_price;
            o.total_price = sel.total_price; o.seats_used = sel.seats_required;
            if (std::find_if(loaded.begin(), loaded.end(),
                [&o](const TicketOrder& x) { return x.id == o.id; }) != loaded.end()) {
                continue;
            }
            hi = std::max(hi, o.id);
            loaded.push_back(o);
        }
        orders_ = std::move(loaded);
        next_id_ = hi + 1; return true;
    }

    bool RailTicketSystem::save_inventory(std::string& msg) {
        std::ofstream out(stock_, std::ios::binary | std::ios::trunc);
        if (!out) { msg = "库存保存失败：" + stock_; return false; }
        out << "\xEF\xBB\xBF" << kStockHeader << '\n';
        for (size_t i = 0; i < kSeatClassCount; ++i)
            out << seat_class_key((SeatClass)i) << ',' << inv_.available[i] << '\n';
        out.flush();
        if (!out) { msg = "库存写入失败。"; return false; }
        return true;
    }

    bool RailTicketSystem::save_orders(std::string& msg) {
        std::ofstream out(order_, std::ios::binary | std::ios::trunc);
        if (!out) { msg = "订单保存失败：" + order_; return false; }
        out << "\xEF\xBB\xBF" << kOrderHeader << '\n'
            << std::fixed << std::setprecision(2);
        for (auto& o : orders_) {
            out << o.id << ',' << internal::escape_csv(o.passenger_name) << ','
                << format_date(o.birth_date) << ',' << format_date(o.travel_date) << ','
                << seat_class_key(o.seat) << ',' << passenger_type_key(o.passenger) << ','
                << ticket_type_key(o.ticket) << ',' << o.quantity << ',' << o.seats_used << ','
                << day_type_key(o.day_type) << ',' << o.unit_price << ',' << o.total_price << '\n';
        }
        out.flush();
        if (!out) { msg = "订单写入失败。"; return false; }
        return true;
    }

    bool RailTicketSystem::validate_order_input(
        const std::string& name, const Date& b, const Date& v, std::string& msg) const {
        std::string n = internal::trim(name);
        if (n.empty()) { msg = "乘客姓名不能为空。"; return false; }
        if (n.size() > 40 || n.find(',') != std::string::npos) {
            msg = "姓名最多 40 字符且不能含英文逗号。"; return false;
        }
        if (v < b) { msg = "出行日期不能早于出生日期。"; return false; }
        return true;
    }

    bool RailTicketSystem::add_holiday(const Date& d, std::string& msg) {
        if (std::find(holidays_.begin(), holidays_.end(), d) != holidays_.end()) {
            msg = format_date(d) + " 已在高峰日列表中。"; return false;
        }
        HolidayCalendar o = holidays_;
        holidays_.push_back(d);
        std::sort(holidays_.begin(), holidays_.end());
        std::string sm;
        if (!save_holidays(sm)) { holidays_ = o; msg = "添加失败：" + sm; return false; }
        msg = "已把 " + format_date(d) + " 设为高峰日。";
        int ch = 0; std::string rm;
        if (!recalculate_orders(ch, rm)) {
            holidays_ = o;
            std::string rollback;
            save_holidays(rollback);
            msg = "添加失败：订单重算未保存（" + rm + "）。";
            return false;
        }
        if (ch > 0) msg += " 重算 " + std::to_string(ch) + " 条订单。";
        return true;
    }

    bool RailTicketSystem::remove_holiday(const Date& d, std::string& msg) {
        auto it = std::find(holidays_.begin(), holidays_.end(), d);
        if (it == holidays_.end()) { msg = format_date(d) + " 不在列表中。"; return false; }
        HolidayCalendar o = holidays_;
        holidays_.erase(it);
        std::string sm;
        if (!save_holidays(sm)) { holidays_ = o; msg = "删除失败：" + sm; return false; }
        msg = "已移出 " + format_date(d) + "。";
        int ch = 0; std::string rm;
        if (!recalculate_orders(ch, rm)) {
            holidays_ = o;
            std::string rollback;
            save_holidays(rollback);
            msg = "删除失败：订单重算未保存（" + rm + "）。";
            return false;
        }
        if (ch > 0) msg += " 重算 " + std::to_string(ch) + " 条订单。";
        return true;
    }

    bool RailTicketSystem::recalculate_orders(int& changed, std::string& msg) {
        const std::vector<TicketOrder> original_orders = orders_;
        changed = 0; bool dirty = false;
        for (auto& o : orders_) {
            SpecialRequest sp = (o.passenger == PassengerType::Preferential)
                ? SpecialRequest::Preferential : SpecialRequest::None;
            TicketSelection sel; std::string pe;
            if (!select_ticket(o.birth_date, o.travel_date, o.seat, o.ticket,
                sp, sel, pe, holidays_, o.quantity)) {
                msg = "重算订单 " + std::to_string(o.id) + " 失败：" + pe; return false;
            }
            if (sel.day != o.day_type || sel.unit_price != o.unit_price ||
                sel.total_price != o.total_price) {
                ++changed; dirty = true;
            }
            o.day_type = sel.day; o.unit_price = sel.unit_price;
            o.total_price = sel.total_price; o.seats_used = sel.seats_required;
        }
        if (dirty) {
            std::string sm;
            if (!save_orders(sm)) {
                orders_ = original_orders;
                msg = sm;
                return false;
            }
        }
        msg = "订单票价已重算。"; return true;
    }

    bool RailTicketSystem::save_holidays(std::string& msg) {
        std::ofstream out(holiday_, std::ios::binary | std::ios::trunc);
        if (!out) { msg = "高峰日保存失败。"; return false; }
        out << "\xEF\xBB\xBF" << kHolidayHeader << '\n';
        for (auto& h : holidays_) out << format_date(h) << '\n';
        out.flush();
        if (!out) { msg = "高峰日写入失败。"; return false; }
        return true;
    }
}

#ifndef RAIL_SYSTEM_CORE_ONLY

// ============================================================
//  GUI 层
// ============================================================

namespace ui {

    constexpr const wchar_t* kAdminPassword = L"admin123"; // 管理端密码，可修改
    constexpr int kDefaultFontSize = 19;
    constexpr int kMinFontSize = 14;
    constexpr int kMaxFontSize = 26;
    constexpr int kFontStep = 2;
    constexpr const char* kUiSettingsPath = "data/ui_settings.ini";

    std::wstring W(const std::string& s) {
        if (s.empty()) return L"";
        int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
        std::wstring w((size_t)len, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], len);
        return w;
    }
    std::string U8(const std::wstring& w) {
        if (w.empty()) return "";
        int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(),
            nullptr, 0, nullptr, nullptr);
        std::string s((size_t)len, '\0');
        WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], len,
            nullptr, nullptr);
        return s;
    }

    std::string GetText(HWND h) {
        int n = GetWindowTextLengthW(h);
        if (n <= 0) return "";
        std::wstring w((size_t)n + 1, L'\0');
        GetWindowTextW(h, &w[0], n + 1);
        w.resize((size_t)n);
        return U8(w);
    }
    void SetText(HWND h, const std::string& s) { SetWindowTextW(h, W(s).c_str()); }

    std::string Money(double v) {
        std::ostringstream s;
        s << std::fixed << std::setprecision(2) << v;
        return s.str();
    }

    void ShowError(HWND parent, const std::string& msg) {
        MessageBoxW(parent, W(msg).c_str(), L"错误", MB_OK | MB_ICONERROR);
    }
    void ShowInfo(HWND parent, const std::string& msg) {
        MessageBoxW(parent, W(msg).c_str(), L"提示", MB_OK | MB_ICONINFORMATION);
    }
    bool Confirm(HWND parent, const std::string& msg) {
        return MessageBoxW(parent, W(msg).c_str(), L"确认",
            MB_YESNO | MB_ICONQUESTION) == IDYES;
    }

    // ---------- 位图/图标资源 ----------
    struct SkinBitmaps {
        HBITMAP btnNormal = nullptr;
        HBITMAP btnHover = nullptr;
        HBITMAP btnDown = nullptr;
        HBITMAP btnActive = nullptr;
        HBITMAP banner = nullptr;
        HBITMAP background = nullptr;
        HBITMAP icon = nullptr;
        HBITMAP watermark = nullptr;
        HBITMAP logo = nullptr;
        int btnW = 64, btnH = 32;
        int bannerW = 900, bannerH = 64;
        int bgW = 64, bgH = 64;
        int iconW = 64, iconH = 64;
        HICON hIconBig = nullptr;
        HICON hIconSmall = nullptr;
    } skins;

    struct AppState {
        rail::RailTicketSystem* sys = nullptr;
        HWND hwndMain = nullptr;
        HWND hwndList = nullptr;
        HWND hwndUserBtn = nullptr;
        HWND hwndAdminBtn = nullptr;
        HWND hwndTimetableBtn = nullptr;
        HWND hwndFontDown = nullptr;
        HWND hwndFontUp = nullptr;
        HWND hoverBtn = nullptr;
        int mode = 0;
        int fontSize = kDefaultFontSize;
        std::vector<HWND> userBtns;
        std::vector<HWND> adminBtns;
        HFONT font = nullptr;
        HFONT titleFont = nullptr;
        std::wstring statusText;
    } g;

    HFONT CreateUiFont(int pixel_size, int weight) {
        return CreateFontW(-pixel_size, 0, 0, 0, weight, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
    }

    void RecreateUiFonts() {
        if (g.font) DeleteObject(g.font);
        if (g.titleFont) DeleteObject(g.titleFont);
        g.font = CreateUiFont(g.fontSize, FW_NORMAL);
        g.titleFont = CreateUiFont(g.fontSize + 8, FW_BOLD);
    }

    BOOL CALLBACK ApplyFontProc(HWND child, LPARAM font) {
        SendMessageW(child, WM_SETFONT, (WPARAM)font, TRUE);
        return TRUE;
    }

    void LoadUiSettings() {
        g.fontSize = kDefaultFontSize;
        std::ifstream in(kUiSettingsPath);
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const std::size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            if (internal::trim(line.substr(0, eq)) != "font_size") continue;
            int value = 0;
            if (internal::parseInt(line.substr(eq + 1), value)) {
                g.fontSize = std::max(kMinFontSize, std::min(kMaxFontSize, value));
            }
            break;
        }
    }

    void SaveUiSettings() {
        std::ofstream out(kUiSettingsPath, std::ios::binary | std::ios::trunc);
        if (out) out << "font_size=" << g.fontSize << '\n';
    }

    int FontLayoutMetric(int base) {
        return MulDiv(base, std::max(g.fontSize, kDefaultFontSize), kDefaultFontSize);
    }

    struct LayoutMetrics {
        int headerHeight = 0;
        int statusTop = 0;
        int statusHeight = 0;
        int contentTop = 0;
        int sidebarWidth = 0;
        int navHeight = 0;
        int navGap = 0;
        int modeX = 0;
        int modeY = 0;
        int modeWidth = 0;
        int modeHeight = 0;
        int modeGap = 0;
        int titleX = 0;
        int titleHeight = 0;
        int logoSize = 0;
        int logoY = 0;
        int fontButtonWidth = 0;
        int fontButtonHeight = 0;
    };

    LayoutMetrics GetLayoutMetrics() {
        LayoutMetrics m;
        m.headerHeight = std::max(64, g.fontSize * 2 + 26);
        m.statusTop = m.headerHeight + 4;
        m.statusHeight = std::max(28, g.fontSize + 10);
        m.contentTop = m.statusTop + m.statusHeight + 8;
        m.sidebarWidth = std::max(220, g.fontSize * 8 + 20);
        m.navHeight = std::max(34, g.fontSize + 10);
        m.navGap = std::max(8, g.fontSize - 16);
        m.modeWidth = std::max(98, g.fontSize * 4 + 10);
        m.modeHeight = std::max(32, g.fontSize + 8);
        m.modeGap = std::max(6, g.fontSize / 3);
        m.modeY = (m.headerHeight - m.modeHeight) / 2;
        m.logoSize = std::max(48, g.fontSize + 28);
        m.logoY = (m.headerHeight - m.logoSize) / 2;
        m.modeX = skins.logo
            ? 12 + m.logoSize + 8
            : 14;
        m.titleX = m.modeX + m.modeWidth * 2 + m.modeGap +
            (skins.logo ? 10 : 20);
        m.titleHeight = std::max(36, g.fontSize + 16);
        m.fontButtonWidth = std::max(42, g.fontSize + 20);
        m.fontButtonHeight = std::max(24, m.statusHeight - 4);
        return m;
    }

    inline uint32_t ARGB(uint8_t a, uint8_t r, uint8_t g, uint8_t b) {
        return ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    }
    inline uint8_t GetA(uint32_t c) { return (uint8_t)(c >> 24); }
    inline uint8_t GetR(uint32_t c) { return (uint8_t)((c >> 16) & 0xFF); }
    inline uint8_t GetG(uint32_t c) { return (uint8_t)((c >> 8) & 0xFF); }
    inline uint8_t GetB(uint32_t c) { return (uint8_t)(c & 0xFF); }

    float RoundedAlpha(int x, int y, int w, int h, float radius) {
        float cx = x + 0.5f, cy = y + 0.5f;
        float cxx = (cx < radius) ? radius : ((cx > w - radius) ? w - radius : cx);
        float cyy = (cy < radius) ? radius : ((cy > h - radius) ? h - radius : cy);
        float d = std::sqrt((cx - cxx) * (cx - cxx) + (cy - cyy) * (cy - cyy));
        float a = radius - d + 0.5f;
        if (a <= 0.0f) return 0.0f;
        if (a >= 1.0f) return 1.0f;
        return a;
    }

    bool SaveBmp32(const std::string& path, int w, int h, const std::vector<uint32_t>& px) {
        std::ofstream f(path, std::ios::binary);
        if (!f) return false;
        uint32_t imgSize = (uint32_t)(w * h * 4);
        BITMAPFILEHEADER bf{};
        bf.bfType = 0x4D42;
        bf.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
        bf.bfSize = bf.bfOffBits + imgSize;
        BITMAPINFOHEADER bi{};
        bi.biSize = sizeof(BITMAPINFOHEADER);
        bi.biWidth = w;
        bi.biHeight = h;
        bi.biPlanes = 1;
        bi.biBitCount = 32;
        bi.biCompression = BI_RGB;
        bi.biSizeImage = imgSize;
        f.write((const char*)&bf, sizeof(bf));
        f.write((const char*)&bi, sizeof(bi));
        for (int y = h - 1; y >= 0; --y)
            f.write((const char*)&px[(size_t)y * w], w * 4);
        return (bool)f;
    }

    bool LoadBmpFile(const std::string& path, HBITMAP& outHbm, int& outW, int& outH) {
        outHbm = nullptr; outW = outH = 0;
        std::ifstream f(path, std::ios::binary);
        if (!f) return false;
        BITMAPFILEHEADER bf{}; BITMAPINFOHEADER bi{};
        f.read((char*)&bf, sizeof(bf));
        f.read((char*)&bi, sizeof(bi));
        if (bf.bfType != 0x4D42) return false;
        if (bi.biBitCount != 24 && bi.biBitCount != 32) return false;
        if (bi.biCompression != BI_RGB) return false;
        int w = bi.biWidth;
        int h = std::abs(bi.biHeight);
        bool topDown = bi.biHeight < 0;
        int bpp = bi.biBitCount;
        size_t stride = (((size_t)bpp * w + 31) / 32) * 4;
        f.seekg(bf.bfOffBits, std::ios::beg);
        std::vector<uint8_t> raw(stride * h);
        f.read((char*)raw.data(), (std::streamsize)raw.size());
        if (!f) return false;

        bool hasAlpha = (bpp == 32);
        if (hasAlpha) {
            hasAlpha = false;
            for (int y = 0; y < h && !hasAlpha; ++y) {
                const uint8_t* row = &raw[(size_t)y * stride];
                for (int x = 0; x < w; ++x)
                    if (row[x * 4 + 3] != 0) { hasAlpha = true; break; }
            }
        }

        BITMAPINFO dib{};
        dib.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        dib.bmiHeader.biWidth = w;
        dib.bmiHeader.biHeight = -h;
        dib.bmiHeader.biPlanes = 1;
        dib.bmiHeader.biBitCount = 32;
        dib.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HDC screen = GetDC(nullptr);
        HBITMAP hbm = CreateDIBSection(screen, &dib, DIB_RGB_COLORS, &bits, nullptr, 0);
        ReleaseDC(nullptr, screen);
        if (!hbm || !bits) {
            if (hbm) DeleteObject(hbm);
            return false;
        }

        uint32_t* dst = (uint32_t*)bits;
        for (int y = 0; y < h; ++y) {
            int sy = topDown ? y : (h - 1 - y);
            const uint8_t* row = &raw[(size_t)sy * stride];
            for (int x = 0; x < w; ++x) {
                int step = bpp / 8;
                uint8_t b = row[x * step + 0];
                uint8_t g = row[x * step + 1];
                uint8_t r = row[x * step + 2];
                uint8_t a = hasAlpha ? row[x * step + 3] : 255;
                if (hasAlpha && a < 255) {
                    r = (uint8_t)(r * a / 255);
                    g = (uint8_t)(g * a / 255);
                    b = (uint8_t)(b * a / 255);
                }
                dst[(size_t)y * w + x] = ARGB(a, r, g, b);
            }
        }
        outHbm = hbm; outW = w; outH = h; return true;
    }

    // ---------- PNG 加载（GDI+）----------
    HBITMAP CreateDibFromPng(const wchar_t* path, int reqW = 0, int reqH = 0) {
        Gdiplus::Bitmap src(path);
        if (src.GetLastStatus() != Gdiplus::Ok) return nullptr;
        int w = reqW > 0 ? reqW : (int)src.GetWidth();
        int h = reqH > 0 ? reqH : (int)src.GetHeight();
        if (w <= 0 || h <= 0) return nullptr;

        Gdiplus::Bitmap bmp(w, h, PixelFormat32bppPARGB);
        Gdiplus::Graphics gr(&bmp);
        gr.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        gr.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        gr.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
        gr.Clear(Gdiplus::Color(0, 0, 0, 0));
        gr.DrawImage(&src, 0, 0, w, h);

        Gdiplus::Rect rc(0, 0, w, h);
        Gdiplus::BitmapData data{};
        if (bmp.LockBits(&rc, Gdiplus::ImageLockModeRead,
            PixelFormat32bppPARGB, &data) != Gdiplus::Ok)
            return nullptr;

        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;

        void* bits = nullptr;
        HDC screen = GetDC(nullptr);
        HBITMAP hbm = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        ReleaseDC(nullptr, screen);

        if (hbm && bits) {
            const BYTE* base = (const BYTE*)data.Scan0;
            BYTE* dst = (BYTE*)bits;
            int stride = data.Stride;
            for (int y = 0; y < h; ++y) {
                const BYTE* row = (stride >= 0)
                    ? base + (ptrdiff_t)y * stride
                    : base + (ptrdiff_t)(h - 1 - y) * (-stride);
                memcpy(dst + (size_t)y * w * 4, row, (size_t)w * 4);
            }
        } else if (hbm) {
            DeleteObject(hbm);
            hbm = nullptr;
        }
        bmp.UnlockBits(&data);
        return hbm;
    }

    HICON CreateIconFromPng(const wchar_t* path, int size) {
        HBITMAP color = CreateDibFromPng(path, size, size);
        if (!color) return nullptr;
        HBITMAP mask = CreateBitmap(size, size, 1, 1, nullptr);
        ICONINFO ii{};
        ii.fIcon = TRUE;
        ii.hbmColor = color;
        ii.hbmMask = mask;
        HICON icon = CreateIconIndirect(&ii);
        DeleteObject(color);
        DeleteObject(mask);
        return icon;
    }

    std::vector<uint32_t> MakeButtonPixels(uint32_t topCol, uint32_t botCol, uint32_t borderCol) {
        int w = 64, h = 32;
        std::vector<uint32_t> px((size_t)w * h, 0);
        for (int y = 0; y < h; ++y) {
            float t = (float)y / (h - 1);
            for (int x = 0; x < w; ++x) {
                float aa = RoundedAlpha(x, y, w, h, 9.0f);
                if (aa <= 0.0f) continue;
                uint8_t r = (uint8_t)(GetR(topCol) * (1 - t) + GetR(botCol) * t);
                uint8_t g = (uint8_t)(GetG(topCol) * (1 - t) + GetG(botCol) * t);
                uint8_t b = (uint8_t)(GetB(topCol) * (1 - t) + GetB(botCol) * t);

                float cx = x + 0.5f, cy = y + 0.5f;
                float cxx = (cx < 9.0f) ? 9.0f : ((cx > w - 9.0f) ? w - 9.0f : cx);
                float cyy = (cy < 9.0f) ? 9.0f : ((cy > h - 9.0f) ? h - 9.0f : cy);
                float d = std::sqrt((cx - cxx) * (cx - cxx) + (cy - cyy) * (cy - cyy));
                if (d > 9.0f - 1.3f) {
                    r = GetR(borderCol); g = GetG(borderCol); b = GetB(borderCol);
                }
                else if (y <= 2) {
                    float hl = (3 - y) / 3.0f * 0.35f;
                    r = (uint8_t)(r + (255 - r) * hl);
                    g = (uint8_t)(g + (255 - g) * hl);
                    b = (uint8_t)(b + (255 - b) * hl);
                }
                uint8_t a = (uint8_t)(aa * 255.0f + 0.5f);
                px[(size_t)y * w + x] = ARGB(a, r, g, b);
            }
        }
        return px;
    }

    std::vector<uint32_t> MakeBannerPixels(int w, int h) {
        std::vector<uint32_t> px((size_t)w * h, 0);
        for (int y = 0; y < h; ++y) {
            float ty = (float)y / (h - 1);
            for (int x = 0; x < w; ++x) {
                float tx = (float)x / (w - 1);
                uint8_t r = (uint8_t)(11 + tx * 8);
                uint8_t g = (uint8_t)(58 + tx * 68 - ty * 12);
                uint8_t b = (uint8_t)(108 + tx * 80 - ty * 16);
                px[(size_t)y * w + x] = ARGB(255, r, g, b);
            }
        }
        auto blend = [&](int x, int y, uint8_t r, uint8_t g, uint8_t b, float alpha) {
            if (x < 0 || y < 0 || x >= w || y >= h) return;
            uint32_t& c = px[(size_t)y * w + x];
            float inv = 1.0f - alpha;
            uint8_t nr = (uint8_t)(GetR(c) * inv + r * alpha);
            uint8_t ng = (uint8_t)(GetG(c) * inv + g * alpha);
            uint8_t nb = (uint8_t)(GetB(c) * inv + b * alpha);
            c = ARGB(255, nr, ng, nb);
            };
        for (int i = 0; i < 6; ++i) {
            int sy = 14 + i * 7;
            for (int x = 560 + i * 15; x < 690 + i * 10; ++x)
                blend(x, sy, 180, 230, 255, 0.25f);
        }
        for (int x = 620; x < w - 10; ++x) {
            blend(x, 52, 200, 235, 255, 0.55f);
            blend(x, 57, 150, 210, 250, 0.35f);
        }
        for (int x = 660; x < 885; ++x) {
            float nose = 0.0f;
            if (x > 810) nose = (float)(x - 810) / 75.0f;
            int top = 20 + (int)(nose * nose * 16.0f);
            int bot = 48 - (int)(nose * 8.0f);
            for (int y = top; y <= bot; ++y) {
                uint8_t shade = (uint8_t)(235 - (y - top) * 2);
                blend(x, y, shade, (uint8_t)std::min(255, shade + 8), 255, 0.96f);
            }
            for (int y = 36; y <= 39; ++y)
                if (y >= top && y <= bot) blend(x, y, 0, 120, 210, 0.85f);
            if (x >= 858 && x <= 872)
                for (int y = 40; y <= 44; ++y)
                    if (y >= top && y <= bot) blend(x, y, 255, 245, 170, 0.95f);
            if (x >= 812 && x <= 846)
                for (int y = 23; y <= 32; ++y)
                    if (y >= top && y <= bot) blend(x, y, 18, 40, 70, 0.92f);
        }
        return px;
    }

    std::vector<uint32_t> MakeBackgroundPixels(int w, int h) {
        std::vector<uint32_t> px((size_t)w * h, 0);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                uint8_t c = (uint8_t)(240 - ((x + y) % 8 == 0 ? 4 : 0));
                px[(size_t)y * w + x] = ARGB(255, c, (uint8_t)(c + 4), (uint8_t)(c + 10));
            }
        return px;
    }

    std::vector<uint32_t> MakeIconPixels(int w, int h) {
        std::vector<uint32_t> px((size_t)w * h, 0);
        for (int y = 0; y < h; ++y) {
            float t = (float)y / (h - 1);
            for (int x = 0; x < w; ++x) {
                float aa = RoundedAlpha(x, y, w, h, 14.0f);
                if (aa <= 0) continue;
                uint8_t r = (uint8_t)(25 * (1 - t) + 10 * t);
                uint8_t g = (uint8_t)(118 * (1 - t) + 58 * t);
                uint8_t b = (uint8_t)(210 * (1 - t) + 120 * t);
                uint8_t a = (uint8_t)(aa * 255.0f);
                px[(size_t)y * w + x] = ARGB(a, r, g, b);
            }
        }
        auto put = [&](int x, int y, uint32_t col) {
            if (x >= 0 && y >= 0 && x < w && y < h) px[(size_t)y * w + x] = col;
            };
        for (int y = 18; y <= 46; ++y) {
            int half = (y < 34) ? 14 : (46 - y);
            if (half < 3) continue;
            for (int x = 32 - half; x <= 32 + half; ++x)
                put(x, y, ARGB(255, 245, 250, 255));
        }
        for (int y = 22; y <= 29; ++y)
            for (int x = 24; x <= 40; ++x)
                put(x, y, ARGB(255, 20, 45, 80));
        put(23, 40, ARGB(255, 255, 230, 120));
        put(41, 40, ARGB(255, 255, 230, 120));
        return px;
    }

    void GenerateDefaultAssets() {
        std::error_code ec;
        std::filesystem::create_directories("assets", ec);

        auto ensure = [](const std::string& path, int w, int h, const std::vector<uint32_t>& px) {
            std::error_code e;
            if (!std::filesystem::exists(path, e))
                SaveBmp32(path, w, h, px);
            };

        ensure("assets/btn_normal.bmp", 64, 32,
            MakeButtonPixels(ARGB(255, 255, 255, 255), ARGB(255, 232, 241, 250), ARGB(255, 168, 192, 218)));
        ensure("assets/btn_hover.bmp", 64, 32,
            MakeButtonPixels(ARGB(255, 238, 248, 255), ARGB(255, 198, 228, 252), ARGB(255, 66, 165, 245)));
        ensure("assets/btn_down.bmp", 64, 32,
            MakeButtonPixels(ARGB(255, 160, 210, 248), ARGB(255, 100, 181, 246), ARGB(255, 25, 118, 210)));
        ensure("assets/btn_active.bmp", 64, 32,
            MakeButtonPixels(ARGB(255, 33, 150, 243), ARGB(255, 13, 71, 161), ARGB(255, 10, 55, 130)));
        ensure("assets/banner.bmp", 900, 64, MakeBannerPixels(900, 64));
        ensure("assets/background.bmp", 64, 64, MakeBackgroundPixels(64, 64));
        ensure("assets/icon.bmp", 64, 64, MakeIconPixels(64, 64));

        // 列车时刻表默认 CSV
        std::string tt = "data/timetable.csv";
        if (!std::filesystem::exists(tt, ec)) {
            std::ofstream out(tt, std::ios::binary | std::ios::trunc);
            if (out) {
                out << "\xEF\xBB\xBF";
                out << "车次,出发站,到达站,发车时间,到达时间,历时,二等座,一等座,商务座\n";
                out << "G1,北京南,上海虹桥,09:00,13:28,4小时28分,553,933,1748\n";
                out << "G3,北京南,上海虹桥,14:00,18:29,4小时29分,553,933,1748\n";
                out << "G7,北京南,上海虹桥,10:00,14:35,4小时35分,553,933,1748\n";
                out << "G101,北京南,南京南,06:36,10:40,4小时04分,443,748,1398\n";
                out << "G1371,上海虹桥,广州南,07:22,14:25,7小时03分,793,1302,2496\n";
                out << "D311,北京南,上海,21:16,09:10,11小时54分,309,494,0\n";
                out << "C2001,天津,北京南,07:00,07:30,0小时30分,54,88,174\n";
            }
        }
    }

    void LoadSkins() {
        LoadBmpFile("assets/btn_normal.bmp", skins.btnNormal, skins.btnW, skins.btnH);
        LoadBmpFile("assets/btn_hover.bmp", skins.btnHover, skins.btnW, skins.btnH);
        LoadBmpFile("assets/btn_down.bmp", skins.btnDown, skins.btnW, skins.btnH);
        LoadBmpFile("assets/btn_active.bmp", skins.btnActive, skins.btnW, skins.btnH);
        LoadBmpFile("assets/banner.bmp", skins.banner, skins.bannerW, skins.bannerH);
        LoadBmpFile("assets/background.bmp", skins.background, skins.bgW, skins.bgH);
        LoadBmpFile("assets/icon.bmp", skins.icon, skins.iconW, skins.iconH);

        // 外部 PNG 优先：任务栏 / 窗口左上角图标
        int bigSize = GetSystemMetrics(SM_CXICON);
        int smallSize = GetSystemMetrics(SM_CXSMICON);
        if (bigSize <= 0) bigSize = 32;
        if (smallSize <= 0) smallSize = 16;
        HICON pngBig = CreateIconFromPng(L"assets/icon.png", bigSize);
        HICON pngSmall = CreateIconFromPng(L"assets/icon.png", smallSize);
        if (pngBig) {
            if (skins.hIconBig) DestroyIcon(skins.hIconBig);
            skins.hIconBig = pngBig;
        }
        if (pngSmall) {
            if (skins.hIconSmall) DestroyIcon(skins.hIconSmall);
            skins.hIconSmall = pngSmall;
        }

        // 回退：用生成的 BMP 图标
        if (!skins.hIconBig && skins.icon) {
            HBITMAP mask = CreateBitmap(skins.iconW, skins.iconH, 1, 1, nullptr);
            ICONINFO ii{};
            ii.fIcon = TRUE; ii.hbmMask = mask; ii.hbmColor = skins.icon;
            skins.hIconBig = CreateIconIndirect(&ii);
            DeleteObject(mask);
        }
        if (!skins.hIconSmall && skins.hIconBig)
            skins.hIconSmall = (HICON)CopyImage(skins.hIconBig, IMAGE_ICON, smallSize, smallSize, 0);

        // 界面左上角 Logo：优先 assets/logo.png，其次 assets/icon.png
        HBITMAP logo = CreateDibFromPng(L"assets/logo.png", 48, 48);
        if (!logo) logo = CreateDibFromPng(L"assets/icon.png", 48, 48);
        skins.logo = logo;
    }

    void DrawBitmapAlpha(HDC hdc, int x, int y, int w, int h, HBITMAP hbm,
        BYTE alpha = 255, int srcX = 0, int srcY = 0,
        int srcW = 0, int srcH = 0) {
        if (!hbm) return;
        BITMAP bm{};
        GetObjectW(hbm, sizeof(bm), &bm);
        if (srcW <= 0) srcW = bm.bmWidth;
        if (srcH <= 0) srcH = bm.bmHeight;
        HDC mem = CreateCompatibleDC(hdc);
        HBITMAP old = (HBITMAP)SelectObject(mem, hbm);
        BLENDFUNCTION bf{ AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA };
        AlphaBlend(hdc, x, y, w, h, mem, srcX, srcY, srcW, srcH, bf);
        SelectObject(mem, old);
        DeleteDC(mem);
    }

    void DrawNineSlice(HDC hdc, const RECT& r, HBITMAP hbm, int sw, int sh) {
        if (!hbm) return;
        int dw = r.right - r.left, dh = r.bottom - r.top;
        if (dw <= 0 || dh <= 0) return;
        if (dw < 20 || dh < 20 || sw < 20 || sh < 20) {
            DrawBitmapAlpha(hdc, r.left, r.top, dw, dh, hbm);
            return;
        }
        int m = 10;
        int sx[4] = { 0, m, sw - m, sw };
        int sy[4] = { 0, m, sh - m, sh };
        int dx[4] = { r.left, r.left + m, r.right - m, r.right };
        int dy[4] = { r.top, r.top + m, r.bottom - m, r.bottom };
        HDC mem = CreateCompatibleDC(hdc);
        HBITMAP old = (HBITMAP)SelectObject(mem, hbm);
        BLENDFUNCTION bf{ AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        for (int j = 0; j < 3; ++j)
            for (int i = 0; i < 3; ++i) {
                int w = dx[i + 1] - dx[i], h = dy[j + 1] - dy[j];
                int sww = sx[i + 1] - sx[i], shh = sy[j + 1] - sy[j];
                if (w > 0 && h > 0 && sww > 0 && shh > 0)
                    AlphaBlend(hdc, dx[i], dy[j], w, h, mem,
                        sx[i], sy[j], sww, shh, bf);
            }
        SelectObject(mem, old);
        DeleteDC(mem);
    }

    void DrawOwnerButton(const DRAWITEMSTRUCT* dis) {
        if (!dis || dis->CtlType != ODT_BUTTON) return;
        int id = (int)dis->CtlID;
        bool isMode = (id == ID_BTN_USER_MODE || id == ID_BTN_ADMIN_MODE);
        bool active = isMode && ((id == ID_BTN_USER_MODE && g.mode == 1) ||
            (id == ID_BTN_ADMIN_MODE && g.mode == 2));
        bool pressed = (dis->itemState & ODS_SELECTED) != 0;
        bool disabled = (dis->itemState & ODS_DISABLED) != 0;
        bool hover = (dis->hwndItem == g.hoverBtn);

        HBITMAP bmp = active ? skins.btnActive
            : (pressed ? skins.btnDown
                : (hover ? skins.btnHover : skins.btnNormal));
        if (bmp)
            DrawNineSlice(dis->hDC, dis->rcItem, bmp, skins.btnW, skins.btnH);
        else
            FillRect(dis->hDC, &dis->rcItem, (HBRUSH)(COLOR_BTNFACE + 1));

        wchar_t buf[128]{};
        GetWindowTextW(dis->hwndItem, buf, 128);
        HFONT oldF = (HFONT)SelectObject(dis->hDC, g.font);
        SetBkMode(dis->hDC, TRANSPARENT);
        COLORREF col = (active || pressed) ? RGB(255, 255, 255) : RGB(25, 45, 75);
        if (disabled) col = RGB(150, 160, 170);
        SetTextColor(dis->hDC, col);
        RECT tr = dis->rcItem;
        DrawTextW(dis->hDC, buf, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(dis->hDC, oldF);
    }

    void SetHoverButton(HWND btn) {
        if (g.hoverBtn == btn) return;
        HWND old = g.hoverBtn;
        g.hoverBtn = btn;
        if (old) InvalidateRect(old, nullptr, TRUE);
        if (btn) InvalidateRect(btn, nullptr, TRUE);
    }

    struct DialogScaleInfo {
        HWND parent = nullptr;
        int percent = 100;
    };

    BOOL CALLBACK ScaleDialogChildProc(HWND child, LPARAM param) {
        auto* info = reinterpret_cast<DialogScaleInfo*>(param);
        if (!info || GetParent(child) != info->parent) return TRUE;
        RECT rc{};
        if (!GetWindowRect(child, &rc)) return TRUE;
        MapWindowPoints(HWND_DESKTOP, info->parent,
            reinterpret_cast<POINT*>(&rc), 2);
        MoveWindow(child,
            MulDiv(rc.left, info->percent, 100),
            MulDiv(rc.top, info->percent, 100),
            MulDiv(rc.right - rc.left, info->percent, 100),
            MulDiv(rc.bottom - rc.top, info->percent, 100),
            TRUE);
        return TRUE;
    }

    void ScaleDialogChildren(HWND parent) {
        DialogScaleInfo info;
        info.parent = parent;
        info.percent = std::max(100,
            MulDiv(g.fontSize, 100, kDefaultFontSize));
        EnumChildWindows(parent, ScaleDialogChildProc,
            reinterpret_cast<LPARAM>(&info));
    }

    // ---------- 模态对话框 ----------
    class ModalDialog {
    public:
        virtual ~ModalDialog() = default;

        // clientW / clientH 表示客户区尺寸
        bool DoModal(HWND parent, const wchar_t* title, int clientW, int clientH) {
            parent_ = parent;
            clientW = FontLayoutMetric(clientW);
            clientH = FontLayoutMetric(clientH);
            WNDCLASSW wc = {};
            wc.lpfnWndProc = StaticProc;
            wc.hInstance = GetModuleHandleW(nullptr);
            wc.lpszClassName = L"RailModalDlgClass";
            wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
            wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
            wc.hIcon = skins.hIconBig;
            RegisterClassW(&wc);

            DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
            DWORD exStyle = WS_EX_DLGMODALFRAME;
            RECT rc{ 0, 0, clientW, clientH };
            AdjustWindowRectEx(&rc, style, FALSE, exStyle);
            int winW = rc.right - rc.left;
            int winH = rc.bottom - rc.top;
            if (winH < clientH + 48) winH = clientH + 48;

            RECT prc; GetWindowRect(parent, &prc);
            int x = prc.left + ((prc.right - prc.left) - winW) / 2;
            int y = prc.top + ((prc.bottom - prc.top) - winH) / 2;

            hwnd_ = CreateWindowExW(exStyle, L"RailModalDlgClass", title, style,
                x, y, winW, winH, parent, nullptr, GetModuleHandleW(nullptr), this);
            if (!hwnd_) return false;

            if (skins.hIconBig) SendMessageW(hwnd_, WM_SETICON, ICON_BIG, (LPARAM)skins.hIconBig);
            if (skins.hIconSmall) SendMessageW(hwnd_, WM_SETICON, ICON_SMALL, (LPARAM)skins.hIconSmall);

            CreateControls();
            ScaleDialogChildren(hwnd_);
            EnumChildWindows(hwnd_, SetFontProc, (LPARAM)g.font);

            EnableWindow(parent, FALSE);
            ShowWindow(hwnd_, SW_SHOW);
            UpdateWindow(hwnd_);

            MSG msg;
            while (!done_ && GetMessageW(&msg, nullptr, 0, 0) > 0) {
                if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
                    EndDialog(false); break;
                }
                if (!IsDialogMessageW(hwnd_, &msg)) {
                    TranslateMessage(&msg);
                    DispatchMessageW(&msg);
                }
            }
            EnableWindow(parent, TRUE);
            SetForegroundWindow(parent);
            DestroyWindow(hwnd_);
            return ok_;
        }

    protected:
        virtual void CreateControls() = 0;
        virtual void OnOK() {}
        virtual void OnCancel() {}
        virtual LRESULT OnExtra(UINT, WPARAM, LPARAM) { return 0; }

        void EndDialog(bool ok) { ok_ = ok; done_ = true; }
        HWND Handle() const { return hwnd_; }
        HWND ParentHandle() const { return parent_; }

        HWND MakeStatic(const wchar_t* text, int x, int y, int w, int h, int id = -1) {
            return CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE,
                x, y, w, h, hwnd_, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
        }
        HWND MakeEdit(const wchar_t* text, int x, int y, int w, int h, int id) {
            return CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", text,
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                x, y, w, h, hwnd_, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
        }
        HWND MakeButton(const wchar_t* text, int x, int y, int w, int h, int id) {
            return CreateWindowExW(0, L"BUTTON", text,
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                x, y, w, h, hwnd_, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
        }
        HWND MakeCombo(int x, int y, int w, int h, int id) {
            return CreateWindowExW(WS_EX_CLIENTEDGE, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                x, y, w, h, hwnd_, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
        }
        HWND MakeCheck(const wchar_t* text, int x, int y, int w, int h, int id) {
            return CreateWindowExW(0, L"BUTTON", text,
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                x, y, w, h, hwnd_, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
        }

    private:
        HWND hwnd_ = nullptr;
        HWND parent_ = nullptr;
        bool done_ = false;
        bool ok_ = false;

        static BOOL CALLBACK SetFontProc(HWND child, LPARAM lp) {
            SendMessageW(child, WM_SETFONT, (WPARAM)lp, TRUE);
            return TRUE;
        }

        static LRESULT CALLBACK StaticProc(HWND h, UINT m, WPARAM w, LPARAM l) {
            if (m == WM_NCCREATE) {
                auto* cs = (CREATESTRUCTW*)l;
                SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
            }
            auto* d = (ModalDialog*)GetWindowLongPtrW(h, GWLP_USERDATA);
            if (!d) return DefWindowProcW(h, m, w, l);

            switch (m) {
            case WM_COMMAND:
                if (LOWORD(w) == IDOK) { d->OnOK(); return 0; }
                if (LOWORD(w) == IDCANCEL) { d->OnCancel(); d->EndDialog(false); return 0; }
                break;
            case WM_CLOSE:
                d->OnCancel(); d->EndDialog(false); return 0;
            case WM_DRAWITEM:
                DrawOwnerButton((const DRAWITEMSTRUCT*)l);
                return TRUE;
            case WM_CTLCOLORSTATIC: {
                HDC hdc = (HDC)w;
                SetBkMode(hdc, TRANSPARENT);
                return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
            }
            }
            LRESULT r = d->OnExtra(m, w, l);
            if (r != 0) return r;
            return DefWindowProcW(h, m, w, l);
        }
    };

    // ---------- 输入对话框 ----------
    class InputDialog : public ModalDialog {
    public:
        std::wstring value;
        bool isPassword = false;
        void Setup(const wchar_t* label, const wchar_t* init, bool pwd = false) {
            label_ = label;
            value = init ? init : L"";
            isPassword = pwd;
        }
    protected:
        void CreateControls() override {
            MakeStatic(label_.c_str(), 16, 10, 348, 52, -1);
            edit_ = MakeEdit(value.c_str(), 16, 70, 348, 28, 2001);
            if (isPassword)
                SendMessageW(edit_, EM_SETPASSWORDCHAR, (WPARAM)L'*', 0);
            MakeButton(L"确定", 276, 110, 88, 32, IDOK);
            MakeButton(L"取消", 178, 110, 88, 32, IDCANCEL);
            SetFocus(edit_);
        }
        void OnOK() override {
            wchar_t buf[512];
            GetWindowTextW(edit_, buf, 512);
            value = buf;
            EndDialog(true);
        }
        void OnCancel() override { EndDialog(false); }
        std::wstring label_;
        HWND edit_ = nullptr;
    };

    bool AskString(HWND parent, const wchar_t* title, const wchar_t* label,
        std::wstring& out, bool pwd = false) {
        InputDialog dlg;
        dlg.Setup(label, out.c_str(), pwd);
        if (!dlg.DoModal(parent, title, 380, 154)) return false;
        out = dlg.value;
        return true;
    }

    bool AskPassword(HWND parent, const wchar_t* title, const wchar_t* label,
        std::wstring& out) {
        out.clear();
        return AskString(parent, title, label, out, true);
    }

    // ---------- 列表辅助 ----------
    void AutoSizeListColumns();

    void SetupListColumns(const std::vector<std::pair<std::wstring, int>>& cols) {
        ListView_DeleteAllItems(g.hwndList);
        while (ListView_DeleteColumn(g.hwndList, 0)) {}
        for (size_t i = 0; i < cols.size(); ++i) {
            LVCOLUMNW c = {};
            c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
            c.iSubItem = (int)i;
            c.cx = cols[i].second;
            c.pszText = const_cast<wchar_t*>(cols[i].first.c_str());
            ListView_InsertColumn(g.hwndList, (int)i, &c);
        }
        AutoSizeListColumns();
    }

    void AutoSizeListColumns() {
        if (!g.hwndList) return;
        const HWND header = ListView_GetHeader(g.hwndList);
        const int count = header ? Header_GetItemCount(header) : 0;
        for (int i = 0; i < count; ++i) {
            ListView_SetColumnWidth(g.hwndList, i, LVSCW_AUTOSIZE);
            const int contentWidth = ListView_GetColumnWidth(g.hwndList, i);
            ListView_SetColumnWidth(g.hwndList, i, LVSCW_AUTOSIZE_USEHEADER);
            const int headerWidth = ListView_GetColumnWidth(g.hwndList, i);
            ListView_SetColumnWidth(g.hwndList, i,
                std::max(contentWidth, headerWidth) + 12);
        }
    }

    void AddRow(const std::vector<std::wstring>& cols) {
        LVITEMW it = {};
        it.mask = LVIF_TEXT;
        it.iItem = ListView_GetItemCount(g.hwndList);
        it.pszText = const_cast<wchar_t*>(cols.empty() ? L"" : cols[0].c_str());
        ListView_InsertItem(g.hwndList, &it);
        for (size_t i = 1; i < cols.size(); ++i)
            ListView_SetItemText(g.hwndList, it.iItem, (int)i,
                const_cast<wchar_t*>(cols[i].c_str()));
        AutoSizeListColumns();
    }

    void RefreshHeader() {
        if (!g.hwndMain) return;
        RECT rc{}; GetClientRect(g.hwndMain, &rc);
        RECT top{ 0, 0, rc.right, GetLayoutMetrics().contentTop };
        InvalidateRect(g.hwndMain, &top, TRUE);
    }

    void UpdateStatus() {
        if (!g.sys) return;
        const auto& inv = g.sys->inventory();
        std::wostringstream s;
        s << L"余票：";
        for (int i = 0; i < rail::kSeatClassCount; ++i) {
            if (i > 0) s << L"   |   ";
            s << W(rail::seat_class_name((rail::SeatClass)i))
                << L" " << inv.available[(size_t)i];
        }
        s << L"        订单 " << g.sys->orders().size()
            << L" 条   |   高峰日 " << g.sys->holiday_count()
            << L" 个   |   字号 " << g.fontSize;
        g.statusText = s.str();
        RefreshHeader();
    }

    void LayoutMainControls(HWND hwnd) {
        if (!hwnd) return;
        RECT rc{};
        GetClientRect(hwnd, &rc);
        const LayoutMetrics m = GetLayoutMetrics();
        if (g.hwndUserBtn)
            MoveWindow(g.hwndUserBtn, m.modeX, m.modeY,
                m.modeWidth, m.modeHeight, TRUE);
        if (g.hwndAdminBtn)
            MoveWindow(g.hwndAdminBtn,
                m.modeX + m.modeWidth + m.modeGap, m.modeY,
                m.modeWidth, m.modeHeight, TRUE);

        const int navWidth = m.sidebarWidth - 25;
        int y = m.contentTop;
        for (HWND button : g.userBtns) {
            MoveWindow(button, 10, y, navWidth, m.navHeight, TRUE);
            y += m.navHeight + m.navGap;
        }
        y = m.contentTop;
        for (HWND button : g.adminBtns) {
            MoveWindow(button, 10, y, navWidth, m.navHeight, TRUE);
            y += m.navHeight + m.navGap;
        }

        if (g.hwndList) {
            MoveWindow(g.hwndList, m.sidebarWidth, m.contentTop,
                std::max(120, static_cast<int>(rc.right) - m.sidebarWidth - 12),
                std::max(120, static_cast<int>(rc.bottom) - m.contentTop - 12),
                TRUE);
        }
        if (g.hwndTimetableBtn) {
            MoveWindow(g.hwndTimetableBtn, 10,
                std::max(m.contentTop + 5 * (m.navHeight + m.navGap),
                    static_cast<int>(rc.bottom) - m.navHeight - 20),
                navWidth, m.navHeight, TRUE);
        }

        const int upX = static_cast<int>(rc.right) - 8 - m.fontButtonWidth;
        const int downX = upX - m.fontButtonWidth - 6;
        const int fontY = m.statusTop + 2;
        if (g.hwndFontDown)
            MoveWindow(g.hwndFontDown, downX, fontY,
                m.fontButtonWidth, m.fontButtonHeight, TRUE);
        if (g.hwndFontUp)
            MoveWindow(g.hwndFontUp, upX, fontY,
                m.fontButtonWidth, m.fontButtonHeight, TRUE);
    }

    void GetMinimumClientSize(int& width, int& height) {
        const LayoutMetrics m = GetLayoutMetrics();
        width = std::max(1000, m.sidebarWidth + 640);
        const int navBottom = m.contentTop + 10 * (m.navHeight + m.navGap);
        height = std::max(680, navBottom + m.navHeight + 28);
    }

    void EnsureMinimumWindowSize(HWND hwnd) {
        if (!hwnd) return;
        int clientW = 0, clientH = 0;
        GetMinimumClientSize(clientW, clientH);
        RECT required{ 0, 0, clientW, clientH };
        const DWORD style = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
        const DWORD exStyle =
            static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
        AdjustWindowRectEx(&required, style, FALSE, exStyle);
        RECT current{};
        GetWindowRect(hwnd, &current);
        const int requiredW = required.right - required.left;
        const int requiredH = required.bottom - required.top;
        const int currentW = current.right - current.left;
        const int currentH = current.bottom - current.top;
        if (currentW >= requiredW && currentH >= requiredH) return;
        SetWindowPos(hwnd, nullptr, 0, 0,
            std::max(currentW, requiredW), std::max(currentH, requiredH),
            SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }

    void ChangeFontSize(HWND hwnd, int delta) {
        const int next = std::max(kMinFontSize, std::min(kMaxFontSize,
            g.fontSize + delta));
        if (next == g.fontSize) return;
        g.fontSize = next;
        RecreateUiFonts();
        EnumChildWindows(hwnd, ApplyFontProc, (LPARAM)g.font);
        SaveUiSettings();
        LayoutMainControls(hwnd);
        EnsureMinimumWindowSize(hwnd);
        AutoSizeListColumns();
        UpdateStatus();
        RedrawWindow(hwnd, nullptr, nullptr,
            RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    }

    void ShowUserMode(bool on) { for (HWND h : g.userBtns) ShowWindow(h, on ? SW_SHOW : SW_HIDE); }
    void ShowAdminMode(bool on) { for (HWND h : g.adminBtns) ShowWindow(h, on ? SW_SHOW : SW_HIDE); }

    // ---------- 业务动作 ----------
    void DoQueryFare() {
        SetupListColumns({
            { L"日期类型", 150 },
            { L"座位等级", 100 },
            { L"儿童票", 100 },{ L"学生票", 100 },{ L"成人票", 100 },
            { L"老年票", 100 },{ L"优待票", 100 }
            });
        for (int d = 0; d < rail::kDayTypeCount; ++d) {
            rail::DayType dt = (rail::DayType)d;
            for (int s = 0; s < rail::kSeatClassCount; ++s) {
                rail::SeatClass seat = (rail::SeatClass)s;
                std::vector<std::wstring> row;
                row.push_back(W(rail::day_type_name(dt)));
                row.push_back(W(rail::seat_class_name(seat)));
                for (int p = 0; p < rail::kPassengerTypeCount; ++p) {
                    double price = rail::ticket_price(seat, dt,
                        (rail::PassengerType)p, rail::TicketType::OneWay);
                    row.push_back(W(Money(price)) + L" 元");
                }
                AddRow(row);
            }
        }
    }

    void DoQueryStock() {
        SetupListColumns({ { L"座位等级 / 项目", 180 },{ L"数量 / 说明", 260 } });
        const auto& inv = g.sys->inventory();
        for (int i = 0; i < rail::kSeatClassCount; ++i) {
            AddRow({ W(rail::seat_class_name((rail::SeatClass)i)) + L" 余票",
                     std::to_wstring(inv.available[(size_t)i]) + L" 个" });
        }
        AddRow({ L"", L"" });
        if (g.sys->holiday_count() == 0) {
            AddRow({ L"自定义高峰日", L"无（使用内置周末/暑运/节假日规则）" });
        }
        else {
            AddRow({ L"--- 自定义高峰日 ---", L"按节假日价计费" });
            for (auto& d : g.sys->holidays())
                AddRow({ W(rail::format_date(d)), L"春运/法定节假日价" });
        }
    }

    void DoShowTimetable() {
        std::string path = "data/timetable.csv";
        std::error_code ec;
        std::filesystem::create_directories("data", ec);
        if (!std::filesystem::exists(path, ec)) {
            GenerateDefaultAssets();
        }
        std::ifstream in(path, std::ios::binary);
        if (!in) { ShowError(g.hwndMain, "无法打开 " + path); return; }

        std::vector<std::vector<std::string>> rows;
        size_t maxCols = 0;
        std::string line; size_t ln = 0;
        while (std::getline(in, line)) {
            ++ln;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (ln == 1 && line.size() >= 3 &&
                (unsigned char)line[0] == 0xEF &&
                (unsigned char)line[1] == 0xBB &&
                (unsigned char)line[2] == 0xBF)
                line = line.substr(3);
            std::string t = internal::trim(line);
            if (t.empty() || t.front() == '#') continue;
            auto fs = internal::split_csv(line);
            for (auto& f : fs) f = internal::trim(f);
            maxCols = std::max(maxCols, fs.size());
            rows.push_back(std::move(fs));
        }
        if (rows.empty()) { ShowInfo(g.hwndMain, "data/timetable.csv 内容为空。"); return; }

        std::vector<std::pair<std::wstring, int>> cols;
        for (size_t i = 0; i < maxCols; ++i) {
            std::wstring title = (i < rows[0].size() && !rows[0][i].empty())
                ? W(rows[0][i]) : (L"列" + std::to_wstring(i + 1));
            int width = (i == 0) ? 90 : 110;
            cols.emplace_back(title, width);
        }
        SetupListColumns(cols);
        for (size_t r = 1; r < rows.size(); ++r) {
            std::vector<std::wstring> row(maxCols);
            for (size_t c = 0; c < maxCols; ++c)
                row[c] = (c < rows[r].size()) ? W(rows[r][c]) : L"";
            AddRow(row);
        }
        g.statusText = L"列车时刻表：" + W(path) + L"（共 " +
            std::to_wstring(rows.size() > 0 ? rows.size() - 1 : 0) + L" 趟列车）";
        RefreshHeader();
    }

    void DoMyOrders() {
        std::wstring kw;
        if (!AskString(g.hwndMain, L"查询我的订单", L"乘客姓名（支持部分匹配）：", kw)) return;
        if (kw.empty()) return;
        auto found = g.sys->find_by_passenger_name(U8(kw));
        SetupListColumns({
            { L"订单号", 80 },{ L"乘客", 80 },{ L"出行日期", 105 },
            { L"座位", 75 },{ L"乘客类型", 85 },{ L"票种", 80 },
            { L"数量", 55 },{ L"单价", 95 },{ L"合计", 95 }
            });
        double total = 0; int tickets = 0;
        for (auto& o : found) {
            AddRow({
                std::to_wstring(o.id), W(o.passenger_name),
                W(rail::format_date(o.travel_date)),
                W(rail::seat_class_name(o.seat)),
                W(rail::passenger_type_name(o.passenger)),
                W(rail::ticket_type_name(o.ticket)),
                std::to_wstring(o.quantity),
                W(Money(o.unit_price)) + L" 元",
                W(Money(o.total_price)) + L" 元"
                });
            total += o.total_price; tickets += o.quantity;
        }
        g.statusText = L"共 " + std::to_wstring(found.size()) + L" 条订单、" +
            std::to_wstring(tickets) + L" 张票，合计 " + W(Money(total)) + L" 元。";
        RefreshHeader();
    }

    void DoCancelOrder() {
        std::wstring idStr;
        if (!AskString(g.hwndMain, L"退票", L"订单号：", idStr)) return;
        int id = 0;
        if (!internal::parseInt(U8(idStr), id)) { ShowError(g.hwndMain, "订单号无效。"); return; }
        const auto* o = g.sys->find_by_id(id);
        if (!o) { ShowError(g.hwndMain, "未找到订单。"); return; }
        std::ostringstream msg;
        msg << "确认退票？\n订单号：" << o->id << "\n乘客：" << o->passenger_name
            << "\n合计：" << std::fixed << std::setprecision(2) << o->total_price << " 元";
        if (!Confirm(g.hwndMain, msg.str())) return;
        std::string m;
        if (!g.sys->remove_order(id, m)) {
            ShowError(g.hwndMain, m);
            UpdateStatus();
            return;
        }
        ShowInfo(g.hwndMain, m);
        UpdateStatus();
        if (g.mode == 1) DoQueryStock();
    }

    void DoAllOrders() {
        SetupListColumns({
            { L"订单号", 80 },{ L"乘客", 80 },{ L"出行日期", 105 },
            { L"座位", 75 },{ L"乘客类型", 85 },{ L"票种", 80 },
            { L"数量", 55 },{ L"单价", 95 },{ L"合计", 95 }
            });
        double total = 0;
        for (auto& o : g.sys->orders()) {
            AddRow({
                std::to_wstring(o.id), W(o.passenger_name),
                W(rail::format_date(o.travel_date)),
                W(rail::seat_class_name(o.seat)),
                W(rail::passenger_type_name(o.passenger)),
                W(rail::ticket_type_name(o.ticket)),
                std::to_wstring(o.quantity),
                W(Money(o.unit_price)) + L" 元",
                W(Money(o.total_price)) + L" 元"
                });
            total += o.total_price;
        }
        g.statusText = L"共 " + std::to_wstring(g.sys->orders().size()) +
            L" 条订单，合计 " + W(Money(total)) + L" 元";
        RefreshHeader();
    }

    void DoQueryOrder() {
        std::wstring kw;
        if (!AskString(g.hwndMain, L"查询订单", L"订单号或乘客姓名：", kw)) return;
        if (kw.empty()) return;
        int id = 0;
        if (internal::parseInt(U8(kw), id)) {
            if (const auto* o = g.sys->find_by_id(id)) {
                SetupListColumns({
                    { L"订单号", 80 },{ L"乘客", 80 },{ L"出生", 100 },{ L"出行", 100 },
                    { L"座位", 75 },{ L"乘客类型", 85 },{ L"票种", 80 },
                    { L"数量", 55 },{ L"座位数", 65 },{ L"日期类型", 115 },
                    { L"单价", 95 },{ L"合计", 95 }
                    });
                AddRow({
                    std::to_wstring(o->id), W(o->passenger_name),
                    W(rail::format_date(o->birth_date)),
                    W(rail::format_date(o->travel_date)),
                    W(rail::seat_class_name(o->seat)),
                    W(rail::passenger_type_name(o->passenger)),
                    W(rail::ticket_type_name(o->ticket)),
                    std::to_wstring(o->quantity),
                    std::to_wstring(o->seats_used),
                    W(rail::day_type_name(o->day_type)),
                    W(Money(o->unit_price)) + L" 元",
                    W(Money(o->total_price)) + L" 元"
                    });
                return;
            }
        }
        auto found = g.sys->find_by_passenger_name(U8(kw));
        SetupListColumns({
            { L"订单号", 80 },{ L"乘客", 80 },{ L"出行日期", 105 },
            { L"座位", 75 },{ L"乘客类型", 85 },{ L"票种", 80 },
            { L"数量", 55 },{ L"单价", 95 },{ L"合计", 95 }
            });
        for (auto& o : found) {
            AddRow({
                std::to_wstring(o.id), W(o.passenger_name),
                W(rail::format_date(o.travel_date)),
                W(rail::seat_class_name(o.seat)),
                W(rail::passenger_type_name(o.passenger)),
                W(rail::ticket_type_name(o.ticket)),
                std::to_wstring(o.quantity),
                W(Money(o.unit_price)) + L" 元",
                W(Money(o.total_price)) + L" 元"
                });
        }
    }

    void DoDeleteOrder() {
        std::wstring idStr;
        if (!AskString(g.hwndMain, L"删除订单", L"订单号：", idStr)) return;
        int id = 0;
        if (!internal::parseInt(U8(idStr), id)) { ShowError(g.hwndMain, "订单号无效。"); return; }
        const auto* o = g.sys->find_by_id(id);
        if (!o) { ShowError(g.hwndMain, "未找到订单。"); return; }
        if (!Confirm(g.hwndMain, "确认删除该订单并恢复余票？")) return;
        std::string m;
        if (!g.sys->remove_order(id, m)) {
            ShowError(g.hwndMain, m);
            UpdateStatus();
            return;
        }
        ShowInfo(g.hwndMain, m);
        UpdateStatus();
        DoAllOrders();
    }

    void DoAddStock() {
        std::wstring seatStr;
        if (!AskString(g.hwndMain, L"补充余票",
            L"座位等级（second/first/business 或 二等座/一等座/商务座）：", seatStr)) return;
        rail::SeatClass sc;
        if (!rail::parse_seat_class(U8(seatStr), sc)) { ShowError(g.hwndMain, "座位等级无效。"); return; }
        std::wstring qtyStr;
        if (!AskString(g.hwndMain, L"补充余票", L"补充数量：", qtyStr)) return;
        int qty = 0;
        if (!internal::parseInt(U8(qtyStr), qty)) { ShowError(g.hwndMain, "数量无效。"); return; }
        std::string m;
        if (!g.sys->add_stock(sc, qty, m)) {
            ShowError(g.hwndMain, m);
            UpdateStatus();
            return;
        }
        ShowInfo(g.hwndMain, m);
        UpdateStatus();
    }

    void DoSortOrders() {
        std::string m;
        if (!g.sys->sort_by_price(m)) {
            ShowError(g.hwndMain, m);
            return;
        }
        ShowInfo(g.hwndMain, m);
        DoAllOrders();
    }

    void DoStatistics() {
        auto st = g.sys->statistics();
        SetupListColumns({ { L"项目", 220 },{ L"数值", 220 } });
        AddRow({ L"订单数", std::to_wstring(st.order_count) });
        AddRow({ L"票数", std::to_wstring(st.ticket_count) });
        AddRow({ L"总销售额", W(Money(st.total_revenue)) + L" 元" });
        AddRow({ L"平均票价", W(Money(st.average_price)) + L" 元" });
        AddRow({ L"", L"" });
        AddRow({ L"--- 按座位等级 ---", L"" });
        for (int i = 0; i < rail::kSeatClassCount; ++i)
            AddRow({ W(rail::seat_class_name((rail::SeatClass)i)),
                     std::to_wstring(st.seat_counts[(size_t)i]) + L" 张" });
        AddRow({ L"", L"" });
        AddRow({ L"--- 按乘客类型 ---", L"" });
        for (int i = 0; i < rail::kPassengerTypeCount; ++i)
            AddRow({ W(rail::passenger_type_name((rail::PassengerType)i)),
                     std::to_wstring(st.passenger_counts[(size_t)i]) + L" 张" });
    }

    // ---------- 购票/修改订单对话框 ----------
    class TicketDialog : public ModalDialog {
    public:
        bool editing = false;
        rail::TicketOrder existing;
        int created_id = 0;
        std::string ok_msg_;
    protected:
        void CreateControls() override {
            bool edit = editing;
            const int labelX = 24;
            const int labelW = 112;
            const int fieldX = 148;
            const int fieldW = 348;
            const int rowHeight = 40;
            int y = 78;

            MakeStatic(edit ? L"修改订单信息" : L"填写购票信息",
                labelX, 8, 472, 28, -1);
            MakeStatic(L"日期格式：YYYY-MM-DD，例如 2000-01-01",
                labelX, 40, 472, 24, -1);

            MakeStatic(L"姓名：", labelX, y + 4, labelW, 24, -1);
            name_ = MakeEdit(edit ? W(existing.passenger_name).c_str() : L"",
                fieldX, y, fieldW, 28, 2101);
            y += rowHeight;

            MakeStatic(L"出生日期：", labelX, y + 4, labelW, 24, -1);
            birth_ = MakeEdit(edit ? W(rail::format_date(existing.birth_date)).c_str() : L"1990-01-01",
                fieldX, y, fieldW, 28, 2102);
            y += rowHeight;

            MakeStatic(L"出行日期：", labelX, y + 4, labelW, 24, -1);
            travel_ = MakeEdit(edit ? W(rail::format_date(existing.travel_date)).c_str() : L"",
                fieldX, y, fieldW, 28, 2103);
            y += rowHeight;

            MakeStatic(L"座位等级：", labelX, y + 4, labelW, 24, -1);
            seat_ = MakeCombo(fieldX, y, fieldW, 200, 2104);
            for (int i = 0; i < rail::kSeatClassCount; ++i)
                SendMessageW(seat_, CB_ADDSTRING, 0,
                    (LPARAM)W(rail::seat_class_name((rail::SeatClass)i)).c_str());
            SendMessageW(seat_, CB_SETCURSEL, edit ? (int)existing.seat : 0, 0);
            y += rowHeight;

            MakeStatic(L"票种：", labelX, y + 4, labelW, 24, -1);
            ticket_ = MakeCombo(fieldX, y, fieldW, 200, 2105);
            for (int i = 0; i < rail::kTicketTypeCount; ++i)
                SendMessageW(ticket_, CB_ADDSTRING, 0,
                    (LPARAM)W(rail::ticket_type_name((rail::TicketType)i)).c_str());
            SendMessageW(ticket_, CB_SETCURSEL, edit ? (int)existing.ticket : 0, 0);
            y += rowHeight;

            MakeStatic(L"数量：", labelX, y + 4, labelW, 24, -1);
            qty_ = MakeEdit(edit ? std::to_wstring(existing.quantity).c_str() : L"1",
                fieldX, y, 100, 28, 2106);
            MakeStatic(L"1～9 张", fieldX + 110, y + 4, 140, 24, -1);
            y += rowHeight;

            pref_ = MakeCheck(L"优待票（残疾军人、消防救援人员等）",
                labelX, y, 472, 28, 2107);
            if (edit && existing.passenger == rail::PassengerType::Preferential)
                SendMessageW(pref_, BM_SETCHECK, BST_CHECKED, 0);
            y += 44;

            MakeButton(L"确认", 388, y, 108, 36, IDOK);
            MakeButton(L"取消", 268, y, 108, 36, IDCANCEL);
            SetFocus(name_);
        }
        void OnOK() override {
            std::string name = GetText(name_);
            std::string birthStr = GetText(birth_);
            std::string travelStr = GetText(travel_);
            rail::Date b, v; std::string err;
            if (!rail::parse_date(birthStr, b, err)) { ShowError(Handle(), err); return; }
            if (!rail::parse_date(travelStr, v, err)) { ShowError(Handle(), err); return; }
            int seatIdx = (int)SendMessageW(seat_, CB_GETCURSEL, 0, 0);
            int ticketIdx = (int)SendMessageW(ticket_, CB_GETCURSEL, 0, 0);
            if (seatIdx < 0 || ticketIdx < 0) { ShowError(Handle(), "请选择座位等级和票种。"); return; }
            rail::SeatClass sc = (rail::SeatClass)seatIdx;
            rail::TicketType tk = (rail::TicketType)ticketIdx;
            int qty = 0;
            if (!internal::parseInt(GetText(qty_), qty) || qty < 1 || qty > rail::kMaxQuantity) {
                ShowError(Handle(), "数量必须是 1~9。"); return;
            }
            rail::SpecialRequest sp = SendMessageW(pref_, BM_GETCHECK, 0, 0) == BST_CHECKED
                ? rail::SpecialRequest::Preferential : rail::SpecialRequest::None;

            rail::TicketSelection preview;
            std::string preview_error;
            if (!rail::select_ticket(b, v, sc, tk, sp, preview, preview_error,
                g.sys->holidays(), qty)) {
                ShowError(Handle(), preview_error);
                return;
            }
            std::ostringstream detail;
            detail << (editing ? "确认修改订单？" : "确认购票？")
                << "\n乘客类型：" << rail::passenger_type_name(preview.passenger)
                << "\n日期类型：" << rail::day_type_name(preview.day)
                << "\n票种：" << rail::ticket_type_name(preview.ticket)
                << "\n数量：" << preview.quantity
                << "\n占用座位：" << preview.seats_required
                << "\n单价：" << Money(preview.unit_price) << " 元"
                << "\n合计：" << Money(preview.total_price) << " 元";
            if (!Confirm(Handle(), detail.str())) return;

            std::string m;
            if (editing) {
                if (!g.sys->update_order(existing.id, name, b, v, sc, tk, sp, qty, m)) {
                    ShowError(Handle(), m); return;
                }
            }
            else {
                if (!g.sys->create_order(name, b, v, sc, tk, sp, qty, created_id, m)) {
                    ShowError(Handle(), m); return;
                }
            }
            ok_msg_ = m;
            EndDialog(true);
        }
        void OnCancel() override { EndDialog(false); }
    private:
        HWND name_ = nullptr, birth_ = nullptr, travel_ = nullptr;
        HWND seat_ = nullptr, ticket_ = nullptr, qty_ = nullptr, pref_ = nullptr;
    };

    void DoBuyTicket(bool adminMode) {
        TicketDialog dlg;
        if (dlg.DoModal(g.hwndMain, adminMode ? L"管理端-代客下单" : L"购票", 520, 414)) {
            ShowInfo(g.hwndMain, dlg.ok_msg_);
            UpdateStatus();
            if (adminMode) DoAllOrders();
        }
    }

    void DoUpdateOrder() {
        std::wstring idStr;
        if (!AskString(g.hwndMain, L"修改订单", L"订单号：", idStr)) return;
        int id = 0;
        if (!internal::parseInt(U8(idStr), id)) { ShowError(g.hwndMain, "订单号无效。"); return; }
        const auto* o = g.sys->find_by_id(id);
        if (!o) { ShowError(g.hwndMain, "未找到订单。"); return; }
        TicketDialog dlg;
        dlg.editing = true;
        dlg.existing = *o;
        if (dlg.DoModal(g.hwndMain, L"修改订单", 520, 414)) {
            ShowInfo(g.hwndMain, dlg.ok_msg_);
            UpdateStatus();
            DoAllOrders();
        }
    }

    // ---------- 高峰日管理 ----------
    class HolidayDialog : public ModalDialog {
    protected:
        void CreateControls() override {
            MakeStatic(L"自定义高峰日", 16, 8, 456, 24, -1);
            MakeStatic(L"日期格式：YYYY-MM-DD 或 YYYYMMDD",
                16, 34, 456, 24, -1);
            list_ = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
                16, 62, 456, 242, Handle(), (HMENU)(INT_PTR)2201,
                GetModuleHandleW(nullptr), nullptr);
            ListView_SetExtendedListViewStyle(list_, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
            ListView_SetBkColor(list_, RGB(252, 254, 255));
            ListView_SetTextBkColor(list_, RGB(242, 249, 255));
            LVCOLUMNW c = {};
            c.mask = LVCF_TEXT | LVCF_WIDTH;
            c.cx = 424; c.pszText = const_cast<wchar_t*>(L"日期");
            ListView_InsertColumn(list_, 0, &c);

            MakeStatic(L"日期：", 16, 322, 100, 22, -1);
            edit_ = MakeEdit(L"", 130, 314, 342, 30, 2202);
            MakeButton(L"添加", 16, 362, 92, 34, 2203);
            MakeButton(L"删除选中", 118, 362, 116, 34, 2204);
            MakeButton(L"关闭", 362, 362, 110, 34, IDCANCEL);
            Refresh();
        }
        void Refresh() {
            ListView_DeleteAllItems(list_);
            for (auto& d : g.sys->holidays()) {
                std::wstring s = W(rail::format_date(d));
                LVITEMW it = {};
                it.mask = LVIF_TEXT;
                it.iItem = ListView_GetItemCount(list_);
                it.pszText = const_cast<wchar_t*>(s.c_str());
                ListView_InsertItem(list_, &it);
            }
        }
        LRESULT OnExtra(UINT m, WPARAM w, LPARAM) override {
            if (m == WM_COMMAND) {
                int id = LOWORD(w);
                if (id == 2203) {
                    rail::Date d; std::string err;
                    if (!rail::parse_date(GetText(edit_), d, err)) { ShowError(Handle(), err); return 0; }
                    std::string msg;
                    bool ok = g.sys->add_holiday(d, msg);
                    if (ok) ShowInfo(Handle(), msg); else ShowError(Handle(), msg);
                    Refresh(); UpdateStatus(); return 0;
                }
                if (id == 2204) {
                    int sel = ListView_GetNextItem(list_, -1, LVNI_SELECTED);
                    if (sel < 0) { ShowError(Handle(), "请先选中一行。"); return 0; }
                    wchar_t buf[64]{};
                    ListView_GetItemText(list_, sel, 0, buf, 64);
                    rail::Date d; std::string err;
                    if (!rail::parse_date(U8(buf), d, err)) { ShowError(Handle(), err); return 0; }
                    std::string msg;
                    bool ok = g.sys->remove_holiday(d, msg);
                    if (ok) ShowInfo(Handle(), msg); else ShowError(Handle(), msg);
                    Refresh(); UpdateStatus(); return 0;
                }
            }
            return 0;
        }
    private:
        HWND list_ = nullptr, edit_ = nullptr;
    };

    void DoHolidayManage() {
        HolidayDialog dlg;
        dlg.DoModal(g.hwndMain, L"高峰日管理", 488, 412);
        if (g.mode == 2) DoAllOrders();
        else DoQueryStock();
        UpdateStatus();
    }

    void SwitchMode(int mode) {
        g.mode = mode;
        ShowUserMode(mode == 1);
        ShowAdminMode(mode == 2);
        if (g.hwndUserBtn) InvalidateRect(g.hwndUserBtn, nullptr, TRUE);
        if (g.hwndAdminBtn) InvalidateRect(g.hwndAdminBtn, nullptr, TRUE);
        if (mode == 1) DoQueryStock();
        else if (mode == 2) DoAllOrders();
    }

    // ---------- 主窗口过程 ----------
    LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
        case WM_GETMINMAXINFO: {
            auto* info = reinterpret_cast<MINMAXINFO*>(lp);
            int clientW = 0, clientH = 0;
            GetMinimumClientSize(clientW, clientH);
            RECT required{ 0, 0, clientW, clientH };
            const DWORD style =
                static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
            const DWORD exStyle =
                static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
            AdjustWindowRectEx(&required, style, FALSE, exStyle);
            info->ptMinTrackSize.x = required.right - required.left;
            info->ptMinTrackSize.y = required.bottom - required.top;
            return 0;
        }
        case WM_CREATE: {
            g.hwndMain = hwnd;
            RecreateUiFonts();

            auto mkModeBtn = [&](const wchar_t* text, int x, int w, int id) {
                HWND b = CreateWindowExW(0, L"BUTTON", text,
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                    x, 16, w, 32, hwnd, (HMENU)(INT_PTR)id,
                    GetModuleHandleW(nullptr), nullptr);
                SendMessageW(b, WM_SETFONT, (WPARAM)g.font, TRUE);
                return b;
                };
            int bx = skins.logo ? 68 : 14;
            g.hwndUserBtn = mkModeBtn(L"旅客端", bx, 98, ID_BTN_USER_MODE);
            g.hwndAdminBtn = mkModeBtn(L"管理端", bx + 104, 98, ID_BTN_ADMIN_MODE);
            g.hwndTimetableBtn = mkModeBtn(L"列车时刻表(CSV)", 10, 195, ID_BTN_TIMETABLE);

            auto mkFontBtn = [&](const wchar_t* text, int id) {
                HWND b = CreateWindowExW(0, L"BUTTON", text,
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                    0, 70, 42, 28, hwnd, (HMENU)(INT_PTR)id,
                    GetModuleHandleW(nullptr), nullptr);
                SendMessageW(b, WM_SETFONT, (WPARAM)g.font, TRUE);
                return b;
                };
            g.hwndFontDown = mkFontBtn(L"A-", ID_BTN_FONT_DOWN);
            g.hwndFontUp = mkFontBtn(L"A+", ID_BTN_FONT_UP);

            g.hwndList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
                220, 104, 760, 540, hwnd, (HMENU)ID_LISTVIEW,
                GetModuleHandleW(nullptr), nullptr);
            ListView_SetExtendedListViewStyle(g.hwndList,
                LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
            ListView_SetBkColor(g.hwndList, RGB(252, 254, 255));
            ListView_SetTextBkColor(g.hwndList, RGB(242, 249, 255));
            ListView_SetTextColor(g.hwndList, RGB(20, 45, 80));
            SendMessageW(g.hwndList, WM_SETFONT, (WPARAM)g.font, TRUE);

            auto mkNavBtn = [&](const wchar_t* text, int y, int id) {
                HWND b = CreateWindowExW(0, L"BUTTON", text,
                    WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
                    10, y, 195, 34, hwnd, (HMENU)(INT_PTR)id,
                    GetModuleHandleW(nullptr), nullptr);
                SendMessageW(b, WM_SETFONT, (WPARAM)g.font, TRUE);
                return b;
                };
            int y = 104;
            g.userBtns.push_back(mkNavBtn(L"查询票价", y, ID_BTN_QFARE)); y += 42;
            g.userBtns.push_back(mkNavBtn(L"余票与高峰日", y, ID_BTN_QSTOCK)); y += 42;
            g.userBtns.push_back(mkNavBtn(L"购票", y, ID_BTN_BUY)); y += 42;
            g.userBtns.push_back(mkNavBtn(L"查询我的订单", y, ID_BTN_MYORDERS)); y += 42;
            g.userBtns.push_back(mkNavBtn(L"退票", y, ID_BTN_CANCEL));

            y = 104;
            g.adminBtns.push_back(mkNavBtn(L"查询票价", y, ID_BTN_QFARE)); y += 42;
            g.adminBtns.push_back(mkNavBtn(L"查看全部订单", y, ID_BTN_ALLORDERS)); y += 42;
            g.adminBtns.push_back(mkNavBtn(L"查询订单", y, ID_BTN_QORDER)); y += 42;
            g.adminBtns.push_back(mkNavBtn(L"代客下单", y, ID_BTN_ADMINBUY)); y += 42;
            g.adminBtns.push_back(mkNavBtn(L"修改订单", y, ID_BTN_UPDATE)); y += 42;
            g.adminBtns.push_back(mkNavBtn(L"删除订单", y, ID_BTN_DELETE)); y += 42;
            g.adminBtns.push_back(mkNavBtn(L"补充余票", y, ID_BTN_ADDSTOCK)); y += 42;
            g.adminBtns.push_back(mkNavBtn(L"按总价排序", y, ID_BTN_SORT)); y += 42;
            g.adminBtns.push_back(mkNavBtn(L"统计", y, ID_BTN_STATS)); y += 42;
            g.adminBtns.push_back(mkNavBtn(L"高峰日管理", y, ID_BTN_HOLIDAY));

            if (skins.hIconBig) SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)skins.hIconBig);
            if (skins.hIconSmall) SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)skins.hIconSmall);

            ShowUserMode(false);
            ShowAdminMode(false);
            LayoutMainControls(hwnd);
            SwitchMode(1);
            UpdateStatus();
            SetTimer(hwnd, 1, 80, nullptr);
            break;
        }
        case WM_TIMER:
            if (wp == 1) {
                POINT pt; GetCursorPos(&pt);
                HWND under = WindowFromPoint(pt);
                if (under != g.hoverBtn) {
                    HWND old = g.hoverBtn;
                    g.hoverBtn = under;
                    if (old) InvalidateRect(old, nullptr, TRUE);
                    if (under) InvalidateRect(under, nullptr, TRUE);
                }
            }
            break;
        case WM_ERASEBKGND: {
            HDC hdc = (HDC)wp;
            RECT rc; GetClientRect(hwnd, &rc);
            const LayoutMetrics m = GetLayoutMetrics();
            if (skins.background) {
                HDC mem = CreateCompatibleDC(hdc);
                HBITMAP old = (HBITMAP)SelectObject(mem, skins.background);
                for (int y = 0; y < rc.bottom; y += skins.bgH)
                    for (int x = 0; x < rc.right; x += skins.bgW)
                        BitBlt(hdc, x, y, skins.bgW, skins.bgH, mem, 0, 0, SRCCOPY);
                SelectObject(mem, old);
                DeleteDC(mem);
            }
            else {
                FillRect(hdc, &rc, (HBRUSH)(COLOR_BTNFACE + 1));
            }

            RECT header{ 0, 0, rc.right, m.headerHeight };
            HBRUSH headerBrush = CreateSolidBrush(RGB(11, 58, 108));
            FillRect(hdc, &header, headerBrush);
            DeleteObject(headerBrush);
            if (skins.banner && skins.bannerH > 0) {
                const int fullWidth =
                    MulDiv(skins.bannerW, m.headerHeight, skins.bannerH);
                const int destWidth = std::min(fullWidth, static_cast<int>(rc.right));
                const int destX = static_cast<int>(rc.right) - destWidth;
                int srcX = 0;
                int srcWidth = skins.bannerW;
                if (fullWidth > rc.right) {
                    srcWidth = std::max(1,
                        MulDiv(static_cast<int>(rc.right), skins.bannerH,
                            m.headerHeight));
                    srcX = std::max(0, skins.bannerW - srcWidth);
                }
                DrawBitmapAlpha(hdc, destX, 0, destWidth, m.headerHeight,
                    skins.banner, 255, srcX, 0, srcWidth, skins.bannerH);
            }

            if (skins.logo)
                DrawBitmapAlpha(hdc, 12, m.logoY,
                    m.logoSize, m.logoSize, skins.logo);

            if (g.titleFont) {
                HFONT oldF = (HFONT)SelectObject(hdc, g.titleFont);
                SetBkMode(hdc, TRANSPARENT);
                const int titleX = m.titleX;
                RECT tr{ titleX, 2, rc.right - 12, 2 + m.titleHeight };
                SetTextColor(hdc, RGB(8, 30, 60));
                OffsetRect(&tr, 1, 1);
                DrawTextW(hdc, L"高铁票务系统", -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                OffsetRect(&tr, -1, -1);
                SetTextColor(hdc, RGB(255, 255, 255));
                DrawTextW(hdc, L"高铁票务系统", -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                SelectObject(hdc, oldF);

                HFONT oldF2 = (HFONT)SelectObject(hdc, g.font);
                RECT sr{ titleX, 2 + m.titleHeight,
                    rc.right - 12, m.headerHeight - 2 };
                SetTextColor(hdc, RGB(200, 232, 255));
                DrawTextW(hdc, L"Rail Ticket System · 旅客 / 管理端一体平台",
                    -1, &sr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                SelectObject(hdc, oldF2);
            }

            if (g.font) {
                RECT bar{ 8, m.statusTop, rc.right - 8,
                    m.statusTop + m.statusHeight };
                HBRUSH barBr = CreateSolidBrush(RGB(232, 243, 253));
                FillRect(hdc, &bar, barBr);
                DeleteObject(barBr);
                FrameRect(hdc, &bar, (HBRUSH)GetStockObject(LTGRAY_BRUSH));
                HFONT oldF = (HFONT)SelectObject(hdc, g.font);
                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, RGB(25, 60, 105));
                RECT tr = bar; tr.left += 10;
                tr.right -= m.fontButtonWidth * 2 + 18;
                if (tr.right < tr.left) tr.right = tr.left;
                DrawTextW(hdc, g.statusText.c_str(), -1, &tr,
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                SelectObject(hdc, oldF);
            }
            return 1;
        }
        case WM_SIZE: {
            (void)wp;
            LayoutMainControls(hwnd);
            InvalidateRect(hwnd, nullptr, TRUE);
            break;
        }
        case WM_DRAWITEM:
            DrawOwnerButton((const DRAWITEMSTRUCT*)lp);
            return TRUE;
        case WM_COMMAND: {
            int id = LOWORD(wp);
            switch (id) {
            case ID_BTN_USER_MODE:
                SwitchMode(1);
                break;
            case ID_BTN_ADMIN_MODE:
                if (g.mode != 2) {
                    // 如需恢复无密码一键切换，可将下面这段注释掉
                    std::wstring pwd;
                    if (!AskPassword(hwnd, L"管理员验证", L"请输入管理端密码：", pwd)) break;
                    if (pwd != kAdminPassword) {
                        ShowError(hwnd, "管理员密码错误。");
                        break;
                    }
                }
                SwitchMode(2);
                break;
            case ID_BTN_TIMETABLE: DoShowTimetable(); break;
            case ID_BTN_FONT_DOWN: ChangeFontSize(hwnd, -kFontStep); break;
            case ID_BTN_FONT_UP: ChangeFontSize(hwnd, kFontStep); break;

            case ID_BTN_QFARE: DoQueryFare(); break;
            case ID_BTN_QSTOCK: DoQueryStock(); break;
            case ID_BTN_BUY: DoBuyTicket(false); break;
            case ID_BTN_MYORDERS: DoMyOrders(); break;
            case ID_BTN_CANCEL: DoCancelOrder(); break;

            case ID_BTN_ALLORDERS: DoAllOrders(); break;
            case ID_BTN_QORDER: DoQueryOrder(); break;
            case ID_BTN_ADMINBUY: DoBuyTicket(true); break;
            case ID_BTN_UPDATE: DoUpdateOrder(); break;
            case ID_BTN_DELETE: DoDeleteOrder(); break;
            case ID_BTN_ADDSTOCK: DoAddStock(); break;
            case ID_BTN_SORT: DoSortOrders(); break;
            case ID_BTN_STATS: DoStatistics(); break;
            case ID_BTN_HOLIDAY: DoHolidayManage(); break;
            }
            UpdateStatus();
            break;
        }
        case WM_DESTROY:
            KillTimer(hwnd, 1);
            if (g.font) { DeleteObject(g.font); g.font = nullptr; }
            if (g.titleFont) { DeleteObject(g.titleFont); g.titleFont = nullptr; }
            if (skins.btnNormal) DeleteObject(skins.btnNormal);
            if (skins.btnHover) DeleteObject(skins.btnHover);
            if (skins.btnDown) DeleteObject(skins.btnDown);
            if (skins.btnActive) DeleteObject(skins.btnActive);
            if (skins.banner) DeleteObject(skins.banner);
            if (skins.background) DeleteObject(skins.background);
            if (skins.icon) DeleteObject(skins.icon);
            if (skins.watermark) DeleteObject(skins.watermark);
            if (skins.logo) DeleteObject(skins.logo);
            if (skins.hIconBig) DestroyIcon(skins.hIconBig);
            if (skins.hIconSmall) DestroyIcon(skins.hIconSmall);
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
        }
        return 0;
    }

} // namespace ui

// ============================================================
//  入口
// ============================================================

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    SetProcessDPIAware();

    wchar_t module_path[MAX_PATH]{};
    const DWORD path_length = GetModuleFileNameW(nullptr, module_path, MAX_PATH);
    std::error_code ec;
    if (path_length > 0 && path_length < MAX_PATH) {
        std::filesystem::current_path(
            std::filesystem::path(module_path).parent_path(),
            ec
        );
    }
    ec.clear();
    std::filesystem::create_directories("assets", ec);
    ec.clear();
    std::filesystem::create_directories("data", ec);
    ui::LoadUiSettings();

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    Gdiplus::GdiplusStartupInput gdiInput;
    ULONG_PTR gdiToken = 0;
    if (Gdiplus::GdiplusStartup(&gdiToken, &gdiInput, nullptr) != Gdiplus::Ok) {
        MessageBoxW(nullptr, L"GDI+ 初始化失败。", L"高铁票务系统",
            MB_OK | MB_ICONERROR);
        return 1;
    }

    ui::GenerateDefaultAssets();
    ui::LoadSkins();

    static rail::RailTicketSystem system("data/stock.csv", "data/orders.csv",
        "data/holidays.csv");
    ui::g.sys = &system;

    std::string message;
    if (!system.load_data(message)) {
        std::string prompt = "数据加载失败：" + message +
            "\n是否初始化默认数据（余票各 100、订单清空）？";
        if (MessageBoxW(nullptr, ui::W(prompt).c_str(), L"高铁票务系统",
            MB_YESNO | MB_ICONQUESTION) != IDYES) {
            Gdiplus::GdiplusShutdown(gdiToken);
            return 0;
        }
        if (!system.initialize_default_data(message)) {
            MessageBoxW(nullptr, ui::W(message).c_str(), L"初始化失败",
                MB_OK | MB_ICONERROR);
            Gdiplus::GdiplusShutdown(gdiToken);
            return 1;
        }
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = ui::MainWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"RailTicketMainWindow";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.hIcon = ui::skins.hIconBig;
    wc.hIconSm = ui::skins.hIconSmall;
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(0, L"RailTicketMainWindow", L"高铁票务系统",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1120, 780,
        nullptr, nullptr, hInst, nullptr);
    if (!hwnd) {
        Gdiplus::GdiplusShutdown(gdiToken);
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    Gdiplus::GdiplusShutdown(gdiToken);
    return (int)msg.wParam;
}

#endif  // RAIL_SYSTEM_CORE_ONLY
