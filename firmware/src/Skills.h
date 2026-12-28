#pragma once
#include "GameTypes.h"
namespace dungeon {
enum class Skill : uint8_t {
 Critical, Power, Iron, Regen, Fleet, Dash, Treasure, Lucky,
 Precision, Execution, Fury, DoubleStrike, Fortitude, Ward, SecondWind, Bulwark,
 Sprint, Pathfinder, Quickstep, Skirmisher, Scavenger, Alchemist, Prospector, Fortune,
 Slayer, BattleRhythm, RoyalGuard, Vitality, Warpath, TrapMaster, Merchant, Herbalist,
 Tempered, Kingslayer, CriticalMaster, LastStand, IronHeart, SteelSkin, Restoration, ElixirMaster,
 SwiftPath, BattleSprint, DesperateSpeed, Windwalk, SecretHunt, CosmicHunt, SecretMastery, CosmicMastery, Count
};
struct SkillDefinition { const char* name; const char* description; uint32_t level; int prerequisite; unsigned branch; };
const SkillDefinition& skillDefinition(unsigned index);
bool hasSkill(const Progress&,Skill);
unsigned availablePoints(const Progress&);
bool unlockSkill(Progress&,unsigned index);
bool autoSpendSkills(Progress&);
const char* biomeName(Biome);
}
