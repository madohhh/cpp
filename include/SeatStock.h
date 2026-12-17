#pragma once

#include <array>

#include "FareRules.h"

namespace train {

class SeatStock {
public:
    static constexpr int kMaxCount = 9999;

    SeatStock();

    static int defaultCount(SeatClass seat) noexcept;

    int count(SeatClass seat) const noexcept;
    bool setCount(SeatClass seat, int count) noexcept;
    void resetToDefault() noexcept;

    bool take(SeatClass seat, int quantity) noexcept;
    bool restore(SeatClass seat, int quantity) noexcept;
    bool replenish(SeatClass seat, int quantity) noexcept;

private:
    std::array<int, kSeatClassCount> counts_{};
};

}  // namespace train
