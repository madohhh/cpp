#pragma once

#include "linked_list.hpp"
#include "student.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace student_system {

enum class SortField {
    Id,
    Name,
    Average
};

struct Statistics {
    std::size_t total = 0;
    double overall_average = 0.0;
    double highest_average = 0.0;
    double lowest_average = 0.0;
    double programming_average = 0.0;
    double mathematics_average = 0.0;
    double english_average = 0.0;
    std::size_t passed_count = 0;
    std::size_t excellent_count = 0;

    double pass_rate() const noexcept;
};

struct Recommendation {
    Student student;
    std::string level;
};

// Owns all student records and provides the business operations used by the
// interactive application. Storage remains separate from presentation.
class StudentManager {
public:
    const LinkedList<Student>& students() const noexcept;
    std::size_t size() const noexcept;
    bool empty() const noexcept;
    const std::string& data_file() const noexcept;

    const Student* find_by_id(const std::string& id) const;
    std::vector<Student> find_by_name(const std::string& keyword) const;
    std::vector<Student> find_by_class(const std::string& keyword) const;

    bool add(const Student& student, std::string& message);
    bool update(const std::string& original_id, const Student& updated, std::string& message);
    bool remove(const std::string& id, std::string& message);

    bool sort_students(SortField field, std::string& message);

    // Calculate score summaries in one traversal of the linked list.
    Statistics statistics() const;
    std::vector<Student> ranked_by_average() const;
    std::vector<Recommendation> scholarship_recommendations(std::size_t limit) const;

    // Parse the complete CSV before replacing the current in-memory records.
    bool load_from_csv(const std::string& path, std::string& message);

    // Persist the current linked list using the configured CSV path.
    bool save_to_csv(std::string& message);

    // Create a header-only CSV file without discarding data if writing fails.
    bool create_new_file(const std::string& path, std::string& message);

private:
    static bool validate(const Student& student, std::string& message);

    std::string data_file_;
    LinkedList<Student> students_;
};

}  // namespace student_system
