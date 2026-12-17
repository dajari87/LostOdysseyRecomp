#pragma once
#include <chrono>

namespace gpu::pipeline_cache
{
    // Only the render thread schedules saves. Multiple requests during a
    // cooldown need a single snapshot once the previous writer is done.
    struct DriverCacheSave
    {
        using Clock = std::chrono::steady_clock;
        Clock::time_point next{};
        bool pending = false;

        bool Due(Clock::time_point now, bool force) const
        {
            return force || (pending && now >= next);
        }

        void Started(Clock::time_point now)
        {
            next = now + std::chrono::seconds(30);
            pending = false;
        }
    };
}
