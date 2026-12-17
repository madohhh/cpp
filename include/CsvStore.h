#pragma once

#include <string>
#include <vector>

#include "FareRules.h"
#include "SeatStock.h"

namespace train::CsvStore {

bool saveOrders(
    const std::string& path,
    const std::vector<Order>& orders,
    std::string& message
);
bool loadOrders(
    const std::string& path,
    std::vector<Order>& orders,
    std::string& message
);
bool saveStock(
    const std::string& path,
    const SeatStock& stock,
    std::string& message
);
bool loadStock(
    const std::string& path,
    SeatStock& stock,
    std::string& message
);

}  // namespace train::CsvStore
