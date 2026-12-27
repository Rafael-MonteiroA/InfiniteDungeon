#include <TFT_eSPI.h>
#include "HeroSprite.h"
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
  static const uint16_t colors[]={0x9E9F,0x65D0,0x8B9F,0xD3BB};
  return colors[std::min(3u,g.rarity)];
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
void drawHero(TFT_eSprite& s,const Hero& h,const Progress& p,Mood,int x,int y,float t,bool paused) {
 static const uint16_t capes[]={0xA946,0xD4A4,0x4D7F,0xA31F};
 uint16_t cape=capes[p.appearance<4?p.appearance:0], armor=gearColor(p,2,0x3D9F), helm=gearColor(p,1,0x9E9F);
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
 int ax,ay,bx,by;
 if(h.attackFlash>0) {
  rotate(h.facing,3,3,ax,ay);rotate(h.facing,4,15,bx,by);
  s.drawLine(x+ax,y+ay,x+bx,y+by,0xFFFF);
  rotate(h.facing,-4,12,bx,by);s.drawLine(x+ax,y+ay,x+bx,y+by,0xFE20);
 } else {
  rotate(h.facing,6,1,ax,ay);rotate(h.facing,9,8,bx,by);
  s.drawLine(x+ax,y+ay,x+bx,y+by,gearColor(p,0,0x9E9F));
  s.drawPixel(x+bx,y+by,0xFFFF);
 }
 if(h.hurt>0) s.drawCircle(x,y,9,0xF800);
}
}