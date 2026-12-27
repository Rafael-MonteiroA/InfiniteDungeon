#include "WorldGenerator.h"
namespace dungeon {
static uint32_t mix(uint32_t v) { v^=v>>16; v*=0x7feb352du; v^=v>>15; v*=0x846ca68bu; return v^(v>>16); }
static uint32_t next(uint32_t& v) { v=mix(v+0x9e3779b9u); return v; }
uint8_t oppositeDoor(uint8_t d) {
 switch(d) { case West:return East; case East:return West; case North:return South; case South:return North; default:return 0; }
}
const char* roomTypeName(RoomType t) {
 static const char* names[]={"Normal","Treasure","Elite","Trap","Rest","Boss"};
 unsigned i=unsigned(t); return i<6?names[i]:"Normal";
}
Room generateRoom(uint32_t seed,uint32_t x,int32_t y) {
 Room r; r.biome=static_cast<Biome>((x/16)%5);
 uint32_t spine=mix(seed^(x*0x9e3779b9u));
 bool boss=y==0 && x>0 && x%8==7;
 if(y==0) {
  r.doors=East|(x?West:0);
  if(!boss && spine%100<48) r.doors|=North;
  if(!boss && (spine>>8)%100<38) r.doors|=South;
 } else r.doors=y<0?South:North;
 uint32_t v=mix(spine^uint32_t(y)*0x85ebca6bu);
 if(boss) r.type=RoomType::Boss;
 else if(y!=0) r.type=(v%4==0)?RoomType::Rest:RoomType::Treasure;
 else if(x && v%11==0) r.type=RoomType::Elite;
 else if(x && v%7==0) r.type=RoomType::Trap;
 for(int ty=0;ty<MapH;ty++) for(int tx=0;tx<MapW;tx++) {
  auto &tile=r.tiles[ty*MapW+tx];
  if(tx==0||ty==0||tx==MapW-1||ty==MapH-1) tile=Tile::Wall;
  else if(ty==4 || tx==10 || tx<=2 || tx>=17 || ty<=1 || ty>=7) tile=Tile::Floor;
  else { uint32_t roll=next(v)%100; tile=roll<15?Tile::Pillar:roll<21&&r.type==RoomType::Trap?Tile::Hazard:Tile::Floor; }
 }
 if(r.doors&West) r.tiles[4*MapW]=Tile::Floor;
 if(r.doors&East) r.tiles[4*MapW+19]=Tile::Floor;
 if(r.doors&North) r.tiles[10]=Tile::Floor;
 if(r.doors&South) r.tiles[8*MapW+10]=Tile::Floor;
 if(r.type==RoomType::Trap) { r.tiles[4*MapW+6]=Tile::Hazard; r.tiles[4*MapW+12]=Tile::Hazard; }
 r.hasChest=r.type!=RoomType::Rest;
 r.chestX=center(16); r.chestY=center(4);
 r.enemyCount=r.type==RoomType::Boss?1:r.type==RoomType::Rest?0:r.type==RoomType::Elite?3:2;
 static const uint8_t weights[5][4]={{0,0,1,2},{1,1,2,0},{0,0,0,1},{2,2,0,1},{2,1,1,0}};
 for(int i=0;i<r.enemyCount;i++) {
  Kind k=boss?Kind::King:static_cast<Kind>(weights[unsigned(r.biome)][next(v)%4]);
  float hp=k==Kind::King?160:k==Kind::Skeleton?38:k==Kind::Bat?24:30;
  hp=(hp+float(x/4)*3)*1.15f; if(r.type==RoomType::Elite) hp*=1.2f;
  r.enemies[i].x=center(boss?13:8+i*3);
  r.enemies[i].y=center(4); r.enemies[i].hp=r.enemies[i].maxHp=hp;
  r.enemies[i].kind=k; r.enemies[i].alive=true; r.enemies[i].cooldown=0.8f;
 }
 return r;
}
}
