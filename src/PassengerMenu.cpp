#include "PassengerMenu.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <string>
#include <utility>

#include "DateUtils.h"
#include "FareRules.h"
#include "Ui.h"

namespace train {
namespace {

SeatClass seatFromChoice(int choice) {
    return static_cast<SeatClass>(choice - 1);
}

DayType dayTypeFromChoice(int choice) {
    return static_cast<DayType>(choice - 1);
}

TicketType ticketTypeFromChoice(int choice) {
    return static_cast<TicketType>(choice - 1);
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

bool readRequiredText(const std::string& label, std::string& value) {
    while (true) {
        if (!Ui::readLine(label + "：", value)) {
            return false;
        }
        if (!value.empty()) {
            return true;
        }
        std::cout << "该项不能为空，请重新输入。\n";
    }
}

bool readDate8(const std::string& label, int& date) {
    while (true) {
        std::string text;
        if (!Ui::readLine(label + "（YYYY-MM-DD）：", text)) {
            return false;
        }
        std::string error;
        if (DateUtils::parseDate(text, date, error)) {
            return true;
        }
        std::cout << error << '\n';
    }
}

void printBaseFareTable(const SeatStock& stock) {
    std::cout << "\n座位等级 | 基础票价(元) | 余票\n"
              << std::string(34, '-') << '\n';
    for (std::size_t i = 0; i < kSeatClassCount; ++i) {
        const auto seat = static_cast<SeatClass>(i);
        std::cout << static_cast<int>(i) + 1 << ". " << seatClassName(seat)
                  << " | " << Ui::formatMoney(FareRules::baseFareCents(seat))
                  << " | " << stock.count(seat) << '\n';
    }
}

}  // namespace

PassengerMenu::PassengerMenu(
    OrderManager& orders,
    SeatStock& stock,
    std::function<void()> onDataChanged
)
    : orders_(orders),
      stock_(stock),
      onDataChanged_(std::move(onDataChanged)) {}

void PassengerMenu::run() {
    while (true) {
        Ui::printTitle("乘客服务");
        std::cout << "1. 查询基础票价\n"
                  << "2. 购买车票\n"
                  << "3. 查询订单\n"
                  << "4. 退票\n"
                  << "5. 按日期查询日期类型\n"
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
                continueReading = queryFare();
                break;
            case 2:
                continueReading = buyTicket();
                break;
            case 3:
                continueReading = queryOrders();
                break;
            case 4:
                continueReading = refundTicket();
                break;
            case 5:
                continueReading = lookupDayType();
                break;
        }
        if (!continueReading) {
            return;
        }
    }
}

bool PassengerMenu::queryFare() {
    printBaseFareTable(stock_);

    int choice = 0;
    if (!Ui::readInt("请选择座位等级（1-3）：", 1, 3, choice)) {
        return false;
    }
    const SeatClass seat = seatFromChoice(choice);
    std::cout << seatClassName(seat) << "基础票价："
              << Ui::formatMoney(FareRules::baseFareCents(seat))
              << " 元\n";
    std::cout << "说明：节假日基础票价上浮 20%；儿童票 5 折，"
                 "14-25 岁学生票 7.5 折；往返票按单程折后价 ×2×95%。\n";
    return true;
}

bool PassengerMenu::buyTicket() {
    std::string name;
    if (!readRequiredText("乘客姓名", name)) {
        return false;
    }

    int birthDate = 0;
    if (!readDate8("出生日期", birthDate)) {
        return false;
    }

    printBaseFareTable(stock_);
    int seatChoice = 0;
    if (!Ui::readInt("请选择座位等级（1-3）：", 1, 3, seatChoice)) {
        return false;
    }

    int dayChoice = 0;
    if (!Ui::readInt(
            "出行日期类型（1=平日，2=春运/法定节假日）：", 1, 2, dayChoice)) {
        return false;
    }

    int ticketChoice = 0;
    if (!Ui::readInt(
            "车票类型（1=单程票，2=往返票）：", 1, 2, ticketChoice)) {
        return false;
    }

    int quantity = 0;
    if (!Ui::readInt(
            "购票数量（1-9）：", 1, FareRules::kMaxQuantity, quantity)) {
        return false;
    }

    const SeatClass seat = seatFromChoice(seatChoice);
    const DayType dayType = dayTypeFromChoice(dayChoice);
    const TicketType ticketType = ticketTypeFromChoice(ticketChoice);

    Order order;
    std::string message;
    if (!orders_.create(
            name,
            birthDate,
            DateUtils::currentDate8(),
            seat,
            dayType,
            ticketType,
            quantity,
            order,
            message)) {
        std::cout << message << '\n';
        return true;
    }

    const FareBreakdown fare = FareRules::calculateFare(
        order.seat,
        order.dayType,
        order.passengerType,
        order.ticketType,
        order.quantity
    );

    std::cout << "\n---------- 购票结果 ----------\n"
              << "订单号：" << order.id << '\n'
              << "乘客：" << order.passengerName
              << "（按当前日期计算 " << order.age << " 岁）\n"
              << "乘客类型：" << passengerTypeName(order.passengerType) << '\n'
              << "座位等级：" << seatClassName(order.seat) << '\n'
              << "出行日期类型：" << dayTypeName(order.dayType)
              << "（基础价 × " << fare.dayPercent << "%）\n"
              << "车票种类及数量：" << ticketTypeName(order.ticketType)
              << " × " << order.quantity << " 张\n"
              << "单程折后票价："
              << Ui::formatMoney(fare.singleFareCents) << " 元\n";
    if (order.ticketType == TicketType::RoundTrip) {
        std::cout << "往返票计算：单程票 × 2 × 95% = "
                  << Ui::formatMoney(order.unitPriceCents) << " 元/张\n";
    }
    std::cout << "应付金额：" << Ui::formatMoney(order.totalCents) << " 元\n"
              << "占用座位：" << order.seatsUsed << " 个\n"
              << "------------------------------\n";

    notifyDataChanged();
    return true;
}

bool PassengerMenu::queryOrders() {
    std::string keyword;
    if (!readRequiredText("请输入订单号或乘客姓名", keyword)) {
        return false;
    }

    if (looksLikeOrderId(keyword)) {
        if (keyword.front() == 't') {
            keyword.front() = 'T';
        }
        const Order* order = orders_.findById(keyword);
        if (order == nullptr) {
            std::cout << "未找到订单号 " << keyword << "。\n";
        } else {
            Ui::printOrderHeader();
            Ui::printOrder(*order);
        }
    } else {
        Ui::printOrders(orders_.findByName(keyword));
    }
    return true;
}

bool PassengerMenu::refundTicket() {
    std::string orderId;
    if (!readRequiredText("请输入要退票的订单号", orderId)) {
        return false;
    }
    if (orderId.front() == 't') {
        orderId.front() = 'T';
    }

    const Order* found = orders_.findById(orderId);
    if (found == nullptr) {
        std::cout << "未找到订单号 " << orderId << "。\n";
        return true;
    }

    std::cout << "即将退票：\n";
    Ui::printOrderHeader();
    Ui::printOrder(*found);

    bool accepted = false;
    if (!Ui::confirm("确认退票", accepted)) {
        return false;
    }
    if (!accepted) {
        std::cout << "已取消退票。\n";
        return true;
    }

    std::string message;
    orders_.refund(orderId, message);
    std::cout << message << '\n';
    notifyDataChanged();
    return true;
}

bool PassengerMenu::lookupDayType() {
    int date = 0;
    if (!readDate8("请输入出行日期", date)) {
        return false;
    }
    const DayType type = orders_.classifyDate(date);
    std::cout << DateUtils::formatDate(date) << " 的日期类型："
              << dayTypeName(type) << '\n';
    std::cout << "说明：自定义节假日及内置 5 月 1-5 日、10 月 1-7 日"
                 "按节假日处理；周末不自动上浮。\n";
    return true;
}

void PassengerMenu::notifyDataChanged() const {
    if (onDataChanged_) {
        onDataChanged_();
    }
}

}  // namespace train
