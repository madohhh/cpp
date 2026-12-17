#pragma once

#include <string>

#include "HolidayCalendar.h"
#include "OrderManager.h"
#include "SeatStock.h"

namespace train {

class App {
public:
    explicit App(std::string dataDirectory = "data");

    int run();

private:
    bool prepareDataDirectory();
    void ensureHolidayTemplate();
    void loadAll();
    bool saveAll();
    std::string pathOf(const std::string& fileName) const;

    std::string dataDirectory_;
    SeatStock stock_;
    HolidayCalendar calendar_;
    OrderManager orders_;
    bool saveFailed_ = false;
};

}  // namespace train
