#pragma once
#include "GameTypes.h"
namespace dungeon {
bool inventoryHasSpace(const Progress&);
uint32_t bossRarity(const Progress&,uint32_t roll,bool relic);
bool autoWorkshop(Progress&);
bool awardGear(Progress&,uint32_t salt,bool applyFilter=true);
bool canAwardGear(const Progress&,uint32_t salt);
bool setAutoDiscard(Progress&,uint32_t mask,bool includeBoss,bool purgeExisting);
void setAutoGear(Progress&,bool enabled);
const char* classGearName(uint32_t classId,uint32_t kind);
bool equipGear(Progress&,uint32_t id);
bool unequipGear(Progress&,uint32_t slot);
bool discardGear(Progress&,uint32_t id);
constexpr uint32_t PotionPrice=12, GearPrice=35, MaxGearPower=10, MaxPotions=99;
bool awardBossLoot(Progress&,uint32_t floor);
bool claimBossLoot(Progress&);
bool exchangePortalReward(Progress&);
bool attunePortal(Progress&);
uint32_t upgradePrice(const Gear&);
// Combat power includes the intrinsic bonus of high-rarity equipment.
uint32_t effectivePower(const Gear&);
bool buyPotion(Progress&);
uint32_t buyMaxPotions(Progress&);
bool buyGear(Progress&);
bool upgradeGear(Progress&,uint32_t id); uint32_t upgradeGearMax(Progress&,uint32_t id);
int gearBonus(const Progress&,GearKind);
const char* gearName(uint32_t kind);
const char* rarityName(uint32_t rarity);
}
