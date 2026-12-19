# Strategic Hard Mode & Dynamic Hard

*Lost Odyssey Recomp — PC Performance Edition* includes an optional **Hard Mode** and adaptive **Dynamic Hard** mode designed to smooth out *Lost Odyssey*’s difficulty curve across all four discs—fixing the Disc 2 and Disc 4 power-creep sag, curbing a few late-game party exploits, and keeping early Disc 1 walls and Lv 85+ superbosses fair.

> [!NOTE]
> The **Boss-specific tuning** table below contains light late-game enemy and boss names.

## Enabling Difficulty Modes

Open **Settings → Gameplay → Difficulty**. Changes take effect from the **next battle**—no restart required.

| Mode | Summary |
| :--- | :--- |
| **Normal** | Original Xbox 360 battle balance. All Hard Mode adjustments are completely bypassed. |
| **Hard** | Fixed `100%` intensity. Full level-curve scaling, boss tuning, and tactical anti-cheese rules stay active throughout the game (outside exempt fights and Lv 85+ superbosses). |
| **Dynamic Hard** | Starts at `100%` intensity and automatically eases back toward Normal if you wipe repeatedly on the same encounter, then climbs back up as you clear bosses cleanly or build a win streak. |

## Enemy Scaling by Level Bracket

The tables below show multipliers at **`100%` intensity** for every non-exempt enemy without a boss-specific override.

| Enemy Level | Progression | Enemy Type | HP Mult | Damage Mult | Speed Bonus | MDef Bonus | Anti-Cheese Rules |
| :---: | :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| **Lv ≤ 1** | Props / scripted units | All | `1.00×` | `1.00×` | `+0.0` | `+0` | Off |
| **Lv 2–21** | **Disc 1** — light bump on trash; keeps early walls fair | Regular | `1.20×` | `1.10×` | `+0.0` | `+0` | On |
| **Lv 2–21** | **Disc 1** — bosses | Boss / Sub-Boss | `1.10×` | `1.00×` | `+0.0` | `+0` | On |
| **Lv 22–31** | **Disc 2** — fixes the mid-game sag | Regular | `1.35×` | `1.20×` | `+1.0` | `+0` | On |
| **Lv 22–31** | **Disc 2** — bosses | Boss / Sub-Boss | `1.60×` | `1.20×` | `+1.0` | `+0` | On |
| **Lv 32–42** | **Disc 3** — balanced for a 5-member party + skill-linking | Regular | `1.45×` | `1.25×` | `+1.5` | `+0` | On |
| **Lv 32–42** | **Disc 3** — bosses | Boss / Sub-Boss | `1.65×` | `1.25×` | `+1.5` | `+0` | On |
| **Lv 43–55** | **Disc 4** — story & mid-optional bosses (counters Immortal power creep) | Regular | `1.55×` | `1.30×` | `+2.0` | `+0` | On |
| **Lv 43–55** | **Disc 4** — bosses | Boss / Sub-Boss | `1.85×` | `1.35×` | `+2.5` | `+0` | On |
| **Lv 56–84** | **Temple of Enlightenment** — light endgame polish only | All | `1.20×` | `1.10×` | `+1.5` | `+0` | On |
| **Lv 85+** | **Ultimate Superbosses & DLC** — vanilla stats & full player offense | All | `1.00×` | `1.00×` | `+0.0` | `+0` | **Off**\* |

*\*The Persistence equipment-swap exploit fix remains active whenever Difficulty is not set to Normal.*

```mermaid
xychart-beta
    title "HP Multiplier by Level Bracket (100% Intensity)"
    x-axis ["D1 (2-21)", "D2 (22-31)", "D3 (32-42)", "D4 (43-55)", "ToE (56-84)", "Super (85+)"]
    y-axis "HP Multiplier" 0.9 --> 2.0
    bar [1.20, 1.35, 1.45, 1.55, 1.20, 1.00]
    line [1.10, 1.60, 1.65, 1.85, 1.20, 1.00]
```
*Bars show regular enemies; the line shows default boss/sub-boss scaling before individual boss overrides.*

### How stats are adjusted
- **HP:** Rounded to the nearest whole number (`max(1, round(baseHP × hpMult))`).
- **Damage:** Applied directly to incoming enemy-to-player damage (physical, magic, skills, counters, and special attacks; minimum `1` damage). Enemy attack stats are not rewritten on the stat sheet.
- **Speed:** Added equally to both physical turn speed and magic cast speed, clamped to `1.0–24.0`.
- **Magic Defense:** Added only where explicitly listed below, clamped to `0–90`.

## Boss-Specific Tuning

Where vanilla stats stand out sharply from surrounding fights, explicit overrides replace the level bracket defaults:

| Disc | Boss / Enemy | HP Mult | Damage Mult | Speed Bonus | MDef Bonus | Why |
| :---: | :--- | :---: | :---: | :---: | :---: | :--- |
| 1 | **Grilgan** | `1.10×` | `1.00×` | `+0.0` | `+0` | Already fast against a 3-person early party |
| 1 | **Bogimoray** | `1.10×` | `1.00×` | `+0.0` | `+0` | Two back-to-back fights with Magic Drain and Paralysis |
| 1 | **Obsidian Tentacles** | `1.10×` | `1.00×` | `+0.0` | `+0` | Keeps an early multi-target Disc 1 wall fair |
| 2 | **Rough Queen** | `1.35×` | `1.15×` | `+1.0` | `+0` | Accounts for her scripted flee / Slot Seed threshold |
| 3 | **Dinozaoro** | `1.25×` | `1.05×` | `+1.0` | `+0` | Already very hard-hitting in vanilla (`20,160` HP, `1,008` Atk) |
| 4 | **Arthrosaurus** *(+ Royal Seal variants)* | `1.45×` | `1.15×` | `+1.5` | `+0` | Trimmed below the Disc 4 boss default to avoid bloat |
| 4 | **Holy Beast** | `1.60×` | `1.00×` | `+1.5` | `+0` | Keeps its scripted `9,999` wipe attack at vanilla damage |
| 4 | **Kakanas Heavy Tank / Support / Cannon** | `2.20×` | `1.35×` | `+2.5` | `+0` | Under-tuned vanilla HP (`~4,100–5,200`) |
| 4 | **General α & β** | `2.20×` | `1.35×` | `+2.5` | `+0` | Under-tuned vanilla HP (`4,050`) |
| 4 | **Final Boss Gongora** | `2.20×` | `1.40×` | `+3.0` | **`+20.0`** | Raises HP from `47,760` to `105,072`, speed `4.0 → 7.0`, and MDef `8.8% → 28.8%` |

## Exempt Fights & Superbosses

- **Always vanilla (`1.00×`, no anti-cheese rules):**
  - Prologue/tutorial encounters, scripted Disc 2 Gongora clash, and Final Gongora’s unkillable mirror fight.
  - Unkillable scripted enemies (opening Heavy Tank units and Final Gongora’s mirror) and `Lv ≤ 1` placeholder units.
- **Ultimate superbosses & DLC (`Lv 85+`, Immortal One, Seeker of the Deep / Killalon):**
  - Kept at **vanilla stats** (`1.00×` HP, damage, and speed).
  - Tactical anti-cheese rules are **turned off** so full late-game builds work as originally designed.
  - The **Persistence equipment-swap exploit fix** remains active.

## Anti-Cheese & Tactical Rules

Vanilla *Lost Odyssey* gives the party—especially Immortals—several ways to become practically unkillable or bypass boss mechanics altogether. Rather than bloating enemy HP into sponges to compensate, Hard Mode and Dynamic Hard curb the five biggest culprits on the **party side only** (enemy elemental absorptions and resistances are never changed, and **Normal** mode keeps everything vanilla).

| Rule | What Happens in Hard Mode | Active When |
| :--- | :--- | :--- |
| **Persistence swap fix** | Once spent, *Persistence* stays off for that life | Always when Difficulty ≠ Normal |
| **Elemental Absorb → Nullify** | Party elemental absorb blocks damage (`0`) instead of healing | Non-exempt, non-superboss, intensity `≥ 50%` |
| **Absorb Attack** | Proc rate lowered from `30%` → **`15%`** (party only) | Same as above |
| **Absorb Magic** | Proc rate lowered from `30%` → **`15%`** (party only) | Same as above |
| **Reversa** | `65%` of missing HP, mitigated by target MDef (min `1` dmg) | Same as above, targets `Lv < 85` |
| **Double-Cast** | Second non-physical cast deals **`75%`** damage (min `1` dmg) | Same as above, targets `Lv < 85` |

### What each rule prevents

- **Persistence equipment-swap exploit:** *Persistence* is supposed to save a character from a fatal blow at `1 HP` once per life. Because the Xbox 360 game re-evaluates passive skills whenever you swap gear or rings mid-battle, a player sitting at `1 HP` could immediately **re-arm *Persistence* infinitely** without ever dying or spending a revival turn—making the party functionally immortal. Hard Mode remembers that *Persistence* was consumed and blocks it from re-arming until you actually die (`0 HP`) and are revived, or enter a new battle.
- **Elemental Absorb turning bosses into free heals:** Equipping matching elemental absorb skills turns a boss’s signature elemental attacks and AoEs into **full party-wide healing**, erasing the threat and removing the need to heal. Hard Mode downgrades party elemental absorption to **Nullify** (`0` damage, no heal). Counter-building against a boss’s element is still strongly rewarded—you completely ignore that hit—without letting the boss heal your team for you.
- **Absorb Attack & Absorb Magic RNG sustain:** Underneath the vague in-game description (“occasionally absorbs”), both skills secretly roll a flat **`30%`** chance to convert incoming hits into HP recovery—nearly 1 in 3 attacks heals you instead of dealing damage. Paired together on Immortals, they absorb enough pressure through sheer RNG to sideline healing turns. Hard Mode halves both rates to **`15%`**, keeping them worthwhile defensive passives rather than passive auto-healing.
- **Reversa true-damage nukes:** *Reversa* deals `Max HP − Current HP` while **completely ignoring magic defense**. Leaving a high-HP Immortal near `1 HP` lets you fire off massive unmitigated damage every turn regardless of a boss’s defenses, skipping phases and deleting story fights in a turn or two. Hard Mode trims it to `65%` and respects the target’s **Magic Defense** (clamped to `0–80%`), keeping it a strong high-risk tool without trivializing bosses:

  $$\text{damage} = \max\!\left(1,\; \text{rawDamage} \times 0.65 \times \left(1 - \frac{\min(\max(\text{MDef}, 0), 80)}{100}\right)\right)$$

  *(For example, against Final Gongora’s buffed `28.8%` MDef, a `9,000` raw Reversa deals `4,165` damage instead of `9,000`.)*
- **Double-Cast burst scaling:** Firing two full-power spells per turn effectively doubles caster output (`200%`), letting late-game setups burst right through boss HP pools even after stat buffs. Hard Mode lowers the second non-physical cast to **`75%`** damage (`175%` total per turn)—still a major DPS spike, just less likely to erase bosses before they get to act.

> [!TIP]
> **Lv 85+ superbosses keep full offense:** Against Immortal One and Seeker of the Deep (Killalon), all tactical rules except the *Persistence* swap fix turn off automatically so endgame builds work at full vanilla strength.

## How Dynamic Hard Adapts

Dynamic Hard tracks two numbers: a **global intensity** (`50%–100%`, starting at `100%`) and your **defeat count on the current encounter**. Each fight uses the lower of the two:

$$\text{effectiveIntensity} = \min(\text{globalIntensity},\; \text{encounterCap})$$

### Per-Encounter Relief (Same Battle)

| Defeats on This Battle | Encounter Cap | Stat Scaling | Anti-Cheese Rules | Persistence Fix |
| :---: | :---: | :--- | :---: | :---: |
| `0` or `1` | **`100%`** | Full Hard Mode scaling (up to global intensity) | On *(if effective ≥ 50%)* | On |
| `2` | **`65%`** | 65% of the bonus above vanilla | On *(if effective ≥ 50%)* | On |
| `3` | **`35%`** | 35% of the bonus above vanilla | **Off** | On |
| `4+` | **`10%`** | 10% of the bonus above vanilla | **Off** | On |

Stat bonuses blend linearly toward `1.00×`—for example, a Disc 3 boss (`1.65×` HP base) at `65%` intensity spawns at `1 + 0.65 × 0.65 = 1.4225×` HP.

### Global Intensity Drift
- **Defeat (2nd+ wipe on the same battle):** Lowers global intensity by **`−10%`** (minimum **`50%`**) and resets your win streak.
- **Victory:** Clears the defeat counter for that battle.
  - **First-try boss/sub-boss win:** **`+10%`** global intensity (maximum `100%`) and resets the streak.
  - **3 consecutive wins:** **`+5%`** global intensity (maximum `100%`) and resets the streak.

The Settings help text for **Dynamic Hard** displays your current global intensity percentage.

## Settings Persistence

Dynamic Hard stores its state in `settings.ini` alongside `difficulty`:

| Key | Purpose |
| :--- | :--- |
| `difficulty` | `0` = Normal, `1` = Hard, `2` = Dynamic Hard |
| `dynamic_hard_intensity` | Current global intensity (`50–100`) |
| `dynamic_hard_last_fail_battle` | Most recently failed battle ID (`0` when cleared) |
| `dynamic_hard_last_fail_count` | Defeats recorded on that battle (capped at `10`) |

Within a single play session, defeats are tracked independently for every battle ID. Across restarts, the most recently failed battle ID and defeat count are remembered, and your win streak resets to `0`.

---

<details>
<summary><strong>Technical details (for contributors &amp; modders)</strong></summary>

### Resolution order
1. Skip if mode is `Normal`.
2. Skip if enemy level `≤ 1` (`baseLevel + bonusLevel`, clamped `0–99`), exempt battle ID, or exempt enemy ID.
3. If superboss (`Lv ≥ 85`, `EID 239`, or `EID ≥ 381`): keep `1.00×` stats, `tacticalRules = false`, `persistenceFix = true`.
4. Check named boss `enemyId` override; otherwise fall back to the level bracket (using race flags `0x8000` boss / `0x4000` sub-boss).
5. Blend stats by Dynamic Hard `effectiveIntensity`; disable `tacticalRules` when blended intensity `< 50%` while keeping `persistenceFix` enabled.

### Exempt & override IDs
- **Exempt battle IDs:** `0`, `1`, `2`, `93`, `255`, `359`, `360`, `367`, `368`
- **Exempt enemy IDs:** `20`, `21`, `22`, `279`
- **Override enemy IDs:** Grilgan `32`, Bogimoray `42`, Obsidian Tentacles `285–288`, Rough Queen `93`, Dinozaoro `115`, Arthrosaurus `195` / `308–311`, Holy Beast `209`, Kakanas `196` / `197` / `297`, General α/β `257` / `349`, Final Gongora `280`
- **Superboss IDs:** Immortal One `239`, DLC `381+` (plus any `Lv ≥ 85` enemy)

### Runtime hooks & source files
- Pure policy logic: `LostOdysseyRecomp/patches/hard_mode_policy.h`
- Runtime hooks & battle lifecycle: `LostOdysseyRecomp/patches/hard_mode.h`, `LostOdysseyRecomp/patches/hard_mode.cpp`
  - `sub_82AC3820` — enemy stat initialization (HP, speed, MDef)
  - `sub_82AC9618` — unified damage choke point (enemy damage scaling, Reversa, Double-Cast)
  - `sub_82B2B468` & `sub_82AC0888` — Persistence consume observer & passive re-apply guard
  - `sub_82B09470` — Elemental Absorb (`8`) → Nullify (`7`)
  - `sub_82B1FF20` & `sub_82B09258` — Absorb Attack / Absorb Magic `30% → 15%`
- Lifecycle wiring: `LostOdysseyRecomp/patches/encounter_defer.cpp`, `LostOdysseyRecomp/debug/battle_menu.cpp`
- Settings UI & persistence: `LostOdysseyRecomp/settings/menu.h`, `LostOdysseyRecomp/settings/menu.cpp`, `LostOdysseyRecomp/settings/config.h`, `LostOdysseyRecomp/settings/config.cpp`
- Policy unit tests: `tools/tests/hard_mode_test.cpp` (`LoHardModeTest`)

</details>
