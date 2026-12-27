#pragma once
#include "GameTypes.h"
namespace dungeon {
constexpr unsigned AppearanceCount=4;
const char* appearanceName(unsigned);
const char* appearanceRequirement(unsigned);
bool appearanceUnlocked(const Progress&,unsigned);
bool selectAppearance(Progress&,unsigned);
}