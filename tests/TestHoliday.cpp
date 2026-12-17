#include <string>

#include "HolidayCalendar.h"
#include "TestFramework.h"
#include "TestUtil.h"

TEST_CASE(holiday_builtin) {
    train::HolidayCalendar calendar;

    CHECK(calendar.classify(20261001) == train::DayType::Holiday);
    CHECK(calendar.classify(20261007) == train::DayType::Holiday);
    CHECK(calendar.classify(20261008) == train::DayType::Weekday);

    CHECK(calendar.classify(20260501) == train::DayType::Holiday);
    CHECK(calendar.classify(20260505) == train::DayType::Holiday);
    CHECK(calendar.classify(20260506) == train::DayType::Weekday);

    // 当前计费规则只区分平日与节假日，周末不自动上浮。
    CHECK(calendar.classify(20261212) == train::DayType::Weekday);
}

TEST_CASE(holiday_custom_file) {
    train_test::TempDir dir;
    const std::string path = dir.file("holidays.txt");
    CHECK(train_test::writeTextFile(
        path,
        "# 自定义节假日\n"
        "20261215\n"
        "20261220-20261222\n"
        "\n"
    ));

    train::HolidayCalendar calendar;
    std::string message;
    CHECK(calendar.loadFromFile(path, message));
    CHECK_EQ(calendar.customRangeCount(), static_cast<std::size_t>(2));
    CHECK_EQ(calendar.customDayCount(), static_cast<std::size_t>(4));
    CHECK(message.find("2") != std::string::npos);

    CHECK(calendar.classify(20261215) == train::DayType::Holiday);
    CHECK(calendar.classify(20261220) == train::DayType::Holiday);
    CHECK(calendar.classify(20261222) == train::DayType::Holiday);
    CHECK(calendar.classify(20261216) == train::DayType::Weekday);
    CHECK(calendar.classify(20261223) == train::DayType::Weekday);
}

TEST_CASE(holiday_custom_priority) {
    train_test::TempDir dir;
    const std::string path = dir.file("holidays.txt");
    CHECK(train_test::writeTextFile(
        path, "2026-12-19-2026-12-20 # 含短横线区间\n"
    ));

    train::HolidayCalendar calendar;
    std::string message;
    CHECK(calendar.loadFromFile(path, message));
    CHECK(calendar.classify(20261219) == train::DayType::Holiday);
    CHECK(calendar.classify(20261220) == train::DayType::Holiday);
}

TEST_CASE(holiday_invalid_lines) {
    train_test::TempDir dir;
    const std::string path = dir.file("holidays.txt");
    CHECK(train_test::writeTextFile(
        path,
        "bad\n"
        "20261301\n"
        "20261230-20261229\n"
        "20261225\n"
    ));

    train::HolidayCalendar calendar;
    std::string message;
    CHECK(calendar.loadFromFile(path, message));
    CHECK_EQ(calendar.customRangeCount(), static_cast<std::size_t>(1));
    CHECK(calendar.classify(20261225) == train::DayType::Holiday);
    CHECK(calendar.classify(20261230) == train::DayType::Weekday);
    CHECK(message.find("跳过") != std::string::npos);
}

TEST_CASE(holiday_missing_file) {
    train_test::TempDir dir;
    train::HolidayCalendar calendar;
    std::string message;
    CHECK(!calendar.loadFromFile(dir.file("not_exists.txt"), message));
    CHECK(!message.empty());
    CHECK(calendar.classify(20261001) == train::DayType::Holiday);
    CHECK(calendar.classify(20261214) == train::DayType::Weekday);
}

TEST_CASE(holiday_config_replaced) {
    train_test::TempDir dir;
    const std::string path = dir.file("holidays.txt");

    CHECK(train_test::writeTextFile(path, "20261215\n"));
    train::HolidayCalendar calendar;
    std::string message;
    CHECK(calendar.loadFromFile(path, message));
    CHECK(calendar.classify(20261215) == train::DayType::Holiday);

    CHECK(train_test::writeTextFile(path, "20261216\n"));
    CHECK(calendar.loadFromFile(path, message));
    CHECK(calendar.classify(20261216) == train::DayType::Holiday);
    CHECK(calendar.classify(20261215) == train::DayType::Weekday);
    CHECK_EQ(calendar.customRangeCount(), static_cast<std::size_t>(1));
}
