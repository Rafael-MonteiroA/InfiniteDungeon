#include "WorldGenerator.h"
namespace dungeon {
static uint32_t randomStep(uint32_t &s) { s^=s<<13; s^=s>>17; s^=s<<5; return s; }
Room generateRoom(uint32_t seed,uint32_t index) {
 uint32_t r=seed^(0x9e3779b9u*(index+1)); if(!r) r=1;
 Room room; room.biome=static_cast<Biome>((index/16)%5); room.blockCount=3;
 for(int i=0;i<3;i++) {
  float x=82+i*125+randomStep(r)%19;
  float w=15+randomStep(r)%12;
  float top=105+randomStep(r)%9;
  room.blocks[i]={x,w,top};
 }
 bool boss=index%8==7; room.enemyCount=boss?1:2;
 for(int i=0;i<room.enemyCount;i++) {
  // Each region favors a different creature while retaining mixed encounters.
  static const uint8_t weights[5][4]={{0,0,1,2},{1,1,2,0},{0,0,0,1},{2,2,0,1},{2,1,1,0}};
  auto biome=static_cast<unsigned>(room.biome);
  Kind k=boss?Kind::King:static_cast<Kind>(weights[biome][randomStep(r)%4]);
  float hp=k==Kind::King?160:k==Kind::Skeleton?38:k==Kind::Bat?24:30;
  hp=(hp+float(index/4)*3)*1.15f;
  float x=boss?350:215+i*175+randomStep(r)%15;
  room.enemies[i]={x,x,hp,hp,0.8f,0,k,true};
 }
 return room;
}
}
