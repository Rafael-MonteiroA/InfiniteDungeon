#include "ItemEnchant.h"
#include "Skills.h"
#include <algorithm>
namespace dungeon {
static uint32_t mix(uint32_t v) {
 v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;return v^(v>>16);
}
static constexpr ItemStat choices[GearSlots][3]={
 {ItemStat::Attack,ItemStat::Critical,ItemStat::Leech},
 {ItemStat::Defense,ItemStat::Health,ItemStat::Recovery},
 {ItemStat::Defense,ItemStat::Health,ItemStat::Recovery},
 {ItemStat::Speed,ItemStat::Evasion,ItemStat::Recovery},
 {ItemStat::Fortune,ItemStat::Health,ItemStat::Recovery}
};
const char* itemStatName(ItemStat s) {
 static const char* names[]={"Nenhum","Ataque","Crítico","Roubo de vida","Defesa","Vida","Cura de poção","Velocidade","Esquiva","Sorte"};
 auto i=static_cast<unsigned>(s);return i<static_cast<unsigned>(ItemStat::Count)?names[i]:names[0];
}
const char* itemSetName(uint32_t id) {
 static const char* names[]={"Sem conjunto","Bastião","Caminhante","Explorador"};
 return id<4?names[id]:names[0];
}
ItemStat allowedStat(uint32_t kind,uint32_t choice) {
 return kind<GearSlots && choice<3?choices[kind][choice]:ItemStat::None;
}
bool validItemStat(uint32_t kind,ItemStat stat) {
 for(unsigned i=0;i<3;i++) if(allowedStat(kind,i)==stat && stat!=ItemStat::None) return true;
 return false;
}
ItemDetails itemDetails(const Progress& p,const Gear& g) {
 ItemDetails d;
 if(!g.id || g.kind>=GearSlots || g.rarity>=8)return d;
 uint32_t roll=mix(p.seed ^ (g.id*2654435761u));
 d.affix=allowedStat(g.kind,roll%3);
 // 45% of pieces belong to one of three sets.
 d.set=roll%100<45?1+(roll/100)%3:0;
 for(const auto &m:p.gearMods) if(m.id==g.id) {
  auto a=static_cast<ItemStat>(m.enchant),b=static_cast<ItemStat>(m.gem);
  if(validItemStat(g.kind,a))d.affix=a;
  if(validItemStat(g.kind,b))d.gem=b;
  break;
 }
 return d;
}
static uint32_t statAmount(ItemStat stat,uint32_t rank) {
 switch(stat) {
  case ItemStat::Attack:return 2*rank;
  case ItemStat::Health:return 5*rank;
  case ItemStat::Critical:return 2*rank;
  default:return rank;
 }
}
ItemBonuses equipmentBonuses(const Progress& p) {
 ItemBonuses b;uint32_t sets[4]{};
 for(unsigned slot=0;slot<GearSlots;slot++) if(p.equipped[slot]) {
  for(const auto &g:p.gear) if(g.id==p.equipped[slot] && g.kind==slot) {
   auto d=itemDetails(p,g);unsigned rank=std::min(8u,g.rarity+1);
   for(auto s:{d.affix,d.gem}) if(s!=ItemStat::None) b.values[static_cast<unsigned>(s)]+=statAmount(s,rank);
   if(d.set)sets[d.set]++;
   break;
  }
 }
 if(sets[1]>=2)b.values[static_cast<unsigned>(ItemStat::Defense)]+=2;
 if(sets[1]>=4)b.values[static_cast<unsigned>(ItemStat::Health)]+=15;
 if(sets[2]>=2)b.values[static_cast<unsigned>(ItemStat::Speed)]+=3;
 if(sets[2]>=4)b.values[static_cast<unsigned>(ItemStat::Recovery)]+=3;
 if(sets[3]>=2)b.values[static_cast<unsigned>(ItemStat::Fortune)]+=3;
 if(sets[3]>=4)b.values[static_cast<unsigned>(ItemStat::Evasion)]+=4;
 return b;
}
uint32_t forgeChance(uint32_t rarity,bool gem) {
 static constexpr uint32_t chance[]={90,85,80,70,60,50,40,30};
 return rarity<8?chance[rarity]-(gem?10:0):0;
}
uint32_t potionHealing(const Progress& p) {
 return 35+(hasSkill(p,Skill::Alchemist)?15:0)+(hasSkill(p,Skill::Herbalist)?20:0)+
  (hasSkill(p,Skill::ElixirMaster)?10:0)+equipmentBonuses(p).get(ItemStat::Recovery);
}
void forgetItemMod(Progress& p,uint32_t id) {
 p.gearMods.erase(std::remove_if(p.gearMods.begin(),p.gearMods.end(),
  [id](const GearMod& m){return m.id==id;}),p.gearMods.end());
}
bool hasItemMod(const Progress& p,uint32_t id) {
 for(const auto &m:p.gearMods) if(m.id==id && (m.enchant || m.gem))return true;
 return false;
}
int forgeItem(Progress& p,uint32_t id,uint32_t choice,bool gem) {
 if(!id || choice>=3 || p.fragments<(gem?2u:1u))return -1;
 const Gear* item=nullptr;
 for(const auto &g:p.gear) if(g.id==id) {item=&g;break;}
 if(!item || item->rarity>=8 || item->kind>=GearSlots)return -1;
 auto stat=allowedStat(item->kind,choice);
 auto details=itemDetails(p,*item);
 // Avoid spending fragments on a duplicate enchantment or socket.
 if((gem?details.gem:details.affix)==stat)return -1;
 p.fragments-=gem?2:1;
 uint32_t roll=mix(p.seed ^ (++p.forgeAttempts*2246822519u) ^ (id*3266489917u) ^ choice ^ (gem?0xdeadbeefu:0u))%100;
 if(roll>=forgeChance(item->rarity,gem))return 0;
 GearMod* mod=nullptr;
 for(auto &m:p.gearMods) if(m.id==id){mod=&m;break;}
 if(!mod){p.gearMods.push_back({id,0,0});mod=&p.gearMods.back();}
 if(gem)mod->gem=static_cast<uint32_t>(stat);
 else mod->enchant=static_cast<uint32_t>(stat);
 return 1;
}
}
