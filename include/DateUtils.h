#pragma once

#include <string>

namespace train::DateUtils {

bool isLeapYear(int year) noexcept;
bool isValidDate(int year, int month, int day) noexcept;
bool isValidDate8(int date) noexcept;

// 支持 YYYY-MM-DD 和 YYYYMMDD 两种输入格式，输出 YYYYMMDD 整数。
bool parseDate(const std::string& text, int& date, std::string& error);

std::string formatDate(int date);
int calcAge(int birthDate, int referenceDate) noexcept;
int currentDate8();

}  // namespace train::DateUtils
