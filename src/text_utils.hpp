#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace park::internal {

inline std::string trim(const std::string& text) {
    const auto first = std::find_if_not(
        text.begin(),
        text.end(),
        [](unsigned char character) { return std::isspace(character) != 0; }
    );
    if (first == text.end()) {
        return {};
    }

    const auto last = std::find_if_not(
        text.rbegin(),
        text.rend(),
        [](unsigned char character) { return std::isspace(character) != 0; }
    ).base();
    return std::string(first, last);
}

inline std::vector<std::string> split_csv(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    for (const char character : line) {
        if (character == ',') {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field.push_back(character);
        }
    }
    fields.push_back(trim(field));
    return fields;
}

}  // namespace park::internal
