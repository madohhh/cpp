#pragma once

#include <string>

namespace student_system {

// One student record. Scores are kept as doubles so statistics do not lose
// fractional averages.
struct Student {
    std::string id;
    std::string name;
    std::string class_name;
    double programming = 0.0;
    double mathematics = 0.0;
    double english = 0.0;

    // Return the arithmetic mean of the three course scores.
    double average() const noexcept {
        return (programming + mathematics + english) / 3.0;
    }

    // A student passes when no individual course score is below 60.
    bool all_passed() const noexcept {
        return programming >= 60.0 && mathematics >= 60.0 && english >= 60.0;
    }
};

// Parse and range-check a score submitted by a user or read from a file.
double parse_score(const std::string& text, bool& valid);

// Apply the project's scholarship recommendation rules.
std::string recommendation_level(const Student& student);

}  // namespace student_system
