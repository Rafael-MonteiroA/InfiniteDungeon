#include "Game.h"
#include "Equipment.h"
#include <cstdio>
#include <cassert>
using namespace dungeon;
static void optimize(Progress& p) {
 for(auto &g:p.gear) if(g.id) {
  auto slot=g.kind; if(slot>=GearSlots) continue;
  int current=gearBonus(p,static_cast<GearKind>(slot));
  if(int(effectivePower(g))>current) equipGear(p,g.id);
 }
 // Leave the best equipped pieces in place and make room for future rewards.
 for(auto &g:p.gear) if(g.id && p.equipped[g.kind]!=g.id) discardGear(p,g.id);
}
int main() {
 for(uint32_t seed=1;seed<=5;seed++) {
  Game game; Progress p; p.seed=seed; game.begin(p);
  for(int i=0;i<180000 && game.progress.bestFloor<31;i++) {
   game.tick(Tick);
   if(i%120==0) optimize(game.progress);
  }
  std::printf("seed %u: best %u, deaths %u, level %u, bosses %u\n",seed,game.progress.bestFloor,game.progress.deaths,game.progress.level,game.progress.bossKills);
  assert(game.progress.bestFloor>=10);
 }
}
