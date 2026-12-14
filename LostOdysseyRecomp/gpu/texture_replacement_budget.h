#pragma once

#include <algorithm>
#include <bit>
#include <cstdint>

namespace gpu::texture_replacement_budget
{
    inline constexpr uint64_t FrameBytes = 8ull << 20;
    inline constexpr uint64_t ProgressAfterFrames = 8;
    inline constexpr uint64_t UploadAlignment = 512;

    constexpr uint64_t Align(uint64_t value, uint64_t alignment)
    {
        return (value + alignment - 1) & ~(alignment - 1);
    }

    // The renderer uses the same level count, row pitch and alignment when
    // checking the budget and recording the actual copies.
    struct Layout
    {
        uint32_t width, height, block, bytesPerBlock, levels;

        constexpr uint32_t Width(uint32_t level) const { return std::max(1u, width >> level); }
        constexpr uint32_t Height(uint32_t level) const { return std::max(1u, height >> level); }
        constexpr uint32_t BlocksX(uint32_t level) const { return (Width(level) + block - 1) / block; }
        constexpr uint32_t Rows(uint32_t level) const { return (Height(level) + block - 1) / block; }
        constexpr uint32_t Pitch(uint32_t level) const { return uint32_t(Align(BlocksX(level) * bytesPerBlock, 256)); }
        constexpr uint64_t LevelBytes(uint32_t level) const { return uint64_t(Pitch(level)) * Rows(level); }

        constexpr uint64_t PackedBytes() const
        {
            uint64_t end = 0;
            for (uint32_t level = 0; level < levels; ++level)
                end = Align(end, UploadAlignment) + LevelBytes(level);
            return end;
        }
    };

    constexpr Layout MakeLayout(uint32_t width, uint32_t height, bool bc, uint32_t bytesPerBlock,
        uint32_t availableLevels, uint32_t guestLevels, uint32_t scale)
    {
        Layout result{width, height, bc ? 4u : 1u, bytesPerBlock,
            std::min(availableLevels, guestLevels + uint32_t(std::countr_zero(scale)))};
        if (bc)
            for (uint32_t level = 1; level < result.levels; ++level)
                if (const auto w = width >> level, h = height >> level; !w || !h || w % 4 || h % 4) {
                    result.levels = level;
                    break;
                }
        return result;
    }

    enum class Decision { Defer, Admit, Progress };

    struct Budget
    {
        uint64_t bytes = 0;
        bool usedProgress = false;

        constexpr Decision Check(uint64_t uploadBytes, uint64_t offset, uint64_t limit, uint64_t age) const
        {
            if (usedProgress) return Decision::Defer;
            const auto start = Align(offset, UploadAlignment);
            const bool fits = start <= limit && uploadBytes <= limit - start;
            if (fits && bytes <= FrameBytes && uploadBytes <= FrameBytes - bytes)
                return Decision::Admit;
            // A single large texture can finish on a quiet frame. A texture
            // repeatedly blocked by other uploads or ring pressure can make
            // progress even when it needs a ring rewind.
            if ((fits && bytes == 0) ||
                (age >= ProgressAfterFrames && (!fits || uploadBytes > FrameBytes)))
                return Decision::Progress;
            return Decision::Defer;
        }

        constexpr void Commit(Decision decision, uint64_t uploadBytes)
        {
            if (decision == Decision::Defer) return;
            bytes += uploadBytes;
            usedProgress |= decision == Decision::Progress;
        }
    };
}
