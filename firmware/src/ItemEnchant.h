#pragma once
#include "GameTypes.h"
namespace dungeon {
struct ItemDetails { ItemStat affix=ItemStat::None,gem=ItemStat::None; uint32_t set=0; };
struct ItemBonuses {
 uint32_t values[static_cast<unsigned>(ItemStat::Count)]{};
 uint32_t get(ItemStat stat) const {return values[static_cast<unsigned>(stat)];}
};
const char* itemStatName(ItemStat);
const char* itemSetName(uint32_t);
ItemStat allowedStat(uint32_t kind,uint32_t choice);
bool validItemStat(uint32_t kind,ItemStat);
ItemDetails itemDetails(const Progress&,const Gear&);
ItemBonuses equipmentBonuses(const Progress&);
uint32_t forgeChance(uint32_t rarity,bool gem);
uint32_t potionHealing(const Progress&);
// Returns -1 for an invalid request, 0 for a failed roll, 1 for success.
int forgeItem(Progress&,uint32_t id,uint32_t choice,bool gem);
void forgetItemMod(Progress&,uint32_t id);
bool hasItemMod(const Progress&,uint32_t id);
}
