# PC Performance Edition changes

## v1.2.0-pc-perf.2

- Added optional **Strategic Hard Mode** and adaptive **Dynamic Hard** under **Settings → Gameplay → Difficulty** (`Normal` / `Hard` / `Dynamic Hard`, defaults to `Normal` — original Xbox 360 balance). Includes progressive Disc 1–4 enemy scaling, targeted boss tuning, Lv 85+ superboss exemptions, party-only anti-cheese rules, and the *Persistence* mid-battle equipment-swap fix. See [HARD_MODE.md](HARD_MODE.md).
- Updated `menu_flow_test.cpp` for the new Gameplay → Difficulty row (`GameRowCount == 11`).

## v1.2.0-pc-perf.1

- Vulkan now exits to desktop immediately after draining GPU work and flushing pipeline recipes and driver caches (set `LO_VK_FULL_EXIT_DESTROY=1` to force full ICD object teardown).
- Deferred rarely used Vulkan shader modules during first-launch shader preparation, matching warm starts.
- Added optional one-time upstream shader pack downloads from freefrank’s GitHub release on Windows (disable with `LO_SHADER_PACK_DOWNLOAD=0` or `-DLO_ENABLE_UPSTREAM_SHADER_PACKS=OFF`).
- Vulkan creates shader modules in parallel on warm starts and defers rarely used modules until needed.
- Pipeline workers finish before the final driver cache save.
- Direct3D 12 reuses descriptor allocations and shader hashes, skips redundant bindings and requests crash diagnostics only when enabled explicitly.
- Windows command-line tools now forward progress and errors to the terminal or redirected files.
- Included offline pipeline recipes and limited background driver cache saves to once every 30 seconds during play.
- Added automatic CPU selection for Windows.
- Optimised CPU draw preparation, Vulkan state reuse, frame pacing and texture memory management.
- Added Windows build targets for AVX2, AMD Zen 4 and older x86-64-v2 CPUs, with startup compatibility checks.
- Kept the upstream disc and DLC importer and added support for Unicode and long Windows paths.
- Enabled local shader preparation and ZIP compression for debug captures. Added support for DLSS, FSR and XeSS on compatible hardware.

[Original project changelog](docs/upstream/CHANGELOG.md)
