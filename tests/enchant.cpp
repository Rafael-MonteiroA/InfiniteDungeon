#include "ItemEnchant.h"
#include "Equipment.h"
#include "AdventureSystems.h"
#include "Game.h"
#include "Skills.h"
#include "Combat.h"
#include <cassert>
#include <cstdio>
using namespace dungeon;
int main() {
 for(unsigned kind=0;kind<GearSlots;kind++) for(unsigned choice=0;choice<3;choice++) {
  auto stat=allowedStat(kind,choice);assert(validItemStat(kind,stat));
  if(kind!=0)assert(stat!=ItemStat::Attack && stat!=ItemStat::Critical && stat!=ItemStat::Leech);
 }
 assert(!validItemStat(3,ItemStat::Attack) && !validItemStat(2,ItemStat::Attack));
 for(auto kind:{Kind::King,Kind::Sovereign}) {
  Progress boss;Room room;Hero hero;Mood mood=Mood::Explore;
  room.enemyCount=1;auto &enemy=room.enemies[0];enemy.kind=kind;enemy.alive=true;
  enemy.x=hero.x;enemy.y=hero.y;enemy.hp=enemy.maxHp=1;
  stepCombat(hero,room,boss,Tick,mood);
  assert(!enemy.alive && boss.fragments==(kind==Kind::Sovereign?3u:1u));
 }
 for(unsigned r=0;r<8;r++) {
  assert(forgeChance(r,false)>forgeChance(r,true));
  if(r)assert(forgeChance(r,false)<forgeChance(r-1,false));
  Progress p;p.gear[0]={1,0,r,r+1};auto d=itemDetails(p,p.gear[0]);
  assert(validItemStat(0,d.affix) && d.set<4);
  p.equipped[0]=1;auto b=equipmentBonuses(p);
  if(d.affix==ItemStat::Attack)assert(b.get(ItemStat::Attack)==2*(r+1));
 }
 for(unsigned set=1;set<=3;set++) {
  Progress q;uint32_t next=1;ItemBonuses sum;
  for(unsigned kind=0;kind<4;kind++) {
   Gear g{};
   do {g={next++,kind,0,1};} while(itemDetails(q,g).set!=set);
   q.gear[kind]=g;q.equipped[kind]=g.id;
   Progress single=q;
   for(unsigned k=0;k<GearSlots;k++)if(k!=kind)single.equipped[k]=0;
   auto one=equipmentBonuses(single);
   for(unsigned s=0;s<static_cast<unsigned>(ItemStat::Count);s++)sum.values[s]+=one.values[s];
  }
  auto all=equipmentBonuses(q);
  auto primary=set==1?ItemStat::Defense:set==2?ItemStat::Speed:ItemStat::Fortune;
  auto secondary=set==1?ItemStat::Health:set==2?ItemStat::Recovery:ItemStat::Evasion;
  assert(all.get(primary)==sum.get(primary)+(set==1?2u:3u));
  assert(all.get(secondary)==sum.get(secondary)+(set==1?15u:set==2?3u:4u));
 }
 Progress p;p.gear[0]={1,3,7,8};p.fragments=1000;
 bool success=false,failed=false;
 for(unsigned i=0;i<200 && !(success&&failed);i++) {
  auto original=itemDetails(p,p.gear[0]);unsigned choice=0;
  while(allowedStat(3,choice)==original.affix)choice++;
  auto before=p.fragments;int result=forgeItem(p,1,choice,false);
  assert(result>=0 && p.fragments==before-1);
  if(result==0) {failed=true;assert(itemDetails(p,p.gear[0]).affix==original.affix);}
  else success=true;
 }
 assert(success&&failed && hasItemMod(p,1));
 assert(forgeItem(p,1,9,false)==-1);
 p.gear[1]={2,3,7,8};p.gear[2]={3,3,7,8};p.essence=1;
 assert(!fuseGear(p,1,2,3));
 p.equipped[3]=1;setAutoGear(p,true);assert(hasItemMod(p,1));
 bool retained=false;for(const auto &g:p.gear)if(g.id==1)retained=true;assert(retained);
 Progress heal;Game g;g.begin(heal);g.hero.hp=66;g.tick(Tick);
 assert(g.hero.hp==66 && g.progress.potions==2);
 g.hero.hp=65;g.tick(Tick);assert(g.hero.hp==100 && g.progress.potions==1);
 g.hero.hp=20;g.tick(Tick);assert(g.hero.hp==55 && g.progress.potions==0);
 Progress strong;strong.skillMask=(uint64_t(1)<<static_cast<unsigned>(Skill::Alchemist))|
  (uint64_t(1)<<static_cast<unsigned>(Skill::Herbalist))|(uint64_t(1)<<static_cast<unsigned>(Skill::ElixirMaster));
 for(unsigned k=1;k<5;k++) {
  strong.gear[k]={k,k,7,8};strong.equipped[k]=k;
  strong.gearMods.push_back({k,static_cast<uint32_t>(ItemStat::Recovery),static_cast<uint32_t>(ItemStat::Recovery)});
 }
 Game large;large.begin(strong);assert(potionHealing(strong)>large.hero.maxHp);
 large.hero.hp=50;large.tick(Tick);assert(large.hero.hp==100 && large.progress.potions==1);
 std::puts("Item affixes, sets, forging and potion threshold passed.");
}
