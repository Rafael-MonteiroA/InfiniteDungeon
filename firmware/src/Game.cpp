#include "Game.h"
#include "WorldGenerator.h"
#include "Physics.h"
#include "Combat.h"
#include "Equipment.h"
#include "Skills.h"
#include <cmath>
namespace dungeon {
void Game::begin(const Progress& p) {
 progress=p; hero=Hero{}; hero.maxHp=100+(progress.level-1)*10; hero.hp=hero.maxHp;
 restartRoom();
}
void Game::restartRoom() { room=generateRoom(progress.seed,progress.room); hero.x=18; hero.y=Floor; hero.vy=0; hero.grounded=true; hero.jumps=0; }
void Game::tick(float dt) {
 checkpoint=false; if(paused) return;
 if(hero.hp<=0) {
  mood=Mood::Dead; progress.deaths++; hero.hp=hero.maxHp; restartRoom(); checkpoint=true; return;
 }
 mood=Mood::Explore;
 if(hasSkill(progress,Skill::Regen)) {
  regenTime+=dt;
  if(regenTime>=3) { regenTime-=3; if(hero.hp<hero.maxHp) hero.hp+=1; }
 }
 if(hero.hp<hero.maxHp*0.35f && progress.potions) {
  progress.potions--; hero.hp+=35; if(hero.hp>hero.maxHp) hero.hp=hero.maxHp; mood=Mood::Heal;
 }
 bool near=false;
 for(int i=0;i<room.enemyCount;i++) {
  const auto &e=room.enemies[i];
  if(e.alive && std::abs(e.x-(hero.x+6))<19 && std::abs(hero.y-Floor)<24) near=true;
 }
 float speed=(profile==Profile::Defensive?Speed*0.8f:Speed)+gearBonus(progress,GearKind::Boots)*2;
 if(hasSkill(progress,Skill::Dash)) speed+=6;
 bool jump=obstacleAhead(hero,room);
 if(jump) mood=Mood::Jump;
 stepPhysics(hero,room,dt,near?0:speed,jump && !near,hasSkill(progress,Skill::DoubleJump));
 stepCombat(hero,room,progress,dt,mood);
 if(!room.chestOpen && hero.x+12>=room.chestX && awardGear(progress,progress.room+1)) {
  room.chestOpen=true; progress.gold+=12; progress.potions++; mood=Mood::Loot;
  if(hasSkill(progress,Skill::Treasure)) progress.gold+=5;
  if(hasSkill(progress,Skill::Lucky) && ((progress.seed^(progress.room*2654435761u))%4)==0) progress.potions++;
 }
 if(hero.x>=RoomWidth-14) {
  progress.room++; restartRoom(); checkpoint=true;
 }
}
const char* Game::moodName() const {
 switch(mood) {
 case Mood::Attack:return "attack"; case Mood::Jump:return "jump"; case Mood::Loot:return "loot";
 case Mood::Heal:return "heal"; case Mood::Dead:return "dead"; default:return "explore";
 }
}
}
