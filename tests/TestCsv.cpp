#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "CsvStore.h"
#include "TestFramework.h"
#include "TestUtil.h"

TEST_CASE(csv_orders_roundtrip_and_escape) {
    train_test::TempDir dir;
    const std::string path = dir.file("orders.csv");

    train::Order order;
    order.id = "T00000001";
    order.passengerName = "张,三 \"测试\"";
    order.birthDate = 20060101;
    order.age = 20;
    order.passengerType = train::PassengerType::Student;
    order.seat = train::SeatClass::First;
    order.dayType = train::DayType::Holiday;
    order.ticketType = train::TicketType::RoundTrip;
    order.quantity = 2;
    order.seatsUsed = 4;
    order.unitPriceCents = 136800;
    order.totalCents = 273600;

    std::string message;
    CHECK(train::CsvStore::saveOrders(path, {order}, message));

    std::ifstream input(path, std::ios::binary);
    const std::string content(
        (std::istreambuf_iterator<char>(input)),
        std::istreambuf_iterator<char>()
    );
    CHECK(content.size() >= 3);
    CHECK(static_cast<unsigned char>(content[0]) == 0xEF);
    CHECK(static_cast<unsigned char>(content[1]) == 0xBB);
    CHECK(static_cast<unsigned char>(content[2]) == 0xBF);

    std::vector<train::Order> loaded;
    CHECK(train::CsvStore::loadOrders(path, loaded, message));
    CHECK_EQ(loaded.size(), static_cast<std::size_t>(1));
    CHECK_EQ(loaded[0].passengerName, order.passengerName);
    CHECK_EQ(loaded[0].unitPriceCents, order.unitPriceCents);
    CHECK_EQ(loaded[0].totalCents, order.totalCents);
    CHECK(loaded[0].seat == order.seat);
    CHECK(loaded[0].ticketType == order.ticketType);
}

TEST_CASE(csv_orders_skip_bad_rows) {
    train_test::TempDir dir;
    const std::string path = dir.file("orders.csv");
    CHECK(train_test::writeTextFile(
        path,
        "orderId,passengerName,birthDate,age,passengerType,seatClass,"
        "dayType,ticketType,quantity,seatsUsed,unitPriceCents,totalCents\n"
        "T00000001,正常,20000101,26,成人票,二等座,平日,单程票,1,1,50000,50000\n"
        "T00000001,重复,20000101,26,成人票,二等座,平日,单程票,1,1,50000,50000\n"
        "bad,data\n"
        "T00000003,类型错误,20000101,26,学生票,二等座,平日,单程票,1,1,50000,50000\n"
        "T00000004,金额错误,20000101,26,成人票,二等座,平日,单程票,2,2,50000,90000\n"
    ));

    std::vector<train::Order> loaded;
    std::string message;
    CHECK(train::CsvStore::loadOrders(path, loaded, message));
    CHECK_EQ(loaded.size(), static_cast<std::size_t>(1));
    CHECK_EQ(loaded[0].passengerName, std::string("正常"));
    CHECK(message.find("跳过 4") != std::string::npos);
}

TEST_CASE(csv_stock_roundtrip) {
    train_test::TempDir dir;
    const std::string path = dir.file("seat_stock.csv");

    train::SeatStock stock;
    CHECK(stock.setCount(train::SeatClass::Second, 12));
    CHECK(stock.setCount(train::SeatClass::First, 34));
    CHECK(stock.setCount(train::SeatClass::Business, 56));

    std::string message;
    CHECK(train::CsvStore::saveStock(path, stock, message));

    train::SeatStock loaded;
    CHECK(train::CsvStore::loadStock(path, loaded, message));
    CHECK_EQ(loaded.count(train::SeatClass::Second), 12);
    CHECK_EQ(loaded.count(train::SeatClass::First), 34);
    CHECK_EQ(loaded.count(train::SeatClass::Business), 56);
}

TEST_CASE(csv_stock_missing_rows_keep_defaults) {
    train_test::TempDir dir;
    const std::string path = dir.file("seat_stock.csv");
    CHECK(train_test::writeTextFile(
        path,
        "seatClass,stock\n"
        "二等座,12\n"
        "bad,row\n"
    ));

    train::SeatStock loaded;
    std::string message;
    CHECK(train::CsvStore::loadStock(path, loaded, message));
    CHECK_EQ(loaded.count(train::SeatClass::Second), 12);
    CHECK_EQ(
        loaded.count(train::SeatClass::First),
        train::SeatStock::defaultCount(train::SeatClass::First)
    );
    CHECK_EQ(
        loaded.count(train::SeatClass::Business),
        train::SeatStock::defaultCount(train::SeatClass::Business)
    );
    CHECK(message.find("跳过 1") != std::string::npos);
}

TEST_CASE(csv_missing_files) {
    train_test::TempDir dir;
    std::vector<train::Order> orders;
    train::SeatStock stock;
    std::string message;
    CHECK(!train::CsvStore::loadOrders(dir.file("missing.csv"), orders, message));
    CHECK(!train::CsvStore::loadStock(dir.file("missing.csv"), stock, message));
    CHECK(!message.empty());
}
