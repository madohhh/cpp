#include <string>

#include "FareRules.h"
#include "TestFramework.h"

TEST_CASE(fare_base_prices) {
    CHECK_EQ(
        train::FareRules::baseFareCents(train::SeatClass::Second),
        50000LL
    );
    CHECK_EQ(
        train::FareRules::baseFareCents(train::SeatClass::First),
        80000LL
    );
    CHECK_EQ(
        train::FareRules::baseFareCents(train::SeatClass::Business),
        150000LL
    );
}

TEST_CASE(fare_passenger_age_boundaries) {
    CHECK(
        train::FareRules::passengerTypeFromAge(13) ==
        train::PassengerType::Child
    );
    CHECK(
        train::FareRules::passengerTypeFromAge(14) ==
        train::PassengerType::Student
    );
    CHECK(
        train::FareRules::passengerTypeFromAge(25) ==
        train::PassengerType::Student
    );
    CHECK(
        train::FareRules::passengerTypeFromAge(26) ==
        train::PassengerType::Adult
    );
}

TEST_CASE(fare_weekday_adult) {
    for (std::size_t i = 0; i < train::kSeatClassCount; ++i) {
        const auto seat = static_cast<train::SeatClass>(i);
        const auto fare = train::FareRules::calculateFare(
            seat,
            train::DayType::Weekday,
            train::PassengerType::Adult,
            train::TicketType::OneWay,
            1
        );
        CHECK_EQ(
            fare.unitPriceCents,
            train::FareRules::baseFareCents(seat)
        );
        CHECK_EQ(fare.totalCents, fare.unitPriceCents);
        CHECK_EQ(fare.seatsUsed, 1);
    }
}

TEST_CASE(fare_holiday_surcharge) {
    const auto second = train::FareRules::calculateFare(
        train::SeatClass::Second,
        train::DayType::Holiday,
        train::PassengerType::Adult,
        train::TicketType::OneWay,
        1
    );
    const auto first = train::FareRules::calculateFare(
        train::SeatClass::First,
        train::DayType::Holiday,
        train::PassengerType::Adult,
        train::TicketType::OneWay,
        1
    );
    const auto business = train::FareRules::calculateFare(
        train::SeatClass::Business,
        train::DayType::Holiday,
        train::PassengerType::Adult,
        train::TicketType::OneWay,
        1
    );

    CHECK_EQ(second.unitPriceCents, 60000LL);
    CHECK_EQ(first.unitPriceCents, 96000LL);
    CHECK_EQ(business.unitPriceCents, 180000LL);
}

TEST_CASE(fare_child_discount) {
    const auto weekday = train::FareRules::calculateFare(
        train::SeatClass::Second,
        train::DayType::Weekday,
        train::PassengerType::Child,
        train::TicketType::OneWay,
        1
    );
    const auto holiday = train::FareRules::calculateFare(
        train::SeatClass::Second,
        train::DayType::Holiday,
        train::PassengerType::Child,
        train::TicketType::OneWay,
        1
    );

    CHECK_EQ(weekday.unitPriceCents, 25000LL);
    CHECK_EQ(holiday.unitPriceCents, 30000LL);
}

TEST_CASE(fare_student_discount) {
    const auto weekday = train::FareRules::calculateFare(
        train::SeatClass::First,
        train::DayType::Weekday,
        train::PassengerType::Student,
        train::TicketType::OneWay,
        1
    );
    const auto holiday = train::FareRules::calculateFare(
        train::SeatClass::First,
        train::DayType::Holiday,
        train::PassengerType::Student,
        train::TicketType::OneWay,
        1
    );

    CHECK_EQ(weekday.unitPriceCents, 60000LL);
    CHECK_EQ(holiday.unitPriceCents, 72000LL);
}

TEST_CASE(fare_round_trip_discount) {
    const auto adultSecond = train::FareRules::calculateFare(
        train::SeatClass::Second,
        train::DayType::Weekday,
        train::PassengerType::Adult,
        train::TicketType::RoundTrip,
        1
    );
    const auto studentSecond = train::FareRules::calculateFare(
        train::SeatClass::Second,
        train::DayType::Weekday,
        train::PassengerType::Student,
        train::TicketType::RoundTrip,
        1
    );
    const auto studentFirstHoliday = train::FareRules::calculateFare(
        train::SeatClass::First,
        train::DayType::Holiday,
        train::PassengerType::Student,
        train::TicketType::RoundTrip,
        1
    );
    const auto childSecondHoliday = train::FareRules::calculateFare(
        train::SeatClass::Second,
        train::DayType::Holiday,
        train::PassengerType::Child,
        train::TicketType::RoundTrip,
        1
    );

    CHECK_EQ(adultSecond.unitPriceCents, 95000LL);
    CHECK_EQ(studentSecond.unitPriceCents, 71250LL);
    CHECK_EQ(studentFirstHoliday.unitPriceCents, 136800LL);
    CHECK_EQ(childSecondHoliday.unitPriceCents, 57000LL);
    CHECK_EQ(adultSecond.seatsUsed, 2);
}

TEST_CASE(fare_quantity_and_seats) {
    const auto oneWay = train::FareRules::calculateFare(
        train::SeatClass::Second,
        train::DayType::Weekday,
        train::PassengerType::Adult,
        train::TicketType::OneWay,
        3
    );
    CHECK_EQ(oneWay.unitPriceCents, 50000LL);
    CHECK_EQ(oneWay.totalCents, 150000LL);
    CHECK_EQ(oneWay.seatsUsed, 3);

    const auto roundTrip = train::FareRules::calculateFare(
        train::SeatClass::Second,
        train::DayType::Weekday,
        train::PassengerType::Adult,
        train::TicketType::RoundTrip,
        2
    );
    CHECK_EQ(roundTrip.unitPriceCents, 95000LL);
    CHECK_EQ(roundTrip.totalCents, 190000LL);
    CHECK_EQ(roundTrip.seatsUsed, 4);
}

TEST_CASE(fare_invalid_quantity) {
    const auto zero = train::FareRules::calculateFare(
        train::SeatClass::First,
        train::DayType::Weekday,
        train::PassengerType::Adult,
        train::TicketType::OneWay,
        0
    );
    const auto tooMany = train::FareRules::calculateFare(
        train::SeatClass::First,
        train::DayType::Weekday,
        train::PassengerType::Adult,
        train::TicketType::OneWay,
        10
    );
    CHECK_EQ(zero.totalCents, 0LL);
    CHECK_EQ(tooMany.totalCents, 0LL);
}

TEST_CASE(fare_name_conversion) {
    train::SeatClass seat = train::SeatClass::Second;
    train::DayType day = train::DayType::Weekday;
    train::TicketType ticket = train::TicketType::OneWay;
    train::PassengerType passenger = train::PassengerType::Adult;

    CHECK(train::parseSeatClassName("一等座", seat));
    CHECK(seat == train::SeatClass::First);
    CHECK(train::parseDayTypeName("holiday", day));
    CHECK(day == train::DayType::Holiday);
    CHECK(train::parseTicketTypeName("往返票", ticket));
    CHECK(ticket == train::TicketType::RoundTrip);
    CHECK(train::parsePassengerTypeName("student", passenger));
    CHECK(passenger == train::PassengerType::Student);
    CHECK(!train::parseSeatClassName("未知座位", seat));
}
