#include <stdafx.h>
#include "hard_mode.h"
#include "hard_mode_policy.h"
#include <os/logger.h>
#include <settings/config.h>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>

extern "C" PPC_FUNC(__imp__sub_82AC3820);
extern "C" PPC_FUNC(__imp__sub_82AC9618);
extern "C" PPC_FUNC(__imp__sub_82B2B468);
extern "C" PPC_FUNC(__imp__sub_82AC0888);
extern "C" PPC_FUNC(__imp__sub_82B09470);
extern "C" PPC_FUNC(__imp__sub_82B1FF20);
extern "C" PPC_FUNC(__imp__sub_82B09258);

namespace
{
constexpr uint32_t kBattleCore = 0x832CA0E8;
constexpr uint32_t kBattleIdAddr = 0x832CB778;
constexpr uint32_t kHpApplyMgrSlot = 0x832CB790;
constexpr uint32_t kWalkingEncounterCaller = 0x829E3220;
constexpr uint32_t kSeaEncounterCaller = 0x8298D8F0;

// UbcChara offsets verified against recompiled PPC and btlmix.bin.
constexpr uint32_t kCharaSlotIdOffset = 0x40;     // int32 m_ID (0..10 player, >=20 enemy)
constexpr uint32_t kCharaParamIdOffset = 0x44;    // int32 m_charaNo (enemy param ID 0..495)
constexpr uint32_t kCharaFlagsOffset = 0x7C;      // uint32 bitfield (0x10000000 = pcflag)
constexpr uint32_t kCharaLevelOffset = 0x8C;      // int32 base Level
constexpr uint32_t kCharaLevelBonusOffset = 0x1358;
constexpr uint32_t kCharaRaceOffset = 0x1318;     // uint32 Race (0x8000 boss, 0x4000 sub-boss)
constexpr uint32_t kCharaStatus4Offset = 1320;    // cat 4 status bitmask (0x80 = status 135 Persistence)
constexpr uint32_t kCharaBaseHpMaxOffset = 2472;  // ParmBase.HpMax
constexpr uint32_t kCharaBasePhcSpdOffset = 2492; // ParmBase.PHC_Speed
constexpr uint32_t kCharaBaseMgcDefOffset = 2508; // ParmBase.MGC_Defense
constexpr uint32_t kCharaBaseMgcSpdOffset = 2520; // ParmBase.MGC_Speed
constexpr uint32_t kCharaNowHpOffset = 2588;      // ParmNow.Hp
constexpr uint32_t kCharaNowMgcDefOffset = 2628;  // ParmNow.MGC_Defense
constexpr uint32_t kCharaActionIndexOffset = 14680; // CurrentActionIndex (>= 1 on 2nd cast of Double-Cast)

constexpr uint32_t kPcFlagBit = 0x10000000u;
constexpr uint32_t kPersistenceStatusBit = 0x80u;

// Caller ranges inside sub_82AC9618.
constexpr uint32_t kReversaBegin = 0x82B0C9E0;
constexpr uint32_t kReversaEnd = 0x82B0CD58;
constexpr uint32_t kPhysicalApplyBegin = 0x82B2BD50;
constexpr uint32_t kPhysicalApplyEnd = 0x82B2C200;

bool ValidGuestPtr(uint32_t p) noexcept
{
    return p >= 0x100000u && p < 0x7BFF0000u && (p & 3u) == 0;
}

float LoadFloat(uint8_t* base, uint32_t addr) noexcept
{
    const uint32_t bits = PPC_LOAD_U32(addr);
    float v = 0.0f;
    std::memcpy(&v, &bits, sizeof(v));
    return v;
}

void StoreFloat(uint8_t* base, uint32_t addr, float v) noexcept
{
    uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    PPC_STORE_U32(addr, bits);
}

bool IsPlayerChara(uint8_t* base, uint32_t chara) noexcept
{
    return ValidGuestPtr(chara) && (PPC_LOAD_U32(chara + kCharaFlagsOffset) & kPcFlagBit) != 0;
}

hard_mode::Mode ActiveMode() noexcept
{
    return static_cast<hard_mode::Mode>(settings::BattleDifficulty());
}

struct RuntimeState
{
    std::mutex mutex;
    hard_mode::DynamicDirector director;
    hard_mode::PersistenceGuard persistence;
    bool initialized = false;
    bool lastRequestRandom = false;
    uint32_t lastRequestBattleId = 0;

    // Active battle lifecycle (guest game thread only).
    uint32_t activeBattleNum = 0;
    int32_t activeBattleId = -1;
    bool activeBattleHadBoss = false;
    bool activeBattleHasSuperboss = false;
    bool outcomeRecorded = false;
    uint32_t prevPhase = ~0u;

    // Simple fast xorshift for 50% coin-flip (30% -> 15% Absorb Attack/Magic).
    uint32_t rng = 0x9E3779B9u;

    void EnsureLoadedLocked()
    {
        if (initialized) return;
        initialized = true;
        const auto cfg = settings::GetConfig();
        director.Load(cfg.dynamicHardIntensity, int32_t(cfg.dynamicHardLastFailBattle), cfg.dynamicHardLastFailCount);
    }

    bool CoinFlipLocked() noexcept
    {
        uint32_t x = rng;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        rng = x ? x : 0x9E3779B9u;
        return (rng & 1u) != 0;
    }
};

RuntimeState& State()
{
    static RuntimeState s;
    return s;
}

hard_mode::EnemyContext ReadEnemyContext(uint8_t* base, uint32_t chara, bool randomReq) noexcept
{
    hard_mode::EnemyContext ctx{};
    ctx.battleId = static_cast<int32_t>(PPC_LOAD_U32(kBattleIdAddr));
    if (!ValidGuestPtr(chara)) return ctx;
    ctx.enemyId = static_cast<int32_t>(PPC_LOAD_U32(chara + kCharaParamIdOffset));
    const int32_t baseLv = static_cast<int32_t>(PPC_LOAD_U32(chara + kCharaLevelOffset));
    const int32_t bonusLv = static_cast<int32_t>(PPC_LOAD_U32(chara + kCharaLevelBonusOffset));
    ctx.level = std::clamp(baseLv + bonusLv, 0, 99);
    ctx.race = PPC_LOAD_U32(chara + kCharaRaceOffset);
    ctx.randomRequest = randomReq;
    return ctx;
}

hard_mode::Scaling ResolveScaling(uint8_t* base, uint32_t chara, float* outIntensity = nullptr)
{
    const auto mode = ActiveMode();
    if (mode == hard_mode::Mode::Normal)
    {
        if (outIntensity) *outIntensity = 0.0f;
        return {};
    }
    auto& st = State();
    std::lock_guard lock(st.mutex);
    st.EnsureLoadedLocked();
    const auto ctx = ReadEnemyContext(base, chara, st.lastRequestRandom);
    const float intensity = st.director.EffectiveIntensity(mode, ctx.battleId);
    if (outIntensity) *outIntensity = intensity;
    return hard_mode::BlendScaling(hard_mode::ComputeHardBase(ctx), intensity);
}

bool ActiveBattleTacticalRules(uint8_t* base)
{
    const auto mode = ActiveMode();
    if (mode == hard_mode::Mode::Normal) return false;
    auto& st = State();
    std::lock_guard lock(st.mutex);
    st.EnsureLoadedLocked();
    const int32_t battleId = static_cast<int32_t>(PPC_LOAD_U32(kBattleIdAddr));
    if (hard_mode::IsExemptBattle(battleId) || st.activeBattleHasSuperboss) return false;
    const float intensity = st.director.EffectiveIntensity(mode, battleId);
    return intensity >= 0.50f;
}
} // namespace

namespace hard_mode
{
void NoteBattleRequest(uint32_t caller, uint32_t battleId)
{
    auto& st = State();
    std::lock_guard lock(st.mutex);
    st.lastRequestRandom = (caller == kWalkingEncounterCaller || caller == kSeaEncounterCaller);
    st.lastRequestBattleId = battleId;
}

void NoteBattleSlotOverwrite()
{
    auto& st = State();
    std::lock_guard lock(st.mutex);
    st.lastRequestRandom = false;
}

uint32_t CurrentDynamicIntensityPct()
{
    auto& st = State();
    std::lock_guard lock(st.mutex);
    st.EnsureLoadedLocked();
    return st.director.GlobalIntensityPct();
}

void OnBattleTick(uint8_t* base, uint32_t core, uint32_t phase, uint32_t battleNumber)
{
    if (!base || core != kBattleCore || PPC_LOAD_U32(core + 0x15CC) != 2)
        return;

    const auto mode = ActiveMode();
    auto& st = State();

    // Detect start of a new battle (or retry) and reset per-battle trackers.
    const bool newBattle = (battleNumber != 0 && battleNumber != st.activeBattleNum) ||
                           (phase >= 1 && phase <= 10 && (st.prevPhase == 0 || st.prevPhase >= 11));
    if (newBattle)
    {
        std::lock_guard lock(st.mutex);
        st.EnsureLoadedLocked();
        st.persistence.ResetBattle();
        st.activeBattleNum = battleNumber;
        st.activeBattleId = static_cast<int32_t>(PPC_LOAD_U32(kBattleIdAddr));
        st.activeBattleHadBoss = false;
        st.activeBattleHasSuperboss = false;
        st.outcomeRecorded = false;
    }

    // Track player HP for genuine death+revive Persistence reset and boss presence.
    if (phase >= 1 && phase <= 10)
    {
        const uint32_t arr = PPC_LOAD_U32(core + 0x14);
        if (ValidGuestPtr(arr))
        {
            const uint32_t data = PPC_LOAD_U32(arr);
            const uint32_t count = PPC_LOAD_U32(arr + 4);
            if (ValidGuestPtr(data) && count <= 32)
            {
                std::lock_guard lock(st.mutex);
                for (uint32_t i = 0; i < count; ++i)
                {
                    const uint32_t ch = PPC_LOAD_U32(data + i * 4);
                    if (!ValidGuestPtr(ch)) continue;
                    if (IsPlayerChara(base, ch))
                    {
                        const uint32_t slot = PPC_LOAD_U32(ch + kCharaSlotIdOffset);
                        st.persistence.ObserveHp(slot, LoadFloat(base, ch + kCharaNowHpOffset));
                    }
                    else
                    {
                        const auto ectx = ReadEnemyContext(base, ch, st.lastRequestRandom);
                        if (IsBossOrSubBoss(ectx.race)) st.activeBattleHadBoss = true;
                        if (IsSuperboss(ectx)) st.activeBattleHasSuperboss = true;
                    }
                }
            }
        }
    }

    // Record Victory (phase 11) or Defeat (phase 12) once per battle for Dynamic Hard.
    if (!st.outcomeRecorded && (phase == 11 || phase == 12) && st.activeBattleId > 0)
    {
        st.outcomeRecorded = true;
        if (mode == Mode::DynamicHard && !IsExemptBattle(st.activeBattleId))
        {
            DynamicStateSnapshot snap{};
            const bool victory = (phase == 11);
            int32_t bid = st.activeBattleId;
            bool hadBoss = st.activeBattleHadBoss;
            uint32_t deathsAfter = 0;
            {
                std::lock_guard lock(st.mutex);
                st.EnsureLoadedLocked();
                snap = victory ? st.director.OnVictory(bid, hadBoss) : st.director.OnDefeat(bid);
                deathsAfter = st.director.DeathsFor(bid);
            }
            settings::SaveDynamicHardState(snap.globalIntensityPct,
                snap.lastFailBattleId > 0 ? uint32_t(snap.lastFailBattleId) : 0u,
                snap.lastFailCount);
            if (victory)
            {
                LOG_NOTICE("hard mode: Dynamic Hard victory battle={} boss={} -> global_intensity={}%",
                    bid, hadBoss ? 1 : 0, snap.globalIntensityPct);
            }
            else
            {
                LOG_NOTICE("hard mode: Dynamic Hard defeat battle={} deaths={} -> next_cap={}% global_intensity={}%",
                    bid, deathsAfter, int(DynamicDirector::PerEncounterCap(deathsAfter) * 100.0f), snap.globalIntensityPct);
            }
        }
    }

    st.prevPhase = phase;
}
} // namespace hard_mode

// 1. Enemy stat initialization (initial/wave spawn, AI level change, enemy transform).
PPC_FUNC(sub_82AC3820)
{
    const uint32_t chara = ctx.r4.u32;
    __imp__sub_82AC3820(ctx, base);

    if (ActiveMode() == hard_mode::Mode::Normal || !ValidGuestPtr(chara) || IsPlayerChara(base, chara))
        return;

    float intensity = 0.0f;
    const auto scaling = ResolveScaling(base, chara, &intensity);
    if (intensity <= 0.0f) return;

    const float baseHp = LoadFloat(base, chara + kCharaBaseHpMaxOffset);
    const float newHp = hard_mode::ScaleRoundedHp(baseHp, scaling.hpMult);
    if (scaling.hpMult != 1.0f && baseHp > 0.0f)
    {
        StoreFloat(base, chara + kCharaBaseHpMaxOffset, newHp);
        StoreFloat(base, chara + kCharaNowHpOffset, newHp);
    }

    if (scaling.speedAdd != 0.0f)
    {
        const float pSpd = std::clamp(LoadFloat(base, chara + kCharaBasePhcSpdOffset) + scaling.speedAdd, 1.0f, 24.0f);
        const float mSpd = std::clamp(LoadFloat(base, chara + kCharaBaseMgcSpdOffset) + scaling.speedAdd, 1.0f, 24.0f);
        StoreFloat(base, chara + kCharaBasePhcSpdOffset, pSpd);
        StoreFloat(base, chara + kCharaBaseMgcSpdOffset, mSpd);
    }

    if (scaling.mdefAdd != 0.0f)
    {
        const float mDef = std::clamp(LoadFloat(base, chara + kCharaBaseMgcDefOffset) + scaling.mdefAdd, 0.0f, 90.0f);
        StoreFloat(base, chara + kCharaBaseMgcDefOffset, mDef);
    }

    const int32_t battleId = static_cast<int32_t>(PPC_LOAD_U32(kBattleIdAddr));
    const int32_t enemyId = static_cast<int32_t>(PPC_LOAD_U32(chara + kCharaParamIdOffset));
    const int32_t level = static_cast<int32_t>(PPC_LOAD_U32(chara + kCharaLevelOffset));
    const uint32_t race = PPC_LOAD_U32(chara + kCharaRaceOffset);
    LOG_NOTICE("hard mode: spawn battle={} eid={} lv={} boss={} intensity={:.0f}% hp={:.0f}->{:.0f} dmg_x={:.2f} spd+={:.1f}",
        battleId, enemyId, level, hard_mode::IsBossOrSubBoss(race) ? 1 : 0,
        intensity * 100.0f, baseHp, newHp, scaling.dmgMult, scaling.speedAdd);
}

// 2. Unified HP damage choke point (physical, magic, skills, counters, enemy SpAtk).
PPC_FUNC(sub_82AC9618)
{
    if (ActiveMode() != hard_mode::Mode::Normal && ctx.f1.f64 > 0.0)
    {
        const uint32_t target = ctx.r3.u32;
        const uint32_t caller = static_cast<uint32_t>(ctx.lr);
        const uint32_t mgr = PPC_LOAD_U32(kHpApplyMgrSlot);
        const uint32_t actor = ValidGuestPtr(mgr) ? PPC_LOAD_U32(mgr + 4) : 0;

        if (ValidGuestPtr(target) && ValidGuestPtr(actor))
        {
            const bool targetPlayer = IsPlayerChara(base, target);
            const bool actorPlayer = IsPlayerChara(base, actor);

            if (!actorPlayer && targetPlayer)
            {
                // Enemy -> Player offensive damage scaling.
                const auto scaling = ResolveScaling(base, actor);
                if (scaling.dmgMult != 1.0f)
                    ctx.f1.f64 = double(float(std::max(1.0, ctx.f1.f64 * double(scaling.dmgMult))));
            }
            else if (actorPlayer && !targetPlayer)
            {
                // Player -> Enemy tactical rules (Reversa balance + Double-Cast 2nd hit 75%).
                const auto targetScaling = ResolveScaling(base, target);
                if (targetScaling.tacticalRules)
                {
                    const int32_t targetLv = std::clamp(
                        static_cast<int32_t>(PPC_LOAD_U32(target + kCharaLevelOffset)) +
                        static_cast<int32_t>(PPC_LOAD_U32(target + kCharaLevelBonusOffset)), 0, 99);

                    if (caller >= kReversaBegin && caller < kReversaEnd)
                    {
                        const float mdef = LoadFloat(base, target + kCharaNowMgcDefOffset);
                        ctx.f1.f64 = double(float(hard_mode::ScaleReversaDamage(ctx.f1.f64, mdef, targetLv, true)));
                    }

                    const bool isPhysical = (caller >= kPhysicalApplyBegin && caller < kPhysicalApplyEnd);
                    if (!isPhysical && PPC_LOAD_U32(actor + kCharaActionIndexOffset) >= 1)
                    {
                        ctx.f1.f64 = double(hard_mode::ScaleDoubleCastSecondHit(float(ctx.f1.f64), true, targetLv));
                    }
                }
            }
        }
    }
    __imp__sub_82AC9618(ctx, base);
}

// 3. Persistence (status 135) consume observer — closes the equipment-swap reset exploit.
PPC_FUNC(sub_82B2B468)
{
    const uint32_t chara = ctx.r4.u32;
    if (ActiveMode() != hard_mode::Mode::Normal && IsPlayerChara(base, chara))
    {
        const float hp = LoadFloat(base, chara + kCharaNowHpOffset);
        const bool hasPersistence = (PPC_LOAD_U32(chara + kCharaStatus4Offset) & kPersistenceStatusBit) != 0;
        if (hp < 1.0f && hasPersistence)
        {
            const uint32_t slot = PPC_LOAD_U32(chara + kCharaSlotIdOffset);
            auto& st = State();
            std::lock_guard lock(st.mutex);
            st.persistence.OnConsumed(slot);
        }
    }
    __imp__sub_82B2B468(ctx, base);
}

// 4. Passive skill re-apply (called on battle start & every mid-battle gear/ring swap).
PPC_FUNC(sub_82AC0888)
{
    const uint32_t chara = ctx.r4.u32;
    __imp__sub_82AC0888(ctx, base);

    if (ActiveMode() != hard_mode::Mode::Normal && IsPlayerChara(base, chara))
    {
        const uint32_t slot = PPC_LOAD_U32(chara + kCharaSlotIdOffset);
        auto& st = State();
        std::lock_guard lock(st.mutex);
        if (st.persistence.ShouldBlockRearm(slot))
        {
            const uint32_t bits = PPC_LOAD_U32(chara + kCharaStatus4Offset);
            if (bits & kPersistenceStatusBit)
                PPC_STORE_U32(chara + kCharaStatus4Offset, bits & ~kPersistenceStatusBit);
        }
    }
}

// 5. Elemental Absorb -> Nullify (party targets only; enemy absorptions stay untouched).
PPC_FUNC(sub_82B09470)
{
    const uint32_t target = ctx.r5.u32;
    __imp__sub_82B09470(ctx, base);

    if (ctx.r3.u32 == 8 && IsPlayerChara(base, target) && ActiveBattleTacticalRules(base))
        ctx.r3.u64 = 7; // Downgrade Absorb (8) -> Nullify (7)
}

// 6. Absorb Attack: trim 30% -> 15% on party targets only.
PPC_FUNC(sub_82B1FF20)
{
    const uint32_t param = ctx.r3.u32;
    const uint32_t target = ValidGuestPtr(param) ? PPC_LOAD_U32(param + 8) : 0;
    __imp__sub_82B1FF20(ctx, base);

    if (ctx.r3.u32 == 3 && IsPlayerChara(base, target) && ActiveBattleTacticalRules(base))
    {
        auto& st = State();
        std::lock_guard lock(st.mutex);
        if (!st.CoinFlipLocked())
            ctx.r3.u64 = 0;
    }
}

// 7. Absorb Magic: trim 30% -> 15% on party targets only.
PPC_FUNC(sub_82B09258)
{
    const uint32_t param = ctx.r3.u32;
    const uint32_t target = ValidGuestPtr(param) ? PPC_LOAD_U32(param + 8) : 0;
    __imp__sub_82B09258(ctx, base);

    if (ctx.r3.u32 == 2 && IsPlayerChara(base, target) && ActiveBattleTacticalRules(base))
    {
        auto& st = State();
        std::lock_guard lock(st.mutex);
        if (!st.CoinFlipLocked())
            ctx.r3.u64 = 0;
    }
}
