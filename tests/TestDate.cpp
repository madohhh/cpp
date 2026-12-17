#include <string>

#include "DateUtils.h"
#include "TestFramework.h"

TEST_CASE(date_leap_year) {
    CHECK(train::DateUtils::isLeapYear(2000));
    CHECK(train::DateUtils::isLeapYear(2024));
    CHECK(!train::DateUtils::isLeapYear(1900));
    CHECK(!train::DateUtils::isLeapYear(2023));
    CHECK(!train::DateUtils::isLeapYear(2026));
}

TEST_CASE(date_validation) {
    CHECK(train::DateUtils::isValidDate(2024, 2, 29));
    CHECK(!train::DateUtils::isValidDate(2023, 2, 29));
    CHECK(!train::DateUtils::isValidDate(2026, 4, 31));
    CHECK(train::DateUtils::isValidDate8(20261220));
    CHECK(!train::DateUtils::isValidDate8(20260229));
    CHECK(!train::DateUtils::isValidDate8(20261301));
}

TEST_CASE(date_parse_formats) {
    int date = 0;
    std::string error;
    CHECK(train::DateUtils::parseDate("2026-12-20", date, error));
    CHECK_EQ(date, 20261220);
    CHECK(train::DateUtils::parseDate("20261220", date, error));
    CHECK_EQ(date, 20261220);
    CHECK(!train::DateUtils::parseDate("2026/12/20", date, error));
    CHECK(!train::DateUtils::parseDate("20260230", date, error));
    CHECK(!error.empty());
}

TEST_CASE(date_age) {
    CHECK_EQ(train::DateUtils::calcAge(20000101, 20261220), 26);
    CHECK_EQ(train::DateUtils::calcAge(20000101, 20251231), 25);
    CHECK_EQ(train::DateUtils::calcAge(20000510, 20260509), 25);
    CHECK_EQ(train::DateUtils::calcAge(20000510, 20260510), 26);
    CHECK_EQ(train::DateUtils::calcAge(20000229, 20260228), 25);
    CHECK_EQ(train::DateUtils::calcAge(20000229, 20260301), 26);
    CHECK_EQ(train::DateUtils::calcAge(20261220, 20261219), -1);
}

TEST_CASE(date_format) {
    CHECK_EQ(
        train::DateUtils::formatDate(20261220),
        std::string("2026-12-20")
    );
    CHECK_EQ(
        train::DateUtils::formatDate(20260101),
        std::string("2026-01-01")
    );
}
