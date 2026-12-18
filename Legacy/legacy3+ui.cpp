// ============================================================
//  高铁票务系统 · Win32 GUI 版
//  - 旅客端 / 管理端 一键切换（无需账号密码）
//  - 原业务逻辑 rail namespace 完全保留
//  - 数据文件仍为 data/stock.csv, data/orders.csv, data/holidays.csv
//
//  MSVC  编译：
//    cl /std:c++17 /utf-8 /EHsc /DUNICODE /D_UNICODE rail_gui.cpp ^
//       user32.lib gdi32.lib comctl32.lib
//  MinGW 编译：
//    g++ -std=c++17 -municode -DUNICODE -D_UNICODE rail_gui.cpp ^
//       -o rail_gui.exe -lcomctl32 -lgdi32 -luser32
// ============================================================

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <commctrl.h>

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
#include <functional>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

// ============================================================
//  【第 1 部分】业务逻辑：rail namespace —— 与原控制台版一致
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
        int  count(SeatClass s) const {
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

// ---------- text_utils ----------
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
        std::vector<std::string> fs; std::string f;
        for (char c : line) {
            if (c == ',') { fs.push_back(f); f.clear(); }
            else f += c;
        }
        fs.push_back(f);
        return fs;
    }
}

// ---------- rail 实现 ----------
namespace rail {
    namespace {
        constexpr std::array<std::array<double, kSeatClassCount>, kDayTypeCount>
            kPriceTable{ { { 460.0, 760.0, 1420.0 },
                          { 506.0, 836.0, 1562.0 },
                          { 575.0, 950.0, 1775.0 } } };

        constexpr std::array<const char*, kSeatClassCount> kSeatNames{ { "二等座","一等座","特等座" } };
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
//  【第 2 部分】rail_system —— 订单/库存/节假日 持久化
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
        Inventory loaded; loaded.available.fill(-1);
        std::string line; size_t ln = 0;
        while (std::getline(in, line)) {
            ++ln;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (ln == 1) line = strip_bom(line);
            std::string t = internal::trim(line);
            if (t.empty() || t.front() == '#') continue;
            auto fs = internal::split_csv(line);
            if (!fs.empty() && internal::trim(fs[0]) == "seat_class") continue;
            if (fs.size() != 2) { msg = "库存文件格式错误（行 " + std::to_string(ln) + "）。"; return false; }
            SeatClass sc;
            if (!parse_seat_class(fs[0], sc)) { msg = "未知座位等级：" + fs[0]; return false; }
            int q = 0;
            if (!internal::parseInt(fs[1], q) || q < 0) { msg = "库存数量无效。"; return false; }
            if (loaded.available[(size_t)sc] >= 0) { msg = "重复座位等级。"; return false; }
            loaded.available[(size_t)sc] = q;
        }
        for (int q : loaded.available) if (q < 0) { msg = "库存文件缺少座位等级。"; return false; }
        inv_ = loaded; return true;
    }

    bool RailTicketSystem::load_holidays(std::string& msg) {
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
            std::string ds = internal::trim(fs[0]);
            if (ds == "date" || ds == "日期") continue;
            Date h; std::string e;
            if (!parse_date(ds, h, e)) { msg = "高峰日文件行 " + std::to_string(ln) + " 无效。"; return false; }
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
            if (fs.size() != 12) { msg = "订单文件行 " + std::to_string(ln) + " 字段数错误。"; return false; }
            TicketOrder o;
            if (!parse_positive_int(fs[0], o.id)) { msg = "订单号无效。"; return false; }
            o.passenger_name = internal::trim(fs[1]);
            std::string e;
            if (!parse_date(fs[2], o.birth_date, e) ||
                !parse_date(fs[3], o.travel_date, e) ||
                !parse_seat_class(fs[4], o.seat) ||
                !parse_passenger_type(fs[5], o.passenger) ||
                !parse_ticket_type(fs[6], o.ticket)) {
                msg = "行 " + std::to_string(ln) + " 数据无效：" + e; return false;
            }
            if (!parse_positive_int(fs[7], o.quantity) ||
                !parse_positive_int(fs[8], o.seats_used) ||
                !parse_day_type(fs[9], o.day_type) ||
                !parse_price(fs[10], o.unit_price) ||
                !parse_price(fs[11], o.total_price)) {
                msg = "行 " + std::to_string(ln) + " 数量/价格无效。"; return false;
            }
            if (!validate_order_input(o.passenger_name, o.birth_date, o.travel_date, msg))
                return false;
            SpecialRequest sp = (o.passenger == PassengerType::Preferential)
                ? SpecialRequest::Preferential : SpecialRequest::None;
            TicketSelection sel;
            std::string pe;
            if (!select_ticket(o.birth_date, o.travel_date, o.seat, o.ticket,
                sp, sel, pe, holidays_, o.quantity) || sel.passenger != o.passenger) {
                msg = "行 " + std::to_string(ln) + " 乘客类型与年龄不符。"; return false;
            }
            o.age = calculate_age(o.birth_date, o.travel_date);
            o.day_type = sel.day; o.unit_price = sel.unit_price;
            o.total_price = sel.total_price; o.seats_used = sel.seats_required;
            if (std::find_if(loaded.begin(), loaded.end(),
                [&o](const TicketOrder& x) { return x.id == o.id; }) != loaded.end()) {
                msg = "订单号重复。"; return false;
            }
            hi = std::max(hi, o.id);
            loaded.push_back(o);
        }
        orders_ = std::move(loaded);
        next_id_ = hi + 1; return true;
    }

    bool RailTicketSystem::save_inventory(std::string& msg) {
        std::ofstream out(stock_, std::ios::trunc);
        if (!out) { msg = "库存保存失败：" + stock_; return false; }
        out << kStockHeader << '\n';
        for (size_t i = 0; i < kSeatClassCount; ++i)
            out << seat_class_key((SeatClass)i) << ',' << inv_.available[i] << '\n';
        out.flush();
        if (!out) { msg = "库存写入失败。"; return false; }
        return true;
    }

    bool RailTicketSystem::save_orders(std::string& msg) {
        std::ofstream out(order_, std::ios::trunc);
        if (!out) { msg = "订单保存失败：" + order_; return false; }
        out << kOrderHeader << '\n' << std::fixed << std::setprecision(2);
        for (auto& o : orders_) {
            out << o.id << ',' << o.passenger_name << ','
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
        if (recalculate_orders(ch, rm) && ch > 0)
            msg += " 重算 " + std::to_string(ch) + " 条订单。";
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
        if (recalculate_orders(ch, rm) && ch > 0)
            msg += " 重算 " + std::to_string(ch) + " 条订单。";
        return true;
    }

    bool RailTicketSystem::recalculate_orders(int& changed, std::string& msg) {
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
        if (dirty) { std::string sm; if (!save_orders(sm)) { msg = sm; return false; } }
        msg = "订单票价已重算。"; return true;
    }

    bool RailTicketSystem::save_holidays(std::string& msg) {
        std::ofstream out(holiday_, std::ios::trunc);
        if (!out) { msg = "高峰日保存失败。"; return false; }
        out << kHolidayHeader << '\n';
        for (auto& h : holidays_) out << format_date(h) << '\n';
        out.flush();
        if (!out) { msg = "高峰日写入失败。"; return false; }
        return true;
    }
}

// ============================================================
//  【第 3 部分】GUI 工具函数
// ============================================================

namespace ui {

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
    void SetText(HWND h, const std::string& s) {
        SetWindowTextW(h, W(s).c_str());
    }
    void SetTextW(HWND h, const std::wstring& s) {
        SetWindowTextW(h, s.c_str());
    }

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
} // namespace ui

// ============================================================
//  【第 4 部分】模态对话框基类
// ============================================================

namespace ui {

    class ModalDialog {
    public:
        virtual ~ModalDialog() = default;

        bool DoModal(HWND parent, const wchar_t* title, int width, int height) {
            parent_ = parent;
            WNDCLASSW wc = {};
            wc.lpfnWndProc = StaticProc;
            wc.hInstance = GetModuleHandleW(nullptr);
            wc.lpszClassName = L"RailModalDlgClass";
            wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
            wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
            RegisterClassW(&wc);

            RECT rc; GetWindowRect(parent, &rc);
            int x = (rc.left + rc.right - width) / 2;
            int y = (rc.top + rc.bottom - height) / 2;

            hwnd_ = CreateWindowExW(
                WS_EX_DLGMODALFRAME, L"RailModalDlgClass", title,
                WS_POPUP | WS_CAPTION | WS_SYSMENU,
                x, y, width, height,
                parent, nullptr, GetModuleHandleW(nullptr), this);
            if (!hwnd_) return false;

            CreateControls();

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
            return CreateWindowExW(0, L"STATIC", text,
                WS_CHILD | WS_VISIBLE, x, y, w, h,
                hwnd_, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
        }
        HWND MakeEdit(const wchar_t* text, int x, int y, int w, int h, int id) {
            return CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", text,
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                x, y, w, h, hwnd_, (HMENU)(INT_PTR)id,
                GetModuleHandleW(nullptr), nullptr);
        }
        HWND MakeButton(const wchar_t* text, int x, int y, int w, int h, int id) {
            return CreateWindowExW(0, L"BUTTON", text,
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                x, y, w, h, hwnd_, (HMENU)(INT_PTR)id,
                GetModuleHandleW(nullptr), nullptr);
        }
        HWND MakeCombo(int x, int y, int w, int h, int id) {
            return CreateWindowExW(WS_EX_CLIENTEDGE, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                x, y, w, h, hwnd_, (HMENU)(INT_PTR)id,
                GetModuleHandleW(nullptr), nullptr);
        }
        HWND MakeCheck(const wchar_t* text, int x, int y, int w, int h, int id) {
            return CreateWindowExW(0, L"BUTTON", text,
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                x, y, w, h, hwnd_, (HMENU)(INT_PTR)id,
                GetModuleHandleW(nullptr), nullptr);
        }

    private:
        HWND hwnd_ = nullptr;
        HWND parent_ = nullptr;
        bool done_ = false;
        bool ok_ = false;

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
            }
            LRESULT r = d->OnExtra(m, w, l);
            if (r != 0) return r;
            return DefWindowProcW(h, m, w, l);
        }
    };

} // namespace ui

// ============================================================
//  【第 5 部分】通用输入对话框
// ============================================================

namespace ui {

    class InputDialog : public ModalDialog {
    public:
        std::wstring value;
        void Setup(const wchar_t* label, const wchar_t* init) {
            label_ = label; value = init ? init : L"";
        }

    protected:
        void CreateControls() override {
            MakeStatic(label_.c_str(), 15, 20, 260, 20, -1);
            edit_ = MakeEdit(value.c_str(), 15, 45, 260, 24, 2001);
            MakeButton(L"确定", 195, 85, 80, 26, IDOK);
            MakeButton(L"取消", 110, 85, 80, 26, IDCANCEL);
            SetFocus(edit_);
        }
        void OnOK() override {
            wchar_t buf[512];
            GetWindowTextW(edit_, buf, 512);
            value = buf;
            EndDialog(true);
        }
        LRESULT OnExtra(UINT m, WPARAM w, LPARAM) override {
            if (m == WM_COMMAND && LOWORD(w) == 2001 && HIWORD(w) == EN_CHANGE) {
                return 0;
            }
            return 0;
        }
        std::wstring label_;
        HWND edit_ = nullptr;
    };

    bool AskString(HWND parent, const wchar_t* title, const wchar_t* label,
        std::wstring& out) {
        InputDialog dlg;
        dlg.Setup(label, out.c_str());
        if (!dlg.DoModal(parent, title, 300, 130)) return false;
        out = dlg.value;
        return true;
    }

} // namespace ui

// ============================================================
//  【第 6 部分】主窗口状态
// ============================================================

namespace ui {

    struct AppState {
        rail::RailTicketSystem* sys = nullptr;
        HWND hwndMain = nullptr;
        HWND hwndStatus = nullptr;
        HWND hwndList = nullptr;
        HWND hwndUserBtn = nullptr;
        HWND hwndAdminBtn = nullptr;
        int mode = 0; // 0=未选, 1=旅客, 2=管理
        std::vector<HWND> userBtns;
        std::vector<HWND> adminBtns;
        HFONT font = nullptr;
    } g;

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
    }

    void AddRow(const std::vector<std::wstring>& cols) {
        LVITEMW it = {};
        it.mask = LVIF_TEXT;
        it.iItem = ListView_GetItemCount(g.hwndList);
        it.pszText = const_cast<wchar_t*>(cols.empty() ? L"" : cols[0].c_str());
        ListView_InsertItem(g.hwndList, &it);
        for (size_t i = 1; i < cols.size(); ++i) {
            ListView_SetItemText(g.hwndList, it.iItem, (int)i,
                const_cast<wchar_t*>(cols[i].c_str()));
        }
    }

    void UpdateStatus() {
        if (!g.sys) return;
        const auto& inv = g.sys->inventory();
        std::wostringstream s;
        s << L"余票：";
        for (int i = 0; i < rail::kSeatClassCount; ++i) {
            if (i > 0) s << L"  |  ";
            s << W(rail::seat_class_name((rail::SeatClass)i))
                << L" " << inv.available[(size_t)i];
        }
        s << L"    订单 " << g.sys->orders().size()
            << L" 条，高峰日 " << g.sys->holiday_count() << L" 个";
        SetWindowTextW(g.hwndStatus, s.str().c_str());
    }

    void ShowUserMode(bool on) {
        for (HWND h : g.userBtns) ShowWindow(h, on ? SW_SHOW : SW_HIDE);
    }
    void ShowAdminMode(bool on) {
        for (HWND h : g.adminBtns) ShowWindow(h, on ? SW_SHOW : SW_HIDE);
    }

    // ---------- 各种操作 ----------

    void DoQueryFare() {
        SetupListColumns({
            { L"日期类型", 150 },
            { L"儿童票", 90 },{ L"学生票", 90 },{ L"成人票", 90 },
            { L"老年票", 90 },{ L"优待票", 90 }
            });
        for (int d = 0; d < rail::kDayTypeCount; ++d) {
            rail::DayType dt = (rail::DayType)d;
            std::vector<std::wstring> row;
            row.push_back(W(rail::day_type_name(dt)));
            for (int p = 0; p < rail::kPassengerTypeCount; ++p) {
                double price = rail::ticket_price(rail::SeatClass::Second, dt,
                    (rail::PassengerType)p, rail::TicketType::OneWay);
                row.push_back(W(Money(price)) + L" 元");
            }
            AddRow(row);
        }
    }

    void DoQueryStock() {
        SetupListColumns({
            { L"座位等级", 150 },{ L"余票", 120 }
            });
        const auto& inv = g.sys->inventory();
        for (int i = 0; i < rail::kSeatClassCount; ++i) {
            AddRow({ W(rail::seat_class_name((rail::SeatClass)i)),
                     std::to_wstring(inv.available[(size_t)i]) });
        }
        // 高峰日在下面
        if (g.sys->holiday_count() == 0) {
            AddRow({ L"（无自定义高峰日）", L"" });
        }
        else {
            AddRow({ L"--- 自定义高峰日 ---", L"" });
            for (auto& d : g.sys->holidays())
                AddRow({ W(rail::format_date(d)), L"节假日价" });
        }
    }

    void DoMyOrders() {
        std::wstring kw;
        if (!AskString(g.hwndMain, L"查询我的订单", L"乘客姓名（可包含部分）：", kw))
            return;
        if (kw.empty()) return;
        auto found = g.sys->find_by_passenger_name(U8(kw));
        SetupListColumns({
            { L"订单号", 80 },{ L"乘客", 80 },{ L"出行日期", 100 },
            { L"座位", 70 },{ L"乘客类型", 80 },{ L"票种", 70 },
            { L"数量", 50 },{ L"单价", 90 },{ L"合计", 90 }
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
        std::wostringstream s;
        s << L"共 " << found.size() << L" 条订单、" << tickets
            << L" 张票，合计 " << W(Money(total)) << L" 元。";
        SetWindowTextW(g.hwndStatus, s.str().c_str());
    }

    void DoCancelOrder() {
        std::wstring idStr;
        if (!AskString(g.hwndMain, L"退票", L"订单号：", idStr)) return;
        int id = 0;
        if (!internal::parseInt(U8(idStr), id)) {
            ShowError(g.hwndMain, "订单号无效。"); return;
        }
        const auto* o = g.sys->find_by_id(id);
        if (!o) { ShowError(g.hwndMain, "未找到订单。"); return; }
        std::ostringstream msg;
        msg << "确认退票？\n订单号：" << o->id
            << "\n乘客：" << o->passenger_name
            << "\n合计：" << std::fixed << std::setprecision(2) << o->total_price << " 元";
        if (!Confirm(g.hwndMain, msg.str())) return;
        std::string m;
        g.sys->remove_order(id, m);
        ShowInfo(g.hwndMain, m);
        UpdateStatus();
    }

    void DoAllOrders() {
        SetupListColumns({
            { L"订单号", 80 },{ L"乘客", 80 },{ L"出行日期", 100 },
            { L"座位", 70 },{ L"乘客类型", 80 },{ L"票种", 70 },
            { L"数量", 50 },{ L"单价", 90 },{ L"合计", 90 }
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
        SetWindowTextW(g.hwndStatus,
            (L"共 " + std::to_wstring(g.sys->orders().size()) +
                L" 条订单，合计 " + W(Money(total)) + L" 元").c_str());
    }

    void DoQueryOrder() {
        std::wstring kw;
        if (!AskString(g.hwndMain, L"查询订单", L"订单号或乘客姓名：", kw))
            return;
        if (kw.empty()) return;
        int id = 0;
        if (internal::parseInt(U8(kw), id)) {
            if (const auto* o = g.sys->find_by_id(id)) {
                SetupListColumns({
                    { L"订单号", 80 },{ L"乘客", 80 },{ L"出生", 100 },{ L"出行", 100 },
                    { L"座位", 70 },{ L"乘客类型", 80 },{ L"票种", 70 },
                    { L"数量", 50 },{ L"座位数", 60 },{ L"日期类型", 110 },
                    { L"单价", 90 },{ L"合计", 90 }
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
            { L"订单号", 80 },{ L"乘客", 80 },{ L"出行日期", 100 },
            { L"座位", 70 },{ L"乘客类型", 80 },{ L"票种", 70 },
            { L"数量", 50 },{ L"单价", 90 },{ L"合计", 90 }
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
        if (!internal::parseInt(U8(idStr), id)) {
            ShowError(g.hwndMain, "订单号无效。"); return;
        }
        const auto* o = g.sys->find_by_id(id);
        if (!o) { ShowError(g.hwndMain, "未找到订单。"); return; }
        if (!Confirm(g.hwndMain, "确认删除该订单并恢复余票？")) return;
        std::string m;
        g.sys->remove_order(id, m);
        ShowInfo(g.hwndMain, m);
        UpdateStatus();
    }

    void DoAddStock() {
        std::wstring seatStr;
        if (!AskString(g.hwndMain, L"补充余票",
            L"座位等级（second/first/business 或 二等座/一等座/商务座）：",
            seatStr)) return;
        rail::SeatClass sc;
        if (!rail::parse_seat_class(U8(seatStr), sc)) {
            ShowError(g.hwndMain, "座位等级无效。"); return;
        }
        std::wstring qtyStr;
        if (!AskString(g.hwndMain, L"补充余票", L"补充数量：", qtyStr)) return;
        int qty = 0;
        if (!internal::parseInt(U8(qtyStr), qty)) {
            ShowError(g.hwndMain, "数量无效。"); return;
        }
        std::string m;
        g.sys->add_stock(sc, qty, m);
        ShowInfo(g.hwndMain, m);
        UpdateStatus();
    }

    void DoSortOrders() {
        std::string m;
        g.sys->sort_by_price(m);
        ShowInfo(g.hwndMain, m);
        DoAllOrders();
    }

    void DoStatistics() {
        auto st = g.sys->statistics();
        SetupListColumns({
            { L"项目", 200 },{ L"数值", 200 }
            });
        AddRow({ L"订单数", std::to_wstring(st.order_count) });
        AddRow({ L"票数", std::to_wstring(st.ticket_count) });
        AddRow({ L"总销售额", W(Money(st.total_revenue)) + L" 元" });
        AddRow({ L"平均票价", W(Money(st.average_price)) + L" 元" });
        AddRow({ L"", L"" });
        AddRow({ L"--- 按座位等级 ---", L"" });
        for (int i = 0; i < rail::kSeatClassCount; ++i) {
            AddRow({ W(rail::seat_class_name((rail::SeatClass)i)),
                     std::to_wstring(st.seat_counts[(size_t)i]) + L" 张" });
        }
        AddRow({ L"", L"" });
        AddRow({ L"--- 按乘客类型 ---", L"" });
        for (int i = 0; i < rail::kPassengerTypeCount; ++i) {
            AddRow({ W(rail::passenger_type_name((rail::PassengerType)i)),
                     std::to_wstring(st.passenger_counts[(size_t)i]) + L" 张" });
        }
    }

    // ---------- 购票 / 修改订单 对话框 ----------

    class TicketDialog : public ModalDialog {
    public:
        rail::TicketOrder* existing = nullptr; // nullptr = 新建
        int created_id = 0;
        bool adminMode = false;

    protected:
        void CreateControls() override {
            bool edit = existing != nullptr;
            int y = 10;
            MakeStatic(edit ? L"修改订单" : L"购票", 15, y, 350, 20, -1);
            y += 30;

            auto mkRow = [&](const wchar_t* label, HWND& h, int hgt = 24) {
                MakeStatic(label, 15, y + 4, 90, 20, -1);
                y += hgt + 6;
                return h;
                };

            // 姓名
            MakeStatic(L"姓名：", 15, y, 90, 20, -1);
            name_ = MakeEdit(existing ? W(existing->passenger_name).c_str() : L"",
                110, y - 4, 280, 24, 2101);
            y += 32;

            // 出生日期
            MakeStatic(L"出生日期（YYYYMMDD）：", 15, y, 160, 20, -1);
            birth_ = MakeEdit(existing ? W(rail::format_date(existing->birth_date)).c_str() : L"19900101",
                180, y - 4, 210, 24, 2102);
            y += 32;

            // 出行日期
            MakeStatic(L"出行日期（YYYYMMDD）：", 15, y, 160, 20, -1);
            travel_ = MakeEdit(existing ? W(rail::format_date(existing->travel_date)).c_str() : L"",
                180, y - 4, 210, 24, 2103);
            y += 32;

            // 座位
            MakeStatic(L"座位等级：", 15, y, 90, 20, -1);
            seat_ = MakeCombo(110, y - 4, 280, 200, 2104);
            for (int i = 0; i < rail::kSeatClassCount; ++i)
                SendMessageW(seat_, CB_ADDSTRING, 0,
                    (LPARAM)W(rail::seat_class_name((rail::SeatClass)i)).c_str());
            SendMessageW(seat_, CB_SETCURSEL,
                existing ? (int)existing->seat : 0, 0);
            y += 32;

            // 票种
            MakeStatic(L"票的类型：", 15, y, 90, 20, -1);
            ticket_ = MakeCombo(110, y - 4, 280, 200, 2105);
            for (int i = 0; i < rail::kTicketTypeCount; ++i)
                SendMessageW(ticket_, CB_ADDSTRING, 0,
                    (LPARAM)W(rail::ticket_type_name((rail::TicketType)i)).c_str());
            SendMessageW(ticket_, CB_SETCURSEL,
                existing ? (int)existing->ticket : 0, 0);
            y += 32;

            // 数量
            MakeStatic(L"数量（1-9）：", 15, y, 100, 20, -1);
            qty_ = MakeEdit(existing ? std::to_wstring(existing->quantity).c_str() : L"1",
                120, y - 4, 80, 24, 2106);
            y += 32;

            // 优待
            pref_ = MakeCheck(L"优待票（残疾军人/消防救援人员等）",
                15, y, 350, 24, 2107);
            if (existing && existing->passenger == rail::PassengerType::Preferential)
                SendMessageW(pref_, BM_SETCHECK, BST_CHECKED, 0);
            y += 32;

            // 按钮
            MakeButton(L"确定", 210, y + 10, 80, 28, IDOK);
            MakeButton(L"取消", 110, y + 10, 80, 28, IDCANCEL);
            SetFocus(name_);
        }

        void OnOK() override {
            std::string name = GetText(name_);
            std::string birthStr = GetText(birth_);
            std::string travelStr = GetText(travel_);
            rail::Date b, v;
            std::string err;
            if (!rail::parse_date(birthStr, b, err)) { ShowError(Handle(), err); return; }
            if (!rail::parse_date(travelStr, v, err)) { ShowError(Handle(), err); return; }
            int seatIdx = (int)SendMessageW(seat_, CB_GETCURSEL, 0, 0);
            int ticketIdx = (int)SendMessageW(ticket_, CB_GETCURSEL, 0, 0);
            if (seatIdx < 0 || ticketIdx < 0) {
                ShowError(Handle(), "请选择座位等级和票种。"); return;
            }
            rail::SeatClass sc = (rail::SeatClass)seatIdx;
            rail::TicketType tk = (rail::TicketType)ticketIdx;
            int qty = 0;
            if (!internal::parseInt(GetText(qty_), qty) || qty < 1 || qty > rail::kMaxQuantity) {
                ShowError(Handle(), "数量必须是 1~9。"); return;
            }
            rail::SpecialRequest sp =
                SendMessageW(pref_, BM_GETCHECK, 0, 0) == BST_CHECKED
                ? rail::SpecialRequest::Preferential
                : rail::SpecialRequest::None;

            std::string m;
            if (existing) {
                if (!g.sys->update_order(existing->id, name, b, v, sc, tk, sp, qty, m)) {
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

    public:
        std::string ok_msg_;

    private:
        HWND name_ = nullptr, birth_ = nullptr, travel_ = nullptr;
        HWND seat_ = nullptr, ticket_ = nullptr, qty_ = nullptr, pref_ = nullptr;
    };

    void DoBuyTicket(bool adminMode) {
        TicketDialog dlg;
        dlg.adminMode = adminMode;
        if (dlg.DoModal(g.hwndMain, adminMode ? L"管理端-代客下单" : L"购票", 440, 360)) {
            ShowInfo(g.hwndMain, dlg.ok_msg_);
            UpdateStatus();
            DoAllOrders();
        }
    }

    void DoUpdateOrder() {
    std::wstring idStr;
    if (!AskString(g.hwndMain, L"修改订单", L"订单号：", idStr)) return;
    int id = 0;
    if (!internal::parseInt(U8(idStr), id)) {
        ShowError(g.hwndMain, "订单号无效。"); return;
    }
    const auto* o = g.sys->find_by_id(id);
    if (!o) { ShowError(g.hwndMain, "未找到订单。"); return; }

    TicketDialog dlg;
    dlg.existing = const_cast<rail::TicketOrder*>(o);

    if (dlg.DoModal(g.hwndMain, L"修改订单", 440, 360)) {
        ShowInfo(g.hwndMain, dlg.ok_msg_);
        UpdateStatus();
        DoAllOrders();
    }
}

    // ---------- 高峰日管理 ----------

    class HolidayDialog : public ModalDialog {
    protected:
        void CreateControls() override {
            MakeStatic(L"高峰日列表：", 15, 10, 200, 20, -1);
            list_ = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
                15, 35, 380, 240, Handle(), (HMENU)(INT_PTR)2201,
                GetModuleHandleW(nullptr), nullptr);
            ListView_SetExtendedListViewStyle(list_, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
            LVCOLUMNW c = {};
            c.mask = LVCF_TEXT | LVCF_WIDTH;
            c.cx = 300; c.pszText = const_cast<wchar_t*>(L"日期");
            ListView_InsertColumn(list_, 0, &c);

            MakeStatic(L"日期（YYYYMMDD 或 YYYY-MM-DD）：", 15, 290, 220, 20, -1);
            edit_ = MakeEdit(L"", 240, 286, 155, 24, 2202);
            MakeButton(L"添加", 15, 320, 80, 28, 2203);
            MakeButton(L"删除选中", 105, 320, 100, 28, 2204);
            MakeButton(L"关闭", 310, 320, 80, 28, IDCANCEL);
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
                if (id == 2203) { // 添加
                    rail::Date d; std::string err;
                    if (!rail::parse_date(GetText(edit_), d, err)) {
                        ShowError(Handle(), err); return 0;
                    }
                    std::string msg;
                    g.sys->add_holiday(d, msg);
                    Refresh();
                    UpdateStatus();
                    return 0;
                }
                if (id == 2204) { // 删除
                    int sel = ListView_GetNextItem(list_, -1, LVNI_SELECTED);
                    if (sel < 0) { ShowError(Handle(), "请先选中一行。"); return 0; }
                    rail::Date d;
                    std::string err;
                    if (!rail::parse_date(GetText(edit_), d, err)) {
                        // 用选中行的日期
                        wchar_t buf[64];
                        ListView_GetItemText(list_, sel, 0, buf, 64);
                        if (!rail::parse_date(U8(buf), d, err)) {
                            ShowError(Handle(), err); return 0;
                        }
                    }
                    std::string msg;
                    g.sys->remove_holiday(d, msg);
                    Refresh();
                    UpdateStatus();
                    return 0;
                }
            }
            return 0;
        }

    private:
        HWND list_ = nullptr, edit_ = nullptr;
    };

    void DoHolidayManage() {
        HolidayDialog dlg;
        dlg.DoModal(g.hwndMain, L"高峰日管理", 420, 380);
    }

    // ---------- 切换模式 ----------

    void SwitchMode(int mode) {
        g.mode = mode;
        ShowUserMode(mode == 1);
        ShowAdminMode(mode == 2);
        if (mode == 1) {
            DoQueryStock();
        }
        else if (mode == 2) {
            DoAllOrders();
        }
    }

} // namespace ui

// ============================================================
//  【第 7 部分】按钮 ID 与主窗口过程
// ============================================================

#define ID_BTN_USER_MODE   1001
#define ID_BTN_ADMIN_MODE  1002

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

namespace ui {

    LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
        case WM_CREATE: {
            g.hwndMain = hwnd;

            // 字体
            g.font = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");

            // 模式切换按钮
            g.hwndUserBtn = CreateWindowExW(0, L"BUTTON", L"旅客端",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                10, 10, 120, 32, hwnd, (HMENU)ID_BTN_USER_MODE,
                GetModuleHandleW(nullptr), nullptr);
            g.hwndAdminBtn = CreateWindowExW(0, L"BUTTON", L"管理端",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                140, 10, 120, 32, hwnd, (HMENU)ID_BTN_ADMIN_MODE,
                GetModuleHandleW(nullptr), nullptr);
            SendMessageW(g.hwndUserBtn, WM_SETFONT, (WPARAM)g.font, TRUE);
            SendMessageW(g.hwndAdminBtn, WM_SETFONT, (WPARAM)g.font, TRUE);

            // 状态栏
            g.hwndStatus = CreateWindowExW(0, L"STATIC", L"",
                WS_CHILD | WS_VISIBLE, 280, 16, 700, 22,
                hwnd, (HMENU)-1, GetModuleHandleW(nullptr), nullptr);
            SendMessageW(g.hwndStatus, WM_SETFONT, (WPARAM)g.font, TRUE);

            // ListView
            g.hwndList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
                220, 50, 760, 600, hwnd, (HMENU)ID_LISTVIEW,
                GetModuleHandleW(nullptr), nullptr);
            ListView_SetExtendedListViewStyle(g.hwndList,
                LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
            SendMessageW(g.hwndList, WM_SETFONT, (WPARAM)g.font, TRUE);

            // 旅客端按钮
            auto mkBtn = [&](const wchar_t* text, int y, int id) {
                HWND b = CreateWindowExW(0, L"BUTTON", text,
                    WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
                    10, y, 195, 32, hwnd, (HMENU)(INT_PTR)id,
                    GetModuleHandleW(nullptr), nullptr);
                SendMessageW(b, WM_SETFONT, (WPARAM)g.font, TRUE);
                return b;
                };
            g.userBtns.push_back(mkBtn(L"查询票价", 50, ID_BTN_QFARE));
            g.userBtns.push_back(mkBtn(L"余票与高峰日", 90, ID_BTN_QSTOCK));
            g.userBtns.push_back(mkBtn(L"购票", 130, ID_BTN_BUY));
            g.userBtns.push_back(mkBtn(L"查询我的订单", 170, ID_BTN_MYORDERS));
            g.userBtns.push_back(mkBtn(L"退票", 210, ID_BTN_CANCEL));

            // 管理端按钮
            g.adminBtns.push_back(mkBtn(L"查询票价", 50, ID_BTN_QFARE));
            g.adminBtns.push_back(mkBtn(L"查看全部订单", 90, ID_BTN_ALLORDERS));
            g.adminBtns.push_back(mkBtn(L"查询订单", 130, ID_BTN_QORDER));
            g.adminBtns.push_back(mkBtn(L"代客下单", 170, ID_BTN_ADMINBUY));
            g.adminBtns.push_back(mkBtn(L"修改订单", 210, ID_BTN_UPDATE));
            g.adminBtns.push_back(mkBtn(L"删除订单", 250, ID_BTN_DELETE));
            g.adminBtns.push_back(mkBtn(L"补充余票", 290, ID_BTN_ADDSTOCK));
            g.adminBtns.push_back(mkBtn(L"按总价排序", 330, ID_BTN_SORT));
            g.adminBtns.push_back(mkBtn(L"统计", 370, ID_BTN_STATS));
            g.adminBtns.push_back(mkBtn(L"高峰日管理", 410, ID_BTN_HOLIDAY));

            ShowUserMode(false);
            ShowAdminMode(false);

            // 初始化默认模式为旅客端
            SwitchMode(1);

            UpdateStatus();
            break;
        }
        case WM_SIZE: {
            int w = LOWORD(lp), h = HIWORD(lp);
            if (g.hwndList)
                MoveWindow(g.hwndList, 220, 50, w - 230, h - 60, TRUE);
            if (g.hwndStatus)
                MoveWindow(g.hwndStatus, 280, 16, w - 290, 22, TRUE);
            break;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp);
            switch (id) {
            case ID_BTN_USER_MODE: SwitchMode(1); break;
            case ID_BTN_ADMIN_MODE: SwitchMode(2); break;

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
            if (g.font) DeleteObject(g.font);
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
        }
        return 0;
    }

} // namespace ui

// ============================================================
//  【第 8 部分】入口
// ============================================================

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    // 通用控件初始化
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    // 确保 data 目录存在
    std::error_code ec;
    std::filesystem::create_directories("data", ec);

    // 创建 system 对象
    static rail::RailTicketSystem system("data/stock.csv", "data/orders.csv",
        "data/holidays.csv");
    ui::g.sys = &system;

    std::string message;
    if (!system.load_data(message)) {
        std::string prompt = "数据加载失败：" + message +
            "\n是否初始化默认数据（余票各 100、订单清空）？";
        if (MessageBoxW(nullptr, ui::W(prompt).c_str(), L"高铁票务系统",
            MB_YESNO | MB_ICONQUESTION) != IDYES) {
            return 0;
        }
        if (!system.initialize_default_data(message)) {
            MessageBoxW(nullptr, ui::W(message).c_str(), L"初始化失败",
                MB_OK | MB_ICONERROR);
            return 1;
        }
    }

    // 注册主窗口
    WNDCLASSW wc = {};
    wc.lpfnWndProc = ui::MainWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"RailTicketMainWindow";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"RailTicketMainWindow",
        L"高铁票务系统",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1020, 700,
        nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}