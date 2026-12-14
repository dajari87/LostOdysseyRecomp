# Building the Windows PC Performance Edition

Use an x64 Visual Studio 2022 development shell with the Windows SDK, clang-cl, CMake 3.28+, Ninja and Python 3.11+. A fresh checkout needs the pinned submodules, developer downloads and your own extracted base game as described under Game data in [the original build guide](docs/BUILDING.md).

## Graphics SDKs

The [Windows graphics profile](cmake/LoPcGraphics.cmake) enables DLSS, FSR, XeSS and frame generation for all three CPU targets. Runtime availability depends on the graphics API, GPU and driver. XeSS requires Direct3D 12.

Prepare the SDKs and generated shaders before configuring CMake. The [upstream Windows release workflow](docs/upstream/workflows/release.yml) lists the preparation commands and pinned dependencies.

| Input | Directory under out/ |
| --- | --- |
| NVIDIA DLSS 310.9.1 | deps/nvidia-dlss |
| NVIDIA Streamline 2.14.1 | deps/streamline |
| Intel XeSS 3.0.2 | deps/xess |
| AMD FidelityFX 1.1.4 | deps/fidelityfx-sdk |
| FSR shader headers | fsr-shaders-vk, fsr-shaders-dx12, fsr-adapter-dx12 |

For a build without vendor SDKs, omit the -C option and its filename and use a fresh build directory.

## Performance

Run these commands from the root of a fresh checkout. Apply the combined Plume patch once, in place of the upstream Windows patches.

```powershell
git submodule update --init --recursive
git -C thirdparty/plume apply --check ../../pc-performance-plume.patch
git -C thirdparty/plume apply ../../pc-performance-plume.patch
.\tools\build_tools.bat
python -B tools/ppc_codegen.py generate
cmake -C cmake/LoPcGraphics.cmake -S . -B out/pc-performance -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl -DLO_TURBO_PC=ON -DLO_RENDERER_PGO_MODE=off
cmake --build out/pc-performance --target LostOdysseyRecomp
```

## Alternative CPU targets

For automatic selection, build both additional targets after completing the Performance build.

### Compatibility

```powershell
cmake -C cmake/LoPcGraphics.cmake -S . -B out/pc-compat -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl -DLO_PC_FALLBACK=ON -DLO_VERSION_SUFFIX=compat -DLO_RENDERER_PGO_MODE=off
cmake --build out/pc-compat --target LostOdysseyRecomp
```

### AMD Zen 4

```powershell
cmake -C cmake/LoPcGraphics.cmake -S . -B out/pc-zen4 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl -DLO_TURBO_PC=ON -DLO_PC_ZEN4=ON -DLO_VERSION_SUFFIX=zen4 -DLO_PGO_MODE=off -DLO_RENDERER_PGO_MODE=off
cmake --build out/pc-zen4 --target LostOdysseyRecomp
```

## Windows package

Run **tools\pc\build-launcher.cmd** from the repository root in the same x64 development shell. Keep the launcher at baseline x64 so it can check CPU support before starting a player.

For the graphics profile, include the vendor runtimes and their license notices. Follow the upstream Windows runtime staging list, including NvLowLatencyVk.dll from the Streamline SDK.

Place the following files together with the shared runtime DLLs, licenses and notices. Rename the three player executables as shown.

| Build | Package filename |
| --- | --- |
| out/launcher | LostOdysseyRecomp.exe |
| Performance | LostOdyssey-AVX2.exe |
| AMD Zen 4 | LostOdyssey-Zen4.exe |
| Compatibility | LostOdyssey-Compatibility.exe |
