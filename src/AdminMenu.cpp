#include "AdminMenu.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "FareRules.h"
#include "Ui.h"

namespace train {
namespace {

SeatClass seatFromChoice(int choice) {
    return static_cast<SeatClass>(choice - 1);
}

bool looksLikeOrderId(const std::string& text) {
    if (text.size() < 2 || (text.front() != 'T' && text.front() != 't')) {
        return false;
    }
    return std::all_of(
        text.begin() + 1,
        text.end(),
        [](unsigned char ch) { return std::isdigit(ch) != 0; }
    );
}

}  // namespace

AdminMenu::AdminMenu(
    OrderManager& orders,
    SeatStock& stock,
    std::function<void()> onDataChanged
)
    : orders_(orders),
      stock_(stock),
      onDataChanged_(std::move(onDataChanged)) {}

void AdminMenu::run() {
    while (true) {
        Ui::printTitle("管理员服务");
        std::cout << "1. 查看全部订单\n"
                  << "2. 查询订单\n"
                  << "3. 销售与票种统计\n"
                  << "4. 补充余票\n"
                  << "5. 按应付金额从高到低查看\n"
                  << "0. 返回主菜单\n";

        int choice = 0;
        if (!Ui::readInt("请选择：", 0, 5, choice)) {
            return;
        }

        bool continueReading = true;
        switch (choice) {
            case 0:
                return;
            case 1:
                continueReading = listAll();
                break;
            case 2:
                continueReading = searchOrders();
                break;
            case 3:
                continueReading = showStatistics();
                break;
            case 4:
                continueReading = replenishStock();
                break;
            case 5:
                continueReading = sortByAmount();
                break;
        }
        if (!continueReading) {
            return;
        }
    }
}

bool AdminMenu::listAll() const {
    const std::vector<Order> orders = orders_.snapshot();
    if (orders.empty()) {
        std::cout << "暂无订单。\n";
        return true;
    }
    Ui::printOrderHeader();
    for (const Order& order : orders) {
        Ui::printOrder(order);
    }
    return true;
}

bool AdminMenu::searchOrders() const {
    std::string keyword;
    if (!Ui::readLine("请输入订单号或乘客姓名关键词：", keyword)) {
        return false;
    }
    while (keyword.empty()) {
        std::cout << "关键词不能为空。\n";
        if (!Ui::readLine("请输入订单号或乘客姓名关键词：", keyword)) {
            return false;
        }
    }

    if (looksLikeOrderId(keyword)) {
        if (keyword.front() == 't') {
            keyword.front() = 'T';
        }
        const Order* order = orders_.findById(keyword);
        if (order == nullptr) {
            std::cout << "未找到订单号 " << keyword << "。\n";
            return true;
        }
        Ui::printOrderHeader();
        Ui::printOrder(*order);
        return true;
    }

    Ui::printOrders(orders_.findByName(keyword));
    return true;
}

bool AdminMenu::showStatistics() const {
    const SalesStatistics stats = orders_.statistics();
    if (stats.orderCount == 0) {
        std::cout << "暂无订单，无法统计。\n";
        return true;
    }

    const long long averageCents =
        (stats.totalRevenueCents +
         static_cast<long long>(stats.orderCount) / 2) /
        static_cast<long long>(stats.orderCount);
    std::cout << "\n订单总数：" << stats.orderCount << '\n'
              << "售票总数：" << stats.totalTickets << " 张\n"
              << "占用座位总数：" << stats.totalSeatsUsed << " 个\n"
              << "销售总额：" << Ui::formatMoney(stats.totalRevenueCents)
              << " 元\n"
              << "平均订单金额：" << Ui::formatMoney(averageCents)
              << " 元\n";

    std::cout << "\n按座位等级统计：\n";
    for (std::size_t i = 0; i < kSeatClassCount; ++i) {
        std::cout << "  " << seatClassName(static_cast<SeatClass>(i)) << "："
                  << stats.seatCounts[i] << " 单\n";
    }
    std::cout << "按乘客类型统计：\n";
    for (std::size_t i = 0; i < kPassengerTypeCount; ++i) {
        std::cout << "  " << passengerTypeName(static_cast<PassengerType>(i))
                  << "：" << stats.passengerCounts[i] << " 单\n";
    }
    return true;
}

bool AdminMenu::replenishStock() {
    std::cout << "\n座位等级 | 当前余票\n" << std::string(24, '-') << '\n';
    for (std::size_t i = 0; i < kSeatClassCount; ++i) {
        const auto seat = static_cast<SeatClass>(i);
        std::cout << static_cast<int>(i) + 1 << ". " << seatClassName(seat)
                  << " | " << stock_.count(seat) << '\n';
    }

    int choice = 0;
    if (!Ui::readInt("选择座位等级（1-3）：", 1, 3, choice)) {
        return false;
    }
    int quantity = 0;
    if (!Ui::readInt("补充数量：", 1, SeatStock::kMaxCount, quantity)) {
        return false;
    }

    const SeatClass seat = seatFromChoice(choice);
    if (!stock_.replenish(seat, quantity)) {
        std::cout << "补充失败：余票不能超过系统上限 "
                  << SeatStock::kMaxCount << "。\n";
        return true;
    }

    std::cout << seatClassName(seat) << "补充成功，当前余票 "
              << stock_.count(seat) << " 个。\n";
    if (onDataChanged_) {
        onDataChanged_();
    }
    return true;
}

bool AdminMenu::sortByAmount() {
    std::string message;
    if (!orders_.sortByAmount(true, message)) {
        std::cout << message << '\n';
        return true;
    }
    std::cout << message << '\n';

    const std::vector<Order> orders = orders_.snapshot();
    Ui::printOrderHeader();
    for (const Order& order : orders) {
        Ui::printOrder(order);
    }

    if (onDataChanged_) {
        onDataChanged_();
    }
    return true;
}

}  // namespace train
