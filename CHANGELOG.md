# PC Performance Edition changes

- Added automatic CPU selection for Windows.
- Optimised CPU draw preparation, Vulkan state reuse, frame pacing and texture memory management.
- Added Windows build targets for AVX2, AMD Zen 4 and older x86-64-v2 CPUs, with startup compatibility checks.
- Kept the upstream disc and DLC importer and added support for Unicode and long Windows paths.
- Enabled local shader preparation and ZIP compression for debug captures. Excluded online services and optional vendor SDK packages.

[Original project changelog](docs/upstream/CHANGELOG.md)
