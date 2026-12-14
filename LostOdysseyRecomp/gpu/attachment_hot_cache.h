#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace gpu {
// Non-owning lookup accelerator. The owning framebuffer map remains authoritative.
// Clear before erasing any attachment/framebuffer; pointer reuse must never hit old entries.
template<class Attachment, class Framebuffer, size_t Slots = 16>
class AttachmentHotCache {
    static_assert(Slots && (Slots & (Slots - 1)) == 0);
    struct Entry { const Attachment* color = nullptr; const Attachment* depth = nullptr; Framebuffer* value = nullptr; };
    std::array<Entry, Slots> entries{};
    static size_t Index(const Attachment* color, const Attachment* depth) {
        const auto c = reinterpret_cast<uintptr_t>(color) >> 4;
        const auto d = reinterpret_cast<uintptr_t>(depth) >> 4;
        return (c ^ (c >> 7) ^ (d * uintptr_t(0x9e3779b1u))) & (Slots - 1);
    }
public:
    void Clear() { entries = {}; }
    Framebuffer* Find(const Attachment* color, const Attachment* depth) const {
        const auto& e = entries[Index(color, depth)];
        return e.color == color && e.depth == depth ? e.value : nullptr;
    }
    void Store(const Attachment* color, const Attachment* depth, Framebuffer* value) {
        entries[Index(color, depth)] = {color, depth, value};
    }
};
}
