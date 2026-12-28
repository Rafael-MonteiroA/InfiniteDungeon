#include "Combat.h"
#include "Equipment.h"
#include "ItemEnchant.h"
#include "Skills.h"
#include "Physics.h"
#include "AdventureSystems.h"
#include <algorithm>
#include <cmath>
namespace dungeon {
void stepCombat(Hero& h,Room& r,Progress& p,float dt,Mood& mood) {
 auto bonuses=equipmentBonuses(p);
 h.cooldown=std::max(0.f,h.cooldown-dt); h.hurt=std::max(0.f,h.hurt-dt);
 h.attackFlash=std::max(0.f,h.attackFlash-dt);
 // Boss abilities use elapsed time and fixed enemy slots.
 for(int i=0;i<r.enemyCount;i++) {
  auto &boss=r.enemies[i]; if(!boss.alive || !isBoss(boss.kind))continue;
  float old=boss.bossClock;boss.bossClock+=dt;
  boss.shieldTime=std::max(0.f,boss.shieldTime-dt);
  if(boss.bossStyle==BossStyle::Shield && int(boss.bossClock/6)>int(old/6))boss.shieldTime=1.4f;
  if(boss.bossStyle==BossStyle::Regenerate && int(boss.bossClock/3)>int(old/3))
   boss.hp=std::min(boss.maxHp,boss.hp+boss.maxHp*0.01f);
  if(boss.hp<=boss.maxHp*0.5f && !boss.bossPhase) {
   boss.bossPhase=true;boss.damageScale*=boss.bossStyle==BossStyle::Frenzy?1.18f:1.08f;
  }
  if(boss.bossStyle==BossStyle::Summon && boss.hp<=boss.maxHp*0.6f && !boss.summoned) {
   boss.summoned=true;
   for(int j=0;j<2 && r.enemyCount<3;j++) {
    auto &minion=r.enemies[r.enemyCount++];minion=Enemy{};
    minion.kind=Kind::Skeleton;minion.x=center(8+j*4);minion.y=center(4);
    minion.hp=minion.maxHp=std::max(15.f,boss.maxHp*0.065f);
    minion.damageScale=boss.damageScale*0.8f;minion.alive=true;minion.cooldown=1.f;
   }
  }
 }
 for(int i=0;i<r.enemyCount;i++) {
  auto &e=r.enemies[i]; if(!e.alive) continue;
  e.frozen=std::max(0.f,e.frozen-dt);
  e.hitFlash=std::max(0.f,e.hitFlash-dt); e.phase+=dt; e.cooldown-=dt;
  float dx=e.x-h.x,dy=e.y-h.y,dist=std::sqrt(dx*dx+dy*dy);
  if(dist<attackRange(p)) {
   mood=Mood::Attack;
   if(h.cooldown<=0) {
    float damage=12+(p.level-1)*2+gearBonus(p,GearKind::Weapon)*2+gearBonus(p,GearKind::Accessory)+bonuses.get(ItemStat::Attack);
    if(p.classId==1 && h.hp<h.maxHp*0.5f) damage*=1.1f;
    if(p.classId==2 && (h.swings+1)%3==0) damage*=1.25f;
    if(p.classId==3) damage*=0.95f;
    bool frostBolt=p.classId==3 && (h.swings+1)%4==0;
    if(frostBolt) damage*=1.3f;
    damage+=companionDamage(p);
    damage*=1.f+0.025f*relicStrength(p,1);
    h.swings++;
    if(hasSkill(p,Skill::Power) && h.swings%3==0) damage*=1.5f;
    if(hasSkill(p,Skill::Execution) && e.hp<e.maxHp*0.25f) damage*=1.2f;
    if(hasSkill(p,Skill::Fury) && h.hp<h.maxHp*0.4f) damage*=1.15f;
    if(hasSkill(p,Skill::DoubleStrike) && h.swings%5==0) damage*=1.5f;
    if(hasSkill(p,Skill::Slayer) && isBoss(e.kind)) damage*=1.25f;
    if(hasSkill(p,Skill::BattleRhythm) && h.swings%4==0) damage*=1.25f;
    if(hasSkill(p,Skill::Tempered)) damage*=1.08f;
    if(hasSkill(p,Skill::Kingslayer) && isBoss(e.kind)) damage*=1.1f;
    if(hasSkill(p,Skill::LastStand) && h.hp<h.maxHp*0.4f) damage*=1.1f;
    uint32_t roll=p.seed^(p.room*2654435761u)^(h.swings*2246822519u);
    roll^=roll>>16; roll*=3266489917u; roll^=roll>>13;
    uint32_t crit=(hasSkill(p,Skill::Critical)?(hasSkill(p,Skill::Precision)?30u:20u):0u)+bonuses.get(ItemStat::Critical);
    if(roll%100<std::min(75u,crit)) damage*=hasSkill(p,Skill::CriticalMaster)?2.25f:2.f;
    if(e.kind==Kind::Golem || e.kind==Kind::Sentinel || e.kind==Kind::Prism) damage*=0.85f;
    if(e.shieldTime>0) damage*=0.5f;
    auto effect=legendaryEffect(p);
    if(effect==1) h.hp=std::min(h.maxHp,h.hp+damage*0.08f);
    h.hp=std::min(h.maxHp,h.hp+damage*std::min(30u,bonuses.get(ItemStat::Leech))*0.01f);
    if(effect==2 || frostBolt) e.frozen=1.2f;
    e.hp-=damage; e.lastDamage=damage; e.hitFlash=0.32f; h.cooldown=hasSkill(p,Skill::Skirmisher)?0.48f:p.classId==2?0.46f:0.55f; h.attackFlash=0.20f;
    if(e.hp<=0) {
     e.alive=false; trainCompanion(p,p.companion,4); p.kills++; p.gold+=5; p.xp+=15;
     if(hasSkill(p,Skill::Scavenger)) p.gold+=4;
     p.gold+=companionGold(p);
     p.gold+=relicStrength(p,2);
     if(e.elite) {p.essence++; p.gold+=15;
      if(p.companionMaterials<UINT32_MAX)p.companionMaterials++;
     }
     if(isBoss(e.kind)) {
      p.gold+=40; p.xp+=80; p.bossKills++; awardBossLoot(p,p.mapX+1);
      if(r.type==RoomType::PortalBoss && p.portalShards<UINT32_MAX)p.portalShards++;
      p.fragments+=std::min(UINT32_MAX-p.fragments,e.kind==Kind::Sovereign?3u:1u);
      if(e.kind==Kind::Sovereign) awardRelic(p,p.mapX+1);
     }
     while(p.xp>=p.level*40) { p.xp-=p.level*40; p.level++; h.maxHp+=10; h.hp=h.maxHp; }
     continue;
    }
   }
   if(dist>=19) continue;
   if(e.windup>0) {
    e.windup-=dt; if(e.windup>0) continue;
    float base=isBoss(e.kind)?(e.hp<e.maxHp/2?13.f:9.f):
     e.kind==Kind::Golem?7.f:e.kind==Kind::Sentinel?6.5f:e.kind==Kind::Revenant?6.f:5.f;
    bool heavy=isBoss(e.kind) && e.attacks%3==2;
    float damage=base*1.10f*e.damageScale*(heavy?1.3f:1.f); e.attacks++;
    if(hasSkill(p,Skill::Ward) && h.hp<h.maxHp*0.35f) damage*=0.85f;
    if(hasSkill(p,Skill::RoyalGuard) && isBoss(e.kind)) damage*=0.8f;
    if(p.classId==1) damage*=0.92f;
    if(h.shield>0) damage*=0.75f;
    damage*=1.f-0.015f*relicStrength(p,0);
    uint32_t evade=(p.seed^(p.room*2654435761u)^(e.attacks*2246822519u)^uint32_t(e.phase*60));
    evade^=evade>>16;evade*=0x7feb352du;evade^=evade>>15;
    if(evade%100>=std::min(50u,bonuses.get(ItemStat::Evasion)))
     h.hp-=std::max(1.f,damage-gearBonus(p,GearKind::Armor)-gearBonus(p,GearKind::Helmet)-bonuses.get(ItemStat::Defense)-(hasSkill(p,Skill::Iron)?2:0)-(hasSkill(p,Skill::Bulwark)?1:0)-(hasSkill(p,Skill::SteelSkin)?2:0));
    h.hurt=0.22f; e.cooldown=isBoss(e.kind)?0.75f:0.85f; e.windup=0;
   } else if(e.cooldown<=0) e.windup=isBoss(e.kind)?(e.attacks%3==2?0.9f:0.55f):
    e.kind==Kind::Stalker||e.kind==Kind::Wraith?0.28f:e.kind==Kind::Golem?0.6f:0.38f;
  } else {
   if(e.windup>0) { e.windup=0; e.cooldown=0.4f; }
   if(dist<85) {
    e.routeTime-=dt;
    if(e.routeTime<=0) {
     if(!nextWaypoint(r,e.x,e.y,h.x,h.y,e.wayX,e.wayY)) {e.wayX=e.x;e.wayY=e.y;}
     e.routeTime=0.15f;
    }
    float speed=e.kind==Kind::Bat?38.f:e.kind==Kind::Slime?23.f:
     e.kind==Kind::Wraith?35.f:e.kind==Kind::Stalker?37.f:e.kind==Kind::Golem?21.f:e.kind==Kind::Shade?38.f:e.kind==Kind::Seraph?33.f:29.f;
    moveToward(r,e.x,e.y,e.wayX,e.wayY,speed*dt*(e.frozen>0?0.6f:1.f));
   }
  }
 }
}
}
