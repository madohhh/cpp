#include "console.hpp"
#include "park_system.hpp"
#include "text_utils.hpp"

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace park::ui {

using park::Date;
using park::Inventory;
using park::Order;
using park::ParkTicketSystem;
using park::SpecialRequest;
using park::TicketType;

std::string executable_data_directory(const char* executable_path) {
    std::error_code error;
    std::filesystem::path executable =
        executable_path != nullptr
            ? std::filesystem::absolute(executable_path, error)
            : std::filesystem::current_path(error);
    if (error) {
        executable = executable_path != nullptr ? executable_path : ".";
    }
    return (executable.parent_path() / "data").lexically_normal().string();
}

std::string read_line(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return internal::trim(value);
}

int read_int(const std::string& prompt, int minimum, int maximum) {
    while (true) {
        const std::string text = read_line(prompt);
        try {
            std::size_t consumed = 0;
            const int value = std::stoi(text, &consumed);
            if (consumed == text.size() && value >= minimum && value <= maximum) {
                return value;
            }
        } catch (const std::exception&) {
        }
        std::cout << "输入无效，请输入 " << minimum << " 到 " << maximum
                  << " 之间的整数。\n";
    }
}

bool confirm(const std::string& prompt) {
    const std::string answer = read_line(prompt + " [y/N]：");
    return answer == "y" || answer == "Y" || answer == "yes";
}

std::string required_text(const std::string& label) {
    while (true) {
        const std::string value = read_line(label + "：");
        if (!value.empty()) {
            return value;
        }
        std::cout << "该项不能为空，请重新输入。\n";
    }
}

Date read_date(
    const std::string& label,
    const Date* default_value = nullptr
) {
    while (true) {
        const std::string suffix =
            default_value == nullptr ? "" : " [" + park::format_date(*default_value) + "]";
        const std::string text = read_line(label + suffix + "：");
        if (text.empty() && default_value != nullptr) {
            return *default_value;
        }

        Date date;
        std::string error;
        if (park::parse_date(text, date, error)) {
            return date;
        }
        std::cout << error << '\n';
    }
}

SpecialRequest read_special_request(SpecialRequest current = SpecialRequest::None) {
    const int current_index = static_cast<int>(current);
    const int value = read_int(
        "特殊需求（0 普通，1 残障票，2 二日票）当前为 " +
            std::to_string(current_index) + "：",
        0,
        2
    );
    return static_cast<SpecialRequest>(value);
}

void print_stock_and_prices(const ParkTicketSystem& system) {
    const Inventory& inventory = system.inventory();
    std::cout << "\n票种 | 常规日 | 高峰日 | 特别高峰日 | 剩余\n"
              << std::string(62, '-') << '\n';
    std::cout << std::fixed << std::setprecision(2);
    for (std::size_t index = 0; index < park::kTicketTypeCount; ++index) {
        const auto ticket = static_cast<TicketType>(index);
        std::cout << park::ticket_type_name(ticket) << " | "
                  << park::ticket_price(ticket, park::DayType::Normal) << " | "
                  << park::ticket_price(ticket, park::DayType::Peak) << " | "
                  << park::ticket_price(ticket, park::DayType::SpecialPeak) << " | "
                  << inventory.available[index] << '\n';
    }
    if (system.has_holiday_config()) {
        std::cout << "\n已加载 " << system.holiday_count()
                  << " 个自定义节假日：" << system.holiday_path() << '\n';
    } else {
        std::cout << "\n未找到节假日配置，使用内置节假日规则。\n";
    }
    std::cout << "说明：自定义节假日、5 月 1-5 日和 10 月 1-7 日为特别高峰日；"
              << "周末及 6-8 月为高峰日。\n";
}

void print_order_header() {
    std::cout << "订单号 | 游客 | 生日 | 入园日 | 票种 | 日期类型 | 票价\n"
              << std::string(82, '-') << '\n';
}

void print_order(const Order& order) {
    std::cout << order.id << " | " << order.visitor_name << " | "
              << park::format_date(order.birth_date) << " | "
              << park::format_date(order.visit_date) << " | "
              << park::ticket_type_name(order.ticket_type) << " | "
              << park::day_type_name(order.day_type) << " | "
              << std::fixed << std::setprecision(2) << order.final_price << '\n';
}

void print_orders(const std::vector<Order>& orders) {
    if (orders.empty()) {
        std::cout << "未找到符合条件的订单。\n";
        return;
    }
    print_order_header();
    for (const Order& order : orders) {
        print_order(order);
    }
}

void print_all_orders(const ParkTicketSystem& system) {
    if (system.orders().empty()) {
        std::cout << "暂无订单。\n";
        return;
    }
    print_order_header();
    system.orders().for_each(print_order);
}

void create_order(ParkTicketSystem& system) {
    const std::string name = required_text("游客姓名");
    const Date birth_date = read_date("出生日期（YYYY-MM-DD）");
    const Date visit_date = read_date("入园日期（YYYY-MM-DD）");
    const SpecialRequest special = read_special_request();

    int id = 0;
    std::string message;
    if (system.create_order(name, birth_date, visit_date, special, id, message)) {
        std::cout << message << '\n';
    } else {
        std::cout << message << '\n';
    }
}

void query_by_name(const ParkTicketSystem& system) {
    const std::string keyword = required_text("游客姓名关键词");
    print_orders(system.find_by_visitor_name(keyword));
}

void visitor_menu(ParkTicketSystem& system) {
    while (true) {
        std::cout << "\n======== 游客服务 ========\n"
                  << "1. 查看票价与余票\n"
                  << "2. 创建购票订单\n"
                  << "3. 按姓名查询订单\n"
                  << "0. 返回主菜单\n";
        const int choice = read_int("请选择：", 0, 3);
        if (choice == 0) {
            return;
        }
        switch (choice) {
            case 1:
                print_stock_and_prices(system);
                break;
            case 2:
                create_order(system);
                break;
            case 3:
                query_by_name(system);
                break;
        }
    }
}

bool authenticate_admin() {
    const char* user_environment = std::getenv("PARK_ADMIN_USER");
    const char* password_environment = std::getenv("PARK_ADMIN_PASSWORD");
    const std::string expected_user =
        user_environment != nullptr && *user_environment != '\0'
            ? user_environment
            : "admin";
    const std::string expected_password =
        password_environment != nullptr && *password_environment != '\0'
            ? password_environment
            : "123456";

    const std::string user = read_line("管理员账号：");
    const std::string password = read_line("管理员密码：");
    if (user != expected_user || password != expected_password) {
        std::cout << "账号或密码错误。\n";
        return false;
    }
    return true;
}

void modify_order(ParkTicketSystem& system) {
    const int id = read_int("请输入要修改的订单号：", 1, 999999999);
    const Order* found = system.find_by_id(id);
    if (found == nullptr) {
        std::cout << "未找到订单号 " << id << "。\n";
        return;
    }

    const Order original = *found;
    std::cout << "当前订单：\n";
    print_order_header();
    print_order(original);

    std::string name;
    while (true) {
        name = read_line("游客姓名 [" + original.visitor_name + "]：");
        if (name.empty()) {
            name = original.visitor_name;
            break;
        }
        if (!name.empty()) {
            break;
        }
    }
    const Date birth_date = read_date("出生日期", &original.birth_date);
    const Date visit_date = read_date("入园日期", &original.visit_date);
    SpecialRequest current_special = SpecialRequest::None;
    if (original.ticket_type == TicketType::Disabled) {
        current_special = SpecialRequest::Disabled;
    } else if (original.ticket_type == TicketType::TwoDay) {
        current_special = SpecialRequest::TwoDay;
    }
    const SpecialRequest special = read_special_request(current_special);

    std::string message;
    system.update_order(id, name, birth_date, visit_date, special, message);
    std::cout << message << '\n';
}

void delete_order(ParkTicketSystem& system) {
    const int id = read_int("请输入要删除的订单号：", 1, 999999999);
    const Order* found = system.find_by_id(id);
    if (found == nullptr) {
        std::cout << "未找到订单号 " << id << "。\n";
        return;
    }
    std::cout << "即将删除订单：\n";
    print_order_header();
    print_order(*found);
    if (!confirm("确认删除")) {
        std::cout << "已取消删除。\n";
        return;
    }

    std::string message;
    system.remove_order(id, message);
    std::cout << message << '\n';
}

void add_stock(ParkTicketSystem& system) {
    print_stock_and_prices(system);
    const int ticket_index = read_int("选择票种（0-5）：", 0, 5);
    const int quantity = read_int("补充数量：", 1, 1000000);
    std::string message;
    system.add_stock(static_cast<TicketType>(ticket_index), quantity, message);
    std::cout << message << '\n';
}

void initialize_data(ParkTicketSystem& system) {
    std::cout << "此操作将清空全部订单，并将所有票种库存恢复为默认值。\n";
    if (!confirm("确认初始化数据")) {
        std::cout << "已取消初始化。\n";
        return;
    }

    std::string message;
    if (system.initialize_default_data(message)) {
        std::cout << "初始化成功：订单已清空，库存已补满。\n";
    } else {
        std::cout << "初始化失败：" << message << '\n';
    }
}

void show_statistics(const ParkTicketSystem& system) {
    const auto stats = system.statistics();
    if (stats.order_count == 0) {
        std::cout << "暂无订单，无法统计。\n";
        return;
    }

    std::cout << std::fixed << std::setprecision(2)
              << "\n订单总数：" << stats.order_count << '\n'
              << "销售总额：" << stats.total_revenue << " 元\n"
              << "平均票价：" << stats.average_price << " 元\n";
    for (std::size_t index = 0; index < park::kTicketTypeCount; ++index) {
        std::cout << park::ticket_type_name(static_cast<TicketType>(index))
                  << "：" << stats.ticket_counts[index] << " 张\n";
    }
}

void admin_menu(ParkTicketSystem& system) {
    if (!authenticate_admin()) {
        return;
    }

    while (true) {
        std::cout << "\n======== 管理员菜单 ========\n"
                  << "1. 查看全部订单\n"
                  << "2. 按订单号查询\n"
                  << "3. 新增订单\n"
                  << "4. 修改订单\n"
                  << "5. 删除订单\n"
                  << "6. 补充库存\n"
                  << "7. 按票价排序\n"
                  << "8. 销售统计\n"
                  << "9. 立即保存\n"
                  << "10. 初始化数据（清空订单并补满库存）\n"
                  << "0. 返回主菜单\n";
        const int choice = read_int("请选择：", 0, 10);
        if (choice == 0) {
            return;
        }
        switch (choice) {
            case 1:
                print_all_orders(system);
                break;
            case 2: {
                const int id = read_int("订单号：", 1, 999999999);
                const Order* order = system.find_by_id(id);
                if (order == nullptr) {
                    std::cout << "未找到订单号 " << id << "。\n";
                } else {
                    print_order_header();
                    print_order(*order);
                }
                break;
            }
            case 3:
                create_order(system);
                break;
            case 4:
                modify_order(system);
                break;
            case 5:
                delete_order(system);
                break;
            case 6:
                add_stock(system);
                break;
            case 7: {
                std::string message;
                system.sort_by_price(message);
                std::cout << message << '\n';
                break;
            }
            case 8:
                show_statistics(system);
                break;
            case 9: {
                std::string message;
                system.save_data(message);
                std::cout << message << '\n';
                break;
            }
            case 10:
                initialize_data(system);
                break;
        }
    }
}

int run_check_mode(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "用法：" << argv[0]
                  << " --check <库存文件> <订单文件> [节假日文件]\n";
        return 2;
    }

    const std::string data_directory =
        executable_data_directory(argc > 0 ? argv[0] : nullptr);
    ParkTicketSystem system(
        argv[2],
        argv[3],
        argc >= 5 ? argv[4] : data_directory + "/holidays.txt"
    );
    std::string message;
    if (!system.load_data(message)) {
        std::cerr << message << '\n';
        return 1;
    }
    std::cout << "校验成功：" << system.orders().size() << " 个订单。\n";
    return 0;
}

int run(int argc, char* argv[]) {
    internal::configure_utf8_console();

    if (argc >= 2) {
        const std::string first_argument = argv[1];
        if (first_argument == "--help" || first_argument == "-h") {
            std::cout << "用法：" << argv[0] << "\n"
                      << "      " << argv[0]
                      << " [库存文件] [订单文件] [节假日文件]\n"
                      << "      " << argv[0]
                      << " --check <库存文件> <订单文件> [节假日文件]\n";
            return 0;
        }
        if (first_argument == "--check") {
            return run_check_mode(argc, argv);
        }
    }

    const std::string data_directory =
        executable_data_directory(argc > 0 ? argv[0] : nullptr);
    ParkTicketSystem system(
        argc >= 2 ? argv[1] : data_directory + "/stock.csv",
        argc >= 3 ? argv[2] : data_directory + "/orders.csv",
        argc >= 4 ? argv[3] : data_directory + "/holidays.txt"
    );
    std::string message;
    if (!system.load_data(message)) {
        std::cout << message << '\n';
        if (!confirm("是否用默认库存和空订单文件覆盖/创建数据文件")) {
            return 1;
        }
        if (!system.initialize_default_data(message)) {
            std::cout << message << '\n';
            return 1;
        }
        std::cout << message << '\n';
    }

    while (true) {
        std::cout << "\n==========================================\n"
                  << "       游乐园票务信息管理系统\n"
                  << "==========================================\n"
                  << "1. 游客服务\n"
                  << "2. 管理员登录\n"
                  << "0. 保存并退出\n";
        const int choice = read_int("请选择：", 0, 2);
        if (choice == 0) {
            system.save_data(message);
            std::cout << message << "\n感谢使用。\n";
            return 0;
        }
        if (choice == 1) {
            visitor_menu(system);
        } else {
            admin_menu(system);
        }
    }
}

}  // namespace park::ui

int main(int argc, char* argv[]) {
    return park::ui::run(argc, argv);
}
