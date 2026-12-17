#include "TextUtils.h"

#include <cctype>
#include <charconv>
#include <string_view>
#include <system_error>

namespace train::TextUtils {
namespace {

template <typename Integer>
bool parseInteger(const std::string& input, Integer& value) {
    const std::string text = trim(input);
    if (text.empty()) {
        return false;
    }

    Integer parsed{};
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto result = std::from_chars(begin, end, parsed);
    if (result.ec != std::errc{} || result.ptr != end) {
        return false;
    }

    value = parsed;
    return true;
}

}  // namespace

std::string trim(const std::string& text) {
    std::size_t begin = 0;
    while (begin < text.size() &&
           std::isspace(static_cast<unsigned char>(text[begin])) != 0) {
        ++begin;
    }

    std::size_t end = text.size();
    while (end > begin &&
           std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
        --end;
    }
    return text.substr(begin, end - begin);
}

bool parseInt(const std::string& text, int& value) {
    return parseInteger(text, value);
}

bool parseInt64(const std::string& text, long long& value) {
    return parseInteger(text, value);
}

}  // namespace train::TextUtils
