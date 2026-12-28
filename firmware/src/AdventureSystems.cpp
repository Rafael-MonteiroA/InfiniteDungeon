#include "AdventureSystems.h"
#include "Equipment.h"
#include "ItemEnchant.h"
#include <algorithm>
namespace dungeon {
bool createCharacter(Progress& p,uint32_t id) {
 if(p.classId || id<1 || id>3) return false;
 p.classId=id; return true;
}
bool selectCompanion(Progress& p,uint32_t id) {
 if(!p.classId || id>3 || (id && !(p.companionOwned & (1u<<(id-1))))) return false;
 p.companion=id; return true;
}
uint32_t findCompanion(const Progress& p) {
 if(!p.classId || (p.companionOwned&7u)==7u) return 0;
 if(p.rescueValid && p.rescueX==p.mapX && p.rescueY==p.mapY && p.rescueDeaths==p.deaths) return 0;
 uint32_t v=p.seed^(p.mapX*0x9e3779b9u)^(uint32_t(p.mapY)*0x85ebca6bu)^(p.deaths*0xc2b2ae35u)^0x4ca73b19u;
 v^=v>>16; v*=0x7feb352du; v^=v>>15; v*=0x846ca68bu; v^=v>>16;
 if(v%1000u!=0) return 0;
 unsigned missing[3]{},count=0;
 for(unsigned id=1;id<=3;id++) if(!(p.companionOwned&(1u<<(id-1)))) missing[count++]=id;
 return missing[(v/1000u)%count];
}
bool rescueCompanion(Progress& p,uint32_t id) {
 if(id<1 || id>3 || (p.companionOwned & (1u<<(id-1)))) return false;
 p.companionOwned|=1u<<(id-1);
 p.rescueValid=1; p.rescueX=p.mapX; p.rescueY=p.mapY; p.rescueDeaths=p.deaths;
 if(!p.companion) p.companion=id;
 return true;
}
bool isBoss(Kind k) {return k==Kind::King || k==Kind::Sovereign;}
float attackRange(const Progress& p) {return p.classId==3?(gearBonus(p,GearKind::Weapon)?37.f:34.f):19.f;}
uint32_t legendaryEffect(const Progress& p) {
 uint32_t id=p.equipped[0];
 for(const auto &g:p.gear) if(g.id && g.id==id && g.rarity>=4) return (g.id%2)?1:2;
 return 0;
}
bool hasRelic(const Progress& p,uint32_t family) {
 if(family>=3) return false;
 for(auto index:p.relicSlots) if(index && (index-1)/8==family && index<=24 && p.relics[index-1]) return true;
 return false;
}
uint32_t relicStrength(const Progress& p,uint32_t family) {
 uint32_t strength=0;
 for(auto index:p.relicSlots) if(index && index<=24 && (index-1)/8==family && p.relics[index-1])
  strength=std::max(strength,1+(index-1)%8);
 return strength;
}
bool equipRelic(Progress& p,uint32_t index,uint32_t slot) {
 if(slot>=3 || index>24) return false;
 if(index) {
  if(!p.relics[index-1]) return false;
  unsigned used=0;
  for(unsigned i=0;i<3;i++) if(i!=slot && p.relicSlots[i]==index) used++;
  if(used>=p.relics[index-1]) return false;
 }
 p.relicSlots[slot]=index; return true;
}
void awardRelic(Progress& p,uint32_t salt) {
 uint32_t v=p.seed ^ (salt*2654435761u) ^ (p.bossKills*2246822519u);
 v^=v>>16; v*=0x7feb352du; v^=v>>15; v*=0x846ca68bu; v^=v>>16;
 unsigned roll=v%10000;
 // Every special boss drops a relic, at least legendary.
 unsigned rarity=bossRarity(p,roll,true);
 auto &count=p.relics[((v>>16)%3)*8+rarity];
 if(count<UINT32_MAX) count++;
}
bool fuseGear(Progress& p,uint32_t a,uint32_t b,uint32_t c) {
 if(!p.essence||!a||!b||!c||a==b||a==c||b==c) return false;
 uint32_t ids[]={a,b,c}; Gear* pieces[3]{};
 for(unsigned i=0;i<3;i++) {
  if(hasItemMod(p,ids[i])) return false;
  for(auto id:p.equipped) if(id==ids[i]) return false;
  for(auto &g:p.gear) if(g.id==ids[i]) pieces[i]=&g;
  if(!pieces[i]) return false;
 }
 if(pieces[0]->rarity>=7 || pieces[0]->kind!=pieces[1]->kind || pieces[0]->kind!=pieces[2]->kind ||
    pieces[0]->rarity!=pieces[1]->rarity || pieces[0]->rarity!=pieces[2]->rarity) return false;
 Gear result={p.nextGearId++,pieces[0]->kind,pieces[0]->rarity+1,
              std::max(pieces[0]->power,pieces[0]->rarity+2)};
 for(auto id:ids)forgetItemMod(p,id);
 *pieces[0]=result; *pieces[1]={}; *pieces[2]={}; p.essence--; return true;
}
}
