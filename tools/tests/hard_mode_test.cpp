#include <patches/hard_mode_policy.h>
#include <cassert>
#include <cmath>
#include <cstdio>

namespace
{
bool Near(double a, double b, double eps = 1e-3)
{
    return std::fabs(a - b) <= eps;
}
}

int main()
{
    using namespace hard_mode;

    // 1. Exemptions: prologue/scripted battles, unkillable Gongora mirror (279), Lv 1 props.
    assert(Near(ComputeHardBase({1, 20, 15, 0, false}).hpMult, 1.0));
    assert(Near(ComputeHardBase({2, 20, 15, 0, false}).hpMult, 1.0));
    assert(Near(ComputeHardBase({93, 104, 29, kRaceBossMask, false}).hpMult, 1.0));
    assert(Near(ComputeHardBase({255, 279, 52, kRaceBossMask, false}).hpMult, 1.0));
    assert(Near(ComputeHardBase({256, 279, 52, kRaceBossMask, false}).hpMult, 1.0));
    assert(Near(ComputeHardBase({50, 999, 1, 0, true}).hpMult, 1.0));

    // 2. Disc 1 walls stay fair (Grilgan = 32, Bogimoray = 42).
    {
        const auto grilgan = ComputeHardBase({13, 32, 13, kRaceBossMask, false});
        assert(Near(grilgan.hpMult, 1.10) && Near(grilgan.dmgMult, 1.00) && Near(grilgan.speedAdd, 0.0));
        assert(grilgan.tacticalRules && grilgan.persistenceFix);

        const auto bogimoray = ComputeHardBase({29, 42, 17, kRaceBossMask, false});
        assert(Near(bogimoray.hpMult, 1.10) && Near(bogimoray.dmgMult, 1.00));

        const auto disc1Trash = ComputeHardBase({10, 15, 10, 0, true});
        assert(Near(disc1Trash.hpMult, 1.20) && Near(disc1Trash.dmgMult, 1.10));
    }

    // 3. Disc 2 sag boost + Rough Queen cap (EID 93).
    {
        const auto oldSorc = ComputeHardBase({75, 87, 26, kRaceBossMask, false});
        assert(Near(oldSorc.hpMult, 1.60) && Near(oldSorc.dmgMult, 1.20) && Near(oldSorc.speedAdd, 1.0));

        const auto roughQueen = ComputeHardBase({81, 93, 27, kRaceBossMask, false});
        assert(Near(roughQueen.hpMult, 1.35) && Near(roughQueen.dmgMult, 1.15));
    }

    // 4. Disc 3 ramp + Dinozaoro trim (EID 115).
    {
        const auto livingIce = ComputeHardBase({137, 143, 35, kRaceBossMask, false});
        assert(Near(livingIce.hpMult, 1.65) && Near(livingIce.dmgMult, 1.25) && Near(livingIce.speedAdd, 1.5));

        const auto dino = ComputeHardBase({106, 115, 32, kRaceBossMask, false});
        assert(Near(dino.hpMult, 1.25) && Near(dino.dmgMult, 1.05));
    }

    // 5. Disc 4 story & Final Gongora (EID 280), Holy Beast (209), Kakanas (196).
    {
        const auto gongora = ComputeHardBase({256, 280, 52, kRaceBossMask, false});
        assert(Near(gongora.hpMult, 2.20) && Near(gongora.dmgMult, 1.40) && Near(gongora.speedAdd, 3.0) && Near(gongora.mdefAdd, 20.0));
        assert(Near(ScaleRoundedHp(47760.0f, gongora.hpMult), 105072.0));

        const auto holyBeast = ComputeHardBase({208, 209, 48, kRaceBossMask, false});
        assert(Near(holyBeast.hpMult, 1.60) && Near(holyBeast.dmgMult, 1.00));

        const auto kakanas = ComputeHardBase({195, 196, 44, kRaceBossMask, false});
        assert(Near(kakanas.hpMult, 2.20));
    }

    // 6. Temple of Enlightenment (Lv 56-84) light polish; Lv 85+ Superbosses (Immortal 239 / DLC 381) stay 1.0x.
    {
        const auto fu = ComputeHardBase({233, 237, 80, kRaceBossMask, false});
        assert(Near(fu.hpMult, 1.20) && Near(fu.dmgMult, 1.10));

        const auto immortal = ComputeHardBase({304, 239, 99, kRaceBossMask, false});
        assert(Near(immortal.hpMult, 1.00) && Near(immortal.dmgMult, 1.00));
        assert(immortal.superbossRelax && !immortal.tacticalRules && immortal.persistenceFix);

        const auto dlc = ComputeHardBase({395, 381, 90, kRaceBossMask, false});
        assert(Near(dlc.hpMult, 1.00) && dlc.superbossRelax && !dlc.tacticalRules);
    }

    // 7. Dynamic Hard director: 1st death stays 100%, 2nd -> 65%, 3rd -> 35% (relaxes tactical rules), 4th -> 10%.
    {
        DynamicDirector dir;
        dir.Load(100, 0, 0);
        assert(Near(dir.EffectiveIntensity(Mode::Normal, 137), 0.0));
        assert(Near(dir.EffectiveIntensity(Mode::Hard, 137), 1.0));
        assert(Near(dir.EffectiveIntensity(Mode::DynamicHard, 137), 1.0));

        dir.OnDefeat(137); // 1st defeat: still 100%
        assert(dir.DeathsFor(137) == 1 && dir.GlobalIntensityPct() == 100);
        assert(Near(dir.EffectiveIntensity(Mode::DynamicHard, 137), 1.0));

        dir.OnDefeat(137); // 2nd defeat: per-encounter cap 65%, global 90%
        assert(dir.DeathsFor(137) == 2 && dir.GlobalIntensityPct() == 90);
        assert(Near(dir.EffectiveIntensity(Mode::DynamicHard, 137), 0.65));
        const auto b2 = BlendScaling(ComputeHardBase({137, 143, 35, kRaceBossMask, false}), 0.65f);
        assert(b2.tacticalRules && b2.persistenceFix && Near(b2.hpMult, 1.0 + 0.65 * 0.65));

        dir.OnDefeat(137); // 3rd defeat: cap 35%, global 80%, tactical rules relax
        assert(dir.DeathsFor(137) == 3 && dir.GlobalIntensityPct() == 80);
        assert(Near(dir.EffectiveIntensity(Mode::DynamicHard, 137), 0.35));
        const auto b3 = BlendScaling(ComputeHardBase({137, 143, 35, kRaceBossMask, false}), 0.35f);
        assert(!b3.tacticalRules && b3.persistenceFix);

        dir.OnDefeat(137); // 4th defeat: cap 10%, global 70%
        assert(Near(dir.EffectiveIntensity(Mode::DynamicHard, 137), 0.10));
        assert(dir.GlobalIntensityPct() == 70);

        // Victory clears encounter deaths; next 3 wins or a 1st-try boss win ramps back up.
        dir.OnVictory(137, true);
        assert(dir.DeathsFor(137) == 0);
        assert(dir.GlobalIntensityPct() == 70); // wasn't first-try, so no +10% jump
        dir.OnVictory(150, true);               // first-try boss win -> +10%
        assert(dir.GlobalIntensityPct() == 80);
        dir.OnVictory(10, false);
        dir.OnVictory(11, false);
        dir.OnVictory(12, false);               // 3 consecutive wins -> +5%
        assert(dir.GlobalIntensityPct() == 85);
    }

    // 8. Persistence swap-exploit guard.
    {
        PersistenceGuard pg;
        assert(!pg.ShouldBlockRearm(0));
        pg.OnConsumed(0);
        assert(pg.ShouldBlockRearm(0));          // gear swap at 1 HP stays blocked!
        pg.ObserveHp(0, 1.0f);
        assert(pg.ShouldBlockRearm(0));
        pg.ObserveHp(0, 0.0f);                   // actually died
        pg.ObserveHp(0, 500.0f);                 // revived -> Persistence resets!
        assert(!pg.ShouldBlockRearm(0));
    }

    // 9. Reversa & Double-Cast scaling.
    {
        assert(Near(ScaleReversaDamage(9000.0, 28.8f, 52, true), 9000.0 * 0.65 * (1.0 - 0.288), 1.0));
        assert(Near(ScaleReversaDamage(9000.0, 28.8f, 99, true), 9000.0)); // Lv 99 superboss untouched
        assert(Near(ScaleDoubleCastSecondHit(2000.0f, true, 52), 1500.0));
        assert(Near(ScaleDoubleCastSecondHit(2000.0f, true, 90), 2000.0));
    }

    std::puts("PASS: Hard Mode & Dynamic Hard policy tests");
    return 0;
}
