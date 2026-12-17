#pragma once

#include <string>

namespace train::TextUtils {

std::string trim(const std::string& text);
bool parseInt(const std::string& text, int& value);
bool parseInt64(const std::string& text, long long& value);

}  // namespace train::TextUtils
