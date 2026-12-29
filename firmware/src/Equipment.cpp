#include "Equipment.h"
#include "Skills.h"
#include "AdventureSystems.h"
#include "ItemEnchant.h"
#include <algorithm>
namespace dungeon {
const char* gearName(uint32_t k) {
 static const char* names[]={"Weapon","Helmet","Armor","Boots","Accessory"};
 return k<GearSlots?names[k]:"Unknown";
}
const char* classGearName(uint32_t c,uint32_t k) {
 static const char* names[3][5]={
  {"Espada","Elmo de guerreiro","Couraça","Grevas","Insígnia de guerra"},
  {"Adagas","Capuz de assassino","Armadura de sombras","Botas furtivas","Selo do assassino"},
  {"Cajado","Chapéu arcano","Túnica arcana","Botas arcanas","Talismã arcano"}
 };
 return c>=1 && c<=3 && k<5?names[c-1][k]:gearName(k);
}
uint32_t effectivePower(const Gear& g) {
 if(!g.id || g.rarity>=8) return 0;
 static constexpr uint32_t bonus[]={0,0,0,0,0,5,9,13};
 return std::min(MaxGearPower,std::max(1u,g.power))+bonus[g.rarity];
}
static uint32_t itemScore(const Progress& p,const Gear& g) {
 if(!g.id)return 0;
 auto d=itemDetails(p,g);uint32_t score=effectivePower(g)*4+(d.gem!=ItemStat::None?2*(g.rarity+1):0);
 if(d.set) {
  score+=1;
  for(const auto &other:p.gear) if(other.id && other.kind!=g.kind && other.kind<GearSlots &&
     p.equipped[other.kind]==other.id && itemDetails(p,other).set==d.set) score+=4;
 }
 return score;
}
// Compare combat power, sockets and matching equipped sets.
static bool better(const Progress& p,const Gear& a,const Gear& b) {
 if(!b.id)return true;
 auto sa=itemScore(p,a),sb=itemScore(p,b);
 return sa>sb || (sa==sb && a.rarity>b.rarity);
}
static bool filtered(const Progress& p,uint32_t rarity) {
 return rarity<8 && (p.autoDiscardMask & (1u<<rarity));
}
static bool filterReservedBossLoot(Progress& p) {
 bool changed=false;
 if(p.pendingBossLoot.id && filtered(p,p.pendingBossLoot.rarity)) {
  p.pendingBossLoot={};p.autoDiscarded++;changed=true;
 }
 for(auto &g:p.queuedBossLoot) if(g.id && filtered(p,g.rarity)) {g={};p.autoDiscarded++;changed=true;}
 if(!p.pendingBossLoot.id) for(auto &g:p.queuedBossLoot) if(g.id) {p.pendingBossLoot=g;g={};changed=true;break;}
 return changed;
}
bool inventoryHasSpace(const Progress& p) {
 for(const auto &g:p.gear) if(!g.id)return true;
 return p.gear.size()<inventoryCapacity(p.level);
}
static Gear* vacantGear(Progress& p) {
 for(auto &g:p.gear) if(!g.id)return &g;
 size_t capacity=inventoryCapacity(p.level);
 if(p.gear.size()>=capacity)return nullptr;
 p.gear.resize(std::min(capacity,p.gear.size()+size_t(GearCapacity)));
 return &p.gear[p.gear.size()-1];
}
static void receiveAutomatic(Progress& p,Gear item) {
 if(!item.id || item.kind>=GearSlots) return;
 Gear current{};
 for(const auto &g:p.gear) if(g.id && g.id==p.equipped[item.kind]) {current=g;break;}
 bool equip=better(p,item,current);
 unsigned matching=0;
 for(const auto &g:p.gear) if(g.id && g.kind==item.kind && g.rarity==item.rarity &&
    g.id!=p.equipped[item.kind])matching++;
 // Keep matching pieces for fusion even while waiting for essence.
 if(!equip && !hasItemMod(p,item.id) && (item.rarity>=7 || matching>=3)) {p.autoDiscarded++;return;}
 Gear* slot=vacantGear(p);
 if(!slot && equip) {
  Gear* worst=nullptr;
  for(auto &g:p.gear) if(g.id && !hasItemMod(p,g.id) && g.kind<GearSlots && p.equipped[g.kind]!=g.id &&
     (!worst || better(p,*worst,g)))worst=&g;
  if(worst){forgetItemMod(p,worst->id);slot=worst;p.autoDiscarded++;}
 }
 if(!slot){p.autoDiscarded++;return;}
 *slot=item;if(equip)p.equipped[item.kind]=item.id;
}
void setAutoGear(Progress& p,bool enabled) {
 p.autoGear=enabled?1u:0u;
 if(!enabled) return;
 filterReservedBossLoot(p);
 // Preserve equipped items as candidates, then evaluate the rest and reserve.
 auto old=p.gear; uint32_t equipped[GearSlots];
 std::copy(p.equipped,p.equipped+GearSlots,equipped);
 std::fill(p.gear.begin(),p.gear.end(),Gear{});
 std::fill(p.equipped,p.equipped+GearSlots,0u);
 for(const auto &g:old) if(g.id && g.kind<GearSlots && equipped[g.kind]==g.id) receiveAutomatic(p,g);
 for(const auto &g:old) if(g.id && g.kind<GearSlots && equipped[g.kind]!=g.id && hasItemMod(p,g.id)) receiveAutomatic(p,g);
 for(const auto &g:old) if(g.id && (g.kind>=GearSlots || equipped[g.kind]!=g.id) && !hasItemMod(p,g.id)) receiveAutomatic(p,g);
 Gear pending=p.pendingBossLoot; p.pendingBossLoot={};
 if(pending.id) receiveAutomatic(p,pending);
 for(auto &q:p.queuedBossLoot) {if(q.id) receiveAutomatic(p,q);q={};}
 p.gearMods.erase(std::remove_if(p.gearMods.begin(),p.gearMods.end(),[&p](const GearMod& m){
  return std::none_of(p.gear.begin(),p.gear.end(),[&m](const Gear& g){return g.id==m.id;});
 }),p.gearMods.end());
}
const char* rarityName(uint32_t r) {
 static const char* names[]={"Common","Uncommon","Rare","Epic","Legendary","Mythic","Secret","Cosmic"};
 return r<8?names[r]:"Unknown";
}
uint32_t bossRarity(const Progress& p,uint32_t roll,bool relic) {
 uint32_t cosmic=10+(hasSkill(p,Skill::CosmicHunt)?10:0)+(hasSkill(p,Skill::CosmicMastery)?20:0);
 uint32_t secret=190+(hasSkill(p,Skill::SecretHunt)?50:0)+(hasSkill(p,Skill::SecretMastery)?50:0);
 if(roll<cosmic)return 7;
 if(roll<cosmic+secret)return 6;
 if(roll<cosmic+secret+(relic?1800u:1000u))return 5;
 if(relic || roll<cosmic+secret+4500u)return 4;
 return 3;
}
bool setAutoDiscard(Progress& p,uint32_t mask,bool /*includeBoss*/,bool purgeExisting) {
 if(mask>255u) return false;
 p.autoDiscardMask=mask; p.autoDiscardBoss=1;
 if(purgeExisting) {
  for(auto &g:p.gear)
   if(g.id && filtered(p,g.rarity) && discardGear(p,g.id)) p.autoDiscarded++;
  // Reserved boss rewards are outside the inventory and need their own cleanup.
  filterReservedBossLoot(p);
 }
 return true;
}
bool claimBossLoot(Progress& p) {
 // Recheck reserved rewards when the filter changed while the bag was full.
 bool changed=filterReservedBossLoot(p);
 if(p.autoGear && p.pendingBossLoot.id) {setAutoGear(p,true);return true;}
 while(p.pendingBossLoot.id) {
  Gear* slot=vacantGear(p);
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
 uint32_t rarity=bossRarity(p,roll,false);
 if(filtered(p,rarity)) {p.autoDiscarded++;return true;}
 Gear reward={p.nextGearId++,(v>>12)%GearSlots,rarity,rarity+1};
 if(p.autoGear) {receiveAutomatic(p,reward);return true;}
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
bool attunePortal(Progress& p) {
 if(p.portalAttunement>=10 || p.portalShards<3+p.portalAttunement)return false;
 p.portalShards-=3+p.portalAttunement;p.portalAttunement++;return true;
  }
  bool exchangePortalReward(Progress& p) {
   if(p.portalShards<3 || (!p.autoGear && !inventoryHasSpace(p)))return false;
   uint32_t v=p.seed^(p.nextGearId*2654435761u)^(p.portalShards*2246822519u);
   v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;v^=v>>16;
   uint32_t roll=v%100,rarity=roll<80?5:roll<98?6:7;
   Gear reward={p.nextGearId++,(v>>8)%GearSlots,rarity,rarity+1};
   if(p.autoGear)receiveAutomatic(p,reward);
   else {Gear* slot=vacantGear(p);if(!slot){p.nextGearId--;return false;}*slot=reward;}
   p.portalShards-=3;return true;
  }
  static uint32_t gearRoll(const Progress& p,uint32_t salt) {
 uint32_t v=p.seed^(salt*2654435761u); v^=v>>16; v*=2246822519u; v^=v>>13; return v;
}
static uint32_t gearRarity(const Progress& p,uint32_t v) {
 uint32_t roll=v%100;
 roll=std::min(99u,roll+(hasSkill(p,Skill::Fortune)?10u:0u)+std::min(10u,equipmentBonuses(p).get(ItemStat::Fortune)));
 return roll<55?0:roll<82?1:roll<96?2:3;
}
bool canAwardGear(const Progress& p,uint32_t salt) {
 if(p.autoGear) return true;
 if(filtered(p,gearRarity(p,gearRoll(p,salt)))) return true;
 return inventoryHasSpace(p);
}
bool awardGear(Progress& p,uint32_t salt,bool applyFilter) {
 uint32_t v=gearRoll(p,salt),rarity=gearRarity(p,v);
 // The rarity filter applies before automatic equipment selection.
 if(applyFilter && filtered(p,rarity)) {p.autoDiscarded++;return true;}
 if(p.autoGear) {
  receiveAutomatic(p,{p.nextGearId++,(v>>8)%GearSlots,rarity,1+rarity}); return true;
 }
 if(auto slot=vacantGear(p)) {
  *slot={p.nextGearId++, (v>>8)%GearSlots, rarity, 1+rarity};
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
 for(auto &g:p.gear) if(g.id==id) {forgetItemMod(p,id);g={};return true;}
 return false;
}
uint32_t upgradePrice(const Gear& g) {
 return g.id && g.power<MaxGearPower ? g.power*15+g.rarity*5 : 0;
}
bool buyPotion(Progress& p) {
 if(p.gold<PotionPrice || p.potions>=MaxPotions) return false;
 p.gold-=PotionPrice; p.potions++; return true;
}
uint32_t buyMaxPotions(Progress& p) {
 if(p.potions>=MaxPotions)return 0;
 uint32_t count=std::min(MaxPotions-p.potions,p.gold/PotionPrice);
 p.potions+=count;p.gold-=count*PotionPrice;return count;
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
uint32_t upgradeGearMax(Progress& p,uint32_t id) {
 if(!id)return 0;
 for(auto &g:p.gear) if(g.id==id) {
  uint32_t levels=0;
  while(g.power<MaxGearPower) {
   uint32_t cost=upgradePrice(g);
   if(!cost || p.gold<cost)break;
   p.gold-=cost;g.power++;levels++;
  }
  return levels;
 }
 return 0;
}
bool autoWorkshop(Progress& p) {
 if(!p.autoGear)return false;
 bool changed=autoSpendSkills(p);
 for(unsigned kind=0;kind<GearSlots && p.essence;kind++) for(unsigned rarity=0;rarity<7 && p.essence;rarity++) {
  while(p.essence) {
   Gear pieces[3]{};unsigned n=0;
   for(const auto &g:p.gear) if(g.id && !hasItemMod(p,g.id) && g.kind==kind && g.rarity==rarity) {
    pieces[n++]=g;if(n==3)break;
   }
   if(n<3)break;
   for(unsigned i=1;i<3;i++)if(better(p,pieces[i],pieces[0]))std::swap(pieces[i],pieces[0]);
   uint32_t equipped=p.equipped[kind];
   for(const auto &g:pieces)if(g.id==equipped)p.equipped[kind]=0;
   if(!fuseGear(p,pieces[0].id,pieces[1].id,pieces[2].id)){p.equipped[kind]=equipped;break;}
   changed=true;
   Gear best{};
   for(const auto &g:p.gear) if(g.id && g.kind==kind && better(p,g,best))best=g;
   if(best.id)p.equipped[kind]=best.id;
  }
 }
 // One affordable equipped upgrade per pass, keeping two potions' worth of gold.
 uint32_t chosen=0,cost=UINT32_MAX;
 for(const auto &g:p.gear) if(g.id && g.kind<GearSlots && p.equipped[g.kind]==g.id) {
  uint32_t price=upgradePrice(g);
  if(price && price<cost && p.gold>=price && p.gold-price>=2*PotionPrice) {chosen=g.id;cost=price;}
 }
 if(chosen && upgradeGear(p,chosen))changed=true;
 return changed;
}
int gearBonus(const Progress& p,GearKind kind) {
 auto k=static_cast<uint32_t>(kind); if(k>=GearSlots || !p.equipped[k]) return 0;
 for(const auto &g:p.gear) if(g.id==p.equipped[k] && g.kind==k) return int(effectivePower(g));
 return 0;
}
}
