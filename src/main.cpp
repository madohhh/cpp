#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "App.h"
#include "CsvStore.h"
#include "HolidayCalendar.h"
#include "SeatStock.h"
#include "Ui.h"

namespace {

std::filesystem::path executablePath(const char* argument) {
    std::error_code error;
    std::filesystem::path path = std::filesystem::absolute(argument, error);
    if (error || path.empty()) {
        path = std::filesystem::current_path(error);
    }
    return path;
}

std::string defaultDataDirectory(const char* argument) {
    return (executablePath(argument).parent_path() / "data")
        .lexically_normal()
        .string();
}

int runCheckMode(const std::string& dataDirectory) {
    const std::filesystem::path base(dataDirectory);

    train::HolidayCalendar calendar;
    std::string message;
    if (!calendar.loadFromFile(
            (base / "holidays.txt").string(), message)) {
        std::cerr << "提示：" << message
                  << "，将使用内置节假日规则。\n";
    }

    train::SeatStock stock;
    if (!train::CsvStore::loadStock(
            (base / "seat_stock.csv").string(), stock, message)) {
        std::cerr << message << '\n';
        return 1;
    }

    std::vector<train::Order> orders;
    if (!train::CsvStore::loadOrders(
            (base / "orders.csv").string(), orders, message)) {
        std::cerr << message << '\n';
        return 1;
    }

    std::cout << "校验成功：" << orders.size() << " 条订单。\n";
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    train::Ui::configureConsole();

    if (argc >= 2 &&
        (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h")) {
        std::cout << "用法：" << argv[0] << " [数据目录]\n"
                  << "      " << argv[0] << " --check [数据目录]\n";
        return 0;
    }

    if (argc >= 2 && std::string(argv[1]) == "--check") {
        const std::string directory = argc >= 3
            ? argv[2]
            : defaultDataDirectory(argc > 0 ? argv[0] : nullptr);
        return runCheckMode(directory);
    }

    const std::string directory = argc >= 2
        ? argv[1]
        : defaultDataDirectory(argc > 0 ? argv[0] : nullptr);
    train::App app(directory);
    return app.run();
}
