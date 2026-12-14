#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace gpu::android_capture {
// Bounded percentile storage; mean/max include every valid sample.
struct Samples {
    std::array<double, 512> values{};
    uint64_t count = 0;
    double sum = 0, maximum = 0;
    bool Add(double value) {
        if (!std::isfinite(value) || value < 0) return false;
        if (count < values.size()) values[count] = value;
        ++count; sum += value; maximum = std::max(maximum, value);
        return true;
    }
    double Mean() const { return count ? sum / double(count) : 0; }
    double Percentile(double fraction) const {
        const auto size = size_t(std::min<uint64_t>(count, values.size()));
        if (!size) return 0;
        auto sorted = values;
        std::sort(sorted.begin(), sorted.begin() + size);
        return sorted[size_t(std::clamp(fraction, 0.0, 1.0) * double(size - 1))];
    }
};
}
