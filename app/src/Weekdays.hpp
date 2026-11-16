// Weekdays.hpp: weekday bit mask helpers (bit 0 = Monday ... bit 6 = Sunday).
#pragma once

namespace Weekdays
{
constexpr int kAll = 0x7f; // Monday to Sunday

/// True for a non-empty mask that only uses bits 0..6.
constexpr bool isValid(int mask)
{
    return (mask & kAll) != 0 && (mask & ~kAll) == 0;
}

/// Is weekday `day` (0 = Monday ... 6 = Sunday) in the mask?
constexpr bool contains(int mask, int day)
{
    return ((mask >> day) & 1) != 0;
}

/// Number of selected days.
constexpr int count(int mask)
{
    int n = 0;
    for (int day = 0; day < 7; ++day)
        n += contains(mask, day) ? 1 : 0;
    return n;
}
} // namespace Weekdays
