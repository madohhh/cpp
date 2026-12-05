#include "student_manager.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

int failures = 0;

void expect(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++failures;
    }
}

student_system::Student make_student(
    const std::string& id,
    const std::string& name,
    double programming,
    double mathematics,
    double english
) {
    return {id, name, "测试班", programming, mathematics, english};
}

void test_crud_and_queries() {
    student_system::StudentManager manager;
    std::string message;

    expect(manager.empty(), "new manager should be empty");
    expect(!manager.add(make_student("", "无学号", 80, 80, 80), message),
           "empty id should be rejected");
    expect(!manager.add(make_student("000", "越界成绩", 101, 80, 80), message),
           "out-of-range score should be rejected");

    expect(manager.add(make_student("001", "张三", 90, 80, 70), message),
           "first valid student should be added");
    expect(manager.add(make_student("002", "李四", 60, 60, 60), message),
           "second valid student should be added");
    expect(!manager.add(make_student("001", "重复", 70, 70, 70), message),
           "duplicate id should be rejected");
    expect(manager.size() == 2, "manager should contain two students");

    expect(manager.find_by_id("001") != nullptr, "id lookup should find student");
    expect(manager.find_by_id("999") == nullptr, "missing id lookup should fail");
    expect(manager.find_by_name("张").size() == 1, "partial name lookup should work");
    expect(manager.find_by_class("测试").size() == 2, "class lookup should work");

    expect(manager.update("001", make_student("001", "张三丰", 91, 81, 71), message),
           "existing student should be updated");
    expect(manager.find_by_id("001")->name == "张三丰", "updated name should persist");
    expect(!manager.update("999", make_student("999", "无此人", 80, 80, 80), message),
           "updating missing student should fail");

    expect(manager.remove("002", message), "existing student should be removed");
    expect(!manager.remove("002", message), "removing same student twice should fail");
    expect(manager.add(make_student("003", "删除后新增", 70, 70, 70), message),
           "adding after removing the old tail should succeed");
    expect(manager.find_by_id("003") != nullptr, "new tail node should be reachable");
}

void test_sort_and_statistics() {
    student_system::StudentManager manager;
    std::string message;
    manager.add(make_student("003", "丙", 50, 80, 90), message);
    manager.add(make_student("001", "甲", 90, 80, 70), message);
    manager.add(make_student("002", "乙", 60, 60, 60), message);

    expect(manager.sort_students(student_system::SortField::Average, message),
           "sort by average should succeed");
    const auto ranked = manager.ranked_by_average();
    expect(ranked.size() == 3, "ranking should contain all students");
    expect(ranked[0].id == "001", "highest average should be first");
    expect(ranked[1].id == "003", "second highest average should be second");
    expect(ranked[2].id == "002", "lowest average should be last");

    const auto stats = manager.statistics();
    expect(stats.total == 3, "statistics should count all students");
    expect(std::abs(stats.overall_average - 71.111111) < 0.001,
           "overall average should be calculated");
    expect(stats.passed_count == 2, "pass count should include all-pass students");
    expect(std::abs(stats.pass_rate() - 66.666666) < 0.001,
           "pass rate should be calculated");
    expect(stats.highest_average == 80.0, "highest average should be correct");
    expect(stats.lowest_average == 60.0, "lowest average should be correct");

    const auto recommendations = manager.scholarship_recommendations(10);
    expect(recommendations.size() == 1, "only eligible student should be recommended");
    expect(recommendations[0].student.id == "001", "recommended student should be ranked first");
}

void test_file_round_trip() {
    const std::string path = "student_manager_test.csv";
    std::remove(path.c_str());

    student_system::StudentManager original;
    std::string message;
    expect(original.create_new_file(path, message), "new CSV file should be created");
    expect(original.add(make_student("1001", "测试学生", 88, 77, 66), message),
           "student should be added before saving");
    expect(original.save_to_csv(message), "CSV file should save successfully");

    student_system::StudentManager loaded;
    expect(loaded.load_from_csv(path, message), "saved CSV file should load successfully");
    expect(loaded.size() == 1, "loaded file should preserve record count");
    const student_system::Student* student = loaded.find_by_id("1001");
    expect(student != nullptr, "loaded student should be found");
    if (student != nullptr) {
        expect(student->name == "测试学生", "loaded name should match");
        expect(student->programming == 88.0, "loaded score should match");
    }

    {
        std::ofstream invalid(path, std::ios::trunc);
        invalid << "id,name,class_name,programming,mathematics,english\n";
        invalid << "2001,错误行,测试班,80,abc,90\n";
    }
    student_system::StudentManager invalid_manager;
    expect(!invalid_manager.load_from_csv(path, message),
           "invalid score should make CSV load fail");

    student_system::StudentManager preserving_manager;
    expect(preserving_manager.add(make_student("3001", "保留数据", 80, 80, 80), message),
           "manager should contain data before invalid load");
    expect(!preserving_manager.load_from_csv(path, message),
           "invalid CSV should not replace valid data");
    expect(preserving_manager.size() == 1 &&
               preserving_manager.find_by_id("3001") != nullptr,
           "failed load must preserve existing records");
    expect(!preserving_manager.create_new_file(".", message),
           "a directory path should not be accepted as a CSV file");
    expect(preserving_manager.size() == 1 &&
               preserving_manager.find_by_id("3001") != nullptr,
           "failed new-file creation must preserve existing records");

    bool valid = true;
    expect(student_system::parse_score("88abc", valid) == 88.0 && !valid,
           "numeric parser should reject trailing characters");

    std::remove(path.c_str());
}

}  // namespace

int main() {
    test_crud_and_queries();
    test_sort_and_statistics();
    test_file_round_trip();

    if (failures == 0) {
        std::cout << "All core tests passed.\n";
        return 0;
    }
    std::cerr << failures << " assertion(s) failed.\n";
    return 1;
}
