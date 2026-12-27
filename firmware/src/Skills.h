#pragma once
#include "GameTypes.h"
namespace dungeon {
enum class Skill : uint8_t { Critical, Power, Iron, Regen, DoubleJump, Dash, Treasure, Lucky, Count };
struct SkillDefinition { const char* name; const char* description; uint32_t level; int prerequisite; };
const SkillDefinition& skillDefinition(unsigned index);
bool hasSkill(const Progress&,Skill);
unsigned availablePoints(const Progress&);
bool unlockSkill(Progress&,unsigned index);
const char* biomeName(Biome);
}