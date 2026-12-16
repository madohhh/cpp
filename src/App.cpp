#include "App.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <utility>
#include <vector>

#include "AdminMenu.h"
#include "CsvStore.h"
#include "Ui.h"
#include "VisitorMenu.h"

namespace fs = std::filesystem;

namespace {

const char* const kHolidayTemplate =
    "# 自定义节假日配置（UTF-8 编码）\n"
    "# 每行写一个日期或一个闭区间，例如：\n"
    "#   20270101\n"
    "#   20270101-20270103\n"
    "# 以 # 开头的内容是注释；自定义节假日优先级最高，会被判定为特别高峰日。\n"
    "# 内置节假日：10月1日-7日、5月1日-5日，无需重复配置。\n";

}  // namespace

App::App(std::string dataDir)
    : dataDir_(std::move(dataDir)), orders_(inventory_, calendar_) {}

int App::run() {
    if (!prepareDataDirectory()) {
        return 1;
    }
    loadAll();

    auto saveHook = [this]() { saveAll(); };
    VisitorMenu visitor(orders_, inventory_, calendar_, saveHook);
    AdminMenu admin(orders_, inventory_, calendar_, saveHook);

    bool running = true;
    while (running) {
        Ui::printTitle("主题乐园票务系统");
        std::cout << "1. 游客服务\n"
                  << "2. 管理员服务\n"
                  << "0. 保存并退出\n";
        int choice = 0;
        if (!Ui::readInt("请选择：", choice)) {
            std::cout << "\n输入结束，准备保存数据。\n";
            break;
        }
        switch (choice) {
            case 1:
                visitor.run();
                break;
            case 2:
                admin.run();
                break;
            case 0:
                running = false;
                break;
            default:
                std::cout << "无效选项，请重新输入。\n";
                break;
        }
    }

    saveAll();
    if (saveFailed_) {
        std::cerr << "警告：部分数据未能保存，请检查数据目录是否可写。\n";
        return 1;
    }
    std::cout << "数据已保存，感谢使用！\n";
    return 0;
}

bool App::prepareDataDirectory() {
    std::error_code ec;
    if (!fs::exists(dataDir_, ec)) {
        fs::create_directories(dataDir_, ec);
    }
    if (ec) {
        std::cerr << "无法创建数据目录 " << dataDir_ << "：" << ec.message() << '\n';
        return false;
    }
    return true;
}

void App::ensureHolidayTemplate() {
    const std::string path = pathOf("holidays.txt");
    std::error_code ec;
    if (fs::exists(path, ec)) {
        return;
    }
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        std::cerr << "警告：无法创建节假日模板文件 " << path << '\n';
        return;
    }
    output << kHolidayTemplate;
}

void App::loadAll() {
    ensureHolidayTemplate();

    std::string message;
    if (!calendar_.loadFromFile(pathOf("holidays.txt"), message)) {
        std::cout << "警告：" << message << "，本次仅使用内置节假日。\n";
    } else {
        std::cout << "节假日配置：" << message << "。\n";
    }

    const std::string inventoryPath = pathOf("inventory.csv");
    std::error_code ec;
    if (fs::exists(inventoryPath, ec)) {
        if (!CsvStore::loadInventory(inventoryPath, inventory_, message)) {
            std::cout << "警告：" << message << "，改用默认库存。\n";
            inventory_.resetToDefault();
        } else {
            std::cout << message << '\n';
        }
    } else {
        std::cout << "未找到库存文件，使用默认库存。\n";
    }

    const std::string ordersPath = pathOf("orders.csv");
    if (fs::exists(ordersPath, ec)) {
        std::vector<Order> loaded;
        if (CsvStore::loadOrders(ordersPath, loaded, message)) {
            orders_.replaceAll(std::move(loaded));
            std::cout << message << '\n';
        } else {
            std::cout << "警告：" << message << "，本次从空订单开始。\n";
        }
    } else {
        std::cout << "未找到订单文件，本次从空订单开始。\n";
    }

    const int changed = orders_.recomputeAll();
    if (changed > 0) {
        std::cout << "已按当前节假日配置重算 " << changed
                  << " 条订单的日期类型和票价。\n";
    }
}

void App::saveAll() {
    std::error_code ec;
    if (!fs::exists(dataDir_, ec)) {
        fs::create_directories(dataDir_, ec);
    }
    if (ec) {
        std::cerr << "保存失败：无法创建数据目录 " << dataDir_ << '\n';
        saveFailed_ = true;
        return;
    }

    std::string message;
    if (!CsvStore::saveOrders(pathOf("orders.csv"), orders_.orders(), message)) {
        std::cerr << message << '\n';
        saveFailed_ = true;
    }
    if (!CsvStore::saveInventory(pathOf("inventory.csv"), inventory_, message)) {
        std::cerr << message << '\n';
        saveFailed_ = true;
    }
}

std::string App::pathOf(const std::string& fileName) const {
    return (fs::path(dataDir_) / fileName).string();
}
