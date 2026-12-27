#include "Equipment.h"
#include "Skills.h"
#include <algorithm>
namespace dungeon {
const char* gearName(uint32_t k) {
 static const char* names[]={"Weapon","Helmet","Armor","Boots","Accessory"};
 return k<GearSlots?names[k]:"Unknown";
}
const char* rarityName(uint32_t r) {
 static const char* names[]={"Common","Uncommon","Rare","Epic"};
 return r<4?names[r]:"Unknown";
}
bool awardGear(Progress& p,uint32_t salt) {
 for(auto &g:p.gear) if(!g.id) {
  uint32_t v=p.seed^(salt*2654435761u); v^=v>>16; v*=2246822519u; v^=v>>13;
  uint32_t roll=v%100;
  if(hasSkill(p,Skill::Fortune)) roll=std::min(99u,roll+10);
  uint32_t rarity=roll<55?0:roll<82?1:roll<96?2:3;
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
 if(!awardGear(p,p.nextGearId^(p.room*2654435761u))) return false;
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
