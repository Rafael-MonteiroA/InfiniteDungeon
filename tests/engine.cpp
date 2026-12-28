#include "Game.h"
#include "WorldGenerator.h"
#include "Physics.h"
#include "Combat.h"
#include "Equipment.h"
#include "Skills.h"
#include "Appearance.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace dungeon;
static void checkPath(const Room& r,float x,float y,float tx,float ty) {
 assert(walkable(r,x,y) && walkable(r,tx,ty));
 for(int i=0;i<1500;i++) {
  float wx,wy; assert(nextWaypoint(r,x,y,tx,ty,wx,wy));
  moveToward(r,x,y,wx,wy,1.f); assert(walkable(r,x,y));
  if(std::hypot(x-tx,y-ty)<1.5f) return;
 }
 assert(false && "path did not converge");
}
int main() {
 assert(inventoryCapacity(1)==20 && inventoryCapacity(14)==20 && inventoryCapacity(15)==40 &&
        inventoryCapacity(29)==40 && inventoryCapacity(30)==60);
 Progress expanded;expanded.level=15;
 for(unsigned i=0;i<40;i++)assert(awardGear(expanded,i+1));
 assert(!awardGear(expanded,999) && !inventoryHasSpace(expanded));
 Progress filteredAfk;setAutoGear(filteredAfk,true);
 assert(setAutoDiscard(filteredAfk,255,true,false));
 assert(awardGear(filteredAfk,1) && filteredAfk.autoDiscarded==1);
 assert(awardBossLoot(filteredAfk,10) && filteredAfk.autoDiscarded==2);
 for(const auto &g:filteredAfk.gear)assert(!g.id);
 // Purchased gear bypasses the collection filter.
 assert(awardGear(filteredAfk,2,false));
 unsigned equippedCount=0;for(auto id:filteredAfk.equipped)if(id)equippedCount++;
 assert(equippedCount==1);
 Progress gear; assert(awardGear(gear,1)); auto item=gear.gear[0];
 assert(equipGear(gear,item.id)); assert(gearBonus(gear,static_cast<GearKind>(item.kind))==int(item.power));
 // Even a fully upgraded lower high-tier item loses to the next fresh tier.
 for(unsigned r=4;r<7;r++) {
  Gear lower{1,0,r,MaxGearPower},higher{2,0,r+1,r+2};
  assert(effectivePower(higher)>effectivePower(lower));
  Progress p;p.gear[0]=lower;p.gear[1]=higher;p.equipped[0]=1;
  setAutoGear(p,true);assert(p.equipped[0]==2);
  assert(gearBonus(p,GearKind::Weapon)==int(effectivePower(higher)));
 }
 assert(!discardGear(gear,item.id)); assert(unequipGear(gear,item.kind)); assert(discardGear(gear,item.id));
 Progress trade; trade.gold=100;
 assert(buyPotion(trade) && trade.gold==88 && trade.potions==3);
 assert(buyGear(trade) && trade.gold==53 && trade.gear[0].id);
 auto purchased=trade.gear[0].id; auto cost=upgradePrice(trade.gear[0]);
 trade.gold=200; assert(upgradeGear(trade,purchased) && trade.gold==200-cost);
 trade.gold=0; assert(!buyPotion(trade) && !buyGear(trade) && !upgradeGear(trade,purchased));
 trade.gold=1000; trade.potions=MaxPotions; assert(!buyPotion(trade));
 assert(!buyMaxPotions(trade));trade.gold=37;trade.potions=1;
 assert(buyMaxPotions(trade)==3 && trade.gold==1 && trade.potions==4);
 trade.gold=1000;trade.potions=MaxPotions-2;
 assert(buyMaxPotions(trade)==2 && trade.gold==976 && trade.potions==MaxPotions);
 trade.gold=1000;trade.gear[0].power=MaxGearPower; assert(!upgradeGear(trade,purchased) && trade.gold==1000);
 Progress full; for(int i=0;i<GearCapacity;i++) assert(awardGear(full,i+1));
 assert(awardBossLoot(full,10) && full.pendingBossLoot.id && full.pendingBossLoot.rarity>=3);
 assert(!claimBossLoot(full)); assert(discardGear(full,full.gear[0].id)); assert(claimBossLoot(full) && !full.pendingBossLoot.id);
 Progress reserve; for(int i=0;i<GearCapacity;i++) assert(awardGear(reserve,i+1));
 for(int i=0;i<8;i++) assert(awardBossLoot(reserve,10*(i+1)));
 auto goldBefore=reserve.gold; assert(awardBossLoot(reserve,90) && reserve.gold>goldBefore);
 assert(discardGear(reserve,reserve.gear[0].id)); assert(claimBossLoot(reserve) && reserve.pendingBossLoot.id);
 Progress filter; assert(awardGear(filter,1)); auto protectedId=filter.gear[0].id;
 assert(equipGear(filter,protectedId)); assert(awardGear(filter,2));
 assert(!setAutoDiscard(filter,256,false,true));
 assert(setAutoDiscard(filter,255,false,true));
 assert(filter.gear[0].id==protectedId && !filter.gear[1].id && filter.autoDiscarded==1);
 assert(awardGear(filter,3) && filter.autoDiscarded==2 && !filter.gear[1].id);
 assert(awardBossLoot(filter,10) && filter.autoDiscarded==3);
 assert(setAutoDiscard(filter,255,true,false)); assert(awardBossLoot(filter,20) && filter.autoDiscarded==4);
 filter.gold=100; assert(buyGear(filter) && filter.gear[1].id);
 assert(setAutoDiscard(filter,0,false,false)); assert(awardGear(filter,4) && filter.gear[2].id);
 Progress reserved;reserved.pendingBossLoot={1,0,5,6};reserved.queuedBossLoot[0]={2,1,6,7};
 reserved.queuedBossLoot[1]={3,2,7,8};
 assert(setAutoDiscard(reserved,(1u<<5)|(1u<<6),false,false));
 assert(claimBossLoot(reserved) && reserved.autoDiscarded==2);
 assert(reserved.gear[0].id==3 && !reserved.pendingBossLoot.id);
 Progress purge;purge.gear[0]={1,0,5,6};purge.gear[1]={2,1,5,6};purge.equipped[0]=1;
 purge.pendingBossLoot={3,2,5,6};purge.queuedBossLoot[0]={4,3,7,8};
 assert(setAutoDiscard(purge,1u<<5,true,true));
 assert(purge.gear[0].id==1 && !purge.gear[1].id && purge.autoDiscarded==2 && purge.pendingBossLoot.id==4);
 unsigned cosmic=0,secret=0,mythic=0,legendary=0;
 for(unsigned i=1;i<=100000;i++) {
  Progress drop; drop.seed=i; assert(awardBossLoot(drop,10));
  unsigned rarity=drop.gear[0].rarity;
  cosmic+=rarity==7; secret+=rarity==6; mythic+=rarity==5; legendary+=rarity==4;
 }
 assert(cosmic>40 && cosmic<200 && secret>1200 && secret<2600 && mythic>8000 && legendary>30000);
 Progress skills; skills.level=4; assert(!unlockSkill(skills,1)); assert(unlockSkill(skills,0)); assert(unlockSkill(skills,1));
 assert(availablePoints(skills)==1); assert(!selectAppearance(skills,1)); skills.level=5; assert(selectAppearance(skills,1));
 Progress tree; tree.level=40;
 assert(!unlockSkill(tree,static_cast<unsigned>(Skill::Fortitude)));
 for(unsigned i=0;i<32;i++) assert(unlockSkill(tree,i));
 assert(availablePoints(tree)==7 && !unlockSkill(tree,0) && !unlockSkill(tree,99));
 assert(tree.skillMask==0xffffffffu);
 Progress workshop;workshop.level=60;workshop.autoGear=1;workshop.gold=200;workshop.essence=1;
 workshop.gear[0]={1,0,1,3};workshop.gear[1]={2,0,1,2};workshop.gear[2]={3,0,1,2};
 workshop.equipped[0]=1;workshop.nextGearId=4;
 assert(autoWorkshop(workshop) && !workshop.essence && workshop.gold<200);
 assert(workshop.equipped[0]==4 && workshop.gear[0].rarity==2 && workshop.gear[0].power==4);
 assert(hasSkill(workshop,Skill::CosmicMastery) && hasSkill(workshop,Skill::SecretMastery));
 assert(bossRarity(workshop,39,true)==7 && bossRarity(workshop,40,true)==6);
 assert(bossRarity(workshop,329,true)==6 && bossRarity(workshop,330,true)==5);
 Game improved; improved.begin(tree);
 assert(improved.hero.maxHp==500 && improved.hero.hp==500);
 improved.progress.potions=0; improved.hero.hp=10; improved.tick(Tick);
 assert(improved.hero.hp>=30);
 improved.hero.hp=10; improved.tick(Tick); assert(improved.hero.hp<30);
 improved.restartRoom(); improved.hero.hp=10; improved.tick(Tick); assert(improved.hero.hp>=30);
 Progress herbal; herbal.skillMask=1u<<static_cast<unsigned>(Skill::Herbalist); herbal.potions=1;
 Game healing; healing.begin(herbal); healing.hero.hp=20; healing.tick(Tick); assert(healing.hero.hp==75 && healing.progress.potions==0);
 Room bossRoom; bossRoom.enemyCount=1; auto &king=bossRoom.enemies[0];
 king.x=30; king.y=72; king.hp=king.maxHp=100; king.kind=Kind::King; king.alive=true;
 Hero champion; champion.swings=3; Progress battle; battle.classId=0;
 battle.skillMask=(1u<<static_cast<unsigned>(Skill::Slayer))|(1u<<static_cast<unsigned>(Skill::BattleRhythm))|(1u<<static_cast<unsigned>(Skill::RoyalGuard));
 Mood battleMood=Mood::Explore; stepCombat(champion,bossRoom,battle,Tick,battleMood);
 assert(std::abs(king.hp-81.25f)<0.01f);
 king.windup=Tick/2; stepCombat(champion,bossRoom,battle,Tick,battleMood);
 assert(std::abs(champion.hp-92.08f)<0.01f);
 Progress returned; returned.mapX=3; returned.spineFlags=3; Game cleared; cleared.begin(returned);
 assert(cleared.room.chestOpen); for(int i=0;i<cleared.room.enemyCount;i++) assert(!cleared.room.enemies[i].alive);
 for(uint32_t seed=1;seed<=30;seed++) {
  for(uint32_t x=0;x<24;x++) {
   Room r=generateRoom(seed,x), same=generateRoom(seed,x);
   assert(r.doors==same.doors && r.type==same.type);
   for(int i=0;i<TileCount;i++) assert(r.tiles[i]==same.tiles[i]);
   checkPath(r,center(1),center(4),center(19),center(4));
   if(r.hasChest) checkPath(r,center(1),center(4),r.chestX,r.chestY);
   if(r.doors&North) { checkPath(r,center(1),center(4),center(10),center(0)); Room side=generateRoom(seed,x,-1); assert(side.doors==South); checkPath(side,center(10),center(7),center(10),center(8)); }
   if(r.doors&South) { checkPath(r,center(1),center(4),center(10),center(8)); Room side=generateRoom(seed,x,1); assert(side.doors==North); }
   for(int i=0;i<r.enemyCount;i++) assert(walkable(r,r.enemies[i].x,r.enemies[i].y));
  }
  Game g; Progress p; p.seed=seed; g.begin(p);
  for(int i=0;i<80000 && g.progress.bestFloor<13;i++) {
   g.tick(Tick);
   if(i%120==0) {
    for(auto &item:g.progress.gear) if(item.id && item.kind<GearSlots &&
     int(item.power)>gearBonus(g.progress,static_cast<GearKind>(item.kind))) equipGear(g.progress,item.id);
    for(auto &item:g.progress.gear) if(item.id && g.progress.equipped[item.kind]!=item.id) discardGear(g.progress,item.id);
   }
  }
  if(g.progress.bestFloor<13) std::fprintf(stderr,"seed %u best %u deaths %u bosses %u\n",seed,g.progress.bestFloor,g.progress.deaths,g.progress.bossKills);
  assert(g.progress.bestFloor>=13 && g.progress.kills>0 && g.progress.bossKills>0);
  g.paused=true; float x=g.hero.x,y=g.hero.y; g.tick(Tick); assert(x==g.hero.x && y==g.hero.y);
 }
 for(unsigned x=0;x<50;x++) {
  Room r=generateRoom(1,x);
  assert((r.type==RoomType::Boss)==(x%10==9));
 }
 Progress retry; retry.mapX=24; retry.mapY=1; retry.room=32; retry.level=12; retry.gold=123;
 retry.skillMask=0x80000001u; retry.bestFloor=25; retry.gear[0]={1,0,4,5};
 Game fallen; fallen.begin(retry); fallen.hero.hp=0; fallen.tick(Tick);
 assert(fallen.checkpoint && fallen.progress.mapX==0 && fallen.progress.mapY==0 && fallen.progress.room==0);
 assert(fallen.progress.level==12 && fallen.progress.gold==123 && fallen.progress.skillMask==0x80000001u);
 assert(fallen.progress.gear[0].power==5 && fallen.progress.bestFloor==25 && fallen.progress.deaths==1);
 Room fight; fight.enemyCount=1; auto &e=fight.enemies[0]; e.x=30;e.y=72;e.hp=e.maxHp=100;e.kind=Kind::Skeleton;e.alive=true;
 Hero hero; hero.x=24;hero.y=72;hero.swings=2; Progress p; p.classId=0; p.skillMask=(1u<<1)|(1u<<2); Mood mood=Mood::Explore;
 stepCombat(hero,fight,p,Tick,mood); assert(e.hp==82 && e.windup>0 && hero.hp==100);
 e.windup=Tick/2; stepCombat(hero,fight,p,Tick,mood); assert(hero.hp==96.5f);
 std::puts("Top-down: 30 seeds, connected rooms, progression, combat and equipment passed.");
}
