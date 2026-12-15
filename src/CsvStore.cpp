#include "CsvStore.h"

#include <fstream>
#include <set>
#include <sstream>
#include <utility>
#include <vector>

#include "DateUtils.h"
#include "FareRules.h"
#include "SeatStock.h"
#include "TextUtils.h"

namespace {

const char kUtf8Bom[] = "\xEF\xBB\xBF";

std::string stripBom(const std::string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        return line.substr(3);
    }
    return line;
}

std::string escapeField(const std::string& field) {
    if (field.find_first_of(",\"\r\n") == std::string::npos) {
        return field;
    }
    std::string escaped = "\"";
    for (char ch : field) {
        if (ch == '"') {
            escaped += "\"\"";
        } else {
            escaped += ch;
        }
    }
    escaped += '"';
    return escaped;
}

// 支持双引号包裹与 "" 转义的单行 CSV 解析
bool parseCsvLine(const std::string& line, std::vector<std::string>& fields) {
    fields.clear();
    std::string field;
    bool inQuotes = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field += '"';
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                field += ch;
            }
        } else if (ch == '"') {
            inQuotes = true;
        } else if (ch == ',') {
            fields.push_back(field);
            field.clear();
        } else {
            field += ch;
        }
    }
    if (inQuotes) {
        return false;
    }
    fields.push_back(field);
    return true;
}

bool isOrdersHeader(const std::vector<std::string>& fields) {
    return !fields.empty() && TextUtils::trim(fields[0]) == "orderId";
}

bool isStockHeader(const std::vector<std::string>& fields) {
    return !fields.empty() && TextUtils::trim(fields[0]) == "seatClass";
}

}  // namespace

namespace CsvStore {

bool saveOrders(const std::string& path, const std::vector<Order>& orders,
                std::string& message) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        message = "无法写入订单文件：" + path;
        return false;
    }
    output.write(kUtf8Bom, 3);
    output << "orderId,passengerName,birthDate,travelDate,age,passengerType,"
              "seatClass,dayType,ticketType,quantity,seatsUsed,unitPriceCents,"
              "totalCents\r\n";
    for (const Order& order : orders) {
        output << escapeField(order.id) << ',' << escapeField(order.passengerName)
               << ',' << order.birthDate << ',' << order.travelDate << ','
               << order.age << ',' << escapeField(passengerTypeName(order.passengerType))
               << ',' << escapeField(seatClassName(order.seat)) << ','
               << escapeField(dayTypeName(order.dayType)) << ','
               << escapeField(ticketTypeName(order.ticketType)) << ','
               << order.quantity << ',' << order.seatsUsed << ','
               << order.unitPriceCents << ',' << order.totalCents << "\r\n";
    }
    if (!output) {
        message = "写入订单文件失败：" + path;
        return false;
    }
    message = "已保存 " + std::to_string(orders.size()) + " 条订单。";
    return true;
}

bool loadOrders(const std::string& path, std::vector<Order>& orders,
                std::string& message) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        message = "无法打开订单文件：" + path;
        return false;
    }

    std::vector<Order> loaded;
    std::set<std::string> ids;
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
        if (TextUtils::trim(line).empty()) {
            continue;
        }

        std::vector<std::string> fields;
        if (!parseCsvLine(line, fields) || fields.size() < 13) {
            ++skipped;
            continue;
        }
        if (isOrdersHeader(fields)) {
            continue;
        }

        const std::string id = TextUtils::trim(fields[0]);
        const std::string name = TextUtils::trim(fields[1]);
        int birthDate = 0;
        int travelDate = 0;
        int age = 0;
        int quantity = 0;
        int seatsUsed = 0;
        long long unitCents = 0;
        long long totalCents = 0;
        PassengerType passengerType = PassengerType::Adult;
        SeatClass seat = SeatClass::Second;
        DayType dayType = DayType::Weekday;
        TicketType ticketType = TicketType::OneWay;

        if (id.empty() || name.empty() ||
            !TextUtils::parseInt(fields[2], birthDate) ||
            !TextUtils::parseInt(fields[3], travelDate) ||
            !TextUtils::parseInt(fields[4], age) ||
            !parsePassengerTypeName(TextUtils::trim(fields[5]), passengerType) ||
            !parseSeatClassName(TextUtils::trim(fields[6]), seat) ||
            !parseDayTypeName(TextUtils::trim(fields[7]), dayType) ||
            !parseTicketTypeName(TextUtils::trim(fields[8]), ticketType) ||
            !TextUtils::parseInt(fields[9], quantity) ||
            !TextUtils::parseInt(fields[10], seatsUsed) ||
            !TextUtils::parseInt64(fields[11], unitCents) ||
            !TextUtils::parseInt64(fields[12], totalCents)) {
            ++skipped;
            continue;
        }

        const int expectedSeats =
            quantity * (ticketType == TicketType::RoundTrip ? 2 : 1);
        if (!DateUtils::isValidDate8(birthDate) ||
            !DateUtils::isValidDate8(travelDate) || travelDate < birthDate ||
            age < 0 || quantity < 1 || quantity > FareRules::kMaxQuantity ||
            seatsUsed != expectedSeats || unitCents < 0 || totalCents < 0 ||
            totalCents != unitCents * quantity) {
            ++skipped;
            continue;
        }
        if (!ids.insert(id).second) {
            ++skipped;
            continue;
        }

        Order order;
        order.id = id;
        order.passengerName = name;
        order.birthDate = birthDate;
        order.travelDate = travelDate;
        order.age = age;
        order.passengerType = passengerType;
        order.seat = seat;
        order.dayType = dayType;
        order.ticketType = ticketType;
        order.quantity = quantity;
        order.seatsUsed = seatsUsed;
        order.unitPriceCents = unitCents;
        order.totalCents = totalCents;
        loaded.push_back(std::move(order));
    }

    orders = std::move(loaded);
    std::ostringstream info;
    info << "已加载 " << orders.size() << " 条订单";
    if (skipped > 0) {
        info << "，跳过 " << skipped << " 行无效数据";
    }
    info << "。";
    message = info.str();
    return true;
}

bool saveStock(const std::string& path, const SeatStock& stock,
               std::string& message) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        message = "无法写入余票文件：" + path;
        return false;
    }
    output.write(kUtf8Bom, 3);
    output << "seatClass,stock\r\n";
    for (int i = 0; i < kSeatClassCount; ++i) {
        const SeatClass seat = static_cast<SeatClass>(i);
        output << escapeField(seatClassName(seat)) << ',' << stock.count(seat)
               << "\r\n";
    }
    if (!output) {
        message = "写入余票文件失败：" + path;
        return false;
    }
    message = "余票已保存。";
    return true;
}

bool loadStock(const std::string& path, SeatStock& stock, std::string& message) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        message = "无法打开余票文件：" + path;
        return false;
    }

    SeatStock loaded;  // 文件中缺少的座位等级保持默认值
    bool seen[kSeatClassCount] = {false};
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
        if (TextUtils::trim(line).empty()) {
            continue;
        }

        std::vector<std::string> fields;
        if (!parseCsvLine(line, fields) || fields.size() < 2) {
            ++skipped;
            continue;
        }
        if (isStockHeader(fields)) {
            continue;
        }

        SeatClass seat = SeatClass::Second;
        int count = 0;
        if (!parseSeatClassName(TextUtils::trim(fields[0]), seat) ||
            !TextUtils::parseInt(fields[1], count) || count < 0 ||
            count > SeatStock::kMaxCount) {
            ++skipped;
            continue;
        }

        const int index = static_cast<int>(seat);
        if (seen[index]) {
            ++skipped;
            continue;
        }
        seen[index] = true;
        loaded.setCount(seat, count);
    }

    stock = loaded;
    std::ostringstream info;
    info << "已加载余票";
    if (skipped > 0) {
        info << "，跳过 " << skipped << " 行无效数据";
    }
    info << "。";
    message = info.str();
    return true;
}

}  // namespace CsvStore
