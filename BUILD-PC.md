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

Run these commands from the root of a fresh checkout. Apply the base Plume patch once, in place of the upstream Windows patches. The second patch adds the Direct3D 12 optimisations. Omit both commands referencing pc-d3d12.patch to build the standard Direct3D 12 backend.

```powershell
git submodule update --init --recursive
git -C thirdparty/plume apply --check ../../pc-performance-plume.patch
git -C thirdparty/plume apply ../../pc-performance-plume.patch
git -C thirdparty/plume apply --check ../../pc-d3d12.patch
git -C thirdparty/plume apply ../../pc-d3d12.patch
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

## Optional renderer PGO

Source builds default to PGO off. To train with Windows clang-cl, first complete the Performance build above. Use the same source revision and compiler for training and all three optimised builds. Close the game normally after each run to flush the counters.

From the repository root in PowerShell, run the following commands. Play the same route on each graphics API, including a busy scene such as a crowded town. The script restores the previous environment settings after both runs.

```powershell
cmake -S . -B out/pc-performance -DLO_RENDERER_PGO_MODE=generate
cmake --build out/pc-performance --target LostOdysseyRecomp
$player = Resolve-Path out/pc-performance/LostOdysseyRecomp/LostOdysseyRecomp.exe
$profiles = New-Item -ItemType Directory -Path "out/training-$(Get-Date -Format yyyyMMdd-HHmmss)"
$oldApi = $env:LO_GRAPHICS_API
$oldProfile = $env:LLVM_PROFILE_FILE
try {
    foreach ($api in 'vulkan','d3d12') {
        $env:LO_GRAPHICS_API = $api
        $env:LLVM_PROFILE_FILE = Join-Path $profiles.FullName "$api.profraw"
        $run = Start-Process -FilePath $player.Path -Wait -PassThru
        if ($run.ExitCode -ne 0 -or !(Test-Path $env:LLVM_PROFILE_FILE)) { throw "Training failed for $api" }
    }
} finally {
    $env:LO_GRAPHICS_API = $oldApi
    $env:LLVM_PROFILE_FILE = $oldProfile
}
$profile = Join-Path $profiles.FullName renderer.profdata
llvm-profdata merge "$profiles/vulkan.profraw" "$profiles/d3d12.profraw" -o $profile
if ($LASTEXITCODE) { throw 'Profile merge failed' }
```

After configuring all three CPU targets above, apply the same merged profile to each renderer. These commands preserve the CPU flags of each existing build directory. Only the renderer uses the profile.

```powershell
foreach ($build in 'out/pc-performance','out/pc-zen4','out/pc-compat') {
    if (!(Test-Path "$build/CMakeCache.txt")) { throw "Configure $build first" }
    cmake -S . -B $build -DLO_RENDERER_PGO_MODE=use "-DLO_RENDERER_PGO_FILE=$profile"
    if ($LASTEXITCODE) { throw "Configuration failed for $build" }
    cmake --build $build --target LostOdysseyRecomp
    if ($LASTEXITCODE) { throw "Build failed for $build" }
}
```

Keep the training executables and profile files out of the release ZIP.

## Windows package

Include one copy of `shaders/pipelines_corpus.bin` beside the launcher under `shaders/`. The build stages this file in each player output folder. It contains device-independent pipeline recipes. Graphics drivers still compile their own pipelines locally.

Run **tools\pc\build-launcher.cmd** from the repository root in the same x64 development shell. Keep the launcher at baseline x64 so it can check CPU support before starting a player.

For the graphics profile, include the vendor runtimes and their license notices. Follow the upstream Windows runtime staging list, including NvLowLatencyVk.dll from the Streamline SDK.

Place the following files together with the shared runtime DLLs, licenses and notices. Rename the three player executables as shown.

| Build | Package filename |
| --- | --- |
| out/launcher | LostOdysseyRecomp.exe |
| Performance | LostOdyssey-AVX2.exe |
| AMD Zen 4 | LostOdyssey-Zen4.exe |
| Compatibility | LostOdyssey-Compatibility.exe |
