#include "App.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <utility>
#include <vector>

#include "AdminMenu.h"
#include "CsvStore.h"
#include "PassengerMenu.h"
#include "Ui.h"

namespace fs = std::filesystem;

namespace train {
namespace {

const char* const kHolidayTemplate =
    "# 火车票节假日配置（UTF-8）\n"
    "# 每行写一个日期或闭区间，例如：\n"
    "#   20270101\n"
    "#   20270101-20270103\n"
    "# 以 # 开头的内容为注释。\n";

}  // namespace

App::App(std::string dataDirectory)
    : dataDirectory_(std::move(dataDirectory)),
      orders_(stock_, calendar_) {}

int App::run() {
    if (!prepareDataDirectory()) {
        return 1;
    }

    loadAll();

    auto saveHook = [this]() { saveAll(); };
    PassengerMenu passenger(orders_, stock_, saveHook);
    AdminMenu admin(orders_, stock_, saveHook);

    while (true) {
        Ui::printTitle("火车票自助售票系统");
        std::cout << "1. 乘客服务\n"
                  << "2. 管理员服务\n"
                  << "0. 保存并退出\n";

        int choice = 0;
        if (!Ui::readInt("请选择：", 0, 2, choice)) {
            std::cout << "\n输入结束，准备保存数据。\n";
            break;
        }

        if (choice == 0) {
            break;
        }
        if (choice == 1) {
            passenger.run();
        } else {
            admin.run();
        }
    }

    const bool saved = saveAll();
    if (!saved) {
        std::cerr << "警告：部分数据未能保存，请检查数据目录是否可写。\n";
        return 1;
    }
    std::cout << "数据已保存，感谢使用！\n";
    return 0;
}

bool App::prepareDataDirectory() {
    std::error_code error;
    if (!fs::exists(dataDirectory_, error)) {
        fs::create_directories(dataDirectory_, error);
    }
    if (error) {
        std::cerr << "无法创建数据目录 " << dataDirectory_ << "："
                  << error.message() << '\n';
        return false;
    }
    return true;
}

void App::ensureHolidayTemplate() {
    const std::string path = pathOf("holidays.txt");
    std::error_code error;
    if (fs::exists(path, error)) {
        return;
    }

    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        std::cerr << "警告：无法创建节假日配置模板 " << path << '\n';
        return;
    }
    output << kHolidayTemplate;
}

void App::loadAll() {
    ensureHolidayTemplate();

    std::string message;
    if (calendar_.loadFromFile(pathOf("holidays.txt"), message)) {
        std::cout << message << '\n';
    } else {
        std::cout << "警告：" << message
                  << "，使用内置 5 月 1-5 日、10 月 1-7 日节假日规则。\n";
    }

    const std::string stockPath = pathOf("seat_stock.csv");
    std::error_code error;
    if (fs::exists(stockPath, error)) {
        if (CsvStore::loadStock(stockPath, stock_, message)) {
            std::cout << message << '\n';
        } else {
            std::cout << "警告：" << message << "，改用默认余票。\n";
            stock_.resetToDefault();
        }
    } else {
        stock_.resetToDefault();
        std::cout << "未找到余票文件，使用默认余票。\n";
    }

    const std::string ordersPath = pathOf("orders.csv");
    if (fs::exists(ordersPath, error)) {
        std::vector<Order> loaded;
        if (CsvStore::loadOrders(ordersPath, loaded, message)) {
            orders_.replaceAll(std::move(loaded));
            std::cout << message << '\n';
        } else {
            orders_.replaceAll({});
            std::cout << "警告：" << message << "，本次从空订单开始。\n";
        }
    } else {
        orders_.replaceAll({});
        std::cout << "未找到订单文件，本次从空订单开始。\n";
    }
}

bool App::saveAll() {
    saveFailed_ = false;

    std::error_code error;
    if (!fs::exists(dataDirectory_, error)) {
        fs::create_directories(dataDirectory_, error);
    }
    if (error) {
        std::cerr << "保存失败：无法创建数据目录 " << dataDirectory_ << '\n';
        saveFailed_ = true;
        return false;
    }

    std::string message;
    if (!CsvStore::saveOrders(
            pathOf("orders.csv"), orders_.snapshot(), message)) {
        std::cerr << message << '\n';
        saveFailed_ = true;
    }
    if (!CsvStore::saveStock(pathOf("seat_stock.csv"), stock_, message)) {
        std::cerr << message << '\n';
        saveFailed_ = true;
    }
    return !saveFailed_;
}

std::string App::pathOf(const std::string& fileName) const {
    return (fs::path(dataDirectory_) / fileName).string();
}

}  // namespace train
