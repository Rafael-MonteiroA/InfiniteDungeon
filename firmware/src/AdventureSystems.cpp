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
 if(id && p.companionMission[id-1])return false;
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
uint32_t companionLevel(const Progress& p,uint32_t id) {
 return id>=1 && id<=3?1+std::min(29u,p.companionXp[id-1]/40):0;
}
uint32_t companionStage(const Progress& p,uint32_t id) {
 uint32_t level=companionLevel(p,id);return level>=15?3:level>=5?2:1;
}
void trainCompanion(Progress& p,uint32_t id,uint32_t xp) {
 if(id<1 || id>3 || !(p.companionOwned&(1u<<(id-1))))return;
 auto &value=p.companionXp[id-1];value+=std::min(xp,1160u-std::min(1160u,value));
}
static bool ownsCompanion(const Progress& p,uint32_t id) {
 return id>=1 && id<=3 && (p.companionOwned&(1u<<(id-1)));
}
bool craftCompanionAccessory(Progress& p,uint32_t id,uint32_t accessory) {
 if(!ownsCompanion(p,id) || accessory<1 || accessory>3 || p.companionMaterials<3)return false;
 uint32_t bit=1u<<(accessory-1);
 if(p.companionAccessories[id-1]&bit)return false;
 p.companionMaterials-=3;p.companionAccessories[id-1]|=bit;return true;
}
bool equipCompanionAccessory(Progress& p,uint32_t id,uint32_t accessory) {
 if(!ownsCompanion(p,id) || accessory>3 || (accessory && !(p.companionAccessories[id-1]&(1u<<(accessory-1)))))return false;
 p.companionAccessory[id-1]=accessory;return true;
}
bool upgradeCompanionGear(Progress& p,uint32_t id) {
 if(!ownsCompanion(p,id) || !p.companionAccessory[id-1] || p.companionGear[id-1]>=3)return false;
 uint32_t cost=2*(p.companionGear[id-1]+1);
 if(p.companionMaterials<cost)return false;
 p.companionMaterials-=cost;p.companionGear[id-1]++;return true;
}
static uint32_t activeGear(const Progress& p) {
 return p.companion>=1 && p.companion<=3 && p.companionAccessory[p.companion-1]?p.companionGear[p.companion-1]:0;
}
static uint32_t activeAccessory(const Progress& p) {
 return p.companion>=1 && p.companion<=3?p.companionAccessory[p.companion-1]:0;
}
void companionPulse(Hero& h,const Progress& p) {
 uint32_t rank=activeGear(p),level=companionLevel(p,p.companion),accessory=activeAccessory(p);
 if(p.companion==1 || accessory==1) {
  float heal=(p.companion==1?3+level/3:0)+(accessory==1?3+rank*2:0);
  h.hp=std::min(h.maxHp,h.hp+heal);h.aura=1.2f;
 }
 if(p.companion==2 || accessory==2) {
  h.shield=std::max(h.shield,(p.companion==2?2.5f:0.f)+(accessory==2?1.f+rank*0.5f:0.f));
 }
}
uint32_t companionDamage(const Progress& p) {
 return p.companion==2?2+companionLevel(p,2)/5+activeGear(p):0;
}
uint32_t companionGold(const Progress& p) {
 return p.companion==3?2+companionLevel(p,3)/5+activeGear(p):0;
}
void companionChestBonus(Progress& p) {
 if(activeAccessory(p)!=3)return;
 uint32_t v=p.seed^(p.room*2654435761u)^(p.kills*2246822519u);
 v^=v>>16;v*=0x7feb352du;v^=v>>15;
 if(v%100<20+activeGear(p)*10) p.gold+=8;
}
bool setCompanionMission(Progress& p,uint32_t id,bool start) {
 if(!ownsCompanion(p,id))return false;
 auto &remaining=p.companionMission[id-1];
 if(start) {
  if(remaining)return false;
  remaining=5;if(p.companion==id)p.companion=0;
 } else {if(!remaining)return false;remaining=0;}
 return true;
}
void advanceCompanionMissions(Progress& p) {
 for(uint32_t id=1;id<=3;id++) {
  auto &remaining=p.companionMission[id-1];
  if(remaining && --remaining==0) {
   uint32_t reward=2+companionLevel(p,id)/5;
   p.companionMaterials+=std::min(reward,UINT32_MAX-p.companionMaterials);
   trainCompanion(p,id,20);
  }
 }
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
