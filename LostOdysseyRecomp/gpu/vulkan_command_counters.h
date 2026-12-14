#pragma once
#include <cstdint>

namespace gpu::vulkan_diagnostics {
// Recording-thread snapshots only. No resource ownership or synchronization.
struct CommandCounters {
    uint64_t skippedPipelineBinds = 0, skippedPushWrites = 0, skippedIndexBinds = 0;
    uint64_t dynamicSetBindAttempts = 0, skippedDynamicSetBinds = 0;
    uint64_t barrierBatches = 0, barrierPassBreaks = 0, imageBarriers = 0, bufferBarriers = 0;
    uint64_t skippedDynamicStates = 0, skippedBlendConstants = 0;
    template<class Commands> void Add(const Commands& commands) {
        skippedPipelineBinds += commands.skippedPipelineBinds;
        skippedPushWrites += commands.skippedPushWrites;
        skippedIndexBinds += commands.skippedIndexBinds;
        dynamicSetBindAttempts += commands.dynamicSetBindAttempts;
        skippedDynamicSetBinds += commands.skippedDynamicSetBinds;
        barrierBatches += commands.barrierBatches;
        barrierPassBreaks += commands.barrierPassBreaks;
        imageBarriers += commands.imageBarriers;
        bufferBarriers += commands.bufferBarriers;
        skippedDynamicStates += commands.skippedDynamicStates;
        skippedBlendConstants += commands.skippedBlendConstants;
    }
    CommandCounters Since(const CommandCounters& previous) const {
        const auto delta = [](uint64_t now, uint64_t before) { return now >= before ? now - before : now; };
        return {delta(skippedPipelineBinds, previous.skippedPipelineBinds),
            delta(skippedPushWrites, previous.skippedPushWrites), delta(skippedIndexBinds, previous.skippedIndexBinds),
            delta(dynamicSetBindAttempts, previous.dynamicSetBindAttempts), delta(skippedDynamicSetBinds, previous.skippedDynamicSetBinds),
            delta(barrierBatches, previous.barrierBatches), delta(barrierPassBreaks, previous.barrierPassBreaks),
            delta(imageBarriers, previous.imageBarriers), delta(bufferBarriers, previous.bufferBarriers),
            delta(skippedDynamicStates, previous.skippedDynamicStates),
            delta(skippedBlendConstants, previous.skippedBlendConstants)};
    }
};
}
