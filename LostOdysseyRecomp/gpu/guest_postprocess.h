#pragma once
#include <bit>
#include <cstdint>
#include <optional>
#include <span>
#include "guest_shader_ids.h"
#include "post_blur.h"
#include "settings/config.h"

namespace gpu::postprocess {

// One guest draw owns one lazy settings snapshot. Constant edits and neutral
// texture bindings must agree, including when settings change during rendering.
// This policy owns no GPU resources and neither records nor submits commands.
class DrawPolicy {
public:
    explicit DrawPolicy(uint64_t pixelShader) : pixelShader(pixelShader) {}

    // Return whether the caller must restore its draw-local copy on the next draw.
    bool ApplyConstants(std::span<uint32_t, 256 * 4> constants) {
        if (pixelShader != guest_shader::kTonemapPS) return false;
        const auto& post = Options();
        // DoF weight uses c5.x/y; c7.x gates additive bloom. The FSR alpha
        // replay intentionally consumes this same edited constant copy.
        if (post.depthOfFieldPercent < 100) {
            const float scale = float(post.depthOfFieldPercent) / 100.0f;
            for (const unsigned component : {0u, 1u})
                constants[5 * 4 + component] = std::bit_cast<uint32_t>(
                    std::bit_cast<float>(constants[5 * 4 + component]) * scale);
        }
        if (!post.bloom) constants[7 * 4] = 0;
        return post.depthOfFieldPercent < 100 || !post.bloom;
    }

    bool UseBlackTexture(bool pixelStage, uint32_t slot) {
        if (!pixelStage || pixelShader != guest_shader::kTonemapPS || (slot != 2 && slot != 3))
            return false;
        const auto& post = Options();
        return slot == 2 ? post_blur::SkipDepthOfField(post) : post_blur::SkipBloom(post);
    }

    // The caller still proves full-screen geometry before suppressing a fade.
    bool SkipSceneFade(float alpha) {
        return pixelShader == guest_shader::kSceneFadePS && alpha < 0.999f && !Options().sceneFades;
    }

private:
    const settings::RendererDrawOptions& Options() {
        if (!options) options = settings::GetRendererDrawOptions();
        return *options;
    }

    uint64_t pixelShader;
    std::optional<settings::RendererDrawOptions> options;
};
}
