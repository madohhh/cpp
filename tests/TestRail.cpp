#ifndef RAIL_TICKET_NO_UI
#define RAIL_TICKET_NO_UI 1
#endif
#include "../src/rail_ticket.cpp"

#include <atomic>
#include <chrono>

namespace {

int failures = 0;

void report_failure(const char* expression, int line) {
    std::cerr << "[FAIL] line " << line << ": " << expression << '\n';
    ++failures;
}

#define CHECK(expression)                                                 \
    do {                                                                  \
        if (!(expression)) {                                              \
            report_failure(#expression, __LINE__);                        \
        }                                                                 \
    } while (false)

template <typename Left, typename Right>
void check_equal(
    const Left& actual,
    const Right& expected,
    const char* actual_expression,
    const char* expected_expression,
    int line
) {
    if (!(actual == expected)) {
        std::cerr << "[FAIL] line " << line << ": " << actual_expression
                  << " == " << expected_expression << '\n';
        ++failures;
    }
}

#define CHECK_EQ(actual, expected)                                        \
    do {                                                                  \
        check_equal(                                                      \
            (actual), (expected), #actual, #expected, __LINE__            \
        );                                                                \
    } while (false)

void check_near(double actual, double expected, int line) {
    if (std::fabs(actual - expected) >= 0.005) {
        std::cerr << "[FAIL] line " << line << ": expected "
                  << expected << ", got " << actual << '\n';
        ++failures;
    }
}

#define CHECK_NEAR(actual, expected)                                      \
    check_near((actual), (expected), __LINE__)

class TempDir {
public:
    TempDir() {
        static std::atomic<int> counter{0};
        const auto stamp = std::chrono::steady_clock::now()
                               .time_since_epoch()
                               .count();
        path_ = std::filesystem::temp_directory_path() /
                ("rail_ticket_tests_" + std::to_string(stamp) + "_" +
                 std::to_string(counter.fetch_add(1)));
        std::filesystem::create_directories(path_);
    }

    ~TempDir() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    std::string file(const std::string& name) const {
        return (path_ / name).string();
    }

private:
    std::filesystem::path path_;
};

void write_text(const std::string& path, const std::string& content) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output << content;
}

rail::RailTicketSystem make_system(const TempDir& directory) {
    return rail::RailTicketSystem(
        directory.file("stock.csv"),
        directory.file("orders.csv"),
        directory.file("holidays.csv")
    );
}

void test_dates_and_age() {
    CHECK(rail::is_leap_year(2000));
    CHECK(rail::is_leap_year(2024));
    CHECK(!rail::is_leap_year(1900));
    CHECK(!rail::is_leap_year(2023));
    CHECK(rail::is_valid_date({2024, 2, 29}));
    CHECK(!rail::is_valid_date({2023, 2, 29}));
    CHECK(!rail::is_valid_date({2026, 4, 31}));

    rail::Date parsed;
    std::string error;
    CHECK(rail::parse_date("2024-02-29", parsed, error));
    CHECK((parsed == rail::Date{2024, 2, 29}));
    CHECK(rail::parse_date("20240229", parsed, error));
    CHECK(!rail::parse_date("2024/02/29", parsed, error));
    CHECK_EQ(rail::format_date({2024, 2, 29}), std::string("2024-02-29"));

    CHECK_EQ(rail::calculate_age({2000, 5, 10}, {2025, 5, 9}), 24);
    CHECK_EQ(rail::calculate_age({2000, 5, 10}, {2025, 5, 10}), 25);
    CHECK_EQ(rail::calculate_age({2024, 1, 1}, {2024, 1, 1}), 0);
    CHECK_EQ(rail::calculate_age({2024, 1, 1}, {2023, 12, 31}), -1);
}

void test_day_classification() {
    const rail::HolidayCalendar no_custom;
    CHECK(
        rail::classify_day({2024, 1, 1}, no_custom) ==
        rail::DayType::Normal
    );
    CHECK(
        rail::classify_day({2024, 1, 6}, no_custom) ==
        rail::DayType::Peak
    );
    CHECK(
        rail::classify_day({2024, 7, 3}, no_custom) ==
        rail::DayType::Peak
    );
    CHECK(
        rail::classify_day({2024, 10, 1}, no_custom) ==
        rail::DayType::SpecialPeak
    );
    CHECK(
        rail::classify_day({2024, 5, 5}, no_custom) ==
        rail::DayType::SpecialPeak
    );

    const rail::HolidayCalendar custom{{2024, 3, 6}};
    CHECK(
        rail::classify_day({2024, 3, 6}, custom) ==
        rail::DayType::SpecialPeak
    );
    CHECK(
        rail::classify_day({2024, 3, 7}, custom) ==
        rail::DayType::Normal
    );
}

void test_fare_rules() {
    CHECK_NEAR(rail::base_fare(rail::SeatClass::Second), 460.0);
    CHECK_NEAR(rail::base_fare(rail::SeatClass::First), 760.0);
    CHECK_NEAR(rail::base_fare(rail::SeatClass::Business), 1420.0);

    CHECK_NEAR(
        rail::ticket_price(
            rail::SeatClass::Second,
            rail::DayType::Normal,
            rail::PassengerType::Adult,
            rail::TicketType::OneWay
        ),
        460.0
    );
    CHECK_NEAR(
        rail::ticket_price(
            rail::SeatClass::First,
            rail::DayType::Peak,
            rail::PassengerType::Student,
            rail::TicketType::OneWay
        ),
        668.8
    );
    CHECK_NEAR(
        rail::ticket_price(
            rail::SeatClass::Business,
            rail::DayType::SpecialPeak,
            rail::PassengerType::Senior,
            rail::TicketType::OneWay
        ),
        1242.5
    );
    CHECK_NEAR(
        rail::ticket_price(
            rail::SeatClass::Second,
            rail::DayType::SpecialPeak,
            rail::PassengerType::Child,
            rail::TicketType::OneWay
        ),
        287.5
    );
    CHECK_NEAR(
        rail::ticket_price(
            rail::SeatClass::Second,
            rail::DayType::Normal,
            rail::PassengerType::Preferential,
            rail::TicketType::RoundTrip
        ),
        414.0
    );
    CHECK_NEAR(
        rail::ticket_price(
            rail::SeatClass::Second,
            rail::DayType::Normal,
            rail::PassengerType::Adult,
            rail::TicketType::RoundTrip
        ),
        828.0
    );
    CHECK_NEAR(
        rail::order_total_price(828.0, 5),
        3933.0
    );
}

void test_ticket_selection_and_age_types() {
    const rail::HolidayCalendar no_custom;
    rail::TicketSelection selection;
    std::string error;

    CHECK(rail::select_ticket(
        {2012, 1, 2},
        {2024, 1, 1},
        rail::SeatClass::Second,
        rail::TicketType::OneWay,
        rail::SpecialRequest::None,
        1,
        selection,
        error,
        no_custom
    ));
    CHECK(selection.passenger == rail::PassengerType::Child);

    CHECK(rail::select_ticket(
        {2012, 1, 1},
        {2024, 1, 1},
        rail::SeatClass::Second,
        rail::TicketType::OneWay,
        rail::SpecialRequest::None,
        1,
        selection,
        error,
        no_custom
    ));
    CHECK(selection.passenger == rail::PassengerType::Student);

    CHECK(rail::select_ticket(
        {1999, 1, 1},
        {2024, 1, 1},
        rail::SeatClass::Second,
        rail::TicketType::OneWay,
        rail::SpecialRequest::None,
        1,
        selection,
        error,
        no_custom
    ));
    CHECK(selection.passenger == rail::PassengerType::Adult);

    CHECK(rail::select_ticket(
        {1965, 1, 1},
        {2024, 1, 1},
        rail::SeatClass::Second,
        rail::TicketType::OneWay,
        rail::SpecialRequest::None,
        1,
        selection,
        error,
        no_custom
    ));
    CHECK(selection.passenger == rail::PassengerType::Adult);

    CHECK(rail::select_ticket(
        {1964, 1, 1},
        {2024, 1, 1},
        rail::SeatClass::Second,
        rail::TicketType::OneWay,
        rail::SpecialRequest::None,
        1,
        selection,
        error,
        no_custom
    ));
    CHECK(selection.passenger == rail::PassengerType::Senior);

    CHECK(rail::select_ticket(
        {1990, 1, 1},
        {2024, 1, 1},
        rail::SeatClass::Second,
        rail::TicketType::RoundTrip,
        rail::SpecialRequest::Preferential,
        5,
        selection,
        error,
        no_custom
    ));
    CHECK(selection.passenger == rail::PassengerType::Preferential);
    CHECK(selection.group_discount);
    CHECK_EQ(selection.seats_required, 10);
    CHECK_NEAR(selection.unit_price, 414.0);
    CHECK_NEAR(selection.total_price, 5 * 414.0 * 0.95);
}

void test_inventory_rules() {
    rail::Inventory inventory = rail::default_inventory();
    CHECK_EQ(inventory.count(rail::SeatClass::Second), 100);
    CHECK(inventory.take(rail::SeatClass::Second, 30));
    CHECK_EQ(inventory.count(rail::SeatClass::Second), 70);
    CHECK(!inventory.take(rail::SeatClass::Second, 71));
    CHECK(inventory.restore(rail::SeatClass::Second, 30));
    CHECK_EQ(inventory.count(rail::SeatClass::Second), 100);

    std::string error;
    CHECK(inventory.replenish(rail::SeatClass::First, 5, error));
    CHECK_EQ(inventory.count(rail::SeatClass::First), 105);
    CHECK(!inventory.replenish(rail::SeatClass::First, 0, error));
    CHECK(!inventory.replenish(rail::SeatClass::First, -1, error));
}

void test_order_lifecycle_and_persistence() {
    TempDir directory;
    rail::RailTicketSystem system = make_system(directory);
    std::string message;
    CHECK(system.initialize_default_data(message));

    int id = 0;
    CHECK(system.create_order(
        "测试乘客",
        {2000, 1, 1},
        {2024, 1, 1},
        rail::SeatClass::Second,
        rail::TicketType::OneWay,
        rail::SpecialRequest::None,
        2,
        id,
        message
    ));
    CHECK_EQ(id, 100001);
    CHECK_EQ(system.inventory().count(rail::SeatClass::Second), 98);

    const rail::TicketOrder* created = system.find_by_id(id);
    CHECK(created != nullptr);
    if (created != nullptr) {
        CHECK(created->passenger == rail::PassengerType::Student);
        CHECK_NEAR(created->unit_price, 368.0);
        CHECK_NEAR(created->total_price, 736.0);
        CHECK_EQ(created->seats_used, 2);
    }

    CHECK(system.update_order(
        id,
        "测试乘客",
        {2000, 1, 1},
        {2024, 1, 6},
        rail::SeatClass::First,
        rail::TicketType::RoundTrip,
        rail::SpecialRequest::None,
        1,
        message
    ));
    CHECK_EQ(system.inventory().count(rail::SeatClass::Second), 100);
    CHECK_EQ(system.inventory().count(rail::SeatClass::First), 98);
    const rail::TicketOrder* updated = system.find_by_id(id);
    CHECK(updated != nullptr);
    if (updated != nullptr) {
        CHECK(updated->day_type == rail::DayType::Peak);
        CHECK_NEAR(updated->unit_price, 1203.84);
    }

    rail::RailTicketSystem reloaded = make_system(directory);
    CHECK(reloaded.load_data(message));
    CHECK_EQ(reloaded.orders().size(), static_cast<std::size_t>(1));

    int second_id = 0;
    CHECK(reloaded.create_order(
        "第二乘客",
        {1990, 1, 1},
        {2024, 3, 6},
        rail::SeatClass::Second,
        rail::TicketType::OneWay,
        rail::SpecialRequest::None,
        1,
        second_id,
        message
    ));
    CHECK_EQ(second_id, 100002);

    CHECK(reloaded.remove_order(id, message));
    CHECK_EQ(reloaded.inventory().count(rail::SeatClass::First), 100);
    CHECK(reloaded.find_by_id(id) == nullptr);
}

void test_insufficient_stock() {
    TempDir directory;
    write_text(
        directory.file("stock.csv"),
        "seat_class,available\nsecond,100\nfirst,100\nbusiness,1\n"
    );
    write_text(
        directory.file("orders.csv"),
        "id,passenger_name,birth_date,travel_date,seat_class,passenger_type,"
        "ticket_type,quantity,seats_used,day_type,unit_price,total_price\n"
    );
    write_text(directory.file("holidays.csv"), "date\n");

    rail::RailTicketSystem system = make_system(directory);
    std::string message;
    CHECK(system.load_data(message));

    int id = 0;
    CHECK(!system.create_order(
        "库存测试",
        {1990, 1, 1},
        {2024, 1, 1},
        rail::SeatClass::Business,
        rail::TicketType::RoundTrip,
        rail::SpecialRequest::None,
        1,
        id,
        message
    ));
    CHECK_EQ(system.inventory().count(rail::SeatClass::Business), 1);
    CHECK(system.orders().empty());
}

void test_holiday_recalculation() {
    TempDir directory;
    rail::RailTicketSystem system = make_system(directory);
    std::string message;
    CHECK(system.initialize_default_data(message));

    int id = 0;
    CHECK(system.create_order(
        "节假日测试",
        {1990, 1, 1},
        {2024, 3, 6},
        rail::SeatClass::Second,
        rail::TicketType::OneWay,
        rail::SpecialRequest::None,
        1,
        id,
        message
    ));
    CHECK_NEAR(system.find_by_id(id)->total_price, 460.0);

    CHECK(system.add_holiday({2024, 3, 6}, message));
    CHECK(system.find_by_id(id)->day_type == rail::DayType::SpecialPeak);
    CHECK_NEAR(system.find_by_id(id)->total_price, 575.0);

    rail::RailTicketSystem reloaded = make_system(directory);
    CHECK(reloaded.load_data(message));
    CHECK_NEAR(reloaded.find_by_id(id)->total_price, 575.0);
    CHECK(reloaded.remove_holiday({2024, 3, 6}, message));
    CHECK(reloaded.find_by_id(id)->day_type == rail::DayType::Normal);
    CHECK_NEAR(reloaded.find_by_id(id)->total_price, 460.0);
}

void test_csv_roundtrip_and_validation() {
    TempDir directory;
    rail::RailTicketSystem system = make_system(directory);
    std::string message;
    CHECK(system.initialize_default_data(message));

    int id = 0;
    CHECK(system.create_order(
        "张,三 \"测试\"",
        {1990, 1, 1},
        {2024, 1, 1},
        rail::SeatClass::Second,
        rail::TicketType::OneWay,
        rail::SpecialRequest::None,
        1,
        id,
        message
    ));

    rail::RailTicketSystem loaded = make_system(directory);
    CHECK(loaded.load_data(message));
    CHECK_EQ(loaded.orders().size(), static_cast<std::size_t>(1));
    CHECK_EQ(
        loaded.orders()[0].passenger_name,
        std::string("张,三 \"测试\"")
    );

    TempDir bad_directory;
    write_text(
        bad_directory.file("stock.csv"),
        "seat_class,available\nsecond,100\nfirst,100\nbusiness,100\n"
    );
    write_text(
        bad_directory.file("orders.csv"),
        "id,passenger_name,birth_date,travel_date,seat_class,passenger_type,"
        "ticket_type,quantity,seats_used,day_type,unit_price,total_price\n"
        "bad,row\n"
        "100001,正常,1990-01-01,2024-01-01,second,adult,one_way,1,1,"
        "normal,460.00,460.00\n"
    );
    write_text(bad_directory.file("holidays.csv"), "date\n");
    rail::RailTicketSystem bad = make_system(bad_directory);
    CHECK(bad.load_data(message));
    CHECK_EQ(bad.orders().size(), static_cast<std::size_t>(1));
    CHECK(message.find("跳过 1") != std::string::npos);
}

void test_sort_and_statistics() {
    TempDir directory;
    rail::RailTicketSystem system = make_system(directory);
    std::string message;
    CHECK(system.initialize_default_data(message));

    int id1 = 0;
    int id2 = 0;
    int id3 = 0;
    CHECK(system.create_order(
        "成人",
        {1990, 1, 1},
        {2024, 1, 1},
        rail::SeatClass::Second,
        rail::TicketType::OneWay,
        rail::SpecialRequest::None,
        1,
        id1,
        message
    ));
    CHECK(system.create_order(
        "学生",
        {2000, 1, 1},
        {2024, 1, 1},
        rail::SeatClass::First,
        rail::TicketType::OneWay,
        rail::SpecialRequest::None,
        1,
        id2,
        message
    ));
    CHECK(system.create_order(
        "儿童",
        {2014, 1, 1},
        {2024, 1, 1},
        rail::SeatClass::Second,
        rail::TicketType::OneWay,
        rail::SpecialRequest::None,
        5,
        id3,
        message
    ));

    const rail::SalesStatistics stats = system.statistics();
    CHECK_EQ(stats.order_count, 3);
    CHECK_EQ(stats.ticket_count, 7);
    CHECK_NEAR(stats.total_revenue, 2160.5);
    CHECK_EQ(stats.seat_counts[0], 6);
    CHECK_EQ(stats.passenger_counts[0], 5);

    CHECK(system.sort_by_price(message));
    CHECK_EQ(system.orders()[0].id, id1);
    CHECK_EQ(system.orders()[1].id, id2);
    CHECK_EQ(system.orders()[2].id, id3);
}

int check_sample_data(const std::string& directory) {
    rail::RailTicketSystem system(
        (std::filesystem::path(directory) / "stock.csv").string(),
        (std::filesystem::path(directory) / "orders.csv").string(),
        (std::filesystem::path(directory) / "holidays.csv").string()
    );
    std::string message;
    if (!system.load_data(message)) {
        std::cerr << "数据校验失败：" << message << '\n';
        return 1;
    }
    if (!system.orders().empty()) {
        std::cerr << "样例订单文件应为空。\n";
        return 1;
    }
    std::cout << "样例数据校验成功：" << system.orders().size()
              << " 条订单。\n";
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc >= 3 && std::string(argv[1]) == "--check-data") {
        return check_sample_data(argv[2]);
    }

    test_dates_and_age();
    test_day_classification();
    test_fare_rules();
    test_ticket_selection_and_age_types();
    test_inventory_rules();
    test_order_lifecycle_and_persistence();
    test_insufficient_stock();
    test_holiday_recalculation();
    test_csv_roundtrip_and_validation();
    test_sort_and_statistics();

    if (failures == 0) {
        std::cout << "所有测试通过：10 组测试。\n";
        return 0;
    }
    std::cerr << failures << " 处断言失败。\n";
    return 1;
}
