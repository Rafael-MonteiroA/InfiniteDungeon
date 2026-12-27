#include <TFT_eSPI.h>
#include "Renderer.h"
#include "Skills.h"
#include <algorithm>
#include <cmath>
namespace dungeon {
static TFT_eSPI display;
static TFT_eSprite canvas(&display);
Renderer::Renderer():lcd(&display),frame(&canvas) {}
bool Renderer::begin() {
 pinMode(15,OUTPUT); digitalWrite(15,HIGH); delay(20);
 lcd->init(); lcd->setRotation(1); pinMode(38,OUTPUT); digitalWrite(38,HIGH);
 frame->setColorDepth(16); return frame->createSprite(320,170)!=nullptr;
}
void Renderer::draw(const Game& g,float t,bool info) {
 auto &s=*frame;
 struct Palette { uint16_t ink,far,stone,edge; };
 static const Palette palettes[]={
  {0x1086,0x212D,0x424D,0x6B17}, {0x084A,0x124F,0x2B55,0x4C9C},
  {0x1806,0x322D,0x5A50,0x8B16}, {0x1802,0x3905,0x7108,0xC2C9},
  {0x084D,0x196F,0x3B76,0x7DDE}
 };
 auto palette=palettes[static_cast<unsigned>(g.room.biome)];
 const uint16_t ink=palette.ink, far=palette.far, stone=palette.stone, edge=palette.edge, gold=0xFE20, steel=0x9E9F;
 s.fillSprite(ink);
 int cam=std::max(0,std::min(240,int(g.hero.x)-105));
 // Layered crypt masonry and distant arches.
 for(int x=-int(cam*0.35f)%48-48;x<320;x+=48) {
  s.fillRect(x,33,43,80,far); s.fillRoundRect(x+7,38,29,61,12,ink);
  s.fillRect(x+3,99,38,3,stone);
 }
 for(int y=23;y<126;y+=12) {
  for(int x=-(cam%32)-32+((y/12)%2)*16;x<320;x+=32) {
   s.drawFastHLine(x,y,30,far); s.drawFastVLine(x,y,10,far);
  }
 }
 if(g.room.biome==Biome::Cavern || g.room.biome==Biome::Frozen) {
  for(int x=-(cam%39)-39;x<320;x+=39) {
   s.fillTriangle(x,22,x+17,22,x+8,36+(x*x%13),edge);
  }
 }
 s.fillRect(0,126,320,44,stone);
 if(g.room.biome==Biome::Inferno) {
  for(int x=-(cam%28)-28;x<320;x+=28) s.drawLine(x,149,x+17,155,0xF320);
 }
 for(int x=-(cam%24)-24;x<320;x+=24) {
  s.fillRect(x,126,22,3,edge); s.drawRect(x,132,24,13,ink);
  s.drawRect(x+10,146,24,13,ink);
 }
 for(int i=0;i<g.room.blockCount;i++) {
  auto b=g.room.blocks[i]; int x=int(b.x)-cam, y=int(b.top);
  s.fillRect(x,y,int(b.width),126-y,stone);
  s.drawRect(x,y,int(b.width),126-y,ink); s.fillRect(x,y,int(b.width),3,edge);
 }
 int cx=int(g.room.chestX)-cam;
 s.fillRoundRect(cx,113,19,13,3,g.room.chestOpen?stone:0x9A40);
 s.drawFastHLine(cx,118,19,gold); s.fillRect(cx+8,117,3,4,gold);
 for(int i=0;i<g.room.enemyCount;i++) {
  auto e=g.room.enemies[i]; if(!e.alive) continue;
  int x=int(e.x)-cam, bob=int(std::sin(t*5+i)*2);
  if(e.kind==Kind::Bat) {
   s.fillTriangle(x-13,111+bob,x,115,x-5,120,0xA2BA);
   s.fillTriangle(x+13,111+bob,x,115,x+5,120,0xA2BA);
  } else if(e.kind==Kind::Slime) {
   s.fillRoundRect(x-10,113+bob,20,13-bob,5,0x55A8);
   s.fillRect(x-5,117+bob,3,3,ink); s.fillRect(x+3,117+bob,3,3,ink);
  } else {
   uint16_t bone=e.kind==Kind::King?gold:steel;
   s.fillRect(x-5,105+bob,10,9,bone); s.fillRect(x-3,108+bob,2,3,ink);
   s.fillRect(x+1,108+bob,2,3,ink); s.fillRect(x-3,115,6,7,bone);
   s.fillRect(x-5,121,3,5,bone); s.fillRect(x+2,121,3,5,bone);
   if(e.kind==Kind::King) s.fillRect(x-6,101,12,4,gold);
  }
  s.fillRect(x-10,98,20,2,ink); s.fillRect(x-10,98,int(20*e.hp/e.maxHp),2,0xE986);
 }
 int x=int(g.hero.x)-cam, y=int(g.hero.y), stride=g.paused?0:int(t*9)%2;
 uint16_t cape=0xA946;
 s.fillTriangle(x-4,y-14,x+5,y-15,x-5,y-3,cape);
 s.fillRect(x+1,y-20,9,8,steel); s.fillRect(x+7,y-17,4,3,ink);
 s.fillRect(x+1,y-12,9,8,0x3D9F);
 int step=(!g.paused && g.hero.grounded && g.mood!=Mood::Attack)?stride:0;
 s.fillRect(x+1-step*2,y-4,3,4,steel);
 s.fillRect(x+7+step*2,y-4,3,4,steel);
 if(g.mood==Mood::Attack) s.drawLine(x+10,y-12,x+23,y-20,0xFFFF);
 else s.drawLine(x+11,y-8,x+15,y-20,steel);
 if(g.hero.hurt>0) s.drawRect(x-2,y-22,16,23,0xF800);
 s.fillRect(0,0,320,20,ink); s.fillRect(5,6,63,8,stone);
 s.fillRect(5,6,int(63*std::max(0.f,g.hero.hp)/g.hero.maxHp),8,0xD923);
 s.setTextColor(0xFFFF,ink); s.setTextSize(1); s.setCursor(74,6);
 s.printf("LV%lu  ROOM %lu  %s",(unsigned long)g.progress.level,(unsigned long)g.progress.room,g.paused?"PAUSE":g.moodName());
 s.fillRect(0,166,int(320.f*g.progress.xp/(g.progress.level*40)),3,gold);
 if(info) {
  s.fillRoundRect(48,35,224,92,5,ink); s.drawRoundRect(48,35,224,92,5,gold);
  s.setTextColor(0xFFFF,ink); s.setCursor(60,47);
  s.printf("Gold %lu  Potions %lu",(unsigned long)g.progress.gold,(unsigned long)g.progress.potions);
  s.setCursor(60,65); s.printf("Wins %lu  Deaths %lu",(unsigned long)g.progress.kills,(unsigned long)g.progress.deaths);
  s.setCursor(60,80); s.printf("XP %lu / %lu",(unsigned long)g.progress.xp,(unsigned long)(g.progress.level*40));
  s.setCursor(60,94); s.print(biomeName(g.room.biome));
  s.setCursor(60,111); s.print("BOOT: close info");
 }
 s.pushSprite(0,0);
}
}
