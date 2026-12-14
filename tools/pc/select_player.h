#pragma once
#include <os/cpu_features.h>

namespace os::cpu {
constexpr const wchar_t* SelectPlayer(Features cpu) noexcept {
    if (SupportsZen4(cpu)) return L"LostOdyssey-Zen4.exe";
    if (SupportsV3(cpu)) return L"LostOdyssey-AVX2.exe";
    if (SupportsV2(cpu)) return L"LostOdyssey-Compatibility.exe";
    return nullptr;
}
}
