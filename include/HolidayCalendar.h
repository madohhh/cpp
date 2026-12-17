#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "FareRules.h"

namespace train {

class HolidayCalendar {
public:
    bool loadFromFile(const std::string& path, std::string& message);
    void clear() noexcept;

    DayType classify(int date) const noexcept;
    bool isHoliday(int date) const noexcept;
    bool isBuiltInHoliday(int date) const noexcept;

    std::size_t customRangeCount() const noexcept;
    std::size_t customDayCount() const noexcept;

private:
    struct DateRange {
        int start = 0;
        int end = 0;
    };

    std::vector<DateRange> ranges_;
};

}  // namespace train
