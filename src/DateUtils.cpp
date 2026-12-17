#include "DateUtils.h"

#include <ctime>
#include <iomanip>
#include <sstream>

#include "TextUtils.h"

namespace train::DateUtils {
namespace {

int daysInMonth(int year, int month) noexcept {
    static constexpr int kDays[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return kDays[month - 1];
}

int toDate8(int year, int month, int day) noexcept {
    return year * 10000 + month * 100 + day;
}

}  // namespace

bool isLeapYear(int year) noexcept {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

bool isValidDate(int year, int month, int day) noexcept {
    if (year < 1900 || year > 2100 || month < 1 || month > 12 ||
        day < 1) {
        return false;
    }
    return day <= daysInMonth(year, month);
}

bool isValidDate8(int date) noexcept {
    if (date < 19000101 || date > 21001231) {
        return false;
    }
    const int year = date / 10000;
    const int month = (date / 100) % 100;
    const int day = date % 100;
    return isValidDate(year, month, day);
}

bool parseDate(const std::string& text, int& date, std::string& error) {
    std::string normalized = TextUtils::trim(text);
    if (normalized.size() == 10 && normalized[4] == '-' &&
        normalized[7] == '-') {
        normalized.erase(7, 1);
        normalized.erase(4, 1);
    }

    if (normalized.size() != 8) {
        error = "日期格式错误，请使用 YYYY-MM-DD 或 YYYYMMDD。";
        return false;
    }
    for (char ch : normalized) {
        if (ch < '0' || ch > '9') {
            error = "日期只能包含数字和标准分隔符。";
            return false;
        }
    }

    int parsed = 0;
    if (!TextUtils::parseInt(normalized, parsed) || !isValidDate8(parsed)) {
        error = "日期无效，请检查年月日。";
        return false;
    }

    date = parsed;
    error.clear();
    return true;
}

std::string formatDate(int date) {
    if (!isValidDate8(date)) {
        return "无效日期";
    }
    const int year = date / 10000;
    const int month = (date / 100) % 100;
    const int day = date % 100;

    std::ostringstream stream;
    stream << std::setfill('0') << std::setw(4) << year << '-'
           << std::setw(2) << month << '-' << std::setw(2) << day;
    return stream.str();
}

int calcAge(int birthDate, int referenceDate) noexcept {
    if (!isValidDate8(birthDate) || !isValidDate8(referenceDate) ||
        birthDate > referenceDate) {
        return -1;
    }

    const int birthYear = birthDate / 10000;
    const int birthMonth = (birthDate / 100) % 100;
    const int birthDay = birthDate % 100;
    const int referenceYear = referenceDate / 10000;
    const int referenceMonth = (referenceDate / 100) % 100;
    const int referenceDay = referenceDate % 100;

    int age = referenceYear - birthYear;
    if (referenceMonth < birthMonth ||
        (referenceMonth == birthMonth && referenceDay < birthDay)) {
        --age;
    }
    return age;
}

int currentDate8() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    if (localtime_s(&local, &now) != 0) {
        return 19700101;
    }
#else
    if (localtime_r(&now, &local) == nullptr) {
        return 19700101;
    }
#endif
    return toDate8(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
}

}  // namespace train::DateUtils
