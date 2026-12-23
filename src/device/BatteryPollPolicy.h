#pragma once

#include <chrono>

namespace strikepro {

// The keyboard publishes level changes on its own, so a known level only needs
// a rare fallback query. Without a level, retry quickly a few times and then
// slow down while the keyboard is asleep or switched off.
[[nodiscard]] constexpr std::chrono::milliseconds
batteryPollInterval(const bool hasReading, const int consecutiveFailures)
{
    using namespace std::chrono_literals;
    if (hasReading) {
        return 60s;
    }
    return consecutiveFailures < 3 ? 2s : 10s;
}

} // namespace strikepro
