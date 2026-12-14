#pragma once
#include "android_capture_stats.h"
#include <os/logger.h>
#include <chrono>
#include <cstdlib>
#include <cstring>
namespace gpu::android_capture {
inline bool Enabled() {
#if defined(__ANDROID__)
    static const bool enabled = [] {
        const char* value = std::getenv("LO_ANDROID_PERF_CAPTURE");
        return value && std::strcmp(value, "1") == 0;
    }();
    return enabled;
#else
    return false;
#endif
}
using Clock = std::chrono::steady_clock;

// Command-thread owner. Query readback uses the existing fence, with no extra wait.
template<class Cpu, class Gpu>
inline void Render(uint64_t frame, const Cpu& cpu, const Gpu& gpu) {
    if (!Enabled()) return;
    struct Window {
        Clock::time_point start = Clock::now();
        uint64_t frames=0, shaders=0, pipelines=0, gpuComplete=0, gpuBatches=0, gpuInvalid=0;
        double draws=0, draw=0, record=0, rt=0, constants=0, sets=0, bind=0, texture=0, fence=0, lookup=0, gpuMs=0;
    };
    static Window w;
    ++w.frames; w.draws+=cpu.draws; w.shaders+=cpu.shaders; w.pipelines+=cpu.pipelines;
    w.draw+=cpu.drawMs; w.record+=cpu.recordMs; w.rt+=cpu.rtAcquireMs;
    w.constants+=cpu.constantsMs; w.sets+=cpu.setsMs; w.bind+=cpu.bindMs;
    w.texture+=cpu.textureMs; w.fence+=cpu.fenceWaitMs; w.lookup+=cpu.pipelineLookupMs;
    w.gpuBatches+=gpu.count; w.gpuInvalid+=gpu.invalid;
    if (gpu.Complete() && gpu.valid) { ++w.gpuComplete; w.gpuMs+=gpu.elapsedMs; }
    const auto now=Clock::now();
    const double seconds=std::chrono::duration<double>(now-w.start).count();
    if (seconds<1.0) return;
    const double n=double(w.frames);
    LOG_NOTICE("android capture render frame={} seconds={:.3f} frames={} draws_mean={:.2f} "
        "draw_ms={:.4f} record_ms={:.4f} rt_ms={:.4f} constants_ms={:.4f} sets_ms={:.4f} "
        "bind_ms={:.4f} texture_ms={:.4f} fence_ms={:.4f} pipeline_lookup_ms={:.4f} "
        "shaders_created={} pipelines_created={} gpu_complete_frames={} gpu_batches={} gpu_invalid_batches={} gpu_ms_valid_mean={:.4f} "
        "cpu_scope=overlapping_wall_components gpu_scope=complete_renderer_queue_batches_excludes_present",
        frame,seconds,w.frames,w.draws/n,w.draw/n,w.record/n,w.rt/n,w.constants/n,w.sets/n,w.bind/n,w.texture/n,w.fence/n,w.lookup/n,
        w.shaders,w.pipelines,w.gpuComplete,w.gpuBatches,w.gpuInvalid,w.gpuComplete?w.gpuMs/double(w.gpuComplete):0.0);
    w={};w.start=now;
}

// Existing accepted-present timing path: API intervals, not display latency.
inline void Present(uint32_t swap,uint32_t target,double interval,double flush,double pace,double present) {
    if (!Enabled()) return;
    struct Window {
        Clock::time_point start=Clock::now();
        Samples intervals;
        uint64_t overBudget=0,longFrames=0;
        double flush=0,pace=0,present=0;
        uint32_t target=0;
    };
    static Window w;
    if (w.intervals.count && w.target!=target) w={}; // Separate target-rate distributions.
    w.target=target;
    if (!w.intervals.Add(interval)) return;
    w.flush+=flush;w.pace+=pace;w.present+=present;
    w.overBudget+=target && interval>1.5*(1000.0/double(target));w.longFrames+=interval>33.334;
    const auto now=Clock::now();
    const double seconds=std::chrono::duration<double>(now-w.start).count();
    if (seconds<1.0) return;
    const double n=double(w.intervals.count);
    LOG_NOTICE("android capture present swap={} seconds={:.3f} target={} samples={} percentile_samples={} "
        "interval_ms_mean={:.4f} p50_ms={:.4f} p95_ms={:.4f} p99_ms={:.4f} max_ms={:.4f} "
        "over_1_5_budget={} over_33_ms={} flush_ms={:.4f} pace_ms={:.4f} present_ms={:.4f} scope=accepted_present_api_wall_intervals",
        swap,seconds,target,w.intervals.count,std::min<uint64_t>(w.intervals.count,w.intervals.values.size()),
        w.intervals.Mean(),w.intervals.Percentile(.5),w.intervals.Percentile(.95),w.intervals.Percentile(.99),
        w.intervals.maximum,w.overBudget,w.longFrames,w.flush/n,w.pace/n,w.present/n);
    w={};w.start=now;
}
}
