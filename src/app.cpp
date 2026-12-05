#include "student_manager.hpp"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using student_system::SortField;
using student_system::Statistics;
using student_system::Student;
using student_system::StudentManager;

constexpr const char* kDefaultDataFile = "data/sample_students.csv";

std::string trim(const std::string& text) {
    const auto first = std::find_if_not(text.begin(), text.end(), [](unsigned char character) {
        return std::isspace(character) != 0;
    });
    if (first == text.end()) {
        return "";
    }
    const auto last = std::find_if_not(text.rbegin(), text.rend(), [](unsigned char character) {
        return std::isspace(character) != 0;
    }).base();
    return std::string(first, last);
}

std::string read_line(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return trim(value);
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
    return answer == "y" || answer == "Y" || answer == "yes" || answer == "YES";
}

std::string text_value(
    const std::string& label,
    const std::string& current,
    bool allow_current
) {
    while (true) {
        const std::string hint = current.empty() ? "" : " [" + current + "]";
        const std::string value = read_line(label + hint + "：");
        if (value.empty() && allow_current) {
            return current;
        }
        if (!value.empty()) {
            return value;
        }
        std::cout << "该项不能为空，请重新输入。\n";
    }
}

double score_value(const std::string& label, double current, bool allow_current) {
    while (true) {
        std::ostringstream prompt;
        prompt << label;
        if (allow_current) {
            prompt << " [" << std::fixed << std::setprecision(1) << current << "]";
        }
        prompt << "：";

        const std::string text = read_line(prompt.str());
        if (text.empty() && allow_current) {
            return current;
        }

        bool valid = false;
        const double value = student_system::parse_score(text, valid);
        if (valid) {
            return value;
        }
        std::cout << "成绩必须是 0 到 100 之间的数字。\n";
    }
}

Student input_student(const Student* existing = nullptr) {
    Student result;
    if (existing != nullptr) {
        result = *existing;
    }

    std::cout << "\n"
              << (existing == nullptr ? "请输入新增学生信息" : "请输入修改后的信息，直接回车保留原值")
              << "：\n";
    result.id = text_value("学号", result.id, existing != nullptr);
    result.name = text_value("姓名", result.name, existing != nullptr);
    result.class_name = text_value("班级", result.class_name, existing != nullptr);
    result.programming =
        score_value("程序设计成绩", result.programming, existing != nullptr);
    result.mathematics =
        score_value("高等数学成绩", result.mathematics, existing != nullptr);
    result.english = score_value("大学英语成绩", result.english, existing != nullptr);
    return result;
}

void print_table_header() {
    std::cout << "学号 | 姓名 | 班级 | 程序设计 | 高数 | 英语 | 平均分 | 状态\n"
              << std::string(82, '-') << '\n';
}

void print_student(const Student& student) {
    std::cout << student.id << " | " << student.name << " | " << student.class_name
              << " | " << std::fixed << std::setprecision(1) << student.programming
              << " | " << student.mathematics << " | " << student.english << " | "
              << student.average() << " | "
              << (student.all_passed() ? "通过" : "有不及格") << '\n';
}

void print_students(const StudentManager& manager) {
    if (manager.empty()) {
        std::cout << "暂无学生记录。\n";
        return;
    }
    print_table_header();
    manager.students().for_each(print_student);
}

void print_students(const std::vector<Student>& students) {
    if (students.empty()) {
        std::cout << "未找到符合条件的学生。\n";
        return;
    }
    print_table_header();
    for (const Student& student : students) {
        print_student(student);
    }
}

void print_menu() {
    std::cout << "\n"
              << "==============================================\n"
              << "        学生成绩信息管理系统\n"
              << "==============================================\n"
              << "  1. 加载或切换数据文件\n"
              << "  2. 查看全部学生\n"
              << "  3. 查询学生\n"
              << "  4. 新增学生\n"
              << "  5. 修改学生\n"
              << "  6. 删除学生\n"
              << "  7. 排序\n"
              << "  8. 成绩统计\n"
              << "  9. 奖学金推荐（特色功能）\n"
              << "  0. 保存并退出\n"
              << "----------------------------------------------\n";
}

void print_save_result(StudentManager& manager) {
    std::string message;
    if (!manager.save_to_csv(message)) {
        std::cout << message << '\n';
    }
}

void load_data_file(StudentManager& manager) {
    std::string path = read_line("请输入数据文件路径 [" + std::string(kDefaultDataFile) + "]：");
    if (path.empty()) {
        path = kDefaultDataFile;
    }

    std::string message;
    if (manager.load_from_csv(path, message)) {
        std::cout << message << '\n';
        return;
    }

    std::cout << message << '\n';
    if (confirm("文件不可用，是否创建空的 CSV 数据文件")) {
        if (manager.create_new_file(path, message)) {
            std::cout << "已创建空数据文件：" << path << '\n';
        } else {
            std::cout << message << '\n';
        }
    } else {
        std::cout << "已保留当前内存中的数据。\n";
    }
}

void query_student(const StudentManager& manager) {
    if (manager.empty()) {
        std::cout << "暂无学生记录。\n";
        return;
    }

    const int field = read_int("查询方式：1.学号 2.姓名 3.班级：", 1, 3);
    const std::string keyword = read_line("请输入查询关键词：");
    if (keyword.empty()) {
        std::cout << "查询失败：关键词不能为空。\n";
        return;
    }

    if (field == 1) {
        const Student* student = manager.find_by_id(keyword);
        if (student == nullptr) {
            std::cout << "未找到学号为 " << keyword << " 的学生。\n";
            return;
        }
        print_students(std::vector<Student>{*student});
    } else if (field == 2) {
        print_students(manager.find_by_name(keyword));
    } else {
        print_students(manager.find_by_class(keyword));
    }
}

void add_student(StudentManager& manager) {
    const Student student = input_student();
    std::string message;
    const bool added = manager.add(student, message);
    std::cout << message << '\n';
    if (added) {
        print_save_result(manager);
    }
}

void modify_student(StudentManager& manager) {
    if (manager.empty()) {
        std::cout << "暂无学生记录。\n";
        return;
    }

    const std::string id = read_line("请输入要修改学生的学号：");
    const Student* found = manager.find_by_id(id);
    if (found == nullptr) {
        std::cout << "修改失败：未找到学号 " << id << "。\n";
        return;
    }

    const Student original = *found;
    const Student updated = input_student(&original);
    std::string message;
    if (manager.update(id, updated, message)) {
        std::cout << message << '\n';
        print_save_result(manager);
    } else {
        std::cout << message << '\n';
    }
}

void delete_student(StudentManager& manager) {
    if (manager.empty()) {
        std::cout << "暂无学生记录。\n";
        return;
    }

    const std::string id = read_line("请输入要删除学生的学号：");
    const Student* found = manager.find_by_id(id);
    if (found == nullptr) {
        std::cout << "删除失败：未找到学号 " << id << "。\n";
        return;
    }

    std::cout << "即将删除：" << found->name << "（" << found->id << "）。\n";
    if (!confirm("确认删除")) {
        std::cout << "已取消删除。\n";
        return;
    }

    std::string message;
    if (manager.remove(id, message)) {
        std::cout << message << '\n';
        print_save_result(manager);
    } else {
        std::cout << message << '\n';
    }
}

void sort_students(StudentManager& manager) {
    if (manager.empty()) {
        std::cout << "排序失败：当前没有学生记录。\n";
        return;
    }

    const int option = read_int("排序方式：1.学号 2.姓名 3.平均分降序：", 1, 3);
    SortField field = SortField::Id;
    if (option == 2) {
        field = SortField::Name;
    } else if (option == 3) {
        field = SortField::Average;
    }

    std::string message;
    manager.sort_students(field, message);
    std::cout << message << '\n';
    print_save_result(manager);
}

void show_statistics(const StudentManager& manager) {
    if (manager.empty()) {
        std::cout << "统计失败：当前没有学生记录。\n";
        return;
    }

    const Statistics stats = manager.statistics();
    std::cout << std::fixed << std::setprecision(2)
              << "\n学生人数：" << stats.total << '\n'
              << "总体平均分：" << stats.overall_average << '\n'
              << "最高平均分：" << stats.highest_average << '\n'
              << "最低平均分：" << stats.lowest_average << '\n'
              << "程序设计平均分：" << stats.programming_average << '\n'
              << "高等数学平均分：" << stats.mathematics_average << '\n'
              << "大学英语平均分：" << stats.english_average << '\n'
              << "全部课程通过人数：" << stats.passed_count << '\n'
              << "全部课程通过率：" << stats.pass_rate() << "%\n"
              << "优秀学生人数（平均分不低于 85 且无不及格）："
              << stats.excellent_count << '\n';
}

void show_recommendations(const StudentManager& manager) {
    if (manager.empty()) {
        std::cout << "推荐失败：当前没有学生记录。\n";
        return;
    }

    const auto recommendations = manager.scholarship_recommendations(10);
    if (recommendations.empty()) {
        std::cout << "未找到符合奖学金推荐条件的学生。\n";
        return;
    }

    std::cout << "\n奖学金推荐名单（按平均分降序）：\n";
    print_table_header();
    for (const auto& recommendation : recommendations) {
        print_student(recommendation.student);
        std::cout << "  推荐等级：" << recommendation.level << '\n';
    }
}

int run_check_mode(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "用法：" << argv[0] << " --check <数据文件>\n";
        return 2;
    }

    StudentManager manager;
    std::string message;
    if (!manager.load_from_csv(argv[2], message)) {
        std::cerr << message << '\n';
        return 1;
    }
    std::cout << "校验成功：" << message << '\n';
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc >= 2) {
        const std::string first_argument = argv[1];
        if (first_argument == "--help" || first_argument == "-h") {
            std::cout << "用法：" << argv[0] << " [数据文件]\n"
                      << "      " << argv[0] << " --check <数据文件>\n";
            return 0;
        }
        if (first_argument == "--check") {
            return run_check_mode(argc, argv);
        }
    }

    StudentManager manager;
    std::string path = argc >= 2 ? argv[1] : "";
    if (path.empty()) {
        path = read_line("请输入数据文件路径 [" + std::string(kDefaultDataFile) + "]：");
        if (path.empty()) {
            path = kDefaultDataFile;
        }
    }

    std::string message;
    if (!manager.load_from_csv(path, message)) {
        std::cout << message << '\n';
        if (!confirm("是否创建新的空数据文件")) {
            std::cout << "程序退出。\n";
            return 1;
        }
        if (!manager.create_new_file(path, message)) {
            std::cout << message << '\n';
            return 1;
        }
        std::cout << "已创建空数据文件：" << path << '\n';
    } else {
        std::cout << message << '\n';
    }

    bool running = true;
    while (running) {
        print_menu();
        const int choice = read_int("请选择功能：", 0, 9);
        switch (choice) {
            case 0:
                print_save_result(manager);
                std::cout << "感谢使用，程序已退出。\n";
                running = false;
                break;
            case 1:
                load_data_file(manager);
                break;
            case 2:
                print_students(manager);
                break;
            case 3:
                query_student(manager);
                break;
            case 4:
                add_student(manager);
                break;
            case 5:
                modify_student(manager);
                break;
            case 6:
                delete_student(manager);
                break;
            case 7:
                sort_students(manager);
                break;
            case 8:
                show_statistics(manager);
                break;
            case 9:
                show_recommendations(manager);
                break;
        }
    }
    return 0;
}
