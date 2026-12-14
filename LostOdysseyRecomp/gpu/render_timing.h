#pragma once

#include "render_timing_contract.h"
#include "android_performance_capture.h"
#include <os/logger.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

// Opt-in diagnostics. The renderer owns these counters on its command thread.
// Query readback happens only after its existing queue fence; no extra GPU wait.
namespace gpu::render_timing
{
    inline constexpr bool Enabled() { return false; }

    struct GpuBatches
    {
        double elapsedMs = 0;
        uint64_t count = 0, valid = 0, invalid = 0;
        // Reject unchanged/stale results after a failed readback, while re-anchoring
        // cleanly when a mobile GPU (e.g. Adreno IFPC) resets its timestamp counter to 0.
        uint64_t lastBeginNs = 0;
        uint64_t lastEndNs = 0;
        uint64_t clockResets = 0;
        static constexpr uint64_t kMaxBatchDurationNs = 5000000000ULL;

        void AddBatch(uint64_t beginNs, uint64_t endNs)
        {
            ++count;
            if (!beginNs || endNs < beginNs || (endNs - beginNs) > kMaxBatchDurationNs)
            {
                ++invalid;
                return;
            }
            if (lastEndNs)
            {
                // Unchanged duplicate readback from a failed/stale query slot.
                if (beginNs == lastBeginNs && endNs == lastEndNs)
                {
                    ++invalid;
                    return;
                }
                if (beginNs < lastEndNs)
                {
                    // Genuine GPU counter reset/wrap (seen on Adreno 740 after idle):
                    // re-anchor the clock instead of rejecting every subsequent frame.
                    if (endNs == lastEndNs)
                    {
                        ++invalid;
                        return;
                    }
                    ++clockResets;
                }
                else if (endNs <= lastEndNs)
                {
                    ++invalid;
                    return;
                }
            }
            elapsedMs += static_cast<double>(endNs - beginNs) / 1000000.0;
            lastBeginNs = beginNs;
            lastEndNs = endNs;
            ++valid;
        }
        void AddUnavailableBatch() { ++count; ++invalid; }
        void Reset() { elapsedMs = 0; count = valid = invalid = 0; }
        // Construct a new GpuBatches when the device/query clock is recreated.
        bool Complete() const { return valid > 0 && invalid == 0; }
    };

    inline void LogFrame(uint64_t, const CpuSegments&, const GpuBatches&, bool, bool) {}
    inline void LogFrameUnused(uint64_t frame, const CpuSegments& cpu, const GpuBatches& gpu,
        bool captureActive, bool geometryTraceActive)
    {
        if (!Enabled()) return;
        if (android_capture::Enabled()) { android_capture::Render(frame, cpu, gpu); return; }
        // CPU components are elapsed wall timers and may overlap: shader/cache,
        // texture work and substeps can occur inside Draw. Do not sum them as CPU
        // utilization. GPU is the sum of measured renderer queue batches, not
        // whole-frame GPU time, presentation, compositor time or display latency.
        LOG_INFO("render timing frame={} draws={} shaders={} pipelines={} textures={} resolves={} "
            "draw_ms={:.6f} constants_ms={:.6f} sets_ms={:.6f} vertex_ms={:.6f} bind_ms={:.6f} index_ms={:.6f} record_ms={:.6f} "
            "shader_ms={:.6f} pipeline_ms={:.6f} texture_ms={:.6f} resolve_ms={:.6f} fence_wait_ms={:.6f} "
            "rt_acquire_ms={:.6f} taa_ms={:.6f} nested_flush_ms={:.6f} "
            "shader_lookup_ms={:.6f} pipeline_lookup_ms={:.6f} scene_copy_ms={:.6f} "
            "gpu_queue_batches_elapsed_ms={} gpu_batches={} gpu_valid={} gpu_invalid={} gpu_complete={} "
            "capture_active={} geometry_trace_active={} cpu_scope=overlapping_wall_components gpu_scope=renderer_queue_batches_excludes_present_and_compositor",
            frame, cpu.draws, cpu.shaders, cpu.pipelines, cpu.textures, cpu.resolves,
            cpu.drawMs, cpu.constantsMs, cpu.setsMs, cpu.vertexMs, cpu.bindMs, cpu.indexMs, cpu.recordMs,
            cpu.shaderMs, cpu.pipelineMs, cpu.textureMs, cpu.resolveMs, cpu.fenceWaitMs,
            cpu.rtAcquireMs, cpu.taaMs, cpu.nestedFlushMs,
            cpu.shaderLookupMs, cpu.pipelineLookupMs, cpu.sceneCopyMs,
            gpu.valid ? fmt::format("{:.6f}", gpu.elapsedMs) : std::string("unknown"),
            gpu.count, gpu.valid, gpu.invalid, gpu.Complete(), captureActive, geometryTraceActive);
    }
}
