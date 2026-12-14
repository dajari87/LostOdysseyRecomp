#include "../pc/select_player.h"
#include <string_view>
#include <cstdio>
using namespace os::cpu;
constexpr Features modern{v2Mask|v3Extra,bmiAndAvx2,33,6};
constexpr Features noAvx{v2Mask,0,1,0};
static_assert(SupportsV2(noAvx) && !SupportsV3(noAvx));
static_assert(SupportsV3(modern));
static_assert(!SupportsV2({}));
constexpr bool TestAllBits() {
    for(unsigned i=0;i<32;++i) {
        unsigned b=1u<<i;
        auto f=modern;
        f.leaf1 &= ~b;
        if(SupportsV2(f) != !(b&v2Mask) || SupportsV3(f) != !(b&(v2Mask|v3Extra))) return false;
        f=modern;
        f.leaf7 &= ~b;
        if(!SupportsV2(f) || SupportsV3(f) != !(b&bmiAndAvx2)) return false;
        f=modern;
        f.extended &= ~b;
        if(SupportsV2(f) != !(b&1u) || SupportsV3(f) != !(b&33u)) return false;
        f=modern;
        f.xcr0 &= ~b;
        if(!SupportsV2(f) || SupportsV3(f) != !(b&6u)) return false;
    }
    return true;
}
static_assert(TestAllBits());
constexpr bool TestZen4() {
    constexpr Features zen{v2Mask|v3Extra,bmiAndAvx2|zenB,33,0xe6,zenC,1u<<5,true};
    auto f=zen;
    if(!SupportsZen4(zen) || SupportsZen4(modern) || SupportsZen4(noAvx)) return false;
    f.amd=false;
    if(SupportsZen4(f)) return false;
    for(unsigned i=0;i<32;++i) {
        unsigned b=1u<<i;
        f=zen; f.leaf7 &= ~b;
        if(SupportsZen4(f) != !(b&(bmiAndAvx2|zenB))) return false;
        f=zen; f.leaf7c &= ~b;
        if(SupportsZen4(f) != !(b&zenC)) return false;
        f=zen; f.leaf71a &= ~b;
        if(SupportsZen4(f) != !(b&32u)) return false;
        f=zen; f.xcr0 &= ~b;
        if(SupportsZen4(f) != !(b&0xe6u)) return false;
    }
    return true;
}
static_assert(TestZen4());
int main() {
    auto f=Detect();
    std::printf("Feature mask checks passed. This host: v2=%d, v3=%d, Zen4=%d\n",SupportsV2(f),SupportsV3(f),SupportsZen4(f));
}
constexpr bool TestSelection() {
    using namespace std::literals;
    Features f{v2Mask|v3Extra,bmiAndAvx2|zenB,33,0xe6,zenC,32,true};
    if (SelectPlayer(f) != L"LostOdyssey-Zen4.exe"sv) return false;
    f.amd=false;
    if (SelectPlayer(f) != L"LostOdyssey-AVX2.exe"sv) return false;
    f.amd=true;
    f.xcr0=6;
    if (SelectPlayer(f) != L"LostOdyssey-AVX2.exe"sv) return false;
    f.xcr0=0;
    return SelectPlayer(f) == L"LostOdyssey-Compatibility.exe"sv &&
           SelectPlayer(noAvx) == L"LostOdyssey-Compatibility.exe"sv &&
           SelectPlayer({}) == nullptr;
}
static_assert(TestSelection());
