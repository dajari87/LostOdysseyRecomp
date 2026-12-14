#pragma once
#include <cstdint>

namespace updater::limits {
inline constexpr uint64_t Download = 2ull * 1024 * 1024 * 1024;
inline constexpr uint64_t Manifest = 4ull * 1024 * 1024;
inline constexpr uint64_t Entry = 512ull * 1024 * 1024;
inline constexpr uint64_t Expanded = 2ull * 1024 * 1024 * 1024;

inline bool CanDownload(uint64_t total, uint64_t bytes, uint64_t expected) {
    if (expected > Download) return false;
    const uint64_t limit = expected ? expected : Download;
    return total <= limit && bytes <= limit - total;
}
inline bool DownloadComplete(uint64_t total, uint64_t expected) {
    return total <= Download && (!expected || total == expected);
}
inline bool CanExpand(uint64_t total, uint64_t bytes, bool manifest) {
    return bytes <= (manifest ? Manifest : Entry) && total <= Expanded && bytes <= Expanded - total;
}
}
