#pragma once

#include <cstddef>
#include <string>

namespace train {

enum class SeatClass {
    Second = 0,
    First = 1,
    Business = 2
};

constexpr std::size_t kSeatClassCount = 3;

enum class DayType {
    Weekday = 0,
    Holiday = 1
};

constexpr std::size_t kDayTypeCount = 2;

enum class TicketType {
    OneWay = 0,
    RoundTrip = 1
};

constexpr std::size_t kTicketTypeCount = 2;

enum class PassengerType {
    Child = 0,
    Student = 1,
    Adult = 2
};

constexpr std::size_t kPassengerTypeCount = 3;

struct FareBreakdown {
    SeatClass seat = SeatClass::Second;
    DayType dayType = DayType::Weekday;
    PassengerType passengerType = PassengerType::Adult;
    TicketType ticketType = TicketType::OneWay;
    int quantity = 1;
    int seatsUsed = 1;
    int dayPercent = 100;
    int passengerPercent = 100;
    int roundTripPercent = 100;
    long long baseCents = 0;
    long long dayAdjustedCents = 0;
    long long singleFareCents = 0;
    long long unitPriceCents = 0;
    long long totalCents = 0;
};

struct Order {
    std::string id;
    std::string passengerName;
    int birthDate = 0;
    int age = 0;
    PassengerType passengerType = PassengerType::Adult;
    SeatClass seat = SeatClass::Second;
    DayType dayType = DayType::Weekday;
    TicketType ticketType = TicketType::OneWay;
    int quantity = 1;
    int seatsUsed = 1;
    long long unitPriceCents = 0;
    long long totalCents = 0;
};

class FareRules {
public:
    static constexpr int kMaxQuantity = 9;
    static constexpr int kMinAge = 0;
    static constexpr int kMaxAge = 120;

    static constexpr long long kSecondClassBaseCents = 50000;
    static constexpr long long kFirstClassBaseCents = 80000;
    static constexpr long long kBusinessClassBaseCents = 150000;

    static constexpr int kHolidayPercent = 120;
    static constexpr int kChildPercent = 50;
    static constexpr int kStudentPercent = 75;
    static constexpr int kRoundTripPercent = 95;

    static long long baseFareCents(SeatClass seat) noexcept;
    static PassengerType passengerTypeFromAge(int age) noexcept;
    static int passengerPercent(PassengerType passenger) noexcept;
    static int dayPercent(DayType dayType) noexcept;
    static FareBreakdown calculateFare(
        SeatClass seat,
        DayType dayType,
        PassengerType passengerType,
        TicketType ticketType,
        int quantity
    ) noexcept;
};

std::string seatClassName(SeatClass seat);
std::string seatClassKey(SeatClass seat);
std::string dayTypeName(DayType dayType);
std::string dayTypeKey(DayType dayType);
std::string ticketTypeName(TicketType ticketType);
std::string ticketTypeKey(TicketType ticketType);
std::string passengerTypeName(PassengerType passengerType);
std::string passengerTypeKey(PassengerType passengerType);

bool parseSeatClassName(const std::string& text, SeatClass& seat);
bool parseDayTypeName(const std::string& text, DayType& dayType);
bool parseTicketTypeName(const std::string& text, TicketType& ticketType);
bool parsePassengerTypeName(const std::string& text, PassengerType& passengerType);

}  // namespace train
