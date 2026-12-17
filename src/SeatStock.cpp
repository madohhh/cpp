#include "SeatStock.h"

namespace train {
namespace {

bool validSeatIndex(SeatClass seat) noexcept {
    return static_cast<std::size_t>(seat) < kSeatClassCount;
}

}  // namespace

SeatStock::SeatStock() {
    resetToDefault();
}

int SeatStock::defaultCount(SeatClass seat) noexcept {
    switch (seat) {
        case SeatClass::Second:
            return 300;
        case SeatClass::First:
            return 180;
        case SeatClass::Business:
            return 60;
    }
    return 0;
}

int SeatStock::count(SeatClass seat) const noexcept {
    return validSeatIndex(seat)
        ? counts_[static_cast<std::size_t>(seat)]
        : 0;
}

bool SeatStock::setCount(SeatClass seat, int count) noexcept {
    if (!validSeatIndex(seat) || count < 0 || count > kMaxCount) {
        return false;
    }
    counts_[static_cast<std::size_t>(seat)] = count;
    return true;
}

void SeatStock::resetToDefault() noexcept {
    for (std::size_t i = 0; i < kSeatClassCount; ++i) {
        counts_[i] = defaultCount(static_cast<SeatClass>(i));
    }
}

bool SeatStock::take(SeatClass seat, int quantity) noexcept {
    if (!validSeatIndex(seat) || quantity <= 0) {
        return false;
    }
    const std::size_t index = static_cast<std::size_t>(seat);
    if (counts_[index] < quantity) {
        return false;
    }
    counts_[index] -= quantity;
    return true;
}

bool SeatStock::restore(SeatClass seat, int quantity) noexcept {
    if (!validSeatIndex(seat) || quantity <= 0) {
        return false;
    }
    const std::size_t index = static_cast<std::size_t>(seat);
    if (counts_[index] > kMaxCount - quantity) {
        return false;
    }
    counts_[index] += quantity;
    return true;
}

bool SeatStock::replenish(SeatClass seat, int quantity) noexcept {
    return restore(seat, quantity);
}

}  // namespace train
