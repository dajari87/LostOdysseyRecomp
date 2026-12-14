#pragma once

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <thread>
#include <os/host_scheduling.h>
#ifdef _WIN32
#include <Windows.h>
#endif
#if defined(_M_X64) || defined(__x86_64__) || defined(_M_IX86) || defined(__i386__)
#include <immintrin.h>
#endif

namespace gpu
{
    // One reusable, auto-reset timer per pacing thread.
    // Sleeps via high-resolution waitable timer until (deadline - spinWindow),
    // then spins briefly with PAUSE to absorb Windows timer wakeup jitter.
    class DeadlineWait
    {
#ifdef _WIN32
        HANDLE timer = nullptr;
        bool highResolution = false;
#endif
        static std::chrono::microseconds DefaultSpinWindow()
        {
#ifdef _WIN32
            static const std::chrono::microseconds window = [] {
                char buf[32]{};
                size_t len = 0;
                const char* raw = (getenv_s(&len, buf, sizeof(buf), "LO_PACER_SPIN_US") == 0 && len > 1) ? buf : nullptr;
                if (raw && *raw)
                {
                    char* end = nullptr;
                    const unsigned long parsed = std::strtoul(raw, &end, 10);
                    if (end != raw)
                        return std::chrono::microseconds(std::min<unsigned long>(parsed, 4000ul));
                }
                return std::chrono::microseconds(850);
            }();
            return window;
#else
            return std::chrono::microseconds(0);
#endif
        }

        static inline void CpuRelax() noexcept
        {
#if defined(_M_X64) || defined(__x86_64__) || defined(_M_IX86) || defined(__i386__)
            _mm_pause();
#elif defined(__aarch64__) || defined(_M_ARM64)
            asm volatile("yield" ::: "memory");
#else
            std::this_thread::yield();
#endif
        }

    public:
        explicit DeadlineWait(bool preferHighResolution = true)
        {
#ifdef _WIN32
            if (preferHighResolution)
                timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                    TIMER_MODIFY_STATE | SYNCHRONIZE);
            highResolution = timer != nullptr;
            if (!timer) timer = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_MODIFY_STATE | SYNCHRONIZE);
#else
            (void)preferHighResolution;
#endif
        }
        ~DeadlineWait()
        {
#ifdef _WIN32
            if (timer) CloseHandle(timer);
#endif
        }
        DeadlineWait(const DeadlineWait&) = delete;
        DeadlineWait& operator=(const DeadlineWait&) = delete;
        bool HighResolution() const
        {
#ifdef _WIN32
            return highResolution;
#else
            return false;
#endif
        }
        void Until(std::chrono::steady_clock::time_point deadline)
        {
            UntilWithSpin(deadline, DefaultSpinWindow());
        }
        void UntilWithSpin(std::chrono::steady_clock::time_point deadline, std::chrono::microseconds spinWindow)
        {
            const auto now = std::chrono::steady_clock::now();
            if (deadline <= now) return;
#ifdef _WIN32
            if (timer)
            {
                using Ticks = std::chrono::duration<int64_t, std::ratio<1, 10000000>>;
                const auto remaining = deadline - now;
                if (spinWindow.count() <= 0)
                {
                    LARGE_INTEGER due;
                    due.QuadPart = -std::chrono::ceil<Ticks>(remaining).count();
                    if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE) &&
                        WaitForSingleObject(timer, INFINITE) == WAIT_OBJECT_0)
                        return;
                }
                else
                {
                    if (remaining > spinWindow)
                    {
                        const auto sleepFor = remaining - spinWindow;
                        const int64_t ticks = std::chrono::floor<Ticks>(sleepFor).count();
                        if (ticks > 0)
                        {
                            LARGE_INTEGER due;
                            due.QuadPart = -ticks;
                            if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE))
                                WaitForSingleObject(timer, INFINITE);
                        }
                    }
                    while (std::chrono::steady_clock::now() < deadline)
                        CpuRelax();
                    return;
                }
            }
#else
            (void)spinWindow;
#endif
            // macOS / fallback: without a real-time policy, timer coalescing wakes this late.
            os::scheduling::PreciseSleepUntil(deadline);
        }
    };
}
