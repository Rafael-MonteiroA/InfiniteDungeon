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
 Progress gear; assert(awardGear(gear,1)); auto item=gear.gear[0];
 assert(equipGear(gear,item.id)); assert(gearBonus(gear,static_cast<GearKind>(item.kind))==int(item.power));
 assert(!discardGear(gear,item.id)); assert(unequipGear(gear,item.kind)); assert(discardGear(gear,item.id));
 Progress trade; trade.gold=100;
 assert(buyPotion(trade) && trade.gold==88 && trade.potions==3);
 assert(buyGear(trade) && trade.gold==53 && trade.gear[0].id);
 auto purchased=trade.gear[0].id; auto cost=upgradePrice(trade.gear[0]);
 trade.gold=200; assert(upgradeGear(trade,purchased) && trade.gold==200-cost);
 trade.gold=0; assert(!buyPotion(trade) && !buyGear(trade) && !upgradeGear(trade,purchased));
 trade.gold=1000; trade.potions=MaxPotions; assert(!buyPotion(trade));
 trade.gear[0].power=MaxGearPower; assert(!upgradeGear(trade,purchased) && trade.gold==1000);
 Progress skills; skills.level=4; assert(!unlockSkill(skills,1)); assert(unlockSkill(skills,0)); assert(unlockSkill(skills,1));
 assert(availablePoints(skills)==1); assert(!selectAppearance(skills,1)); skills.level=5; assert(selectAppearance(skills,1));
 Progress tree; tree.level=40;
 assert(!unlockSkill(tree,static_cast<unsigned>(Skill::Fortitude)));
 for(unsigned i=0;i<static_cast<unsigned>(Skill::Count);i++) assert(unlockSkill(tree,i));
 assert(availablePoints(tree)==7 && !unlockSkill(tree,0) && !unlockSkill(tree,99));
 assert(tree.skillMask==0xffffffffu);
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
 Hero champion; champion.swings=3; Progress battle;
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
  for(int i=0;i<40000 && g.progress.mapX<12;i++) g.tick(Tick);
  if(g.progress.mapX<12) std::printf("stalled seed %u at %u,%d hero %.1f,%.1f\n",seed,g.progress.mapX,g.progress.mapY,g.hero.x,g.hero.y);
  assert(g.progress.mapX>=12 && g.progress.kills>0);
  g.paused=true; float x=g.hero.x,y=g.hero.y; g.tick(Tick); assert(x==g.hero.x && y==g.hero.y);
 }
 Room fight; fight.enemyCount=1; auto &e=fight.enemies[0]; e.x=30;e.y=72;e.hp=e.maxHp=100;e.kind=Kind::Skeleton;e.alive=true;
 Hero hero; hero.x=24;hero.y=72;hero.swings=2; Progress p; p.skillMask=(1u<<1)|(1u<<2); Mood mood=Mood::Explore;
 stepCombat(hero,fight,p,Tick,mood); assert(e.hp==82 && e.windup>0 && hero.hp==100);
 e.windup=Tick/2; stepCombat(hero,fight,p,Tick,mood); assert(hero.hp==96.5f);
 std::puts("Top-down: 30 seeds, connected rooms, progression, combat and equipment passed.");
}
