#pragma once
#include <cstdint>
#if defined(_WIN32) && defined(_M_X64)
#include <intrin.h>
#endif

namespace os::cpu {
struct Features {
    uint32_t leaf1, leaf7, extended;
    uint64_t xcr0;
    uint32_t leaf7c{}, leaf71a{};
    bool amd{};
};
constexpr uint32_t v2Mask = (1u<<0)|(1u<<9)|(1u<<13)|(1u<<19)|(1u<<20)|(1u<<23);
constexpr uint32_t avxMask = (1u<<27)|(1u<<28);
constexpr uint32_t v3Extra = (1u<<12)|(1u<<22)|(1u<<29)|avxMask;
constexpr uint32_t bmiAndAvx2 = (1u<<3)|(1u<<5)|(1u<<8);
constexpr bool SupportsV2(Features f) noexcept {
    // SSE3, SSSE3, CX16, SSE4.1/4.2, POPCNT, LAHF/SAHF.
    return (f.leaf1 & v2Mask) == v2Mask && (f.extended & 1u);
}
constexpr bool SupportsV3(Features f) noexcept {
    return SupportsV2(f) && (f.leaf1 & v3Extra) == v3Extra &&
        (f.leaf7 & bmiAndAvx2) == bmiAndAvx2 && (f.extended & (1u<<5)) &&
        (f.xcr0 & 6u) == 6u;
}
#if defined(_WIN32) && defined(_M_X64)
// Zen 4 AVX-512 subsets, GFNI, VAES and VPCLMULQDQ. Require Windows
// to save the mask registers, high ZMM halves and extra vector registers.
constexpr uint32_t zenB=(1u<<16)|(1u<<17)|(1u<<21)|(1u<<28)|(1u<<30)|(1u<<31);
constexpr uint32_t zenC=(1u<<1)|(1u<<6)|(1u<<8)|(1u<<9)|(1u<<10)|(1u<<11)|(1u<<12)|(1u<<14);
constexpr bool SupportsZen4(Features f) noexcept {
    return f.amd && SupportsV3(f) && (f.xcr0 & 0xe6u)==0xe6u &&
        (f.leaf7 & zenB)==zenB && (f.leaf7c & zenC)==zenC &&
        (f.leaf71a & (1u<<5)); // AVX512BF16
}
inline Features Detect() noexcept {
    int r[4]{};
    Features f{};
    __cpuid(r,0);
    const int maxLeaf=r[0];
    f.amd=r[1]==0x68747541 && r[3]==0x69746e65 && r[2]==0x444d4163;
    if(maxLeaf < 1) return f;
    __cpuid(r,1);
    f.leaf1=static_cast<uint32_t>(r[2]);
    if(maxLeaf >= 7) {
        __cpuidex(r,7,0);
        f.leaf7=static_cast<uint32_t>(r[1]);
        f.leaf7c=static_cast<uint32_t>(r[2]);
        if(r[0]>=1) {
            __cpuidex(r,7,1);
            f.leaf71a=static_cast<uint32_t>(r[0]);
        }
    }
    __cpuid(r,static_cast<int>(0x80000000u));
    if(static_cast<uint32_t>(r[0]) >= 0x80000001u) {
        __cpuid(r,static_cast<int>(0x80000001u));
        f.extended=static_cast<uint32_t>(r[2]);
    }
#if !defined(LO_PC_FALLBACK)
    // Never execute XGETBV on systems without OSXSAVE.
    if((f.leaf1 & avxMask) == avxMask) f.xcr0=_xgetbv(0);
#endif
    return f;
}
#endif
}
