#include "WorldGenerator.h"
#include <algorithm>
namespace dungeon {
static uint32_t mix(uint32_t v) { v^=v>>16; v*=0x7feb352du; v^=v>>15; v*=0x846ca68bu; return v^(v>>16); }
static uint32_t next(uint32_t& v) { v=mix(v+0x9e3779b9u); return v; }
uint8_t oppositeDoor(uint8_t d) {
 switch(d) { case West:return East; case East:return West; case North:return South; case South:return North; default:return 0; }
}
const char* roomTypeName(RoomType t) {
 static const char* names[]={"Normal","Treasure","Elite","Trap","Rest","Boss","Secret","Portal","Portal boss","Shrine","Merchant","Challenge"};
 unsigned i=unsigned(t); return i<11?names[i]:"Normal";
}
SideFeature sideFeature(uint32_t seed,uint32_t x,uint8_t direction) {
 uint32_t roll=mix(seed^(x*0x9e3779b9u)^(uint32_t(direction)*0x85ebca6bu)^0x1f37a9u)%100;
 return roll<22?SideFeature::Secret:roll<38?SideFeature::Portal:SideFeature::Normal;
}
Room generateRoom(uint32_t seed,uint32_t x,int32_t y,uint32_t heroLevel) {
 Room r;
 uint32_t chapter=x/10;
 r.biome=static_cast<Biome>(chapter%9);
 uint32_t spine=mix(seed^(x*0x9e3779b9u));
 bool portal=y!=0 && sideFeature(seed,x,y<0?North:South)==SideFeature::Portal;
 bool boss=(y==0 && x%10==9) || (portal && (y==-4 || y==4));
 if(y==0) {
  r.doors=East|(x?West:0);
  if(!boss && spine%100<48) r.doors|=North;
  if(!boss && (spine>>8)%100<38) r.doors|=South;
  for(uint8_t d:{uint8_t(North),uint8_t(South)}) if((r.doors&d) && sideFeature(seed,x,d)==SideFeature::Secret) {
   r.hiddenDoors|=d;r.doors&=~d;
  }
 } else if(y<=-2 || y>=2) r.doors=uint8_t(y<0?South:North)|uint8_t(y<0?North:South);
 else r.doors=y<0?South:North;
 uint32_t v=mix(spine^uint32_t(y)*0x85ebca6bu);
 bool eliteRoll=!boss && mix(spine^uint32_t(y)*0x85ebca6bu^0x91b3u)%100<5;
 if(boss) r.type=portal?RoomType::PortalBoss:RoomType::Boss;
 else if(portal) r.type=RoomType::Portal;
 else if(y!=0 && sideFeature(seed,x,y<0?North:South)==SideFeature::Secret) r.type=RoomType::Secret;
 else if(eliteRoll) r.type=RoomType::Elite;
 else if(y!=0) r.type=(v%4==0)?RoomType::Rest:RoomType::Treasure;
 else if(x && v%100<4) r.type=RoomType::Shrine;
 else if(x && v%100<8) r.type=RoomType::Merchant;
 else if(x && v%100<12) r.type=RoomType::Challenge;
 else if(x && v%7==0) r.type=RoomType::Trap;
 for(int ty=0;ty<MapH;ty++) for(int tx=0;tx<MapW;tx++) {
  auto &tile=r.tiles[ty*MapW+tx];
  if(tx==0||ty==0||tx==MapW-1||ty==MapH-1) tile=Tile::Wall;
  else if(ty==4 || tx==10 || tx<=2 || tx>=17 || ty<=1 || ty>=7) tile=Tile::Floor;
  else if(boss) {
   // Open arenas with four pillars around the central fighting lane.
   tile=((tx==5||tx==14)&&(ty==2||ty==6))?Tile::Pillar:Tile::Floor;
  } else {
   uint32_t roll=next(v)%100;
   unsigned pillars=12+(chapter%4)*3;
   tile=roll<pillars?Tile::Pillar:roll<pillars+(r.type==RoomType::Trap?12:chapter?3:0)?Tile::Hazard:Tile::Floor;
   // Each new chapter introduces a recognizable side-room pattern.
   unsigned theme=chapter%9;
   if(theme==1 && tx%4==0 && (ty==2||ty==6)) tile=Tile::Pillar;
   if(theme==2 && (ty==3||ty==5) && tx%5==2) tile=Tile::Pillar;
   if(theme==3 && (ty==3||ty==5) && tx%4==1) tile=Tile::Hazard;
   if(theme==4 && (ty==2||ty==6) && tx%3==0) tile=Tile::Pillar;
   if(theme==5 && (ty==2||ty==6) && tx%3==1) tile=Tile::Pillar;
   if(theme==6 && (ty==3||ty==5) && tx%5==3) tile=Tile::Pillar;
   if(theme==7 && (ty==2||ty==6) && tx%4==2) tile=Tile::Pillar;
   if(theme==8 && (ty==3||ty==5) && tx%4==2) tile=Tile::Hazard;
  }
 }
 if(r.doors&West) r.tiles[4*MapW]=Tile::Floor;
 if(r.doors&East) r.tiles[4*MapW+19]=Tile::Floor;
 if(r.doors&North) r.tiles[10]=Tile::Floor;
 if(r.doors&South) r.tiles[8*MapW+10]=Tile::Floor;
 if(r.type==RoomType::Trap) { r.tiles[4*MapW+6]=Tile::Hazard; r.tiles[4*MapW+12]=Tile::Hazard; }
 bool event=r.type==RoomType::Shrine || r.type==RoomType::Merchant || r.type==RoomType::Challenge;
 r.hasChest=r.type!=RoomType::Rest && !boss && !event;
 r.chestX=center(16); r.chestY=center(4);
 r.enemyCount=boss?1:(r.type==RoomType::Rest || r.type==RoomType::Shrine || r.type==RoomType::Merchant)?0:r.type==RoomType::Challenge?3:2;
 static const Kind pools[9][4]={
  {Kind::Skeleton,Kind::Bat,Kind::Slime,Kind::Skeleton},
  {Kind::Wraith,Kind::Bat,Kind::Golem,Kind::Wraith},
  {Kind::Stalker,Kind::Golem,Kind::Sentinel,Kind::Stalker},
  {Kind::Sentinel,Kind::Revenant,Kind::Wraith,Kind::Sentinel},
  {Kind::Revenant,Kind::Stalker,Kind::Golem,Kind::Revenant},
  {Kind::Briar,Kind::Briar,Kind::Slime,Kind::Stalker},
  {Kind::Prism,Kind::Golem,Kind::Prism,Kind::Wraith},
  {Kind::Seraph,Kind::Sentinel,Kind::Seraph,Kind::Bat},
  {Kind::Shade,Kind::Shade,Kind::Revenant,Kind::Stalker}
 };
 float depth=1.f+0.075f*float(x)+0.18f*float(chapter);
 float levelScale=1.f+std::min(2.f,0.045f*float(heroLevel>0?heroLevel-1:0));
 float damageScale=(1.f+0.045f*float(x)+0.12f*float(chapter))*
  (1.f+std::min(1.4f,0.035f*float(heroLevel>0?heroLevel-1:0)));
 for(int i=0;i<r.enemyCount;i++) {
  // A special boss is guaranteed on every fourth boss floor.
  bool special=boss && (portal || (chapter+1)%4==0 || mix(spine^0xa57f31u)%100<30);
  Kind k=boss?(special?Kind::Sovereign:Kind::King):r.type==RoomType::Secret && i==0?Kind::Mimic:pools[chapter%9][next(v)%4];
  float hp=38;
  switch(k) {
   case Kind::King:hp=190;break;
   case Kind::Sovereign:hp=285;break;
   case Kind::Bat:hp=26;break;
   case Kind::Slime:hp=32;break;
   case Kind::Wraith:hp=34;break;
   case Kind::Golem:hp=52;break;
   case Kind::Stalker:hp=36;break;
   case Kind::Sentinel:hp=48;break;
   case Kind::Revenant:hp=43;break;
   case Kind::Briar:hp=44;break;
   case Kind::Prism:hp=54;break;
   case Kind::Seraph:hp=40;break;
   case Kind::Shade:hp=38;break;
   default:break;
  }
  bool elite=(r.type==RoomType::Elite || r.type==RoomType::Secret || r.type==RoomType::Challenge) && i==0;
  hp*=depth*levelScale*(elite?1.55f:1.f);
  r.enemies[i].x=center(boss?13:8+i*3); r.enemies[i].y=center(4);
  r.enemies[i].hp=r.enemies[i].maxHp=hp; r.enemies[i].damageScale=damageScale;
  r.enemies[i].kind=k; r.enemies[i].alive=true; r.enemies[i].cooldown=0.8f;
  if(boss) r.enemies[i].bossStyle=static_cast<BossStyle>(1+(portal?mix(v):chapter)%4);
  r.enemies[i].elite=elite; if(elite) r.enemies[i].damageScale*=1.25f;
 }
 return r;
}
}
