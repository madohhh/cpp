#include "DateUtils.h"
#include "TestFramework.h"

TEST_CASE(date_leap_year) {
    CHECK(DateUtils::isLeapYear(2000));
    CHECK(DateUtils::isLeapYear(2024));
    CHECK(!DateUtils::isLeapYear(1900));
    CHECK(!DateUtils::isLeapYear(2023));
    CHECK(!DateUtils::isLeapYear(2026));
}

TEST_CASE(date_validation) {
    CHECK(DateUtils::isValidDate(2024, 2, 29));
    CHECK(!DateUtils::isValidDate(2023, 2, 29));
    CHECK(!DateUtils::isValidDate(2026, 4, 31));
    CHECK(DateUtils::isValidDate8(20261220));
    CHECK(!DateUtils::isValidDate8(20260229));
    CHECK(!DateUtils::isValidDate8(20261301));
}

TEST_CASE(date_age) {
    CHECK_EQ(DateUtils::calcAge(20000101, 20261220), 26);
    CHECK_EQ(DateUtils::calcAge(20000101, 20251231), 25);
    CHECK_EQ(DateUtils::calcAge(20000510, 20260509), 25);
    CHECK_EQ(DateUtils::calcAge(20000510, 20260510), 26);
    CHECK_EQ(DateUtils::calcAge(20150101, 20261220), 11);
    CHECK_EQ(DateUtils::calcAge(20261220, 20261219), -1);
}

TEST_CASE(date_format) {
    CHECK_EQ(DateUtils::formatDate(20261220), std::string("2026-12-20"));
    CHECK_EQ(DateUtils::formatDate(20260101), std::string("2026-01-01"));
}
