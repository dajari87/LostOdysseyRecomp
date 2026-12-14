#pragma once

namespace gpu::pipeline_cache {
// The owning node map must not erase keys while these entries are live.
// unordered_map rehash preserves key/value addresses; its iterators do not survive.
template<class Key, class Slot>
struct RecentLookup {
    Key raw{};
    const Key* key = nullptr;
    Slot* slot = nullptr;
};
}
