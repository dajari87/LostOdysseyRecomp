# PC Performance Edition changes

- Vulkan now creates shader modules in parallel on warm starts and defers rarely used modules until needed.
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
