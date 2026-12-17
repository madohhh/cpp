#include "FareRules.h"

#include <array>

#include "TextUtils.h"

namespace train {
namespace {

long long applyPercent(long long cents, int percent) noexcept {
    return (cents * percent + 50) / 100;
}

template <std::size_t Size>
bool matchesNameOrKey(
    const std::string& text,
    const std::array<const char*, Size>& names,
    const std::array<const char*, Size>& keys,
    std::size_t& index
) {
    const std::string value = TextUtils::trim(text);
    for (std::size_t i = 0; i < Size; ++i) {
        if (value == names[i] || value == keys[i]) {
            index = i;
            return true;
        }
    }
    return false;
}

constexpr std::array<const char*, kSeatClassCount> kSeatNames{
    "二等座", "一等座", "商务座"
};
constexpr std::array<const char*, kSeatClassCount> kSeatKeys{
    "second", "first", "business"
};
constexpr std::array<const char*, kDayTypeCount> kDayNames{
    "平日", "春运/法定节假日"
};
constexpr std::array<const char*, kDayTypeCount> kDayKeys{
    "weekday", "holiday"
};
constexpr std::array<const char*, kTicketTypeCount> kTicketNames{
    "单程票", "往返票"
};
constexpr std::array<const char*, kTicketTypeCount> kTicketKeys{
    "one_way", "round_trip"
};
constexpr std::array<const char*, kPassengerTypeCount> kPassengerNames{
    "儿童票", "学生票", "成人票"
};
constexpr std::array<const char*, kPassengerTypeCount> kPassengerKeys{
    "child", "student", "adult"
};

}  // namespace

long long FareRules::baseFareCents(SeatClass seat) noexcept {
    switch (seat) {
        case SeatClass::Second:
            return kSecondClassBaseCents;
        case SeatClass::First:
            return kFirstClassBaseCents;
        case SeatClass::Business:
            return kBusinessClassBaseCents;
    }
    return 0;
}

PassengerType FareRules::passengerTypeFromAge(int age) noexcept {
    if (age < 14) {
        return PassengerType::Child;
    }
    if (age <= 25) {
        return PassengerType::Student;
    }
    return PassengerType::Adult;
}

int FareRules::passengerPercent(PassengerType passenger) noexcept {
    switch (passenger) {
        case PassengerType::Child:
            return kChildPercent;
        case PassengerType::Student:
            return kStudentPercent;
        case PassengerType::Adult:
            return 100;
    }
    return 100;
}

int FareRules::dayPercent(DayType dayType) noexcept {
    return dayType == DayType::Holiday ? kHolidayPercent : 100;
}

FareBreakdown FareRules::calculateFare(
    SeatClass seat,
    DayType dayType,
    PassengerType passengerType,
    TicketType ticketType,
    int quantity
) noexcept {
    FareBreakdown result;
    result.seat = seat;
    result.dayType = dayType;
    result.passengerType = passengerType;
    result.ticketType = ticketType;
    result.quantity = quantity;
    result.baseCents = baseFareCents(seat);
    result.dayPercent = dayPercent(dayType);
    result.passengerPercent = passengerPercent(passengerType);
    result.roundTripPercent =
        ticketType == TicketType::RoundTrip ? kRoundTripPercent : 100;

    if (quantity < 1 || quantity > kMaxQuantity || result.baseCents <= 0) {
        result.quantity = 0;
        result.seatsUsed = 0;
        result.totalCents = 0;
        return result;
    }

    result.dayAdjustedCents =
        applyPercent(result.baseCents, result.dayPercent);
    result.singleFareCents =
        applyPercent(result.dayAdjustedCents, result.passengerPercent);

    // 往返票：单程折后价 × 2 × 95%。
    result.unitPriceCents =
        ticketType == TicketType::RoundTrip
            ? applyPercent(result.singleFareCents * 2, kRoundTripPercent)
            : result.singleFareCents;
    result.seatsUsed =
        quantity * (ticketType == TicketType::RoundTrip ? 2 : 1);
    result.totalCents = result.unitPriceCents * quantity;
    return result;
}

std::string seatClassName(SeatClass seat) {
    const auto index = static_cast<std::size_t>(seat);
    return index < kSeatNames.size() ? kSeatNames[index] : "未知座位";
}

std::string seatClassKey(SeatClass seat) {
    const auto index = static_cast<std::size_t>(seat);
    return index < kSeatKeys.size() ? kSeatKeys[index] : "unknown";
}

std::string dayTypeName(DayType dayType) {
    const auto index = static_cast<std::size_t>(dayType);
    return index < kDayNames.size() ? kDayNames[index] : "未知日期类型";
}

std::string dayTypeKey(DayType dayType) {
    const auto index = static_cast<std::size_t>(dayType);
    return index < kDayKeys.size() ? kDayKeys[index] : "unknown";
}

std::string ticketTypeName(TicketType ticketType) {
    const auto index = static_cast<std::size_t>(ticketType);
    return index < kTicketNames.size() ? kTicketNames[index] : "未知票种";
}

std::string ticketTypeKey(TicketType ticketType) {
    const auto index = static_cast<std::size_t>(ticketType);
    return index < kTicketKeys.size() ? kTicketKeys[index] : "unknown";
}

std::string passengerTypeName(PassengerType passengerType) {
    const auto index = static_cast<std::size_t>(passengerType);
    return index < kPassengerNames.size()
        ? kPassengerNames[index]
        : "未知乘客类型";
}

std::string passengerTypeKey(PassengerType passengerType) {
    const auto index = static_cast<std::size_t>(passengerType);
    return index < kPassengerKeys.size() ? kPassengerKeys[index] : "unknown";
}

bool parseSeatClassName(const std::string& text, SeatClass& seat) {
    std::size_t index = 0;
    if (!matchesNameOrKey(text, kSeatNames, kSeatKeys, index)) {
        return false;
    }
    seat = static_cast<SeatClass>(index);
    return true;
}

bool parseDayTypeName(const std::string& text, DayType& dayType) {
    std::size_t index = 0;
    if (!matchesNameOrKey(text, kDayNames, kDayKeys, index)) {
        return false;
    }
    dayType = static_cast<DayType>(index);
    return true;
}

bool parseTicketTypeName(const std::string& text, TicketType& ticketType) {
    std::size_t index = 0;
    if (!matchesNameOrKey(text, kTicketNames, kTicketKeys, index)) {
        return false;
    }
    ticketType = static_cast<TicketType>(index);
    return true;
}

bool parsePassengerTypeName(
    const std::string& text,
    PassengerType& passengerType
) {
    std::size_t index = 0;
    if (!matchesNameOrKey(text, kPassengerNames, kPassengerKeys, index)) {
        return false;
    }
    passengerType = static_cast<PassengerType>(index);
    return true;
}

}  // namespace train
