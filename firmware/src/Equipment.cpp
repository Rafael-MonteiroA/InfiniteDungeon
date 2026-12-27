#include "Equipment.h"
#include "Skills.h"
#include <algorithm>
namespace dungeon {
const char* gearName(uint32_t k) {
 static const char* names[]={"Weapon","Helmet","Armor","Boots","Accessory"};
 return k<GearSlots?names[k]:"Unknown";
}
const char* rarityName(uint32_t r) {
 static const char* names[]={"Common","Uncommon","Rare","Epic","Legendary","Mythic","Secret","Cosmic"};
 return r<8?names[r]:"Unknown";
}
static bool filtered(const Progress& p,uint32_t rarity) {
 return rarity<8 && (p.autoDiscardMask & (1u<<rarity));
}
bool setAutoDiscard(Progress& p,uint32_t mask,bool includeBoss,bool purgeExisting) {
 if(mask>255u) return false;
 p.autoDiscardMask=mask; p.autoDiscardBoss=includeBoss?1u:0u;
 if(purgeExisting) for(auto &g:p.gear) {
  if(g.id && filtered(p,g.rarity) && discardGear(p,g.id)) p.autoDiscarded++;
 }
 return true;
}
bool claimBossLoot(Progress& p) {
 bool changed=false;
 while(p.pendingBossLoot.id) {
  Gear* slot=nullptr; for(auto &g:p.gear) if(!g.id) {slot=&g;break;}
  if(!slot) break;
  *slot=p.pendingBossLoot; p.pendingBossLoot={}; changed=true;
  for(auto &queued:p.queuedBossLoot) if(queued.id) {
   p.pendingBossLoot=queued; queued={}; break;
  }
 }
 return changed;
}
bool awardBossLoot(Progress& p,uint32_t floor) {
 uint32_t v=p.seed^(floor*2654435761u)^(p.deaths*2246822519u)^(p.bossKills*3266489917u);
 v^=v>>16; v*=0x7feb352du; v^=v>>15; v*=0x846ca68bu; v^=v>>16;
 uint32_t roll=v%10000;
 // Boss drops: 0.1% cosmic, 1.9% secret, 10% mythic, 35% legendary, 53% epic.
 uint32_t rarity=roll<10?7:roll<200?6:roll<1200?5:roll<4700?4:3;
 if(p.autoDiscardBoss && filtered(p,rarity)) {p.autoDiscarded++;return true;}
 Gear reward={p.nextGearId++,(v>>12)%GearSlots,rarity,rarity+1};
 if(!p.pendingBossLoot.id) p.pendingBossLoot=reward;
 else {
  bool stored=false;
  for(auto &queued:p.queuedBossLoot) if(!queued.id) {queued=reward;stored=true;break;}
  // Keep the expedition moving even if all eight reserve slots are occupied.
  if(!stored) {p.gold+=50+rarity*25;return true;}
 }
 claimBossLoot(p);
 return true;
}
static uint32_t gearRoll(const Progress& p,uint32_t salt) {
 uint32_t v=p.seed^(salt*2654435761u); v^=v>>16; v*=2246822519u; v^=v>>13; return v;
}
static uint32_t gearRarity(const Progress& p,uint32_t v) {
 uint32_t roll=v%100;
 if(hasSkill(p,Skill::Fortune)) roll=std::min(99u,roll+10);
 return roll<55?0:roll<82?1:roll<96?2:3;
}
bool canAwardGear(const Progress& p,uint32_t salt) {
 if(filtered(p,gearRarity(p,gearRoll(p,salt)))) return true;
 for(const auto &g:p.gear) if(!g.id) return true;
 return false;
}
bool awardGear(Progress& p,uint32_t salt,bool applyFilter) {
 uint32_t v=gearRoll(p,salt),rarity=gearRarity(p,v);
 if(applyFilter && filtered(p,rarity)) {p.autoDiscarded++;return true;}
 for(auto &g:p.gear) if(!g.id) {
  g={p.nextGearId++, (v>>8)%GearSlots, rarity, 1+rarity};
  return true;
 } return false;
}
bool equipGear(Progress& p,uint32_t id) {
 if(!id) return false;
 for(const auto &g:p.gear) if(g.id==id && g.kind<GearSlots) {p.equipped[g.kind]=id; return true;}
 return false;
}
bool unequipGear(Progress& p,uint32_t slot) {
 if(slot>=GearSlots) return false;
 p.equipped[slot]=0; return true;
}
bool discardGear(Progress& p,uint32_t id) {
 if(!id) return false;
 for(auto equipped:p.equipped) if(equipped==id) return false;
 for(auto &g:p.gear) if(g.id==id) { g={}; return true; }
 return false;
}
uint32_t upgradePrice(const Gear& g) {
 return g.id && g.power<MaxGearPower ? g.power*15+g.rarity*5 : 0;
}
bool buyPotion(Progress& p) {
 if(p.gold<PotionPrice || p.potions>=MaxPotions) return false;
 p.gold-=PotionPrice; p.potions++; return true;
}
bool buyGear(Progress& p) {
 if(p.gold<GearPrice) return false;
 if(!awardGear(p,p.nextGearId^(p.room*2654435761u),false)) return false;
 p.gold-=GearPrice; return true;
}
bool upgradeGear(Progress& p,uint32_t id) {
 if(!id) return false;
 for(auto &g:p.gear) if(g.id==id) {
  uint32_t cost=upgradePrice(g);
  if(!cost || p.gold<cost) return false;
  p.gold-=cost; g.power++; return true;
 }
 return false;
}
int gearBonus(const Progress& p,GearKind kind) {
 auto k=static_cast<uint32_t>(kind); if(k>=GearSlots || !p.equipped[k]) return 0;
 for(const auto &g:p.gear) if(g.id==p.equipped[k] && g.kind==k) return int(g.power);
 return 0;
}
}
