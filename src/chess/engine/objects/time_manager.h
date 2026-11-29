#pragma once

#include <algorithm>
#include <chrono>
#include <cstdint>

struct TimeBudget
{
    int softLimit = -1;
    int hardLimit = -1;
};

using Clock = std::chrono::steady_clock;

struct TimeManager
{
    TimeBudget makeBudget(int remainingTime, int movesToGo, int increment = 0)
    {
        if (remainingTime < 0)
            return {};

        int reserve = std::min(50, remainingTime / 20);
        int available = remainingTime - reserve;
        int moves = movesToGo > 0 ? movesToGo : 30;
        int64_t incrementBudget = static_cast<int64_t>(std::max(0, increment)) * 3 / 4;

        int soft = static_cast<int>(std::min<int64_t>(available, available / moves + incrementBudget));
        int hard = static_cast<int>(std::min<int64_t>(available, std::max<int64_t>(soft, static_cast<int64_t>(soft) * 3)));

        return {soft, hard};
    }
};