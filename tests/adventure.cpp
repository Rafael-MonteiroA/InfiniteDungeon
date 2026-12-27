#include "AdventureSystems.h"
#include "WorldGenerator.h"
#include "Combat.h"
#include "Game.h"
#include <cassert>
#include <cstdio>
using namespace dungeon;
int main() {
 Progress p; p.classId=0;
 assert(!createCharacter(p,0) && createCharacter(p,2) && !createCharacter(p,3));
 assert(!selectCompanion(p,1) && !selectCompanion(p,4));
 assert(rescueCompanion(p,1) && p.companion==1 && selectCompanion(p,1));
 assert(!rescueCompanion(p,1) && !selectCompanion(p,2));
 unsigned discoveries=0;
 for(unsigned seed=1;seed<=200000;seed++) {
  Progress probe; probe.seed=seed;
  auto found=findCompanion(probe);
  if(found) {discoveries++; assert(found<=3); assert(rescueCompanion(probe,found)); assert(!findCompanion(probe));}
 }
 assert(discoveries>130 && discoveries<270);
 p.companionOwned=7; assert(!findCompanion(p));
 Game rescue; Progress fresh; rescue.begin(fresh);
 rescue.room.foundCompanion=2;
 rescue.hero.x=rescue.room.companionX; rescue.hero.y=rescue.room.companionY;
 rescue.tick(Tick); assert(!rescue.progress.companionOwned);
 for(int i=0;i<rescue.room.enemyCount;i++) rescue.room.enemies[i].alive=false;
 rescue.tick(Tick);
 assert(rescue.progress.companionOwned==2 && rescue.progress.companion==2 && rescue.checkpoint);
 p.relics[12]=1; assert(equipRelic(p,13,0) && !equipRelic(p,13,1));
 assert(relicStrength(p,1)==5 && equipRelic(p,0,0) && !relicStrength(p,1));
 p.gear[0]={1,0,1,2}; p.gear[1]={2,0,1,2}; p.gear[2]={3,0,1,2}; p.nextGearId=4;
 assert(!fuseGear(p,1,2,3)); p.essence=1; p.equipped[0]=1; assert(!fuseGear(p,1,2,3));
 p.equipped[0]=0; assert(fuseGear(p,1,2,3) && p.gear[0].rarity==2 && !p.essence);
 unsigned special=0,elite=0;
 for(unsigned seed=1;seed<=20000;seed++) {
  Room boss=generateRoom(seed,9); special+=boss.enemies[0].kind==Kind::Sovereign;
  Room room=generateRoom(seed,1); unsigned n=0;
  for(int i=0;i<room.enemyCount;i++) n+=room.enemies[i].elite;
  assert(n<=1); elite+=n;
 }
 assert(special>850 && special<1150 && elite>850 && elite<1150);
 Room boss; boss.enemyCount=1; auto &e=boss.enemies[0];
 e.kind=Kind::Sovereign;e.alive=true;e.hp=1;e.maxHp=100;e.x=30;e.y=72;
 Hero h; Mood mood=Mood::Explore; Progress reward;
 stepCombat(h,boss,reward,Tick,mood);
 unsigned drops=0; for(auto n:reward.relics) drops+=n;
 assert(drops==1 && reward.bossKills==1);
 std::puts("Character, companions, relics, fusion and encounter rates passed.");
}
