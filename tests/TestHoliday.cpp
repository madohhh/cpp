#include <string>

#include "HolidayCalendar.h"
#include "TestFramework.h"
#include "TestUtil.h"

TEST_CASE(holiday_builtin) {
    HolidayCalendar calendar;

    CHECK(calendar.classify(20261001) == DayType::SpecialPeak);
    CHECK(calendar.classify(20261007) == DayType::SpecialPeak);
    CHECK(calendar.classify(20261008) == DayType::Regular);

    CHECK(calendar.classify(20260501) == DayType::SpecialPeak);
    CHECK(calendar.classify(20260505) == DayType::SpecialPeak);
    CHECK(calendar.classify(20260506) == DayType::Regular);

    CHECK(calendar.classify(20261212) == DayType::Peak);     // 星期六
    CHECK(calendar.classify(20261213) == DayType::Peak);     // 星期日
    CHECK(calendar.classify(20261214) == DayType::Regular);  // 星期一
}

TEST_CASE(holiday_custom_file) {
    TempDir dir;
    const std::string path = dir.file("holidays.txt");
    writeTextFile(path,
                  "# 自定义节假日\n"
                  "20261215\n"
                  "20261220-20261222\n"
                  "\n");

    HolidayCalendar calendar;
    std::string message;
    CHECK(calendar.loadFromFile(path, message));
    CHECK_EQ(calendar.customRangeCount(), static_cast<std::size_t>(2));
    CHECK(message.find("2") != std::string::npos);

    CHECK(calendar.classify(20261215) == DayType::SpecialPeak);
    CHECK(calendar.classify(20261220) == DayType::SpecialPeak);
    CHECK(calendar.classify(20261222) == DayType::SpecialPeak);
    CHECK(calendar.classify(20261216) == DayType::Regular);
    CHECK(calendar.classify(20261223) == DayType::Regular);
}

TEST_CASE(holiday_custom_priority) {
    TempDir dir;
    const std::string path = dir.file("holidays.txt");
    // 20261219 是星期六，本来只是高峰日；自定义后应升级为特别高峰日
    writeTextFile(path, "20261219-20261220\n");

    HolidayCalendar calendar;
    std::string message;
    CHECK(calendar.loadFromFile(path, message));
    CHECK(calendar.classify(20261219) == DayType::SpecialPeak);
    CHECK(calendar.classify(20261220) == DayType::SpecialPeak);
}

TEST_CASE(holiday_invalid_lines) {
    TempDir dir;
    const std::string path = dir.file("holidays.txt");
    writeTextFile(path,
                  "bad\n"
                  "20261301\n"
                  "20261230-20261229\n"
                  "20261225\n");

    HolidayCalendar calendar;
    std::string message;
    CHECK(calendar.loadFromFile(path, message));
    CHECK_EQ(calendar.customRangeCount(), static_cast<std::size_t>(1));
    CHECK(calendar.classify(20261225) == DayType::SpecialPeak);
    CHECK(calendar.classify(20261230) == DayType::Regular);
    CHECK(message.find("跳过") != std::string::npos);
}

TEST_CASE(holiday_missing_file) {
    TempDir dir;
    HolidayCalendar calendar;
    std::string message;
    CHECK(!calendar.loadFromFile(dir.file("not_exists.txt"), message));
    CHECK(!message.empty());
    CHECK(calendar.classify(20261214) == DayType::Regular);
}

TEST_CASE(holiday_config_replaced) {
    TempDir dir;
    const std::string path = dir.file("holidays.txt");

    writeTextFile(path, "20261215\n");
    HolidayCalendar calendar;
    std::string message;
    CHECK(calendar.loadFromFile(path, message));
    CHECK(calendar.classify(20261215) == DayType::SpecialPeak);

    // 配置变更后应整体替换，而不是与旧配置叠加
    writeTextFile(path, "20261216\n");
    CHECK(calendar.loadFromFile(path, message));
    CHECK(calendar.classify(20261216) == DayType::SpecialPeak);
    CHECK(calendar.classify(20261215) == DayType::Regular);
    CHECK_EQ(calendar.customRangeCount(), static_cast<std::size_t>(1));
}
