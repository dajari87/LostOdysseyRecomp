#pragma once
#include <cstdint>

namespace hard_mode
{
// Called from patches/encounter_defer.cpp (sub_828278A0 / sub_82828698).
void NoteBattleRequest(uint32_t caller, uint32_t battleId);
void NoteBattleSlotOverwrite();

// Called from debug/battle_menu.cpp (sub_8238A640) on the guest game thread.
void OnBattleTick(uint8_t* base, uint32_t core, uint32_t phase, uint32_t battleNumber);

// Current Dynamic Hard global intensity percent (50..100) for Settings UI display.
uint32_t CurrentDynamicIntensityPct();
} // namespace hard_mode
