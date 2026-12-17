![Lost Odyssey Recomp â€” PC Performance Edition](assets/pc-performance/social.jpg)

# Lost Odyssey Recomp â€” PC Performance Edition

An unofficial Windows x64 fork of **freefrankâ€™s Lost Odyssey Recomp**, tuned for modern CPUs and Vulkan graphics. It runs the Xbox 360 game on PC using data you import from your own copy.

## What changes on PC

- **CPU work per frame.** The renderer reuses draw data and avoids repeating graphics state changes. The primary Windows build targets x86-64-v3.
- **Vulkan rendering.** The fork batches compatible resource transitions, reuses descriptor allocations and skips redundant binds. Its texture budget limits the memory used by replacement textures.
- **Graphics options.** Choose DLSS, FSR or XeSS on supported hardware. [Compare Vulkan and Direct3D 12 support](COMPATIBILITY.md#graphics-options).
- **Frame pacing.** The game retains 30, 60, 90 and 120 FPS options. Those are selectable targets. Performance depends on the scene, hardware and drivers.
- **Offline play.** Prepare shaders locally or accept an optional download from the [upstream shader packs](https://github.com/freefrank/LostOdysseyRecomp/releases/tag/shader-packs) on GitHub. When a pack is missing, the player checks `index.json` before asking whether to download it. Set `LO_SHADER_PACK_DOWNLOAD=0` before launch to skip both requests. There is no auto-updater, telemetry, Discord integration or log upload. [Privacy details](PRIVACY.md)

## Automatic CPU selection

Extract the full Windows package into one folder and run **LostOdysseyRecomp.exe**. The launcher checks your processor and Windows support at startup. It selects Zen 4 AVX-512 on compatible AMD systems, AVX2 on other x86-64-v3 PCs, and the compatibility build on older x86-64-v2 systems.

[Check CPU and graphics requirements](COMPATIBILITY.md) Â· [Build from source](BUILD-PC.md)

## Import your game

Run **LostOdysseyRecomp.exe** in a fresh folder to open the disc importer.

1. Choose **Files** for an ISO, an extracted discâ€™s default.xex or a Games on Demand header. Choose **Folder** to scan for multiple discs and DLC.
2. Check the detected edition and disc numbers. Disc 1 is required to start. Keep all four discs available for the complete game.
3. Choose a destination and confirm. The importer remembers a custom location in game-path.txt.
4. To add another disc or DLC later, use **Settings â†’ System â†’ Import discs & DLC**. Keep your originals and back up existing saves before switching builds.

## Project origins

**freefrank and the LostOdysseyRecomp community** created the native port, game integration, importer and much of the renderer.

[Credits and acknowledgements](CREDITS.md) Â· [Changes](CHANGELOG.md) Â· [GPLv3](LICENSE)

Lost Odyssey was developed by Mistwalker and feelplus and published by Microsoft. This independent project has no affiliation with or endorsement from the rights holders. Game files, DLC, generated guest source, keys, saves and shader caches are excluded from the source repository. Please keep them out of issues and pull requests.
