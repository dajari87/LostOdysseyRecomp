![Lost Odyssey Recomp — PC Performance Edition](assets/pc-performance/social.jpg)

# Lost Odyssey Recomp — PC Performance Edition

An unofficial Windows x64 fork of **[freefrank’s Lost Odyssey Recomp](https://github.com/freefrank/LostOdysseyRecomp)**, focused on **higher PC performance** and **less online integration**. It runs the Xbox 360 game natively on Windows using files imported from your own copy.

## Project aims

- **Higher PC performance.** Tuned CPU and renderer hot paths, profile-guided Windows builds, lower Vulkan and Direct3D 12 overhead, faster shader startup, and instant exit to desktop.
- **Less online integration.** No auto-updater, no telemetry, no Discord Rich Presence, and no log uploaders. Works completely offline, or optionally offers a one-time download of [freefrank’s upstream shader packs](https://github.com/freefrank/LostOdysseyRecomp/releases/tag/shader-packs) on first launch so you don’t have to compile shaders locally. [Privacy details](PRIVACY.md)
- **Automatic CPU optimization.** One launcher (**LostOdysseyRecomp.exe**) detects your CPU at startup and runs the best build for your hardware: AMD Zen 4 (AVX-512), AVX2 (`x86-64-v3`), or Compatibility (`x86-64-v2`).
- **Modern graphics & upstream features.** Keeps NVIDIA DLSS, AMD FSR, and Intel XeSS upscaling and frame generation on supported GPUs, high frame-rate modes (30, 60, 90, and 120 FPS), the multi-disc/DLC importer, and mod support.

## Quick start

Extract the full Windows package into one writable folder and run **LostOdysseyRecomp.exe**. Keep all four executables together so automatic CPU selection works.

[System & graphics compatibility](COMPATIBILITY.md) · [Privacy & offline controls](PRIVACY.md) · [Build from source](BUILD-PC.md)

## Import your game

Run **LostOdysseyRecomp.exe** in a fresh folder to open the disc importer.

1. Choose **Files** for an ISO, an extracted disc’s `default.xex`, or a Games on Demand header. Choose **Folder** to scan for multiple discs and DLC.
2. Check the detected edition and disc numbers. Disc 1 is required to start; keep all four discs available for the complete game.
3. Choose a destination and confirm. The importer remembers a custom location in `game-path.txt`.
4. To add another disc or DLC later, use **Settings → System → Import discs & DLC**. Keep your originals and back up existing saves before switching builds.

## Project origins

**freefrank and the LostOdysseyRecomp community** created the native port, game integration, disc importer, and core renderer.

[Credits and acknowledgements](CREDITS.md) · [Changes](CHANGELOG.md) · [GPLv3 License](LICENSE)

Lost Odyssey was developed by Mistwalker and feelplus and published by Microsoft. This independent project has no affiliation with or endorsement from the rights holders. Game files, DLC, generated guest source, keys, saves, and shader caches are excluded from this repository — please keep them out of issues and pull requests.
