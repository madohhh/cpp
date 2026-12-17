#include "Ui.h"

#include <iomanip>
#include <iostream>
#include <sstream>

#include "DateUtils.h"
#include "TextUtils.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace train::Ui {

void configureConsole() noexcept {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

void printTitle(const std::string& title) {
    std::cout << "\n========================================\n"
              << "        " << title << '\n'
              << "========================================\n";
}

bool readLine(const std::string& prompt, std::string& value) {
    std::cout << prompt << std::flush;
    std::string input;
    if (!std::getline(std::cin, input)) {
        return false;
    }
    value = TextUtils::trim(input);
    return true;
}

bool readInt(
    const std::string& prompt,
    int minimum,
    int maximum,
    int& value
) {
    while (true) {
        std::string text;
        if (!readLine(prompt, text)) {
            return false;
        }

        int parsed = 0;
        if (TextUtils::parseInt(text, parsed) &&
            parsed >= minimum && parsed <= maximum) {
            value = parsed;
            return true;
        }
        std::cout << "输入无效，请输入 " << minimum << " 到 " << maximum
                  << " 之间的整数。\n";
    }
}

bool confirm(const std::string& prompt, bool& accepted) {
    std::string answer;
    if (!readLine(prompt + " [y/N]：", answer)) {
        accepted = false;
        return false;
    }
    accepted = answer == "y" || answer == "Y" || answer == "yes" ||
               answer == "YES";
    return true;
}

std::string formatMoney(long long cents) {
    const bool negative = cents < 0;
    const unsigned long long absolute = negative
        ? static_cast<unsigned long long>(-(cents + 1)) + 1
        : static_cast<unsigned long long>(cents);

    std::ostringstream stream;
    if (negative) {
        stream << '-';
    }
    stream << absolute / 100 << '.'
           << std::setw(2) << std::setfill('0') << absolute % 100;
    return stream.str();
}

void printOrderHeader() {
    std::cout << "订单号 | 乘客 | 年龄 | 乘客类型 | 座位 | 日期类型 | 票种 | "
                 "数量 | 单价(元) | 应付(元)\n"
              << std::string(108, '-') << '\n';
}

void printOrder(const Order& order) {
    std::cout << order.id << " | "
              << order.passengerName << " | "
              << order.age << " | "
              << passengerTypeName(order.passengerType) << " | "
              << seatClassName(order.seat) << " | "
              << dayTypeName(order.dayType) << " | "
              << ticketTypeName(order.ticketType) << " | "
              << order.quantity << " | "
              << formatMoney(order.unitPriceCents) << " | "
              << formatMoney(order.totalCents) << '\n';
}

void printOrders(const std::vector<Order>& orders) {
    if (orders.empty()) {
        std::cout << "未找到符合条件的订单。\n";
        return;
    }
    printOrderHeader();
    for (const Order& order : orders) {
        printOrder(order);
    }
}

}  // namespace train::Ui
