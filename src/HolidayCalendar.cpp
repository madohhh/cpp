#include "HolidayCalendar.h"

#include <fstream>
#include <sstream>
#include <utility>

#include "DateUtils.h"
#include "TextUtils.h"

namespace train {
namespace {

std::string stripBom(const std::string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        return line.substr(3);
    }
    return line;
}

bool parseRange(const std::string& text, int& start, int& end) {
    std::string error;
    if (text.size() == 17 && text[8] == '-') {
        return DateUtils::parseDate(text.substr(0, 8), start, error) &&
               DateUtils::parseDate(text.substr(9, 8), end, error) &&
               start <= end;
    }
    if (text.size() == 21 && text[10] == '-') {
        return DateUtils::parseDate(text.substr(0, 10), start, error) &&
               DateUtils::parseDate(text.substr(11, 10), end, error) &&
               start <= end;
    }
    return false;
}

int nextDate8(int date) {
    static constexpr int kDaysInMonth[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int year = date / 10000;
    int month = (date / 100) % 100;
    int day = date % 100;

    int limit = kDaysInMonth[month - 1];
    if (month == 2 && DateUtils::isLeapYear(year)) {
        limit = 29;
    }
    ++day;
    if (day > limit) {
        day = 1;
        ++month;
        if (month > 12) {
            month = 1;
            ++year;
        }
    }
    return year * 10000 + month * 100 + day;
}

}  // namespace

void HolidayCalendar::clear() noexcept {
    ranges_.clear();
}

bool HolidayCalendar::loadFromFile(
    const std::string& path,
    std::string& message
) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        clear();
        message = "无法打开节假日配置文件：" + path;
        return false;
    }

    std::vector<DateRange> loaded;
    std::string line;
    int lineNumber = 0;
    int skipped = 0;

    while (std::getline(input, line)) {
        ++lineNumber;
        if (lineNumber == 1) {
            line = stripBom(line);
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) {
            line.erase(comment);
        }
        const std::string value = TextUtils::trim(line);
        if (value.empty()) {
            continue;
        }

        int start = 0;
        int end = 0;
        std::string error;
        if (DateUtils::parseDate(value, start, error)) {
            loaded.push_back({start, start});
            continue;
        }
        if (parseRange(value, start, end)) {
            loaded.push_back({start, end});
            continue;
        }
        ++skipped;
    }

    ranges_ = std::move(loaded);

    std::ostringstream result;
    result << "已加载 " << ranges_.size() << " 条自定义节假日配置（"
           << customDayCount() << " 天）";
    if (skipped > 0) {
        result << "，跳过 " << skipped << " 行无效数据";
    }
    result << "。";
    message = result.str();
    return true;
}

bool HolidayCalendar::isBuiltInHoliday(int date) const noexcept {
    if (!DateUtils::isValidDate8(date)) {
        return false;
    }
    const int month = (date / 100) % 100;
    const int day = date % 100;
    const bool mayDay = month == 5 && day >= 1 && day <= 5;
    const bool nationalDay = month == 10 && day >= 1 && day <= 7;
    return mayDay || nationalDay;
}

bool HolidayCalendar::isHoliday(int date) const noexcept {
    if (!DateUtils::isValidDate8(date)) {
        return false;
    }

    for (const DateRange& range : ranges_) {
        if (date >= range.start && date <= range.end) {
            return true;
        }
    }
    return isBuiltInHoliday(date);
}

DayType HolidayCalendar::classify(int date) const noexcept {
    return isHoliday(date) ? DayType::Holiday : DayType::Weekday;
}

std::size_t HolidayCalendar::customRangeCount() const noexcept {
    return ranges_.size();
}

std::size_t HolidayCalendar::customDayCount() const noexcept {
    std::size_t total = 0;
    for (const DateRange& range : ranges_) {
        if (range.start > 0 && range.end >= range.start) {
            int date = range.start;
            while (date <= range.end) {
                ++total;
                const int next = nextDate8(date);
                if (next <= date) {
                    break;
                }
                date = next;
            }
        }
    }
    return total;
}

}  // namespace train
