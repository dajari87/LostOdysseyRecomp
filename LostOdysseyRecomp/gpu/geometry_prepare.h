#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#if defined(__AVX2__)
#include <immintrin.h>
#endif
#if defined(__SSE2__)
#include <emmintrin.h>
#endif
#if defined(__SSSE3__)
#include <tmmintrin.h>
#endif
#if defined(__ARM_NEON) || defined(__aarch64__)
#include <arm_neon.h>
#endif

namespace gpu::geometry_prepare
{
    // Shared QuadList expansion used by the guest draw and its motion replay.
    // Direct raw-pointer resize avoids per-quad std::vector::insert capacity checks.
    inline void ExpandQuadList(std::vector<uint32_t>& indices, std::vector<uint32_t>& primitiveScratch,
        bool& useIndices, uint32_t indexCount)
    {
        auto& out = primitiveScratch;
        const uint32_t quads = (useIndices ? uint32_t(indices.size()) : indexCount) / 4;
        out.resize(size_t(quads) * 6);
        uint32_t* dst = out.data();
        if (useIndices)
        {
            const uint32_t* src = indices.data();
            for (uint32_t q = 0; q < quads; ++q, src += 4, dst += 6)
            {
                const uint32_t v0 = src[0];
                const uint32_t v1 = src[1];
                const uint32_t v2 = src[2];
                const uint32_t v3 = src[3];
                dst[0] = v0; dst[1] = v1; dst[2] = v2;
                dst[3] = v0; dst[4] = v2; dst[5] = v3;
            }
        }
        else
        {
            for (uint32_t q = 0; q < quads; ++q, dst += 6)
            {
                const uint32_t base = q * 4;
                dst[0] = base;     dst[1] = base + 1; dst[2] = base + 2;
                dst[3] = base;     dst[4] = base + 2; dst[5] = base + 3;
            }
        }
        indices.swap(out);
        useIndices = true;
    }

    template<unsigned Endian>
#if defined(__clang__) && defined(LO_PC_FALLBACK)
    // The scalar loop has different control flow from the profiled AVX2 loop.
    __attribute__((no_profile_instrument_function))
#endif
    inline void CopyDwordsSwappedImpl(uint8_t* dst, const uint8_t* src, size_t dwords)
    {
#if defined(__AVX2__)
        const __m256i order256 = Endian == 1
            ? _mm256_setr_epi8(
                1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14,
                1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14)
            : Endian == 2
            ? _mm256_setr_epi8(
                3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12,
                3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12)
            : _mm256_setr_epi8(
                2, 3, 0, 1, 6, 7, 4, 5, 10, 11, 8, 9, 14, 15, 12, 13,
                2, 3, 0, 1, 6, 7, 4, 5, 10, 11, 8, 9, 14, 15, 12, 13);
        // 2x unrolled 64-byte full cacheline bursts for write-combined arena uploads (Zen 4 / AVX2).
        while (dwords >= 16)
        {
            const __m256i v0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src));
            const __m256i v1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src + 32));
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst), _mm256_shuffle_epi8(v0, order256));
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst + 32), _mm256_shuffle_epi8(v1, order256));
            src += 64;
            dst += 64;
            dwords -= 16;
        }
        while (dwords >= 8)
        {
            const __m256i value = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src));
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst), _mm256_shuffle_epi8(value, order256));
            src += 32;
            dst += 32;
            dwords -= 8;
        }
#endif
#if defined(__SSSE3__)
        // Unaligned loads/stores support guest buffers and upload offsets
        // without introducing destination reads on write-combined heaps.
        const __m128i order = Endian == 1
            ? _mm_setr_epi8(1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14)
            : Endian == 2
            ? _mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12)
            : _mm_setr_epi8(2, 3, 0, 1, 6, 7, 4, 5, 10, 11, 8, 9, 14, 15, 12, 13);
        while (dwords >= 4)
        {
            const __m128i value = _mm_loadu_si128(reinterpret_cast<const __m128i*>(src));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(dst), _mm_shuffle_epi8(value, order));
            src += 16;
            dst += 16;
            dwords -= 4;
        }
#elif defined(__ARM_NEON) || defined(__aarch64__)
        // AArch64 NEON fast path for write-combined vertex arena uploads.
        while (dwords >= 4)
        {
            uint8x16_t value = vld1q_u8(src);
            if constexpr (Endian == 1)
                value = vrev16q_u8(value);
            else if constexpr (Endian == 2)
                value = vrev32q_u8(value);
            else
                value = vreinterpretq_u8_u16(vrev32q_u16(vreinterpretq_u16_u8(value)));
            vst1q_u8(dst, value);
            src += 16;
            dst += 16;
            dwords -= 4;
        }
#endif
        while (dwords--)
        {
            uint32_t value;
            std::memcpy(&value, src, 4);
            if constexpr (Endian == 1) value = ((value & 0xFF00FF00u) >> 8) | ((value & 0x00FF00FFu) << 8);
            if constexpr (Endian == 2) value = (value >> 24) | ((value >> 8) & 0xFF00u) | ((value << 8) & 0xFF0000u) | (value << 24);
            if constexpr (Endian == 3) value = (value >> 16) | (value << 16);
            std::memcpy(dst, &value, 4);
            src += 4;
            dst += 4;
        }
    }

    // Source and destination must not overlap. Upload heaps are write-combined:
    // swap on the way in, never read the destination, and never touch tail bytes.
    inline void CopyDwordsSwapped(void* dst, const void* src, size_t dwords, uint32_t endian)
    {
        if (!dwords) return;
        switch (endian & 3)
        {
        case 0: std::memcpy(dst, src, dwords * 4); return;
        case 1: return CopyDwordsSwappedImpl<1>(static_cast<uint8_t*>(dst), static_cast<const uint8_t*>(src), dwords);
        case 2: return CopyDwordsSwappedImpl<2>(static_cast<uint8_t*>(dst), static_cast<const uint8_t*>(src), dwords);
        case 3: return CopyDwordsSwappedImpl<3>(static_cast<uint8_t*>(dst), static_cast<const uint8_t*>(src), dwords);
        }
    }

    template<bool Wide, unsigned Endian>
#if defined(__clang__) && defined(LO_PC_FALLBACK)
    // The scalar loop has different control flow from the profiled AVX2 loop.
    __attribute__((no_profile_instrument_function))
#endif
    inline void Convert(const uint8_t* src, uint32_t* dst, uint32_t count)
    {
        if (!count) return;
        if constexpr (Wide)
        {
            CopyDwordsSwapped(dst, src, count, Endian);
            return;
        }
        else if constexpr (Endian == 2 || Endian == 3)
        {
            // Bit-exact match with zero-extended 16-bit load followed by 32-bit swap & 0xFFFF mask.
            std::memset(dst, 0, size_t(count) * sizeof(uint32_t));
            return;
        }
        else
        {
            uint32_t i = 0;
#if defined(__AVX2__)
            const __m128i swap16 = _mm_setr_epi8(1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14);
            for (; i + 16 <= count; i += 16)
            {
                __m128i lo = _mm_loadu_si128(reinterpret_cast<const __m128i*>(src + size_t(i) * 2));
                __m128i hi = _mm_loadu_si128(reinterpret_cast<const __m128i*>(src + size_t(i) * 2 + 16));
                if constexpr (Endian == 1)
                {
                    lo = _mm_shuffle_epi8(lo, swap16);
                    hi = _mm_shuffle_epi8(hi, swap16);
                }
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst + i), _mm256_cvtepu16_epi32(lo));
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst + i + 8), _mm256_cvtepu16_epi32(hi));
            }
            for (; i + 8 <= count; i += 8)
            {
                __m128i v = _mm_loadu_si128(reinterpret_cast<const __m128i*>(src + size_t(i) * 2));
                if constexpr (Endian == 1)
                    v = _mm_shuffle_epi8(v, swap16);
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst + i), _mm256_cvtepu16_epi32(v));
            }
#elif defined(__SSSE3__)
            const __m128i zero = _mm_setzero_si128();
            const __m128i swap16 = _mm_setr_epi8(1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14);
            for (; i + 8 <= count; i += 8)
            {
                __m128i v = _mm_loadu_si128(reinterpret_cast<const __m128i*>(src + size_t(i) * 2));
                if constexpr (Endian == 1)
                    v = _mm_shuffle_epi8(v, swap16);
                _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + i), _mm_unpacklo_epi16(v, zero));
                _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + i + 4), _mm_unpackhi_epi16(v, zero));
            }
#endif
            for (; i < count; ++i)
            {
                uint16_t narrow;
                std::memcpy(&narrow, src + size_t(i) * 2, 2);
                uint32_t v = narrow;
                if constexpr (Endian == 1)
                    v = ((v & 0xFF00u) >> 8) | ((v & 0x00FFu) << 8);
                dst[i] = v;
            }
        }
    }

    inline void ConvertIndices(const uint8_t* src, uint32_t* dst, uint32_t count, bool wide, uint32_t endian)
    {
        // Dispatch once, allowing each loop to vectorize without per-index branches.
        switch ((wide ? 4 : 0) | (endian & 3))
        {
        case 0: return Convert<false, 0>(src, dst, count);
        case 1: return Convert<false, 1>(src, dst, count);
        case 2: return Convert<false, 2>(src, dst, count);
        case 3: return Convert<false, 3>(src, dst, count);
        case 4: return Convert<true, 0>(src, dst, count);
        case 5: return Convert<true, 1>(src, dst, count);
        case 6: return Convert<true, 2>(src, dst, count);
        case 7: return Convert<true, 3>(src, dst, count);
        }
    }
}
