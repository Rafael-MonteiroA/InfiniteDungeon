#include "Combat.h"
#include "Equipment.h"
#include <algorithm>
#include <cmath>
namespace dungeon {
void stepCombat(Hero& h,Room& r,Progress& p,float dt,Mood& mood) {
 h.cooldown=std::max(0.f,h.cooldown-dt); h.hurt=std::max(0.f,h.hurt-dt);
 for(int i=0;i<r.enemyCount;i++) {
  auto &e=r.enemies[i]; if(!e.alive) continue;
  e.phase+=dt; e.x=e.home+std::sin(e.phase*1.8f)*7; e.cooldown-=dt;
  if(std::abs(e.x-(h.x+6))<23 && std::abs(h.y-Floor)<24) {
   mood=Mood::Attack;
   if(h.cooldown<=0) {
    e.hp-=12+(p.level-1)*2+gearBonus(p,GearKind::Weapon)*2+gearBonus(p,GearKind::Accessory); h.cooldown=0.55f;
    if(e.hp<=0) {
     e.alive=false; p.kills++; p.gold+=5; p.xp+=15;
     if(e.kind==Kind::King) { p.gold+=40; p.xp+=80; }
     while(p.xp>=p.level*40) { p.xp-=p.level*40; p.level++; h.maxHp+=10; h.hp=h.maxHp; }
     continue;
    }
   }
   if(e.cooldown<=0) {
    float damage=e.kind==Kind::King?(e.hp<e.maxHp/2?13:9):5;
    h.hp-=std::max(1.f,damage-gearBonus(p,GearKind::Armor)-gearBonus(p,GearKind::Helmet));
    h.hurt=0.22f; e.cooldown=e.kind==Kind::King?0.9f:1.3f;
   }
  }
 }
}
}
