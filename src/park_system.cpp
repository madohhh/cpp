#include "park_system.hpp"
#include "text_utils.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>

namespace park {
namespace {

constexpr const char* kStockHeader = "ticket_type,available";
constexpr const char* kOrderHeader =
    "id,visitor_name,birth_date,visit_date,ticket_type,day_type,final_price";

bool parse_positive_int(const std::string& text, int& value) {
    try {
        const std::string normalized = internal::trim(text);
        std::size_t consumed = 0;
        value = std::stoi(normalized, &consumed);
        return consumed == normalized.size() && value > 0;
    } catch (const std::exception&) {
        return false;
    }
}

bool parse_price(const std::string& text, double& price) {
    try {
        const std::string normalized = internal::trim(text);
        std::size_t consumed = 0;
        price = std::stod(normalized, &consumed);
        return consumed == normalized.size() && std::isfinite(price) &&
               price >= 0.0;
    } catch (const std::exception&) {
        return false;
    }
}

}  // namespace

ParkTicketSystem::ParkTicketSystem(
    std::string stock_path,
    std::string order_path,
    std::string holiday_path
)
    : stock_path_(std::move(stock_path)),
      order_path_(std::move(order_path)),
      holiday_path_(std::move(holiday_path)),
      inventory_(default_inventory()) {}

const LinkedList<Order>& ParkTicketSystem::orders() const noexcept {
    return orders_;
}

const Inventory& ParkTicketSystem::inventory() const noexcept {
    return inventory_;
}

const std::string& ParkTicketSystem::stock_path() const noexcept {
    return stock_path_;
}

const std::string& ParkTicketSystem::order_path() const noexcept {
    return order_path_;
}

const std::string& ParkTicketSystem::holiday_path() const noexcept {
    return holiday_path_;
}

std::size_t ParkTicketSystem::holiday_count() const noexcept {
    return custom_holidays_.size();
}

bool ParkTicketSystem::has_holiday_config() const noexcept {
    return holiday_config_loaded_;
}

bool ParkTicketSystem::load_data(std::string& message) {
    const Inventory original_inventory = inventory_;
    const LinkedList<Order> original_orders = orders_;
    const HolidayCalendar original_holidays = custom_holidays_;
    const bool original_holiday_state = holiday_config_loaded_;
    const int original_next_id = next_order_id_;

    if (!load_inventory(message) || !load_holidays(message) ||
        !load_orders(message)) {
        inventory_ = original_inventory;
        orders_ = original_orders;
        custom_holidays_ = original_holidays;
        holiday_config_loaded_ = original_holiday_state;
        next_order_id_ = original_next_id;
        return false;
    }
    message = holiday_config_loaded_
        ? "数据加载成功，已加载 " + std::to_string(custom_holidays_.size()) +
              " 个自定义节假日。"
        : "数据加载成功，未找到节假日配置，使用内置节假日规则。";
    return true;
}

bool ParkTicketSystem::save_data(std::string& message) {
    std::string inventory_message;
    if (!save_inventory(inventory_message)) {
        message = inventory_message;
        return false;
    }
    if (!save_orders(message)) {
        return false;
    }
    message = "库存和订单保存成功。";
    return true;
}

bool ParkTicketSystem::initialize_default_data(std::string& message) {
    orders_.clear();
    inventory_ = default_inventory();
    next_order_id_ = 100001;
    return save_data(message);
}

const Order* ParkTicketSystem::find_by_id(int id) const {
    return orders_.find_if([id](const Order& order) { return order.id == id; });
}

std::vector<Order> ParkTicketSystem::find_by_visitor_name(
    const std::string& keyword
) const {
    std::vector<Order> result;
    orders_.for_each([&result, &keyword](const Order& order) {
        if (order.visitor_name.find(keyword) != std::string::npos) {
            result.push_back(order);
        }
    });
    return result;
}

bool ParkTicketSystem::create_order(
    const std::string& visitor_name,
    const Date& birth_date,
    const Date& visit_date,
    SpecialRequest special,
    int& created_id,
    std::string& message
) {
    if (!validate_order_input(visitor_name, birth_date, visit_date, message)) {
        return false;
    }

    TicketSelection selection;
    if (!select_ticket(
            birth_date,
            visit_date,
            special,
            selection,
            message,
            custom_holidays_
        )) {
        return false;
    }

    const std::size_t ticket_index = static_cast<std::size_t>(selection.ticket);
    if (inventory_.available[ticket_index] <= 0) {
        message = "创建失败：" + ticket_type_name(selection.ticket) + "库存不足。";
        return false;
    }

    Order order;
    order.id = next_order_id_++;
    order.visitor_name = internal::trim(visitor_name);
    order.birth_date = birth_date;
    order.visit_date = visit_date;
    order.ticket_type = selection.ticket;
    order.day_type = selection.day;
    order.final_price = selection.price;

    --inventory_.available[ticket_index];
    orders_.push_back(order);
    created_id = order.id;

    std::string save_message;
    if (!save_data(save_message)) {
        orders_.remove_if([created_id](const Order& item) { return item.id == created_id; });
        ++inventory_.available[ticket_index];
        --next_order_id_;
        message = "创建失败，数据无法保存：" + save_message;
        return false;
    }

    std::ostringstream result;
    result << "创建成功：订单号 " << order.id << "，票种 "
           << ticket_type_name(order.ticket_type) << "，日期 "
           << day_type_name(order.day_type) << "，票价 " << std::fixed
           << std::setprecision(2) << order.final_price << " 元。";
    message = result.str();
    return true;
}

bool ParkTicketSystem::update_order(
    int id,
    const std::string& visitor_name,
    const Date& birth_date,
    const Date& visit_date,
    SpecialRequest special,
    std::string& message
) {
    Order* target = orders_.find_if([id](const Order& order) { return order.id == id; });
    if (target == nullptr) {
        message = "修改失败：未找到订单号 " + std::to_string(id) + "。";
        return false;
    }
    if (!validate_order_input(visitor_name, birth_date, visit_date, message)) {
        return false;
    }

    TicketSelection selection;
    if (!select_ticket(
            birth_date,
            visit_date,
            special,
            selection,
            message,
            custom_holidays_
        )) {
        return false;
    }

    const Order original = *target;
    const Inventory original_inventory = inventory_;
    ++inventory_.available[static_cast<std::size_t>(original.ticket_type)];
    const std::size_t new_index = static_cast<std::size_t>(selection.ticket);
    if (inventory_.available[new_index] <= 0) {
        inventory_ = original_inventory;
        message = "修改失败：" + ticket_type_name(selection.ticket) + "库存不足。";
        return false;
    }
    --inventory_.available[new_index];

    target->visitor_name = internal::trim(visitor_name);
    target->birth_date = birth_date;
    target->visit_date = visit_date;
    target->ticket_type = selection.ticket;
    target->day_type = selection.day;
    target->final_price = selection.price;

    std::string save_message;
    if (!save_data(save_message)) {
        *target = original;
        inventory_ = original_inventory;
        message = "修改失败，数据无法保存：" + save_message;
        return false;
    }

    message = "修改成功：订单号 " + std::to_string(id) + " 已重新计算票价。";
    return true;
}

bool ParkTicketSystem::remove_order(int id, std::string& message) {
    const Order* found = find_by_id(id);
    if (found == nullptr) {
        message = "删除失败：未找到订单号 " + std::to_string(id) + "。";
        return false;
    }

    const Order original = *found;
    const Inventory original_inventory = inventory_;
    orders_.remove_if([id](const Order& order) { return order.id == id; });
    ++inventory_.available[static_cast<std::size_t>(original.ticket_type)];

    std::string save_message;
    if (!save_data(save_message)) {
        orders_.push_back(original);
        inventory_ = original_inventory;
        message = "删除失败，数据无法保存：" + save_message;
        return false;
    }

    message = "删除成功：订单号 " + std::to_string(id) +
              "，对应票库存已恢复。";
    return true;
}

bool ParkTicketSystem::add_stock(
    TicketType ticket,
    int quantity,
    std::string& message
) {
    if (quantity <= 0) {
        message = "补票失败：补充数量必须大于 0。";
        return false;
    }

    const std::size_t ticket_index = static_cast<std::size_t>(ticket);
    if (inventory_.available[ticket_index] >
        std::numeric_limits<int>::max() - quantity) {
        message = "补票失败：库存数量超过系统上限。";
        return false;
    }
    inventory_.available[ticket_index] += quantity;
    std::string save_message;
    if (!save_inventory(save_message)) {
        inventory_.available[ticket_index] -= quantity;
        message = "补票失败，库存无法保存：" + save_message;
        return false;
    }

    message = ticket_type_name(ticket) + " 补充成功，共增加 " +
              std::to_string(quantity) + " 张。";
    return true;
}

bool ParkTicketSystem::sort_by_price(std::string& message) {
    if (orders_.empty()) {
        message = "排序失败：当前没有订单。";
        return false;
    }

    orders_.sort([](const Order& left, const Order& right) {
        if (left.final_price == right.final_price) {
            return left.id < right.id;
        }
        return left.final_price < right.final_price;
    });
    if (!save_orders(message)) {
        return false;
    }
    message = "订单已按票价升序排列并保存。";
    return true;
}

SalesStatistics ParkTicketSystem::statistics() const {
    SalesStatistics result;
    result.order_count = orders_.size();
    orders_.for_each([&result](const Order& order) {
        result.total_revenue += order.final_price;
        ++result.ticket_counts[static_cast<std::size_t>(order.ticket_type)];
    });
    if (result.order_count > 0) {
        result.average_price =
            result.total_revenue / static_cast<double>(result.order_count);
    }
    return result;
}

bool ParkTicketSystem::load_inventory(std::string& message) {
    std::ifstream input(stock_path_);
    if (!input) {
        message = "库存文件不存在：" + stock_path_;
        return false;
    }

    Inventory loaded;
    loaded.available.fill(-1);
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (internal::trim(line).empty() || internal::trim(line).front() == '#') {
            continue;
        }
        const auto fields = internal::split_csv(line);
        if (!fields.empty() && fields[0] == "ticket_type") {
            continue;
        }
        if (fields.size() != 2) {
            message = "库存文件第 " + std::to_string(line_number) +
                      " 行格式错误。";
            return false;
        }

        TicketType ticket;
        if (!parse_ticket_type(fields[0], ticket)) {
            message = "库存文件包含未知票种：" + fields[0];
            return false;
        }
        int quantity = 0;
        if (!parse_positive_int(fields[1], quantity) &&
            internal::trim(fields[1]) != "0") {
            message = "库存数量必须是非负整数。";
            return false;
        }
        if (internal::trim(fields[1]) == "0") {
            quantity = 0;
        }
        const std::size_t index = static_cast<std::size_t>(ticket);
        if (loaded.available[index] >= 0) {
            message = "库存文件包含重复票种：" + fields[0];
            return false;
        }
        loaded.available[index] = quantity;
    }

    for (int quantity : loaded.available) {
        if (quantity < 0) {
            message = "库存文件必须包含全部 6 种票。";
            return false;
        }
    }
    inventory_ = loaded;
    return true;
}

bool ParkTicketSystem::load_holidays(std::string& message) {
    std::ifstream input(holiday_path_);
    if (!input) {
        custom_holidays_.clear();
        holiday_config_loaded_ = false;
        message = "未找到节假日配置：" + holiday_path_;
        return true;
    }

    HolidayCalendar loaded;
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (internal::trim(line).empty() ||
            internal::trim(line).front() == '#') {
            continue;
        }

        Date holiday;
        std::string date_error;
        if (!parse_date(line, holiday, date_error)) {
            message = "节假日文件第 " + std::to_string(line_number) +
                      " 行无效：" + date_error;
            return false;
        }
        if (std::find(loaded.begin(), loaded.end(), holiday) == loaded.end()) {
            loaded.push_back(holiday);
        }
    }

    custom_holidays_ = std::move(loaded);
    holiday_config_loaded_ = true;
    return true;
}

bool ParkTicketSystem::load_orders(std::string& message) {
    std::ifstream input(order_path_);
    if (!input) {
        message = "订单文件不存在：" + order_path_;
        return false;
    }

    LinkedList<Order> loaded;
    int highest_id = 100000;
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (internal::trim(line).empty() || internal::trim(line).front() == '#') {
            continue;
        }
        const auto fields = internal::split_csv(line);
        if (!fields.empty() && fields[0] == "id") {
            continue;
        }
        if (fields.size() != 7) {
            message = "订单文件第 " + std::to_string(line_number) +
                      " 行应包含 7 个字段。";
            return false;
        }

        Order order;
        if (!parse_positive_int(fields[0], order.id)) {
            message = "订单文件第 " + std::to_string(line_number) +
                      " 行订单号无效。";
            return false;
        }
        order.visitor_name = fields[1];
        std::string date_error;
        if (!parse_date(fields[2], order.birth_date, date_error) ||
            !parse_date(fields[3], order.visit_date, date_error) ||
            !parse_ticket_type(fields[4], order.ticket_type) ||
            !parse_day_type(fields[5], order.day_type) ||
            !parse_price(fields[6], order.final_price)) {
            message = "订单文件第 " + std::to_string(line_number) +
                      " 行数据无效：" + date_error;
            return false;
        }
        if (!validate_order_input(
                order.visitor_name,
                order.birth_date,
                order.visit_date,
                message
            )) {
            return false;
        }
        if (order.ticket_type != TicketType::Disabled &&
            order.ticket_type != TicketType::TwoDay) {
            TicketSelection age_selection;
            std::string policy_error;
            if (!select_ticket(
                    order.birth_date,
                    order.visit_date,
                    SpecialRequest::None,
                    age_selection,
                    policy_error,
                    custom_holidays_
                ) ||
                age_selection.ticket != order.ticket_type) {
                message = "订单文件第 " + std::to_string(line_number) +
                          " 行票种与游客年龄不一致。";
                return false;
            }
        }

        const DayType calculated_day =
            classify_day(order.visit_date, custom_holidays_);
        const double calculated_price =
            ticket_price(order.ticket_type, calculated_day);
        // The holiday calendar is authoritative. Existing orders are adjusted
        // when the configuration changes instead of becoming unloadable.
        order.day_type = calculated_day;
        order.final_price = calculated_price;
        if (loaded.find_if([&order](const Order& item) {
                return item.id == order.id;
            }) != nullptr) {
            message = "订单文件第 " + std::to_string(line_number) +
                      " 行订单号重复。";
            return false;
        }

        highest_id = std::max(highest_id, order.id);
        loaded.push_back(order);
    }

    orders_ = std::move(loaded);
    next_order_id_ = highest_id + 1;
    return true;
}

bool ParkTicketSystem::save_inventory(std::string& message) {
    std::ofstream output(stock_path_, std::ios::trunc);
    if (!output) {
        message = "库存保存失败：" + stock_path_;
        return false;
    }

    output << kStockHeader << '\n';
    for (std::size_t index = 0; index < kTicketTypeCount; ++index) {
        output << ticket_type_key(static_cast<TicketType>(index)) << ','
               << inventory_.available[index] << '\n';
    }
    output.flush();
    if (!output) {
        message = "库存写入失败：" + stock_path_;
        return false;
    }
    return true;
}

bool ParkTicketSystem::save_orders(std::string& message) {
    std::ofstream output(order_path_, std::ios::trunc);
    if (!output) {
        message = "订单保存失败：" + order_path_;
        return false;
    }

    output << kOrderHeader << '\n' << std::fixed << std::setprecision(2);
    orders_.for_each([&output](const Order& order) {
        output << order.id << ',' << order.visitor_name << ','
               << format_date(order.birth_date) << ','
               << format_date(order.visit_date) << ','
               << ticket_type_key(order.ticket_type) << ','
               << day_type_key(order.day_type) << ','
               << order.final_price << '\n';
    });
    output.flush();
    if (!output) {
        message = "订单写入失败：" + order_path_;
        return false;
    }
    return true;
}

bool ParkTicketSystem::validate_order_input(
    const std::string& visitor_name,
    const Date& birth_date,
    const Date& visit_date,
    std::string& message
) const {
    const std::string normalized_name = internal::trim(visitor_name);
    if (normalized_name.empty()) {
        message = "校验失败：游客姓名不能为空。";
        return false;
    }
    if (normalized_name.size() > 40 ||
        normalized_name.find(',') != std::string::npos) {
        message = "校验失败：姓名最多 40 个字符且不能包含英文逗号。";
        return false;
    }
    if (visit_date < birth_date) {
        message = "校验失败：入园日期不能早于出生日期。";
        return false;
    }
    return true;
}

}  // namespace park
