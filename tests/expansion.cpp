#include "Game.h"
#include "Equipment.h"
#include "Combat.h"
#include "AdventureSystems.h"
#include "WorldGenerator.h"
#include <cassert>
#include <cstdio>
using namespace dungeon;
int main() {
 unsigned secrets=0;
 for(uint32_t x=1;x<500;x++) {
  Room spine=generateRoom(42,x);
  for(uint8_t d:{uint8_t(North),uint8_t(South)}) if(spine.hiddenDoors&d) {
   secrets++;assert(!(spine.doors&d));
   Room secret=generateRoom(42,x,d==North?-1:1);
   assert(secret.type==RoomType::Secret && secret.enemies[0].kind==Kind::Mimic);
   Progress p;p.seed=42;p.mapX=x;Game g;g.begin(p);
   for(int i=0;i<g.room.enemyCount;i++)g.room.enemies[i].alive=false;
   g.tick(Tick);assert(g.room.doors&d);
   assert(g.progress.spineFlags&(d==North?8u:16u));
   g.restartRoom();assert(g.room.doors&d);
  }
 }
 assert(secrets>20);
 unsigned portals=0;
 for(uint32_t x=1;x<500;x++) for(uint8_t d:{uint8_t(North),uint8_t(South)}) {
  Room spine=generateRoom(42,x);
  if(!(spine.doors&d) || sideFeature(42,x,d)!=SideFeature::Portal)continue;
  portals++; int sign=d==North?-1:1;
  assert(generateRoom(42,x,sign*2).type==RoomType::Portal);
  assert(generateRoom(42,x,sign*3).type==RoomType::Portal);
  Room end=generateRoom(42,x,sign*4);assert(end.type==RoomType::PortalBoss && end.enemies[0].kind==Kind::Sovereign);
  Progress p;p.seed=42;p.mapX=x;Game g;g.begin(p);
  for(int i=0;i<g.room.enemyCount;i++)g.room.enemies[i].alive=false;
  g.room.hasChest=false;g.room.foundCompanion=0;g.room.eventResolved=true;
  assert(g.requestDoor(d));g.hero.x=center(10);g.hero.y=center(d==North?0:8);g.tick(Tick);
  assert(g.progress.mapY==sign*2);
  for(int depth=2;depth<=4;depth++){
   for(int i=0;i<g.room.enemyCount;i++)g.room.enemies[i].alive=false;
   g.room.hasChest=false;g.room.foundCompanion=0;g.room.eventResolved=true;
   bool out=depth<4;g.hero.x=center(10);g.hero.y=center((sign<0)==out?0:8);g.tick(Tick);
  }
  assert(g.progress.mapY==0);
 }
 assert(portals>10);
 Progress p;p.portalShards=3;assert(exchangePortalReward(p));assert(!p.portalShards && p.gear[0].rarity>=5);
 unsigned events[3]{};
 for(uint32_t x=1;x<2000;x++){
  Room r=generateRoom(42,x);
  if(r.type<RoomType::Shrine || r.type>RoomType::Challenge)continue;
  events[unsigned(r.type)-unsigned(RoomType::Shrine)]++;
  Progress q;q.seed=42;q.mapX=x;q.gold=50;q.potions=0;
  Game game;game.begin(q);game.hero.hp=30;
  for(int i=0;i<game.room.enemyCount;i++)game.room.enemies[i].alive=false;
  game.hero.x=game.room.chestX;game.hero.y=game.room.chestY;game.tick(Tick);
  assert(game.room.eventResolved && (game.progress.spineFlags&32));
  if(r.type==RoomType::Shrine)assert(game.hero.hp==65);
  if(r.type==RoomType::Merchant)assert(game.progress.potions==2 && game.progress.gold==26);
  if(r.type==RoomType::Challenge)assert(game.progress.essence==1 && game.progress.gold==80);
  game.restartRoom();assert(game.room.eventResolved);
 }
 assert(events[0] && events[1] && events[2]);
 Room boss=generateRoom(42,9);Progress q;Hero hero;Mood mood=Mood::Explore;
 auto &b=boss.enemies[0];b.bossStyle=BossStyle::Shield;b.bossClock=5.99f;
 stepCombat(hero,boss,q,0.02f,mood);assert(b.shieldTime>1);
 b.bossStyle=BossStyle::Regenerate;b.bossClock=2.99f;b.hp=b.maxHp*0.7f;float old=b.hp;
 stepCombat(hero,boss,q,0.02f,mood);assert(b.hp>old);
 b.bossStyle=BossStyle::Summon;b.hp=b.maxHp*0.45f;
 stepCombat(hero,boss,q,0.02f,mood);assert(boss.enemyCount==3 && b.summoned && b.bossPhase);
 stepCombat(hero,boss,q,0.02f,mood);assert(boss.enemyCount==3);
 for(unsigned chapter=0;chapter<9;chapter++)
  assert(unsigned(generateRoom(42,chapter*10).biome)==chapter);
 Progress c;c.companionOwned=1;trainCompanion(c,1,160);
 assert(companionLevel(c,1)==5 && companionStage(c,1)==2);
 trainCompanion(c,1,4000);assert(companionLevel(c,1)==30 && companionStage(c,1)==3);
 c.companion=1;c.companionMaterials=20;
 assert(craftCompanionAccessory(c,1,1));assert(equipCompanionAccessory(c,1,1));
 assert(upgradeCompanionGear(c,1));Hero h;h.hp=20;companionPulse(h,c);assert(h.hp>20 && h.aura>0);
 assert(craftCompanionAccessory(c,1,2));assert(equipCompanionAccessory(c,1,2));
 companionPulse(h,c);assert(h.shield>0);
 assert(setCompanionMission(c,1,true));assert(!c.companion && !selectCompanion(c,1));
 uint32_t materials=c.companionMaterials;
 for(int i=0;i<5;i++)advanceCompanionMissions(c);
 assert(!c.companionMission[0] && c.companionMaterials>materials && selectCompanion(c,1));
 std::puts("Dungeon and companion systems passed.");
}
