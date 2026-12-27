#pragma once
#include "GameTypes.h"
namespace dungeon {
bool awardGear(Progress&,uint32_t salt);
bool equipGear(Progress&,uint32_t id);
bool unequipGear(Progress&,uint32_t slot);
bool discardGear(Progress&,uint32_t id);
int gearBonus(const Progress&,GearKind);
const char* gearName(uint32_t kind);
const char* rarityName(uint32_t rarity);
}
