// Baseline x64 initializer, before dynamic C++ initialization.
#if defined(_WIN32) && defined(_M_X64) && (defined(LO_REQUIRE_X86_64_V3) || defined(LO_PC_FALLBACK))
#include <Windows.h>
#include <os/cpu_features.h>
namespace {
int __cdecl CheckCpuBeforeInit() {
    const auto cpu=os::cpu::Detect();
    const wchar_t* error=nullptr;
    if(!os::cpu::SupportsV2(cpu))
        error=L"This CPU does not meet the x86-64-v2 minimum (including SSE4.2 and POPCNT).";
#if defined(LO_REQUIRE_X86_64_V3)
    else if(!os::cpu::SupportsV3(cpu))
        error=L"The Performance build requires x86-64-v3 and Windows AVX support. "
               L"Use the Compatibility (No AVX) download instead.";
#endif
#if defined(LO_PC_ZEN4)
    else if(!os::cpu::SupportsZen4(cpu))
        error=L"This edition requires an AMD CPU with Zen 4 AVX-512 features and Windows support. "
               L"Use the Performance (AVX2) download instead.";
#endif
    if(error) {
        MessageBoxW(nullptr,error,L"Lost Odyssey Recomp | CPU compatibility",MB_OK|MB_ICONERROR);
        ExitProcess(1);
    }
    return 0;
}
}
extern "C" {
#pragma section(".CRT$XIU", long, read)
__declspec(allocate(".CRT$XIU")) extern int (__cdecl * const g_loCheckCpuInit)() = CheckCpuBeforeInit;
}
#pragma comment(linker, "/include:g_loCheckCpuInit")
#endif
