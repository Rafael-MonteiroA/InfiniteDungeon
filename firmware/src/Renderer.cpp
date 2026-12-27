#include <TFT_eSPI.h>
#include "Renderer.h"
#include "HeroSprite.h"
#include "Skills.h"
#include "WorldGenerator.h"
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
struct Palette { uint16_t bg,floor,grain,wall,edge,light; };
static const Palette palettes[]={
 {0x1086,0x31AA,0x426E,0x2129,0x6B17,0x9E9F},
 {0x084A,0x224F,0x3392,0x124A,0x4C9C,0x7E5D},
 {0x1806,0x4930,0x5A72,0x3228,0x8B16,0xBAF8},
 {0x1802,0x5107,0x69A7,0x3904,0xC2C9,0xFB68},
 {0x084D,0x2A70,0x3BB4,0x196E,0x7DDE,0xBFFF}
};
static constexpr int Top=20;
static void drawTile(TFT_eSprite& s,const Game& g,const Palette& p,int x,int y,float t) {
 int px=x*16,py=Top+y*16;
 Tile tile=g.room.tiles[y*MapW+x];
 uint32_t n=g.progress.seed ^ (g.progress.mapX*2654435761u) ^ (x*97u+y*193u) ^ uint32_t(g.progress.mapY*37);
 n^=n>>13; n*=2246822519u;
 if(tile==Tile::Wall) {
  s.fillRect(px,py,16,16,p.wall); s.fillRect(px,py,16,3,p.edge);
  s.drawFastHLine(px,py+8,16,p.bg); s.drawFastVLine(px+((y%2)?5:11),py+3,5,p.bg);
  s.drawFastVLine(px+((y%2)?11:5),py+9,7,p.bg);
  s.drawFastHLine(px+2,py+4,8,p.grain);
  if(y==0 && x>1 && x<19 && x%5==2) {
   int flick=int(t*8+x)%3;
   s.fillRect(px+7,py+8,3,6,0x8A43);
   s.fillTriangle(px+5,py+8,px+11,py+8,px+8,py+2+flick,0xFD20);
   s.fillRect(px+7,py+5,2,3,0xFFE0);
  }
  return;
 }
 s.fillRect(px,py,16,16,p.floor);
 s.drawFastHLine(px,py+15,16,p.wall); s.drawFastVLine(px+15,py,15,p.wall);
 s.drawFastHLine(px+1,py+1,12,p.grain);
 if(n%3==0) { s.drawFastHLine(px+3,py+6,4,p.grain); s.drawPixel(px+7,py+7,p.grain); }
 if(n%5==0) { s.drawLine(px+10,py+10,px+12,py+12,p.wall); s.drawPixel(px+9,py+9,p.wall); }
 if(tile==Tile::Hazard) {
  s.fillRect(px+2,py+2,12,12,p.wall);
  for(int i=0;i<3;i++) s.fillTriangle(px+3+i*4,py+12,px+6+i*4,py+12,px+5+i*4,py+5,0xC965);
 }
 if(tile==Tile::Pillar) {
  s.fillEllipse(px+8,py+12,8,3,p.bg); s.fillRect(px+3,py+3,10,10,p.wall);
  s.fillRect(px+4,py+3,8,8,p.edge); s.fillRect(px+5,py+4,3,6,p.light);
  s.drawFastHLine(px+3,py+12,10,p.bg);
 }
}
static void doorArt(TFT_eSprite& s,uint8_t d,const Palette& p) {
 int x=d==West?0:d==East?304:160;
 int y=Top+(d==North?0:d==South?128:64);
 s.fillRect(x+1,y+1,14,14,0x6043);
 s.fillRect(x+3,y+2,10,12,0x9A45);
 s.drawFastVLine(x+7,y+2,12,0x4A22);
 s.fillRect(x+4,y+4,2,2,0xFE20); s.fillRect(x+10,y+10,2,2,0xFE20);
 s.drawRect(x+1,y+1,14,14,p.edge);
}
static void chestArt(TFT_eSprite& s,int x,int y,bool open,float t) {
 s.fillEllipse(x,y+4,8,4,0x1084); s.fillRoundRect(x-7,y-5,14,11,2,0x8243);
 s.fillRect(x-6,y-5,12,5,open?0x4208:0xBC68);
 s.drawFastHLine(x-6,y,12,0xE5A0); s.fillRect(x-1,y-1,3,4,0xFE20);
 if(!open && int(t*3)%3==0) s.drawPixel(x+7,y-6,0xFFFF);
}
static void enemyArt(TFT_eSprite& s,const Enemy& e,int x,int y,float t) {
 int bob=int(std::sin(t*5+e.phase)*1.5f);
 s.fillEllipse(x,y+4,7,3,0x1084);
 if(e.kind==Kind::Slime) {
  s.fillEllipse(x,y+bob,7,6,0x55A8); s.fillEllipse(x-2,y-3+bob,3,2,0x9FEC);
  s.fillRect(x-4,y+bob,2,2,0x2106);s.fillRect(x+2,y+bob,2,2,0x2106);
 } else if(e.kind==Kind::Bat) {
  s.fillTriangle(x,y-3,x-9,y-5+bob,x-5,y+3,0x8A9F);
  s.fillTriangle(x,y-3,x+9,y-5+bob,x+5,y+3,0x8A9F);
  s.fillEllipse(x,y,4,5,0x534C);s.drawPixel(x-2,y,0xF800);s.drawPixel(x+2,y,0xF800);
 } else {
  uint16_t bone=e.kind==Kind::King?0xFE20:0xBDF1;
  s.fillRoundRect(x-5,y-5,10,10,3,bone);s.fillRect(x-4,y-1,3,3,0x2106);s.fillRect(x+1,y-1,3,3,0x2106);
  s.fillRect(x-3,y+4,6,3,0x7B8E);
  if(e.kind==Kind::King) {s.fillRect(x-6,y-8,12,3,0xFE20);s.fillRect(x-5,y-10,2,3,0xFE20);}
 }
 if(e.windup>0) s.drawCircle(x,y,10+int(e.windup*6),0xF9A0);
 if(e.hitFlash>0) {s.setTextColor(0xFE20);s.drawNumber(int(e.lastDamage),x-5,y-15-int(e.hitFlash*10));}
 s.fillRect(x-7,y+8,14,2,0x2106);s.fillRect(x-7,y+8,int(14*std::max(0.f,e.hp)/e.maxHp),2,0xE986);
}
void Renderer::draw(const Game& g,float t,bool info) {
 auto &s=*frame; auto p=palettes[unsigned(g.room.biome)]; s.fillSprite(p.bg);
 for(int y=0;y<MapH;y++) for(int x=0;x<MapW;x++) drawTile(s,g,p,x,y,t);
 for(uint8_t d:{uint8_t(West),uint8_t(East),uint8_t(North),uint8_t(South)}) if(g.room.doors&d) doorArt(s,d,p);
 // Sort actors by their floor position for consistent overlap.
 struct Actor {float y;int id;}; Actor actors[5]; int count=0;
 if(g.room.hasChest) actors[count++]={g.room.chestY,-2};
 actors[count++]={g.hero.y,-1};
 for(int i=0;i<g.room.enemyCount;i++) if(g.room.enemies[i].alive) actors[count++]={g.room.enemies[i].y,i};
 for(int i=1;i<count;i++) {auto a=actors[i];int j=i;while(j>0&&actors[j-1].y>a.y){actors[j]=actors[j-1];j--;}actors[j]=a;}
 for(int i=0;i<count;i++) {
  int id=actors[i].id;
  if(id==-2) chestArt(s,int(g.room.chestX),Top+int(g.room.chestY),g.room.chestOpen,t);
  else if(id==-1) drawHero(s,g.hero,g.progress,g.mood,int(g.hero.x),Top+int(g.hero.y),t,g.paused);
  else {const auto &e=g.room.enemies[id];enemyArt(s,e,int(e.x),Top+int(e.y),t);}
 }
 s.fillRect(0,0,320,20,p.bg); s.fillRect(4,6,56,8,p.wall);
 s.fillRect(4,6,int(56*std::max(0.f,g.hero.hp)/g.hero.maxHp),8,0xD923);
 s.setTextColor(0xFFFF,p.bg);s.setTextSize(1);s.setCursor(66,6);
 s.printf("LV%lu  %s  %s",(unsigned long)g.progress.level,roomTypeName(g.room.type),g.paused?"PAUSE":g.moodName());
 s.fillRect(0,166,int(320.f*g.progress.xp/(g.progress.level*40)),3,0xFE20);
 if(info) {
  s.fillRoundRect(47,38,226,86,5,p.bg);s.drawRoundRect(47,38,226,86,5,0xFE20);
  s.setTextColor(0xFFFF,p.bg);s.setCursor(58,49);s.print(biomeName(g.room.biome));
  s.setCursor(58,66);s.printf("Map %lu,%ld  %s",(unsigned long)g.progress.mapX,(long)g.progress.mapY,roomTypeName(g.room.type));
  s.setCursor(58,83);s.printf("Gold %lu  Potions %lu",(unsigned long)g.progress.gold,(unsigned long)g.progress.potions);
  s.setCursor(58,104);s.print("BOOT: close info");
 }
 s.pushSprite(0,0);
}
}