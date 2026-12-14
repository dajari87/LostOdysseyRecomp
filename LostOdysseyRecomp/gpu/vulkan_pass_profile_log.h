// Optional Vulkan pass-report formatting. Resource ownership and draining stay in the renderer.
#pragma once
#include <plume_vulkan_pass_profile.h>
#include <os/logger.h>

namespace gpu::vulkan_pass_diagnostics {
inline void Log(const plume::pass_profile::Snapshot& total, uint64_t fromFrame, uint64_t throughFrame)
{
    LOG_INFO("render vk passes from_frame={} through_frame={} begins={} ends={} deferred_clear_only={}",
        fromFrame, throughFrame, total.begins, total.EndCount(), total.deferredClearOnlyEnds);
    for (size_t i = 0; i < total.ends.size(); ++i)
        if (total.ends[i])
            LOG_INFO("render vk pass ends from_frame={} through_frame={} reason={} reason_index={} count={}",
                fromFrame, throughFrame, plume::pass_profile::ReasonName(i), i, total.ends[i]);
    for (size_t change = 0; change < plume::pass_profile::ChangeCount; ++change)
        for (size_t site = 0; site < plume::pass_profile::SiteCount; ++site) {
            const auto count = total.framebufferChanges[change * plume::pass_profile::SiteCount + site];
            if (count)
                LOG_INFO("render vk framebuffer ends from_frame={} through_frame={} change={} site={} count={}",
                    fromFrame, throughFrame, plume::pass_profile::ChangeName(change),
                    plume::pass_profile::SiteName(site), count);
        }
    for (size_t from = 0; from < plume::pass_profile::LayoutCount; ++from)
        for (size_t to = 0; to < plume::pass_profile::LayoutCount; ++to) {
            const auto& cell = total.transitions[from * plume::pass_profile::LayoutCount + to];
            if (cell.images)
                LOG_INFO("render vk transitions from_frame={} through_frame={} from={} to={} images={} with_active_pass={}",
                    fromFrame, throughFrame, plume::pass_profile::LayoutName(from),
                    plume::pass_profile::LayoutName(to), cell.images, cell.withActivePass);
        }
}
}
