#include "Game.h"
#include "WorldGenerator.h"
#include "Physics.h"
#include "Equipment.h"
#include <cassert>
#include <cstdio>
using namespace dungeon;
int main() {
 Progress gear; assert(awardGear(gear,1));
 auto item=gear.gear[0]; assert(equipGear(gear,item.id));
 assert(gearBonus(gear,static_cast<GearKind>(item.kind))==int(item.power));
 assert(!discardGear(gear,item.id)); assert(unequipGear(gear,item.kind));
 assert(discardGear(gear,item.id)); assert(!equipGear(gear,9999));
 for(int i=0;i<GearCapacity;i++) assert(awardGear(gear,i+2));
 assert(!awardGear(gear,999));
 Room a=generateRoom(42,3), b=generateRoom(42,3);
 assert(a.blockCount==b.blockCount && a.blocks[0].x==b.blocks[0].x);
 assert(generateRoom(42,7).enemies[0].kind==Kind::King);
 Hero h; h.x=18; stepPhysics(h,a,Tick,0,true); assert(h.y<Floor && !h.grounded);
 for(int i=0;i<100;i++) stepPhysics(h,a,Tick,0,false);
 assert(h.grounded && h.y==Floor);
 Game g; Progress p; p.seed=42; g.begin(p);
 for(int i=0;i<6000;i++) g.tick(Tick);
 std::printf("room=%u kills=%u deaths=%u level=%u\n",g.progress.room,g.progress.kills,g.progress.deaths,g.progress.level);
 assert(g.progress.room>=2 && g.progress.kills>0 && g.progress.level>1);
 g.paused=true; float x=g.hero.x; g.tick(Tick); assert(x==g.hero.x);
 // Exercise multiple seeds through the first boss encounter.
 for(uint32_t seed=1;seed<=20;seed++) {
  Game run; Progress start; start.seed=seed; run.begin(start);
  for(int tick=0;tick<14000;tick++) run.tick(Tick);
  if(run.progress.room<8) std::printf("stalled seed=%u room=%u x=%.1f\n",seed,run.progress.room,run.hero.x);
  assert(run.progress.room>=8);
 }
}
