# Windows compatibility

Run **LostOdysseyRecomp.exe**. The launcher checks CPU features and Windows support in order of preference, starting with Zen 4, then Performance and finally Compatibility. Keep all four executables together.

| Build | CPU requirements |
| --- | --- |
| **Performance** | Recommended for most modern PCs. Requires full x86-64-v3 support, including AVX2, BMI1, BMI2 and FMA, with AVX enabled in Windows. |
| **Zen 4** | Selected for AMD CPUs with the Zen 4 instruction set and AVX-512 support enabled in Windows. If AVX-512 is unavailable, use Performance on x86-64-v3 CPUs. |
| **Compatibility** | Fallback for older x86-64-v2 CPUs with SSE4.2 and POPCNT. No AVX required. |

## System requirements

All three builds target Windows 10 and Windows 11 (64-bit) and require a modern Vulkan or Direct3D 12 GPU with a current driver. Choose a writable local folder with space for extracted game files, temporary imports and the shader cache. NTFS allows duplicate disc archives to share storage.

## Graphics options

| Graphics API | Upscaling | Frame generation |
| --- | --- | --- |
| Vulkan | NVIDIA DLSS, AMD FSR | NVIDIA DLSS |
| Direct3D 12 | NVIDIA DLSS, AMD FSR, Intel XeSS | NVIDIA DLSS, AMD FSR, Intel XeSS |

Available options depend on your GPU and driver. CPU selection is independent of graphics settings.

## Direct3D 12 crash diagnostics

To collect extra diagnostics after a GPU device loss, set the environment variable `LO_D3D12_DRED=1` before launching the game. Remove it and restart after troubleshooting. The debug log setting is independent.

[Disc and DLC import instructions](README.md#import-your-game)
