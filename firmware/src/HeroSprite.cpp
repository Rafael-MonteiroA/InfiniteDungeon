#include <TFT_eSPI.h>
#include "HeroSprite.h"
#include "ItemPixels.h"
#include <algorithm>
namespace dungeon {
static const char* pixels[]={
 "...dddddd...","..dshhhhsd..",".dshhhhhhsd.","dshhhhhhhhsd",
 "dshhgggghhsd","dshhgggghhsd",".dshgggghsd.","..dsggggsd..",
 ".ddssssssdd.","dsssaasssssd","dshhaaaahhsd","dssaaaggaasd",
 ".dsaaagaaasd","..dssaasssd.","..drrssrrd..","...dddddd..."
};
static uint16_t gearColor(const Progress& p,unsigned slot,uint16_t fallback) {
 if(slot>=GearSlots || !p.equipped[slot]) return fallback;
 for(const auto &g:p.gear) if(g.id==p.equipped[slot] && g.kind==slot) {
  static const uint16_t colors[]={0x9E9F,0x65D0,0x8B9F,0xD3BB,0xFDE5,0xFA69,0x5FD6,0xB53F};
  return colors[std::min(7u,g.rarity)];
 }
 return fallback;
}
static void rotate(Facing f,int u,int v,int& x,int& y) {
 switch(f) {
 case Facing::Up:x=-u;y=-v;break;
 case Facing::Left:x=-v;y=u;break;
 case Facing::Right:x=v;y=-u;break;
 default:x=u;y=v;break;
 }
}
static void equippedWeapon(TFT_eSprite& s,const Hero& h,const Progress& p,int x,int y,float t) {
 if(!p.equipped[0]) return;
 // The same pixel art and palette used by the Companion, at 16px.
 auto &pixels=WeaponPixels[p.classId==3?2:p.classId==2?1:0];
 unsigned rarity=0;
 for(const auto &g:p.gear) if(g.id==p.equipped[0]) {rarity=g.rarity;break;}
 static unsigned cached=8;
 static uint16_t colors[128]{};
 rarity=std::min(rarity,7u);
 if(cached!=rarity) {
  std::fill(colors,colors+128,0);
  for(unsigned i=0;ItemPixelCodes[i];i++) colors[unsigned(ItemPixelCodes[i])]=ItemPixelColors[rarity][i];
  cached=rarity;
 }
 for(int row=0;row<16;row++) for(int col=0;col<16;col++) {
  unsigned char c=pixels[row][col]; if(c=='.' || c=='z' || c>=128) continue;
  int rx,ry;rotate(h.facing,col+2,row-7,rx,ry);s.drawPixel(x+rx,y+ry,colors[c]);
 }
 if(rarity>=5 && int(t*3)%3==0) {
  int rx,ry;rotate(h.facing,17,-7,rx,ry);s.drawPixel(x+rx,y+ry,0xFFFF);
 }
}
void drawHero(TFT_eSprite& s,const Hero& h,const Progress& p,Mood,int x,int y,float t,bool paused) {
 static const uint16_t capes[]={0xA946,0xD4A4,0x4D7F,0xA31F};
 uint16_t cape=capes[p.appearance<4?p.appearance:0], armor=gearColor(p,2,0x3D9F), helm=gearColor(p,1,0x9E9F);
 if(p.classId==2) {cape=0x584D;armor=gearColor(p,2,0x4149);helm=gearColor(p,1,0x6256);}
 if(p.classId==3) {cape=0x695F;armor=gearColor(p,2,0x514E);helm=gearColor(p,1,0x8B1F);}
 s.fillEllipse(x,y+3,7,4,0x1084);
 int stride=(!paused&&h.moving)?int(t*10)%2:0;
 for(int row=0;row<16;row++) for(int col=0;col<12;col++) {
  char c=pixels[row][col]; uint16_t color;
  switch(c) {
   case 'd':color=0x2106;break; case 's':color=row<8?helm:armor;break;
   case 'h':color=0xDF5F;break; case 'g':color=0xFE20;break;
   case 'a':color=armor;break; case 'r':color=cape;break; default:continue;
  }
  int u=col-6,v=row-8,rx,ry;
  if(row>=14 && stride) v+=(col<6?-1:1);
  rotate(h.facing,u,v,rx,ry); s.drawPixel(x+rx,y+ry,color);
 }
 if(p.classId==2 || p.classId==3) {
  // Hood or pointed hat, rotated with the actor.
  const char* hood[]={"..dddddd..",".dhhhhhd..","dhhdddhhd.","dhddddhhd."};
  const char* hat[]={".....dd...","....dhd...","...dhhd...","..dhhhhd..",".dhgggghd.","dddddddddd"};
  int rows=p.classId==2?4:6;
  for(int row=0;row<rows;row++) for(int col=0;col<10;col++) {
   char c=p.classId==2?hood[row][col]:hat[row][col]; if(c=='.') continue;
   int rx,ry;rotate(h.facing,col-5,row-(p.classId==2?8:12),rx,ry);
   s.drawPixel(x+rx,y+ry,c=='d'?0x2106:c=='g'?0xFE20:helm);
  }
 }
 int ax,ay,bx,by;
 if(p.classId==2 || p.classId==3) {
  auto line=[&](int u,int v,int a,int b,uint16_t color) {
   int x1,y1,x2,y2;rotate(h.facing,u,v,x1,y1);rotate(h.facing,a,b,x2,y2);
   s.drawLine(x+x1,y+y1,x+x2,y+y2,color);
  };
  if(!p.equipped[0] && p.classId==3) {
   line(7,1,10,12,0xA2C5); line(8,1,11,12,0xD5A7);
   int rx,ry;rotate(h.facing,11,13,rx,ry);s.fillCircle(x+rx,y+ry,3,0x67FF);
  } else if(!p.equipped[0]) {
   line(6,2,10,9,0xC7DF);line(7,2,11,9,0xFFFF);line(5,4,9,2,0xFE20);
   line(-6,2,-10,9,0xC7DF);line(-7,2,-11,9,0xFFFF);line(-5,4,-9,2,0xFE20);
  }
  if(h.hurt>0) s.drawCircle(x,y,9,0xF800);
  equippedWeapon(s,h,p,x,y,t);
  return;
 }
 if(h.attackFlash>0) {
  rotate(h.facing,3,3,ax,ay);rotate(h.facing,4,15,bx,by);
  s.drawLine(x+ax,y+ay,x+bx,y+by,0xFFFF);
  rotate(h.facing,-4,12,bx,by);s.drawLine(x+ax,y+ay,x+bx,y+by,0xFE20);
 } else if(!p.equipped[0]) {
  rotate(h.facing,6,1,ax,ay);rotate(h.facing,9,8,bx,by);
  s.drawLine(x+ax,y+ay,x+bx,y+by,gearColor(p,0,0x9E9F));
  s.drawPixel(x+bx,y+by,0xFFFF);
 }
 if(!h.attackFlash) equippedWeapon(s,h,p,x,y,t);
 if(h.hurt>0) s.drawCircle(x,y,9,0xF800);
}
}
