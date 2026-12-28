#include "Game.h"
#include "WorldGenerator.h"
#include "Physics.h"
#include "Combat.h"
#include "Equipment.h"
#include "ItemEnchant.h"
#include "Skills.h"
#include "AdventureSystems.h"
#include <cmath>
#include <algorithm>
namespace dungeon {
static float distance(float x,float y,float a,float b) { float dx=x-a,dy=y-b; return std::sqrt(dx*dx+dy*dy); }
static void doorPosition(uint8_t d,float& x,float& y) {
 x=d==West?center(0):d==East?center(19):center(10);
 y=d==North?center(0):d==South?center(8):center(4);
}
void Game::begin(const Progress& p) {
 progress=p; progress.bestFloor=std::max(progress.bestFloor,progress.mapX+1);
 hero=Hero{}; hero.maxHp=100+(progress.level-1)*10+(hasSkill(progress,Skill::Fortitude)?10:0)+(hasSkill(progress,Skill::IronHeart)?20:0)+equipmentBonuses(progress).get(ItemStat::Health)+2*progress.portalAttunement; hero.hp=hero.maxHp;
 workshopTime=0;workshopRevision=0; paused=false; checkpoint=false; mood=Mood::Explore;
 restartRoom();
}
void Game::restartRoom(uint8_t entrance) {
 room=generateRoom(progress.seed,progress.mapX,progress.mapY,progress.level);
 room.foundCompanion=findCompanion(progress);
 if(progress.mapY==0) {
  if(progress.spineFlags&1) for(int i=0;i<room.enemyCount;i++) room.enemies[i].alive=false;
  if(progress.spineFlags&2) room.chestOpen=true;
  if(progress.spineFlags&4) room.foundCompanion=0;
  if(progress.spineFlags&32) room.eventResolved=true;
  if(progress.spineFlags&8 && room.hiddenDoors&North) {
   room.doors|=North;room.hiddenDoors&=~North;room.tiles[10]=Tile::Floor;
  }
  if(progress.spineFlags&16 && room.hiddenDoors&South) {
   room.doors|=South;room.hiddenDoors&=~South;room.tiles[8*MapW+10]=Tile::Floor;
  }
 } else {
  if(progress.sideFlags&1)for(int i=0;i<room.enemyCount;i++)room.enemies[i].alive=false;
  if(progress.sideFlags&2)room.chestOpen=true;
  if(progress.sideFlags&4)room.eventResolved=true;
 }
 if(!entrance) entrance=progress.mapY<0?South:progress.mapY>0?North:West;
 hero.x=entrance==West?center(1):entrance==East?center(18):center(10);
 hero.y=entrance==North?center(1):entrance==South?center(7):center(4);
 hero.facing=entrance==West?Facing::Right:entrance==East?Facing::Left:entrance==North?Facing::Down:Facing::Up;
 hero.moving=false; navTime=0; goalX=goalY=-1; requestedDoor=0; hazardTime=0; secondWindUsed=false;
}
uint8_t Game::availableDoors() const {
 uint8_t allowed=room.doors;
 if(progress.mapY==0)allowed &= ~(West|progress.branchMask);
 if(std::abs(progress.mapY)>=2) {
  uint8_t direction=std::abs(progress.mapY)==4?(progress.mapY<0?South:North):(progress.mapY<0?North:South);
  allowed &= direction;
 }
 return allowed;
}
bool Game::requestDoor(uint8_t d) {
 if((d!=West&&d!=East&&d!=North&&d!=South)||!(availableDoors()&d))return false;
 requestedDoor=d;return true;
}
void Game::enterDoor(uint8_t d) {
 if(progress.mapY==0) {
  if(d==East) { progress.mapX++; progress.branchMask=0; progress.spineFlags=0; }
  else if(d==North||d==South) {
   progress.spineFlags=(progress.spineFlags&60u)|1u|(room.chestOpen?2u:0u);
   progress.branchMask|=d; progress.mapY=(d==North?-1:1)*(sideFeature(progress.seed,progress.mapX,d)==SideFeature::Portal?2:1);
   progress.sideFlags=0;
  }
 } else {
  if(std::abs(progress.mapY)>=2 && std::abs(progress.mapY)<4) progress.mapY+=progress.mapY<0?-1:1;
  else progress.mapY=0;
  progress.sideFlags=0;
 }
 progress.room++; advanceCompanionMissions(progress); restartRoom(oppositeDoor(d));
 progress.bestFloor=std::max(progress.bestFloor,progress.mapX+1);
 if(room.type==RoomType::Rest) hero.hp=std::min(hero.maxHp,hero.hp+30);
 if(room.type==RoomType::Boss || room.type==RoomType::PortalBoss) hero.hp=std::min(hero.maxHp,hero.hp+hero.maxHp*0.15f);
 checkpoint=true;
}
void Game::tick(float dt) {
 checkpoint=false; if(paused || !progress.classId) return;
 workshopTime-=dt;
 if(progress.autoGear && workshopTime<=0) {
  workshopTime=5;
  if(autoWorkshop(progress)){checkpoint=true;workshopRevision++;}
 }
 auto bonuses=equipmentBonuses(progress);
 float expectedMax=100+(progress.level-1)*10+(hasSkill(progress,Skill::Fortitude)?10:0)+(hasSkill(progress,Skill::IronHeart)?20:0)+bonuses.get(ItemStat::Health)+2*progress.portalAttunement;
 if(expectedMax!=hero.maxHp) {hero.maxHp=expectedMax;hero.hp=std::min(hero.hp,hero.maxHp);}
 if(hero.hp<=0) {
  mood=Mood::Dead; progress.deaths++; progress.room=0; progress.mapX=0; progress.mapY=0;
  progress.branchMask=0; progress.spineFlags=0; hero.hp=hero.maxHp; hero.cooldown=0;
  restartRoom(); checkpoint=true; return;
 }
 if(claimBossLoot(progress)) checkpoint=true;
 companionTime+=dt;
 if(companionTime>=5) {
  companionTime-=5;
  companionPulse(hero,progress);
 }
 hero.shield=std::max(0.f,hero.shield-dt);hero.aura=std::max(0.f,hero.aura-dt);
 mood=Mood::Explore;
 if(hasSkill(progress,Skill::SecondWind) && !secondWindUsed && hero.hp<hero.maxHp*0.2f) {
  hero.hp=std::min(hero.maxHp,hero.hp+20); secondWindUsed=true; mood=Mood::Heal;
 }
 if(hasSkill(progress,Skill::Regen)) {
  regenTime+=dt; if(regenTime>=3) { regenTime-=3; hero.hp=std::min(hero.maxHp,hero.hp+1+(hasSkill(progress,Skill::Vitality)?2:0)+(hasSkill(progress,Skill::Restoration)?1:0)); }
 }
 if(progress.potions && hero.hp<hero.maxHp) {
  uint32_t healing=potionHealing(progress);
  // A potion stronger than the entire health bar must still be usable while alive.
  float threshold=healing>=hero.maxHp?hero.maxHp*0.5f:float(healing);
  if(hero.maxHp-hero.hp>=threshold) {
   progress.potions--;hero.hp=std::min(hero.maxHp,hero.hp+healing);mood=Mood::Heal;checkpoint=true;
  }
 }
 float tx=hero.x,ty=hero.y,best=1000000; bool fighting=false;
 for(int i=0;i<room.enemyCount;i++) {
  const auto &e=room.enemies[i]; if(!e.alive) continue;
  float d=distance(hero.x,hero.y,e.x,e.y);
  if(d<best) {best=d;tx=e.x;ty=e.y;fighting=true;}
 }
 if(!fighting && room.hiddenDoors) {
  uint8_t found=room.hiddenDoors;room.doors|=found;room.hiddenDoors=0;
  if(found&North) {progress.spineFlags|=8u;room.tiles[10]=Tile::Floor;}
  if(found&South) {progress.spineFlags|=16u;room.tiles[8*MapW+10]=Tile::Floor;}
  checkpoint=true;
 }
 if(!fighting && progress.mapY!=0 && !(progress.sideFlags&1)) {progress.sideFlags|=1;checkpoint=true;}
 bool hasSpace=canAwardGear(progress,progress.room+1);
 uint8_t exit=0;
 if(!fighting && room.foundCompanion) {
  tx=room.companionX; ty=room.companionY;
  if(distance(hero.x,hero.y,tx,ty)<9) {
   if(rescueCompanion(progress,room.foundCompanion)) {
    if(progress.mapY==0) progress.spineFlags|=4u;
    checkpoint=true;
   }
   room.foundCompanion=0;
  }
 } else if(!fighting && !room.eventResolved &&
   (room.type==RoomType::Shrine || room.type==RoomType::Merchant || room.type==RoomType::Challenge)) {
  tx=room.chestX;ty=room.chestY;
  if(distance(hero.x,hero.y,tx,ty)<10) {
   if(room.type==RoomType::Shrine) hero.hp=std::min(hero.maxHp,hero.hp+hero.maxHp*0.35f);
   else if(room.type==RoomType::Merchant) {
    // Buy only needed potions and retain an emergency gold reserve.
    for(int i=0;i<2 && progress.potions<3 && progress.gold>=3*PotionPrice;i++) buyPotion(progress);
   } else {
    progress.gold+=30; if(progress.essence<UINT32_MAX)progress.essence++;
    progress.companionMaterials+=std::min(2u,UINT32_MAX-progress.companionMaterials);
   }
   room.eventResolved=true;
   if(progress.mapY==0)progress.spineFlags|=32u;else progress.sideFlags|=4u;
   checkpoint=true;mood=Mood::Loot;
  }
 } else if(!fighting && room.hasChest && !room.chestOpen && hasSpace) {
  tx=room.chestX;ty=room.chestY;
  if(distance(hero.x,hero.y,tx,ty)<10 && (room.type==RoomType::Secret?awardBossLoot(progress,progress.mapX+1):awardGear(progress,progress.room+1))) {
   companionChestBonus(progress);
   room.chestOpen=true; progress.gold+=room.type==RoomType::Treasure?24:12;
   if(progress.mapY!=0) {progress.sideFlags|=2;checkpoint=true;}
   if(progress.potions<MaxPotions) progress.potions++;
   if(hasSkill(progress,Skill::Treasure)) progress.gold+=5;
   if(hasSkill(progress,Skill::Prospector)) { progress.gold+=(room.type==RoomType::Treasure?24:12)/4; }
   if(hasSkill(progress,Skill::Merchant)) { progress.gold+=(room.type==RoomType::Treasure?24:12)/2; }
   if(hasSkill(progress,Skill::Lucky) && progress.potions<MaxPotions && ((progress.seed^(progress.room*2654435761u))%4)==0) progress.potions++;
   mood=Mood::Loot;
  }
 } else if(!fighting) {
  if(requestedDoor && (room.doors&requestedDoor)) exit=requestedDoor;
  else if(progress.mapY<=-2 || progress.mapY>=2) {
   bool outward=std::abs(progress.mapY)<4;
   exit=progress.mapY<0?(outward?North:South):(outward?South:North);
  }
  else if(progress.mapY<0) exit=South;
  else if(progress.mapY>0) exit=North;
  else {
   uint8_t remaining=room.doors & ~progress.branchMask;
   if(profile!=Profile::Aggressive && (remaining&North)) exit=North;
   else if(profile!=Profile::Aggressive && (remaining&South)) exit=South;
   else exit=East;
  }
  doorPosition(exit,tx,ty);
  if(distance(hero.x,hero.y,tx,ty)<5) { enterDoor(exit); return; }
 }
 float dist=distance(hero.x,hero.y,tx,ty);
 hero.moving=false;
 if(fighting && dist<attackRange(progress)-2) {
  float dx=tx-hero.x,dy=ty-hero.y;
  hero.facing=std::abs(dx)>std::abs(dy)?(dx>0?Facing::Right:Facing::Left):(dy>0?Facing::Down:Facing::Up);
 }
 if(!(fighting && dist<attackRange(progress)-2) && dist>1) {
  navTime-=dt;
  if(navTime<=0 || std::abs(tx-goalX)>8 || std::abs(ty-goalY)>8) {
   if(!nextWaypoint(room,hero.x,hero.y,tx,ty,wayX,wayY)) {wayX=hero.x;wayY=hero.y;}
   goalX=tx;goalY=ty;navTime=0.12f;
  }
  float dx=wayX-hero.x,dy=wayY-hero.y;
  if(std::abs(dx)>std::abs(dy)) hero.facing=dx>0?Facing::Right:Facing::Left;
  else if(std::abs(dy)>0.1f) hero.facing=dy>0?Facing::Down:Facing::Up;
  float speed=Speed*(profile==Profile::Defensive?0.8f:1.f)+gearBonus(progress,GearKind::Boots)*2+bonuses.get(ItemStat::Speed);
  if(hasSkill(progress,Skill::Fleet)) speed+=3;
  if(hasSkill(progress,Skill::Dash)) speed+=6;
  if(hasSkill(progress,Skill::Sprint)) speed+=4;
  if(hasSkill(progress,Skill::Quickstep) && hero.hp<hero.maxHp*0.4f) speed+=5;
  if(hasSkill(progress,Skill::Warpath) && fighting) speed+=5;
  if(hasSkill(progress,Skill::SwiftPath)) speed+=5;
  if(hasSkill(progress,Skill::BattleSprint) && fighting) speed+=4;
  if(hasSkill(progress,Skill::DesperateSpeed) && hero.hp<hero.maxHp*0.4f) speed+=4;
  if(hasSkill(progress,Skill::Windwalk)) speed*=1.1f;
  hero.moving=moveToward(room,hero.x,hero.y,wayX,wayY,speed*dt);
 }
 hazardTime=std::max(0.f,hazardTime-dt);
 int hx=tileX(hero.x),hy=tileY(hero.y);
 if(hx>=0&&hx<MapW&&hy>=0&&hy<MapH&&room.tiles[hy*MapW+hx]==Tile::Hazard&&hazardTime<=0) {
  if(!hasSkill(progress,Skill::TrapMaster)) { hero.hp-=hasSkill(progress,Skill::Pathfinder)?1.5f:3.f; hero.hurt=0.22f; }
  hazardTime=0.8f;
 }
 uint32_t previousBossKills=progress.bossKills, previousEssence=progress.essence;
 stepCombat(hero,room,progress,dt,mood);
 if(progress.bossKills!=previousBossKills) { progress.spineFlags|=1u; checkpoint=true; }
 if(progress.essence!=previousEssence) checkpoint=true;
}
const char* Game::moodName() const {
 switch(mood) { case Mood::Attack:return "attack"; case Mood::Loot:return "loot";
 case Mood::Heal:return "heal"; case Mood::Dead:return "dead"; default:return "explore"; }
}
}
