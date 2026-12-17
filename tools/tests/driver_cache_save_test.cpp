#include <gpu/driver_cache_save.h>
#include <cassert>
#include <chrono>

int main()
{
    using namespace std::chrono_literals;
    gpu::pipeline_cache::DriverCacheSave save;
    const auto start = decltype(save)::Clock::time_point{};
    assert(!save.Due(start, false));
    save.pending = true;
    assert(save.Due(start, false));
    save.Started(start);
    assert(save.Due(start + 1s, true));
    for (int i = 1; i < 60; ++i) {
        save.pending = true;
        assert(!save.Due(start + i * 500ms, false));
    }
    assert(save.Due(start + 30s, false));
    save.Started(start + 30s);
    assert(!save.Due(start + 60s, false));
    save.pending = true;
    save.Started(start + 65s);
    save.pending = true;
    assert(!save.Due(start + 94s, false));
    assert(save.Due(start + 95s, false));
}
