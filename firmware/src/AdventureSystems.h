#pragma once
#include "GameTypes.h"
namespace dungeon {
bool createCharacter(Progress&,uint32_t classId);
bool selectCompanion(Progress&,uint32_t id);
uint32_t findCompanion(const Progress&);
bool rescueCompanion(Progress&,uint32_t id);
uint32_t companionLevel(const Progress&,uint32_t id);
uint32_t companionStage(const Progress&,uint32_t id);
void trainCompanion(Progress&,uint32_t id,uint32_t xp);
bool craftCompanionAccessory(Progress&,uint32_t id,uint32_t accessory);
bool equipCompanionAccessory(Progress&,uint32_t id,uint32_t accessory);
bool upgradeCompanionGear(Progress&,uint32_t id);
void companionPulse(Hero&,const Progress&);
uint32_t companionDamage(const Progress&);
uint32_t companionGold(const Progress&);
void companionChestBonus(Progress&);
bool setCompanionMission(Progress&,uint32_t id,bool start);
void advanceCompanionMissions(Progress&);
bool equipRelic(Progress&,uint32_t index,uint32_t slot);
bool hasRelic(const Progress&,uint32_t family);
uint32_t relicStrength(const Progress&,uint32_t family);
void awardRelic(Progress&,uint32_t salt);
// Fuse three unequipped pieces of the same kind and rarity into the next rarity.
bool fuseGear(Progress&,uint32_t a,uint32_t b,uint32_t c);
bool isBoss(Kind);
float attackRange(const Progress&);
uint32_t legendaryEffect(const Progress&); // 0 none, 1 leech, 2 frost
}
