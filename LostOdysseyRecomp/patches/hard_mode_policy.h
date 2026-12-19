#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>

namespace hard_mode
{
enum class Mode : uint32_t
{
    Normal = 0,
    Hard = 1,
    DynamicHard = 2,
};

struct EnemyContext
{
    int32_t battleId = -1;
    int32_t enemyId = -1;
    int32_t level = 0;
    uint32_t race = 0;
    bool randomRequest = false;
};

struct Scaling
{
    float hpMult = 1.0f;
    float dmgMult = 1.0f;
    float speedAdd = 0.0f;
    float mdefAdd = 0.0f;
    bool persistenceFix = false;
    bool tacticalRules = false;   // Elemental Absorb -> Nullify, Absorb Atk/Mag 15%, Double-Cast 2nd 75%, Reversa balance
    bool superbossRelax = false;  // Lv 85+ superbosses & DLC keep full player offense & vanilla stats
};

inline constexpr uint32_t kRaceBossMask = 0x00008000u;
inline constexpr uint32_t kRaceSubBossMask = 0x00004000u;

inline bool IsBossOrSubBoss(uint32_t race) noexcept
{
    return (race & (kRaceBossMask | kRaceSubBossMask)) != 0;
}

// Prologue/tutorial fights, scripted Disc 2 Gongora clash, and Final Gongora's unkillable mirror fight.
inline bool IsExemptBattle(int32_t battleId) noexcept
{
    switch (battleId)
    {
    case 0:
    case 1:
    case 2:
    case 93:
    case 255:
    case 359:
    case 360:
    case 367:
    case 368:
        return true;
    default:
        return false;
    }
}

// Unkillable scripted enemies (Opening Heavy Tank units + Final Gongora mirror clamped >= 1 HP in sub_82B2B468).
inline bool IsExemptEnemy(int32_t enemyId) noexcept
{
    return enemyId == 20 || enemyId == 21 || enemyId == 22 || enemyId == 279;
}

// Lv 85+ ultimate superbosses & DLC Seeker of the Deep (Immortal One = 239, DLC/Lv90+ = 381+).
inline bool IsSuperboss(const EnemyContext& ctx) noexcept
{
    return ctx.level >= 85 || ctx.enemyId == 239 || ctx.enemyId >= 381;
}

// Base 100%-intensity Strategic Hard Mode scaling derived from community difficulty guides
// and retail btlmix.bin / battleset.bin data across Discs 1-4.
inline Scaling ComputeHardBase(const EnemyContext& ctx) noexcept
{
    Scaling s{};
    if (ctx.level <= 1 || IsExemptBattle(ctx.battleId) || IsExemptEnemy(ctx.enemyId))
        return s;

    s.persistenceFix = true;
    if (IsSuperboss(ctx))
    {
        // Keep Immortal One (175k HP) & Killalon at vanilla stats and relax offensive nerfs,
        // while still closing the Persistence equipment-swap exploit.
        s.superbossRelax = true;
        s.tacticalRules = false;
        return s;
    }

    s.tacticalRules = true;
    const bool boss = IsBossOrSubBoss(ctx.race);

    // Targeted per-boss tuning where vanilla retail stats deviate sharply from surrounding content.
    switch (ctx.enemyId)
    {
    case 32:  // Disc 1 Grilgan (already fast 7/8 speed vs 3-person party)
    case 42:  // Disc 1 Bogimoray (2 consecutive fights + Magic Drain + Paralysis)
    case 285: // Disc 1 Obsidian Tentacles
    case 286:
    case 287:
    case 288:
        s.hpMult = 1.10f;
        s.dmgMult = 1.00f;
        s.speedAdd = 0.0f;
        return s;
    case 93: // Disc 2 Rough Queen (B81 flee/Slot-Seed threshold script)
        s.hpMult = 1.35f;
        s.dmgMult = 1.15f;
        s.speedAdd = 1.0f;
        return s;
    case 115: // Disc 3 Dinozaoro (already 20,160 HP & 1,008 PAtk)
        s.hpMult = 1.25f;
        s.dmgMult = 1.05f;
        s.speedAdd = 1.0f;
        return s;
    case 195: // Disc 4 Arthrosaurus (plus B272-B275 Royal Seal variants)
    case 308:
    case 309:
    case 310:
    case 311:
        s.hpMult = 1.45f;
        s.dmgMult = 1.15f;
        s.speedAdd = 1.5f;
        return s;
    case 209: // Disc 4 Holy Beast (keeps 9,999 wipe gimmick at vanilla damage)
        s.hpMult = 1.60f;
        s.dmgMult = 1.00f;
        s.speedAdd = 1.5f;
        return s;
    case 196: // Disc 4 Kakanas Heavy Tank / Support / Cannon (tiny 4.1k-5.2k HP)
    case 197:
    case 297:
    case 257: // Disc 4 General alpha & beta (tiny 4,050 HP)
    case 349:
        s.hpMult = 2.20f;
        s.dmgMult = 1.35f;
        s.speedAdd = 2.5f;
        return s;
    case 280: // Final Boss Gongora (vanilla 47,760 HP, 4.0 speed, 8.8% MDef)
        s.hpMult = 2.20f;
        s.dmgMult = 1.40f;
        s.speedAdd = 3.0f;
        s.mdefAdd = 20.0f;
        return s;
    default:
        break;
    }

    // Progressive disc / level curve.
    if (ctx.level <= 21)
    {
        // Disc 1: gentle bump on trash mobs, keep early walls fair.
        s.hpMult = boss ? 1.10f : 1.20f;
        s.dmgMult = boss ? 1.00f : 1.10f;
        s.speedAdd = 0.0f;
    }
    else if (ctx.level <= 31)
    {
        // Disc 2: fix the mid-game sag.
        s.hpMult = boss ? 1.60f : 1.35f;
        s.dmgMult = 1.20f;
        s.speedAdd = 1.0f;
    }
    else if (ctx.level <= 42)
    {
        // Disc 3: party has 5 members and active skill-linking.
        s.hpMult = boss ? 1.65f : 1.45f;
        s.dmgMult = 1.25f;
        s.speedAdd = 1.5f;
    }
    else if (ctx.level <= 55)
    {
        // Disc 4 story & mid-optional bosses: counter Immortal power creep.
        s.hpMult = boss ? 1.85f : 1.55f;
        s.dmgMult = boss ? 1.35f : 1.30f;
        s.speedAdd = boss ? 2.5f : 2.0f;
    }
    else
    {
        // Lv 56-84: Temple of Enlightenment endgame spike (light polish only).
        s.hpMult = 1.20f;
        s.dmgMult = 1.10f;
        s.speedAdd = 1.5f;
    }
    return s;
}

inline Scaling BlendScaling(const Scaling& hardBase, float intensity) noexcept
{
    const float t = std::clamp(intensity, 0.0f, 1.0f);
    if (t <= 0.0f)
        return Scaling{};
    Scaling out{};
    out.hpMult = 1.0f + (hardBase.hpMult - 1.0f) * t;
    out.dmgMult = 1.0f + (hardBase.dmgMult - 1.0f) * t;
    out.speedAdd = hardBase.speedAdd * t;
    out.mdefAdd = hardBase.mdefAdd * t;
    out.superbossRelax = hardBase.superbossRelax;
    out.persistenceFix = hardBase.persistenceFix;
    // Below 50% intensity (e.g. 3+ defeats on the same encounter in Dynamic Hard),
    // relax Absorb / Double-Cast / Reversa rules while keeping the Persistence fix.
    out.tacticalRules = hardBase.tacticalRules && (t >= 0.50f);
    return out;
}

// Reversa (CalcCategory 17): vanilla deals MaxHP - CurrentHP ignoring MGC_Def.
// Under Hard Mode tactical rules (Lv < 85 targets), apply MGC_Def and a 65% missing-HP factor.
inline double ScaleReversaDamage(double rawDmg, float targetMdef, int32_t targetLevel, bool tacticalRules) noexcept
{
    if (!tacticalRules || targetLevel >= 85 || rawDmg <= 0.0)
        return rawDmg;
    const double mdef = std::clamp(double(targetMdef), 0.0, 80.0);
    const double mdefFactor = std::clamp(1.0 - mdef / 100.0, 0.20, 1.0);
    return std::max(1.0, rawDmg * 0.65 * mdefFactor);
}

inline float ScaleDoubleCastSecondHit(float rawDmg, bool tacticalRules, int32_t targetLevel) noexcept
{
    if (!tacticalRules || targetLevel >= 85 || rawDmg <= 0.0f)
        return rawDmg;
    return std::max(1.0f, rawDmg * 0.75f);
}

struct DynamicStateSnapshot
{
    uint32_t globalIntensityPct = 100;
    int32_t lastFailBattleId = 0;
    uint32_t lastFailCount = 0;
};

class DynamicDirector
{
public:
    static constexpr uint32_t kMinGlobalPct = 50;
    static constexpr uint32_t kMaxGlobalPct = 100;

    void Load(uint32_t globalPct, int32_t lastFailBattleId, uint32_t lastFailCount)
    {
        globalIntensityPct_ = std::clamp(globalPct, kMinGlobalPct, kMaxGlobalPct);
        consecutiveWins_ = 0;
        encounterDeaths_.clear();
        lastFailBattleId_ = 0;
        lastFailCount_ = 0;
        if (lastFailBattleId > 0 && lastFailCount > 0)
        {
            encounterDeaths_[lastFailBattleId] = std::min(lastFailCount, 10u);
            lastFailBattleId_ = lastFailBattleId;
            lastFailCount_ = std::min(lastFailCount, 10u);
        }
    }

    static float PerEncounterCap(uint32_t deaths) noexcept
    {
        if (deaths <= 1) return 1.00f;
        if (deaths == 2) return 0.65f;
        if (deaths == 3) return 0.35f;
        return 0.10f;
    }

    uint32_t DeathsFor(int32_t battleId) const
    {
        const auto it = encounterDeaths_.find(battleId);
        return it == encounterDeaths_.end() ? 0u : it->second;
    }

    uint32_t GlobalIntensityPct() const noexcept { return globalIntensityPct_; }

    float EffectiveIntensity(Mode mode, int32_t battleId) const
    {
        if (mode == Mode::Normal) return 0.0f;
        if (mode == Mode::Hard) return 1.0f;
        const float global = float(globalIntensityPct_) / 100.0f;
        const float cap = PerEncounterCap(DeathsFor(battleId));
        return std::min(global, cap);
    }

    DynamicStateSnapshot OnDefeat(int32_t battleId)
    {
        consecutiveWins_ = 0;
        uint32_t deaths = 0;
        if (battleId > 0)
        {
            deaths = ++encounterDeaths_[battleId];
            lastFailBattleId_ = battleId;
            lastFailCount_ = std::min(deaths, 10u);
        }
        if (deaths >= 2 && globalIntensityPct_ > kMinGlobalPct)
            globalIntensityPct_ = std::max(kMinGlobalPct, globalIntensityPct_ - 10u);
        return Snapshot();
    }

    DynamicStateSnapshot OnVictory(int32_t battleId, bool hadBoss)
    {
        const bool firstTry = (DeathsFor(battleId) == 0);
        if (battleId > 0)
        {
            encounterDeaths_.erase(battleId);
            if (lastFailBattleId_ == battleId)
            {
                lastFailBattleId_ = 0;
                lastFailCount_ = 0;
            }
        }
        ++consecutiveWins_;
        if (hadBoss && firstTry)
        {
            globalIntensityPct_ = std::min(kMaxGlobalPct, globalIntensityPct_ + 10u);
            consecutiveWins_ = 0;
        }
        else if (consecutiveWins_ >= 3)
        {
            globalIntensityPct_ = std::min(kMaxGlobalPct, globalIntensityPct_ + 5u);
            consecutiveWins_ = 0;
        }
        return Snapshot();
    }

    DynamicStateSnapshot Snapshot() const noexcept
    {
        return {globalIntensityPct_, lastFailBattleId_, lastFailCount_};
    }

private:
    uint32_t globalIntensityPct_ = kMaxGlobalPct;
    uint32_t consecutiveWins_ = 0;
    int32_t lastFailBattleId_ = 0;
    uint32_t lastFailCount_ = 0;
    std::unordered_map<int32_t, uint32_t> encounterDeaths_;
};

// Prevents the Persistence (status 135) mid-battle equipment-swap reset exploit.
// Persistence stays consumed for the remainder of the character's current life,
// and resets naturally if the character actually dies (HP <= 0) and is revived,
// or when a new battle starts.
class PersistenceGuard
{
public:
    static constexpr size_t kMaxSlots = 16;

    void ResetBattle() noexcept
    {
        used_.fill(false);
        wasDead_.fill(false);
    }

    void OnConsumed(uint32_t slot) noexcept
    {
        if (slot < kMaxSlots)
            used_[slot] = true;
    }

    void ObserveHp(uint32_t slot, float hp) noexcept
    {
        if (slot >= kMaxSlots) return;
        if (hp <= 0.0f)
        {
            wasDead_[slot] = true;
        }
        else if (wasDead_[slot] && hp >= 1.0f)
        {
            wasDead_[slot] = false;
            used_[slot] = false;
        }
    }

    bool ShouldBlockRearm(uint32_t slot) const noexcept
    {
        return slot < kMaxSlots && used_[slot];
    }

private:
    std::array<bool, kMaxSlots> used_{};
    std::array<bool, kMaxSlots> wasDead_{};
};

inline float ScaleRoundedHp(float baseHp, float mult) noexcept
{
    if (baseHp <= 0.0f || mult <= 0.0f) return baseHp;
    return std::max(1.0f, std::round(baseHp * mult));
}
} // namespace hard_mode
