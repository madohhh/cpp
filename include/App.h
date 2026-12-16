#pragma once

#include <string>

#include "HolidayCalendar.h"
#include "Inventory.h"
#include "OrderManager.h"

// 应用入口：负责启动时加载数据、主菜单循环、退出时自动保存。
class App {
public:
    explicit App(std::string dataDir = "data");

    int run();

private:
    bool prepareDataDirectory();
    void ensureHolidayTemplate();
    void loadAll();
    void saveAll();
    std::string pathOf(const std::string& fileName) const;

    std::string dataDir_;
    Inventory inventory_;
    HolidayCalendar calendar_;
    OrderManager orders_;
    bool saveFailed_ = false;
};
