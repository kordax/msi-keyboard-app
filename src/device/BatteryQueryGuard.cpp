#include "BatteryQueryGuard.h"

#include <algorithm>

namespace strikepro {
namespace {

constexpr std::chrono::milliseconds kMinimumQueryInterval{1000};

} // namespace

BatteryQueryGuard::BatteryQueryGuard(
    const std::chrono::milliseconds settleInterval, const TimePoint now)
    : m_settleInterval(settleInterval)
    , m_resumeAfter(now + settleInterval)
{}

void BatteryQueryGuard::observeTopologyEvent(const TimePoint now)
{
    m_resumeAfter = now + m_settleInterval;
}

void BatteryQueryGuard::observeQuery(const TimePoint now)
{
    m_lastQuery = now;
}

std::chrono::milliseconds
BatteryQueryGuard::remainingSettleTime(const TimePoint now) const
{
    return std::max(
        std::chrono::ceil<std::chrono::milliseconds>(m_resumeAfter - now),
        std::chrono::milliseconds::zero());
}

BatteryQueryBlockReason BatteryQueryGuard::blockReason(
    const DeviceDefinition &definition,
    const quint16 targetProductId,
    const bool wiredUsbMayBePresent,
    const TimePoint now) const
{
    if (!definition.canQueryBatteryOver(targetProductId)) {
        return BatteryQueryBlockReason::TransportDisabled;
    }
    if (targetProductId == definition.dongleProductId && wiredUsbMayBePresent) {
        return BatteryQueryBlockReason::WiredUsbMayBePresent;
    }
    if (now < m_resumeAfter) {
        return BatteryQueryBlockReason::TopologySettling;
    }
    if (m_lastQuery.has_value() && now - *m_lastQuery < kMinimumQueryInterval) {
        return BatteryQueryBlockReason::RateLimited;
    }
    return BatteryQueryBlockReason::None;
}

} // namespace strikepro
