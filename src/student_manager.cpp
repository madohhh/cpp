#include "student_manager.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>

namespace student_system {
namespace {

constexpr const char* kCsvHeader =
    "id,name,class_name,programming,mathematics,english";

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

std::vector<std::string> split_csv(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, ',')) {
        fields.push_back(trim(field));
    }
    if (!line.empty() && line.back() == ',') {
        fields.emplace_back();
    }
    return fields;
}

bool contains_keyword(const std::string& value, const std::string& keyword) {
    return value.find(keyword) != std::string::npos;
}

void normalize(Student& student) {
    student.id = trim(student.id);
    student.name = trim(student.name);
    student.class_name = trim(student.class_name);
}

}  // namespace

double parse_score(const std::string& text, bool& valid) {
    try {
        std::size_t consumed = 0;
        const double value = std::stod(text, &consumed);
        valid = consumed == text.size() && value >= 0.0 && value <= 100.0;
        return value;
    } catch (const std::exception&) {
        valid = false;
        return 0.0;
    }
}

std::string recommendation_level(const Student& student) {
    const double average = student.average();

    if (average >= 90.0 && student.programming >= 85.0 &&
        student.mathematics >= 85.0 && student.english >= 85.0) {
        return "一等奖学金候选人";
    }
    if (average >= 85.0 && student.programming >= 75.0 &&
        student.mathematics >= 75.0 && student.english >= 75.0) {
        return "二等奖学金候选人";
    }
    if (average >= 80.0 && student.all_passed()) {
        return "三等奖学金候选人";
    }
    return "暂不推荐";
}

double Statistics::pass_rate() const noexcept {
    if (total == 0) {
        return 0.0;
    }
    return static_cast<double>(passed_count) * 100.0 / static_cast<double>(total);
}

const LinkedList<Student>& StudentManager::students() const noexcept {
    return students_;
}

std::size_t StudentManager::size() const noexcept {
    return students_.size();
}

bool StudentManager::empty() const noexcept {
    return students_.empty();
}

const std::string& StudentManager::data_file() const noexcept {
    return data_file_;
}

const Student* StudentManager::find_by_id(const std::string& id) const {
    return students_.find_if([&id](const Student& student) { return student.id == id; });
}

std::vector<Student> StudentManager::find_by_name(const std::string& keyword) const {
    std::vector<Student> result;
    students_.for_each([&result, &keyword](const Student& student) {
        if (contains_keyword(student.name, keyword)) {
            result.push_back(student);
        }
    });
    return result;
}

std::vector<Student> StudentManager::find_by_class(const std::string& keyword) const {
    std::vector<Student> result;
    students_.for_each([&result, &keyword](const Student& student) {
        if (contains_keyword(student.class_name, keyword)) {
            result.push_back(student);
        }
    });
    return result;
}

bool StudentManager::add(const Student& student, std::string& message) {
    Student normalized = student;
    normalize(normalized);

    if (!validate(normalized, message)) {
        return false;
    }
    if (find_by_id(normalized.id) != nullptr) {
        message = "新增失败：学号 " + normalized.id + " 已存在。";
        return false;
    }

    students_.push_back(normalized);
    message = "新增成功：已添加学生 " + normalized.name + "。";
    return true;
}

bool StudentManager::update(
    const std::string& original_id,
    const Student& updated,
    std::string& message
) {
    Student normalized = updated;
    normalize(normalized);

    Student* target = students_.find_if(
        [&original_id](const Student& student) { return student.id == original_id; }
    );
    if (target == nullptr) {
        message = "修改失败：未找到学号 " + original_id + "。";
        return false;
    }
    if (!validate(normalized, message)) {
        return false;
    }
    if (normalized.id != original_id && find_by_id(normalized.id) != nullptr) {
        message = "修改失败：学号 " + normalized.id + " 已存在。";
        return false;
    }

    *target = normalized;
    message = "修改成功：已更新学生 " + normalized.name + "。";
    return true;
}

bool StudentManager::remove(const std::string& id, std::string& message) {
    const bool removed = students_.remove_if(
        [&id](const Student& student) { return student.id == id; }
    );
    if (!removed) {
        message = "删除失败：未找到学号 " + id + "。";
        return false;
    }
    message = "删除成功：已删除学号 " + id + "。";
    return true;
}

bool StudentManager::sort_students(SortField field, std::string& message) {
    if (students_.empty()) {
        message = "排序失败：当前没有学生记录。";
        return false;
    }

    switch (field) {
        case SortField::Id:
            students_.sort([](const Student& left, const Student& right) {
                return left.id < right.id;
            });
            message = "排序完成：已按学号升序排列。";
            break;
        case SortField::Name:
            students_.sort([](const Student& left, const Student& right) {
                return left.name < right.name;
            });
            message = "排序完成：已按姓名升序排列。";
            break;
        case SortField::Average:
            students_.sort([](const Student& left, const Student& right) {
                return left.average() > right.average();
            });
            message = "排序完成：已按平均分降序排列。";
            break;
    }
    return true;
}

Statistics StudentManager::statistics() const {
    Statistics result;
    result.total = students_.size();
    if (result.total == 0) {
        return result;
    }

    result.lowest_average = std::numeric_limits<double>::max();
    double average_sum = 0.0;

    students_.for_each([&result, &average_sum](const Student& student) {
        const double average = student.average();
        average_sum += average;
        result.highest_average = std::max(result.highest_average, average);
        result.lowest_average = std::min(result.lowest_average, average);
        result.programming_average += student.programming;
        result.mathematics_average += student.mathematics;
        result.english_average += student.english;
        if (student.all_passed()) {
            ++result.passed_count;
        }
        if (average >= 85.0 && student.all_passed()) {
            ++result.excellent_count;
        }
    });

    const double count = static_cast<double>(result.total);
    result.overall_average = average_sum / count;
    result.programming_average /= count;
    result.mathematics_average /= count;
    result.english_average /= count;
    return result;
}

std::vector<Student> StudentManager::ranked_by_average() const {
    LinkedList<Student> ordered = students_;
    ordered.sort([](const Student& left, const Student& right) {
        if (left.average() == right.average()) {
            return left.id < right.id;
        }
        return left.average() > right.average();
    });

    std::vector<Student> result;
    result.reserve(ordered.size());
    ordered.for_each([&result](const Student& student) { result.push_back(student); });
    return result;
}

std::vector<Recommendation> StudentManager::scholarship_recommendations(
    std::size_t limit
) const {
    std::vector<Recommendation> result;
    for (const Student& student : ranked_by_average()) {
        if (result.size() >= limit) {
            break;
        }
        const std::string level = recommendation_level(student);
        if (level != "暂不推荐") {
            result.push_back({student, level});
        }
    }
    return result;
}

bool StudentManager::load_from_csv(const std::string& path, std::string& message) {
    std::ifstream input(path);
    if (!input) {
        message = "加载失败：无法打开文件 " + path + "。";
        return false;
    }

    // Build a temporary list so a malformed file cannot corrupt live records.
    LinkedList<Student> loaded;
    std::string line;
    std::size_t line_number = 0;
    std::size_t valid_records = 0;

    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const std::string trimmed_line = trim(line);
        if (trimmed_line.empty() || trimmed_line.front() == '#') {
            continue;
        }

        const std::vector<std::string> fields = split_csv(line);
        if (!fields.empty() && trim(fields[0]) == "id") {
            continue;
        }
        if (fields.size() != 6) {
            message = "加载失败：第 " + std::to_string(line_number) +
                      " 行应包含 6 个字段。";
            return false;
        }

        Student student;
        student.id = fields[0];
        student.name = fields[1];
        student.class_name = fields[2];
        normalize(student);

        bool programming_valid = false;
        bool mathematics_valid = false;
        bool english_valid = false;
        student.programming = parse_score(fields[3], programming_valid);
        student.mathematics = parse_score(fields[4], mathematics_valid);
        student.english = parse_score(fields[5], english_valid);
        if (!programming_valid || !mathematics_valid || !english_valid) {
            message = "加载失败：第 " + std::to_string(line_number) +
                      " 行成绩必须为 0 到 100 之间的数字。";
            return false;
        }

        std::string validation_message;
        if (!validate(student, validation_message)) {
            message = "加载失败：第 " + std::to_string(line_number) + " 行" +
                      validation_message;
            return false;
        }
        if (loaded.find_if([&student](const Student& item) {
                return item.id == student.id;
            }) != nullptr) {
            message = "加载失败：第 " + std::to_string(line_number) + " 行学号重复。";
            return false;
        }

        loaded.push_back(student);
        ++valid_records;
    }

    if (input.bad()) {
        message = "加载失败：读取文件时发生错误。";
        return false;
    }

    students_ = std::move(loaded);
    data_file_ = path;
    message = "加载成功：共读取 " + std::to_string(valid_records) + " 条学生记录。";
    return true;
}

bool StudentManager::save_to_csv(std::string& message) {
    if (data_file_.empty()) {
        message = "保存失败：尚未指定数据文件。";
        return false;
    }

    std::ofstream output(data_file_, std::ios::trunc);
    if (!output) {
        message = "保存失败：无法写入文件 " + data_file_ + "。";
        return false;
    }

    output << kCsvHeader << '\n';
    output << std::fixed << std::setprecision(1);
    students_.for_each([&output](const Student& student) {
        output << student.id << ',' << student.name << ',' << student.class_name << ','
               << student.programming << ',' << student.mathematics << ','
               << student.english << '\n';
    });
    output.flush();

    if (!output) {
        message = "保存失败：写入文件时发生错误。";
        return false;
    }
    message = "保存成功：数据已写入 " + data_file_ + "。";
    return true;
}

bool StudentManager::create_new_file(const std::string& path, std::string& message) {
    const std::string trimmed_path = trim(path);
    if (trimmed_path.empty()) {
        message = "创建失败：文件路径不能为空。";
        return false;
    }

    // Use a temporary manager first; only commit the path after a successful
    // header write, otherwise retain the previously loaded list.
    StudentManager candidate;
    candidate.data_file_ = trimmed_path;
    if (!candidate.save_to_csv(message)) {
        message = "创建失败：" + message;
        return false;
    }

    data_file_ = trimmed_path;
    students_.clear();
    return true;
}

bool StudentManager::validate(const Student& student, std::string& message) {
    if (student.id.empty()) {
        message = "校验失败：学号不能为空。";
        return false;
    }
    if (student.name.empty()) {
        message = "校验失败：姓名不能为空。";
        return false;
    }
    if (student.class_name.empty()) {
        message = "校验失败：班级不能为空。";
        return false;
    }
    if (student.id.find(',') != std::string::npos ||
        student.name.find(',') != std::string::npos ||
        student.class_name.find(',') != std::string::npos) {
        message = "校验失败：学号、姓名和班级不能包含英文逗号。";
        return false;
    }
    if (student.programming < 0.0 || student.programming > 100.0 ||
        student.mathematics < 0.0 || student.mathematics > 100.0 ||
        student.english < 0.0 || student.english > 100.0) {
        message = "校验失败：成绩必须在 0 到 100 之间。";
        return false;
    }
    return true;
}

}  // namespace student_system
