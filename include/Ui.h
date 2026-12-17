#pragma once

#include <string>
#include <vector>

#include "FareRules.h"

namespace train::Ui {

void configureConsole() noexcept;
void printTitle(const std::string& title);

bool readLine(const std::string& prompt, std::string& value);
bool readInt(const std::string& prompt, int minimum, int maximum, int& value);
bool confirm(const std::string& prompt, bool& accepted);

std::string formatMoney(long long cents);
void printOrderHeader();
void printOrder(const Order& order);
void printOrders(const std::vector<Order>& orders);

}  // namespace train::Ui
