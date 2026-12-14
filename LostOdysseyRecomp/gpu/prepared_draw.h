#pragma once
#include <plume_render_interface.h>

namespace gpu {

// Geometry after conversion and upload. Borrowed GPU storage remains owned by
// the renderer's fenced slot/arena; this value must not escape the current draw.
// In particular, do not retain a command list: uploads may have changed slots.
class PreparedDraw {
public:
    PreparedDraw(plume::RenderBuffer* indices, uint64_t offset, uint32_t bytes,
        uint32_t count, int32_t baseVertex) :
        indexView(plume::RenderBufferReference(indices, offset), bytes, plume::RenderFormat::R32_UINT),
        count(count), baseVertex(baseVertex) {}

    const plume::RenderIndexBufferView* Indices() const {
        return indexView.buffer.ref ? &indexView : nullptr;
    }

    void Record(plume::RenderCommandList* commands) const {
        if (const auto* indices = Indices()) {
            commands->setIndexBuffer(indices);
            commands->drawIndexedInstanced(count, 1, 0, baseVertex, 0);
        } else {
            commands->drawInstanced(count, 1, uint32_t(baseVertex), 0);
        }
    }

private:
    plume::RenderIndexBufferView indexView;
    uint32_t count;
    int32_t baseVertex;
};
}
