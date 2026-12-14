#pragma once
#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#if defined(__AVX2__)
#include <immintrin.h>
#endif

namespace gpu {
// Match ReadRegister's zero-value MMIO fallback. Callers run on the command
// processor thread and keep the same register order; this is not a cache.
template<class MmioValue>
inline void CopyRegisterSnapshot(std::span<const uint32_t> registers,
    uint32_t first, std::span<uint32_t> output, const MmioValue* mmio)
{
    const size_t count = first < registers.size()
        ? std::min(output.size(), registers.size() - first) : 0;
    const auto* source = count ? registers.data() + first : nullptr;
    for (size_t i = 0; i < count; ++i)
        output[i] = source[i] ? source[i] : uint32_t(mmio[i]);
    std::fill(output.begin() + count, output.end(), 0);
}

constexpr uint32_t SwapGuestWord(uint32_t word)
{
    return (word >> 24) | ((word >> 8) & 0xFF00u) | ((word << 8) & 0xFF0000u) | (word << 24);
}

// Renderer copy of one ALU constant bank with ReadRegister's zero-value MMIO
// fallback. Command writes mark 16-word blocks dirty; between them only the
// zero-register words can change, through direct guest MMIO stores.
struct ConstantBankSnapshot
{
    static constexpr size_t kWords = 1024, kBlockWords = 16;
    uint32_t values[kWords]{};
    uint32_t mmio[kWords]{}; // guest-endian MMIO image at the last check
    uint64_t zero[kWords / 64]{};
    uint64_t zeroBlocks = 0;
    bool valid = false;
    // Zero-register fallback work since the caller last reset them (diagnostics).
    uint64_t mmioBlockChecks = 0, mmioBlockDiffs = 0, mmioWordChanges = 0;
};

// Re-reads the dirty blocks (all of them for a new snapshot), then, with
// checkMmio, the zero-register words whose MMIO word changed. Returns the
// blocks re-read or changed. `registers` and guest-endian `mmio` cover the bank.
inline uint64_t UpdateConstantBankSnapshot(ConstantBankSnapshot& s, const uint32_t* registers,
    const uint32_t* mmio, uint64_t dirty, bool checkMmio = true)
{
    constexpr size_t kBlock = ConstantBankSnapshot::kBlockWords;
    if (!s.valid) { dirty = ~0ull; s.valid = true; }
    uint64_t changed = dirty;
#if defined(__AVX2__)
    const __m256i zeroVec = _mm256_setzero_si256();
    const __m256i bswap32 = _mm256_setr_epi8(
        3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12,
        3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12);
    for (; dirty; dirty &= dirty - 1) {
        const size_t block = size_t(std::countr_zero(dirty)), first = block * kBlock;
        const __m256i r0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(registers + first));
        const __m256i r1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(registers + first + 8));
        const __m256i m0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(mmio + first));
        const __m256i m1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(mmio + first + 8));
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(s.mmio + first), m0);
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(s.mmio + first + 8), m1);
        const __m256i z0 = _mm256_cmpeq_epi32(r0, zeroVec);
        const __m256i z1 = _mm256_cmpeq_epi32(r1, zeroVec);
        const uint64_t zero = uint64_t(uint32_t(_mm256_movemask_ps(_mm256_castsi256_ps(z0)))) |
            (uint64_t(uint32_t(_mm256_movemask_ps(_mm256_castsi256_ps(z1)))) << 8);
        if (zero == 0) {
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(s.values + first), r0);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(s.values + first + 8), r1);
        } else {
            const __m256i v0 = _mm256_blendv_epi8(r0, _mm256_shuffle_epi8(m0, bswap32), z0);
            const __m256i v1 = _mm256_blendv_epi8(r1, _mm256_shuffle_epi8(m1, bswap32), z1);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(s.values + first), v0);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(s.values + first + 8), v1);
        }
        uint64_t& bits = s.zero[first / 64];
        bits = (bits & ~(uint64_t(0xFFFF) << (first % 64))) | (zero << (first % 64));
        s.zeroBlocks = zero ? s.zeroBlocks | (1ull << block) : s.zeroBlocks & ~(1ull << block);
    }
#else
    for (; dirty; dirty &= dirty - 1) {
        const size_t block = size_t(std::countr_zero(dirty)), first = block * kBlock;
        uint64_t zero = 0;
        for (size_t i = 0; i < kBlock; ++i) {
            const uint32_t value = registers[first + i], word = mmio[first + i];
            s.values[first + i] = value ? value : SwapGuestWord(word);
            s.mmio[first + i] = word;
            zero |= uint64_t(value == 0) << i;
        }
        uint64_t& bits = s.zero[first / 64];
        bits = (bits & ~(uint64_t(0xFFFF) << (first % 64))) | (zero << (first % 64));
        s.zeroBlocks = zero ? s.zeroBlocks | (1ull << block) : s.zeroBlocks & ~(1ull << block);
    }
#endif
    if (!checkMmio) return changed;
    s.mmioBlockChecks += uint64_t(std::popcount(s.zeroBlocks & ~changed));
    for (uint64_t blocks = s.zeroBlocks & ~changed; blocks; blocks &= blocks - 1) {
        const size_t block = size_t(std::countr_zero(blocks)), first = block * kBlock;
#if defined(__AVX2__)
        const __m256i d0 = _mm256_xor_si256(
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(s.mmio + first)),
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(mmio + first)));
        const __m256i d1 = _mm256_xor_si256(
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(s.mmio + first + 8)),
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(mmio + first + 8)));
        const __m256i dAll = _mm256_or_si256(d0, d1);
        if (_mm256_testz_si256(dAll, dAll)) continue;
#else
        uint32_t diff = 0;
        for (size_t i = first; i < first + kBlock; ++i) diff |= s.mmio[i] ^ mmio[i];
        if (!diff) continue;
#endif
        ++s.mmioBlockDiffs;
        for (size_t i = first; i < first + kBlock; ++i) {
            if (s.mmio[i] == mmio[i]) continue;
            s.mmio[i] = mmio[i];
            const uint32_t value = SwapGuestWord(mmio[i]);
            if (((s.zero[i / 64] >> (i % 64)) & 1) && s.values[i] != value) {
                s.values[i] = value;
                changed |= 1ull << block;
                ++s.mmioWordChanges;
            }
        }
    }
    return changed;
}

inline bool CanReuseUploadedConstants(uint64_t uploadedOffset, uint64_t uploadedVersion,
    uint64_t snapshotVersion)
{
    return snapshotVersion != 0 && uploadedOffset != UINT64_MAX && uploadedVersion == snapshotVersion;
}
}
