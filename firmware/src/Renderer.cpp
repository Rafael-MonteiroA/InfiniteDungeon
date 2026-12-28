#include <TFT_eSPI.h>
#include <Arduino.h>
#include "Renderer.h"
#include "HeroSprite.h"
#include "Skills.h"
#include "WorldGenerator.h"
#include "Mining.h"
#include "AdventureSystems.h"
#include <algorithm>
#include <cmath>
namespace dungeon {
static TFT_eSPI display;
static TFT_eSprite canvas(&display);
static TFT_eSprite terrain(&display);
static bool terrainReady=false,terrainValid=false;
static uint32_t terrainSeed=0,terrainX=0;
static int32_t terrainY=0;
static uint8_t terrainDoors=0;
Renderer::Renderer():lcd(&display),frame(&canvas) {}
void Renderer::drawStartupMenu() {
 auto &s=*frame;
 s.fillSprite(0x2129); s.drawRoundRect(10,10,300,150,6,0xB48A);
 s.setTextSize(1);s.setTextColor(0xFE20,0x2129);s.setCursor(24,23);s.print("INFINITE DUNGEON");
 s.setTextColor(0xFFFF,0x2129);s.setTextSize(2);s.setCursor(24,43);
 s.print("Escolha o modo");
 s.setTextSize(1);s.setTextColor(0xE62A,0x2129);
 s.setCursor(24,79);s.print("A: USB - Companion no PC");
 s.setCursor(24,97);s.print("B: Wi-Fi - jogo AFK e mineracao");
 s.setCursor(24,115);s.print("AFK exclui equipamentos inferiores.");
 s.pushSprite(0,0);
}
void Renderer::drawWifiSetup(const WifiDisplay& d) {
 auto &s=*frame;s.fillSprite(0x2129);s.drawRoundRect(10,10,300,150,6,0xB48A);
 s.setTextSize(1);s.setTextColor(0xFE20,0x2129);s.setCursor(22,22);s.print("INFINITE DUNGEON / WI-FI");
 s.setTextColor(0xFFFF,0x2129);s.setTextSize(2);s.setCursor(22,40);
 s.print(d.setup?"Configurar rede":"Conectando...");
 s.setTextSize(1);s.setTextColor(0xE62A,0x2129);s.setCursor(22,68);
 if(d.setup) {
  s.printf("Rede: %s",d.network);s.setCursor(22,85);s.printf("Senha: %s",d.password);
  s.setCursor(22,102);s.printf("Abra http://%s",d.address);
  s.setCursor(22,119);s.print("No celular, conecte a rede acima.");
 } else {
  s.print(d.message);s.setCursor(22,94);s.print("Segure B por 3s para configurar.");
 }
 s.pushSprite(0,0);
}
bool Renderer::begin() {
 pinMode(15,OUTPUT); digitalWrite(15,HIGH); delay(20);
 lcd->init(); lcd->setRotation(1); pinMode(38,OUTPUT); digitalWrite(38,HIGH);
 frame->setColorDepth(16);
 if(!frame->createSprite(320,170))return false;
 // Cache terrain only in PSRAM, leaving internal RAM available for Wi-Fi.
 if(psramFound() && ESP.getFreePsram()>160000) {
  terrain.setColorDepth(16);terrainReady=terrain.createSprite(320,170)!=nullptr;
 }
 return true;
}
struct Palette { uint16_t bg,floor,grain,wall,edge,light; };
static const Palette palettes[]={
 {0x1086,0x31AA,0x426E,0x2129,0x6B17,0x9E9F},
 {0x084A,0x224F,0x3392,0x124A,0x4C9C,0x7E5D},
 {0x1806,0x4930,0x5A72,0x3228,0x8B16,0xBAF8},
 {0x1802,0x5107,0x69A7,0x3904,0xC2C9,0xFB68},
 {0x084D,0x2A70,0x3BB4,0x196E,0x7DDE,0xBFFF},
 {0x1083,0x2945,0x3A08,0x1944,0x6BA7,0xAFE9},
 {0x084C,0x1A6F,0x2BB4,0x1150,0x66FF,0xBFFF},
 {0x2109,0x5A51,0x7396,0x39CD,0xD5CB,0xFFF0},
 {0x1009,0x292D,0x3A52,0x1910,0x724F,0xC5BF}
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
 if((g.room.type==RoomType::Boss || g.room.type==RoomType::PortalBoss) && x>=4 && x<=15 && y>=2 && y<=6) {
  if((x==4||x==15||y==2||y==6) && (x+y)%2==0) {
   s.drawLine(px+6,py+8,px+8,py+6,p.edge); s.drawLine(px+8,py+6,px+10,py+8,p.edge);
   s.drawLine(px+10,py+8,px+8,py+10,p.edge); s.drawLine(px+8,py+10,px+6,py+8,p.edge);
  }
 } else if(n%11==0 && tile==Tile::Floor) {
  s.drawPixel(px+4,py+10,p.edge); s.drawPixel(px+5,py+11,p.grain); s.drawPixel(px+11,py+5,p.edge);
 }
 // Sparse, deterministic floor motifs keep the new regions recognizable.
 if(tile==Tile::Floor && n%5==0) {
  if(g.room.biome==Biome::CursedForest) {
   s.drawLine(px+5,py+11,px+10,py+5,p.edge);s.drawFastHLine(px+7,py+8,4,p.light);
  } else if(g.room.biome==Biome::CrystalAbyss) {
   s.fillTriangle(px+6,py+10,px+9,py+4,px+11,py+10,p.edge);s.drawPixel(px+9,py+6,p.light);
  } else if(g.room.biome==Biome::CelestialRuins) {
   s.drawFastHLine(px+5,py+8,6,p.edge);s.drawFastVLine(px+8,py+5,6,p.light);
  } else if(g.room.biome==Biome::ShadowRealm) {
   s.drawLine(px+5,py+10,px+9,py+6,p.edge);s.drawPixel(px+11,py+8,p.light);
  }
 }
 if(g.room.type==RoomType::Portal || g.room.type==RoomType::PortalBoss) {
  if((x+y)%4==0 && tile==Tile::Floor){s.drawPixel(px+7,py+7,0xA29F);s.drawPixel(px+8,py+8,0x7DFF);}
 }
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
 if(e.kind==Kind::Mimic) {
  s.fillRoundRect(x-8,y-5,16,11,2,0x7443);s.fillRect(x-7,y-5,14,4,0xC486);
  s.drawFastHLine(x-7,y,14,0xFE20);s.fillRect(x-4,y+1,8,3,0x2106);
  s.drawPixel(x-3,y+1,0xFFFF);s.drawPixel(x+2,y+1,0xFFFF);
  s.drawPixel(x-4,y-3,0xF800);s.drawPixel(x+3,y-3,0xF800);
 } else if(e.kind==Kind::Briar || e.kind==Kind::Prism || e.kind==Kind::Seraph || e.kind==Kind::Shade) {
  uint16_t c=e.kind==Kind::Briar?0x64C5:e.kind==Kind::Prism?0x57FF:e.kind==Kind::Seraph?0xFFE8:0x925F;
  if(e.kind==Kind::Briar || e.kind==Kind::Prism) {
   s.fillTriangle(x-7,y+5,x-3,y-8+bob,x+1,y+5,c);
   s.fillTriangle(x-1,y+5,x+4,y-9+bob,x+7,y+5,c);
   s.drawFastVLine(x-2,y-4+bob,6,0xFFFF);
  } else {
   s.fillTriangle(x-4,y-2,x-10,y-7+bob,x-7,y+4,c);
   s.fillTriangle(x+4,y-2,x+10,y-7+bob,x+7,y+4,c);
   s.fillTriangle(x-6,y+6,x+6,y+6,x,y-8+bob,c);
  }
  s.fillRect(x-4,y-1,8,4,0x2106);s.drawPixel(x-2,y,0xFFE0);s.drawPixel(x+2,y,0xFFE0);
 } else if(e.kind==Kind::Slime) {
  s.fillEllipse(x,y+bob,7,6,0x55A8); s.fillEllipse(x-2,y-3+bob,3,2,0x9FEC);
  s.fillRect(x-4,y+bob,2,2,0x2106);s.fillRect(x+2,y+bob,2,2,0x2106);
 } else if(e.kind==Kind::Bat) {
  s.fillTriangle(x,y-3,x-9,y-5+bob,x-5,y+3,0x8A9F);
  s.fillTriangle(x,y-3,x+9,y-5+bob,x+5,y+3,0x8A9F);
  s.fillEllipse(x,y,4,5,0x534C);s.drawPixel(x-2,y,0xF800);s.drawPixel(x+2,y,0xF800);
 } else if(e.kind==Kind::Wraith || e.kind==Kind::Stalker || e.kind==Kind::Revenant) {
  uint16_t robe=e.kind==Kind::Wraith?0x55DF:e.kind==Kind::Stalker?0xA34F:0xD286;
  s.fillTriangle(x-7,y+6+bob,x+7,y+6+bob,x,y-8+bob,robe);
  s.fillEllipse(x,y-3+bob,5,5,0xBDF1);
  s.fillRect(x-4,y-4+bob,3,2,0x2106); s.fillRect(x+1,y-4+bob,3,2,0x2106);
  s.drawPixel(x-3,y-3+bob,0xFFE0); s.drawPixel(x+2,y-3+bob,0xFFE0);
 } else if(e.kind==Kind::Golem || e.kind==Kind::Sentinel) {
  uint16_t stone=e.kind==Kind::Golem?0x9B2A:0x6B7E;
  s.fillRoundRect(x-7,y-5+bob,14,12,2,stone); s.fillRect(x-4,y-8+bob,8,6,0x7BEF);
  s.fillRect(x-4,y-5+bob,3,2,0x2106); s.fillRect(x+1,y-5+bob,3,2,0x2106);
  s.fillRect(x-2,y+1+bob,4,4,0xFE20); s.drawPixel(x,y+2+bob,0xFFFF);
 } else {
  uint16_t bone=e.kind==Kind::Sovereign?0xF81F:e.kind==Kind::King?0xFE20:0xBDF1;
  s.fillRoundRect(x-5,y-5,10,10,3,bone);s.fillRect(x-4,y-1,3,3,0x2106);s.fillRect(x+1,y-1,3,3,0x2106);
  s.fillRect(x-3,y+4,6,3,0x7B8E);
  if(e.kind==Kind::King || e.kind==Kind::Sovereign) {s.fillRect(x-6,y-8,12,3,bone);s.fillRect(x-5,y-10,2,3,bone);}
 }
 if(e.elite) s.drawCircle(x,y,10,0xFD20);
 if(e.shieldTime>0) {s.drawCircle(x,y,12,0x7DFF);s.drawCircle(x,y,13,0x4BDF);}
 if(e.bossPhase) {s.drawPixel(x-8,y-9,0xF986);s.drawPixel(x+8,y-9,0xF986);}
 if(e.windup>0) s.drawCircle(x,y,10+int(e.windup*6),0xF9A0);
 if(e.hitFlash>0) {s.setTextColor(0xFE20);s.drawNumber(int(e.lastDamage),x-5,y-15-int(e.hitFlash*10));}
 s.fillRect(x-7,y+8,14,2,0x2106);s.fillRect(x-7,y+8,int(14*std::max(0.f,e.hp)/e.maxHp),2,0xE986);
}
void Renderer::draw(const Game& g,float t,bool info,const char* wifiMessage,const DashboardAccess* access) {
 auto &s=*frame; auto p=palettes[unsigned(g.room.biome)];
 if(terrainReady) {
  if(!terrainValid || terrainSeed!=g.progress.seed || terrainX!=g.progress.mapX ||
     terrainY!=g.progress.mapY || terrainDoors!=g.room.doors) {
   terrain.fillSprite(p.bg);
   for(int y=0;y<MapH;y++)for(int x=0;x<MapW;x++)drawTile(terrain,g,p,x,y,0);
   terrainSeed=g.progress.seed;terrainX=g.progress.mapX;terrainY=g.progress.mapY;
   terrainDoors=g.room.doors;terrainValid=true;
  }
  terrain.pushToSprite(&s,0,0);
  // Animate only the torch flames over the cached walls.
  for(int x=2;x<19;x+=5) {
   int px=x*16,py=Top, flick=int(t*8+x)%3;
   s.fillRect(px+5,py+2,7,7,p.wall);
   s.fillTriangle(px+5,py+8,px+11,py+8,px+8,py+2+flick,0xFD20);
   s.fillRect(px+7,py+5,2,3,0xFFE0);
  }
 } else {
  s.fillSprite(p.bg);
  for(int y=0;y<MapH;y++)for(int x=0;x<MapW;x++)drawTile(s,g,p,x,y,t);
 }
 for(uint8_t d:{uint8_t(West),uint8_t(East),uint8_t(North),uint8_t(South)}) if(g.room.doors&d) {
  doorArt(s,d,p);
  if((d==North||d==South) && g.progress.mapY==0 && sideFeature(g.progress.seed,g.progress.mapX,d)==SideFeature::Portal) {
   int y=Top+(d==North?0:128);s.drawRect(161,y+1,14,14,0xA29F);
   s.drawFastVLine(166,y+3,10,0x7DFF);s.drawFastVLine(170,y+3,10,0xF81F);
  }
 }
 if(g.room.foundCompanion) {
  int x=int(g.room.companionX),y=Top+int(g.room.companionY);
  int bob=int(std::sin(t*5)*2);
  uint16_t c=g.room.foundCompanion==1?0x7FEA:g.room.foundCompanion==2?0xF986:0xFE20;
  s.drawCircle(x,y,10,0xFE20); s.fillEllipse(x,y+5,7,3,0x1084);
  s.fillCircle(x,y-1+bob,6,c); s.fillTriangle(x-5,y-4+bob,x-3,y-9+bob,x,y-4+bob,c);
  s.fillTriangle(x+1,y-4+bob,x+5,y-9+bob,x+6,y-3+bob,c);
  s.drawPixel(x-2,y-2+bob,0x2106);s.drawPixel(x+2,y-2+bob,0x2106);
  s.drawPixel(x+10,y-9+bob,0xFFFF);
 }
 // Sort actors by their floor position for consistent overlap.
 if(!g.room.eventResolved && (g.room.type==RoomType::Shrine || g.room.type==RoomType::Merchant || g.room.type==RoomType::Challenge)) {
  int x=int(g.room.chestX),y=Top+int(g.room.chestY);
  s.fillEllipse(x,y+5,9,4,p.bg);
  if(g.room.type==RoomType::Shrine) {
   s.fillRect(x-6,y+1,12,4,p.edge);s.fillTriangle(x-5,y,x+5,y,x,y-11,0x5FDF);
   s.drawFastVLine(x,y-8,7,0xFFFF);
  } else if(g.room.type==RoomType::Merchant) {
   s.fillRoundRect(x-7,y-6,14,12,3,0x9864);s.fillRect(x-4,y-8,8,3,0xFE20);
   s.drawFastVLine(x,y-3,6,0xFE20);
  } else {
   s.fillTriangle(x-7,y-6,x+7,y-6,x,y+7,0xB144);s.drawFastVLine(x,y-4,7,0xFFE0);
  }
 }
 struct Actor {float y;int id;}; Actor actors[5]; int count=0;
 if(g.room.hasChest) actors[count++]={g.room.chestY,-2};
 actors[count++]={g.hero.y,-1};
 for(int i=0;i<g.room.enemyCount;i++) if(g.room.enemies[i].alive) actors[count++]={g.room.enemies[i].y,i};
 for(int i=1;i<count;i++) {auto a=actors[i];int j=i;while(j>0&&actors[j-1].y>a.y){actors[j]=actors[j-1];j--;}actors[j]=a;}
 for(int i=0;i<count;i++) {
  int id=actors[i].id;
  if(id==-2) chestArt(s,int(g.room.chestX),Top+int(g.room.chestY),g.room.chestOpen,t);
  else if(id==-1) {
   if(g.hero.shield>0)s.drawCircle(int(g.hero.x),Top+int(g.hero.y),12,0x7DFF);
   if(g.hero.aura>0)s.drawCircle(int(g.hero.x),Top+int(g.hero.y),int(10+(1.2f-g.hero.aura)*9),0x7FEA);
   drawHero(s,g.hero,g.progress,g.mood,int(g.hero.x),Top+int(g.hero.y),t,g.paused);
  }
  else {const auto &e=g.room.enemies[id];enemyArt(s,e,int(e.x),Top+int(e.y),t);}
 }
 if(g.progress.companion) {
  int x=std::clamp(int(g.hero.x)-9,5,314),y=Top+int(g.hero.y)+5+int(std::sin(t*4)*2);
  uint16_t c=g.progress.companion==1?0x7FEA:g.progress.companion==2?0xF986:0xFE20;
  s.fillEllipse(x,y+2,5,2,0x1084); s.fillCircle(x,y-1,4,c);
  s.drawPixel(x-2,y-2,0x2106); s.drawPixel(x+2,y-2,0x2106);
  unsigned stage=companionStage(g.progress,g.progress.companion);
  if(stage>=2){s.drawPixel(x-4,y-5,c);s.drawPixel(x+4,y-5,c);s.drawFastHLine(x-2,y-6,4,0xFFE0);}
  if(stage>=3){s.drawPixel(x-6,y-3,0xFFFF);s.drawPixel(x+6,y-3,0xFFFF);s.drawPixel(x,y-8,0xFFE0);}
 }
 s.fillRect(0,0,320,20,p.bg); s.fillRect(4,6,56,8,p.wall);
 s.fillRect(4,6,int(56*std::max(0.f,g.hero.hp)/g.hero.maxHp),8,0xD923);
 s.setTextColor(0xFFFF,p.bg);s.setTextSize(1);s.setCursor(66,6);
 s.printf("F%lu LV%lu %s",(unsigned long)(g.progress.mapX+1),(unsigned long)g.progress.level,
  g.paused?"PAUSE":!g.progress.classId?"CREATE":g.moodName());
 // ESP32-S3 internal die temperature in Celsius, sampled once per second.
 static float lastTempAt=-2; static float chipTemp=0;
 if(t-lastTempAt>=1) {chipTemp=temperatureRead();lastTempAt=t;}
 // Rate is sampled from the board's own completed-hash counter.
 static uint32_t rateAt=0,previousHashes=0,rate=0;
 uint32_t ms=millis(),hashCount=miningHashes();
 if(uint32_t(ms-rateAt)>=2000) {
  rate=uint32_t((uint64_t(uint32_t(hashCount-previousHashes))*1000)/(ms-rateAt));
  previousHashes=hashCount;rateAt=ms;
 }
 char telemetry[24];
 if(miningActive()) snprintf(telemetry,sizeof(telemetry),"%lu H/s T:%dC",(unsigned long)rate,int(chipTemp+0.5f));
 else snprintf(telemetry,sizeof(telemetry),"-- H/s T:%dC",int(chipTemp+0.5f));
 int labelX=320-int(strlen(telemetry))*6-4;
 s.fillRect(204,0,116,19,p.bg);s.setTextColor(0xFE20,p.bg);
 s.setCursor(std::max(205,labelX),6);s.print(telemetry);
 if((g.room.type==RoomType::Boss || g.room.type==RoomType::PortalBoss) && g.room.enemies[0].alive) {
  const auto &boss=g.room.enemies[0]; s.fillRect(92,22,136,7,0x2106);
  s.fillRect(94,24,int(132*std::max(0.f,boss.hp)/boss.maxHp),3,boss.shieldTime>0?0x7DFF:0xF986);
  if(boss.bossPhase)s.drawPixel(230,25,0xFE20);
 }
 s.fillRect(0,166,int(320.f*g.progress.xp/(g.progress.level*40)),3,0xFE20);
 if(info && access && access->ready) {
  s.fillRoundRect(29,28,262,116,5,p.bg);s.drawRoundRect(29,28,262,116,5,0xFE20);
  s.setTextColor(0xFFFF,p.bg);s.setCursor(41,40);s.print("PAINEL WI-FI");
  s.setCursor(41,58);s.printf("http://%s",access->address);
  s.setCursor(41,75);s.print("Usuario: admin");
  s.setCursor(41,92);s.printf("Senha: %s",access->password);
  s.setCursor(41,115);s.print("B: fechar");
 } else if(info) {
  s.fillRoundRect(47,38,226,86,5,p.bg);s.drawRoundRect(47,38,226,86,5,0xFE20);
  s.setTextColor(0xFFFF,p.bg);s.setCursor(58,49);s.print(biomeName(g.room.biome));
  s.setCursor(58,66);s.printf("Floor %lu  Chapter %lu",(unsigned long)(g.progress.mapX+1),(unsigned long)(g.progress.mapX/10+1));
  s.setCursor(58,83);s.printf("Gold %lu  Potions %lu",(unsigned long)g.progress.gold,(unsigned long)g.progress.potions);
  s.setCursor(58,104);s.print("BOOT: close info");
 }
 if(wifiMessage && wifiMessage[0]) {
  s.fillRect(0,151,320,15,p.bg);s.setTextColor(0xFE20,p.bg);
  s.setCursor(5,155);s.print(wifiMessage);
 }
 s.pushSprite(0,0);
}
}
