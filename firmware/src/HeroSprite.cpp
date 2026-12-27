#include <TFT_eSPI.h>
#include "HeroSprite.h"
#include <algorithm>
namespace dungeon {
static const char* heroPixels[]={
 "......dddd......",
 ".....dssssd.....",
 "....dshhhhsd....",
 "....dshhhhsd....",
 "....dshhddhd....",
 "....dsgggggd....",
 "....dswwwwdd....",
 ".....dwwdd......",
 "...dddggsdd.....",
 "..drrdshhhsd....",
 ".drrrdshhhhsd...",
 ".drrrdshhghsd...",
 ".drrrdshhhhsd...",
 "..drrddshhsd....",
 "..drrd dshsd....",
 "...ddd.dsssd....",
 "....dd.dsssd....",
 "....dhs.dhsd....",
 "....dhs.dhsd....",
 "....dhs.dhsd....",
 "....dgg.dggd....",
 "....dddd.dddd..."
};
static uint16_t gearColor(const Progress& p,unsigned slot,uint16_t fallback) {
 if(slot>=GearSlots || !p.equipped[slot]) return fallback;
 for(const auto &g:p.gear) if(g.id==p.equipped[slot] && g.kind==slot) {
  static const uint16_t colors[]={0x9E9F,0x65D0,0x8B9F,0xD3BB};
  return colors[std::min(3u,g.rarity)];
 }
 return fallback;
}
void drawHero(TFT_eSprite& s,const Hero& h,const Progress& p,Mood mood,int x,int y,float t,bool paused) {
 static const uint16_t capes[]={0xA946,0xD4A4,0x4D7F,0xA31F};
 const uint16_t dark=0x2106, steel=0x9E9F, gold=0xFE20, cape=capes[p.appearance<4?p.appearance:0], light=0xDF5F;
 uint16_t armor=gearColor(p,2,0x3D9F), helm=gearColor(p,1,steel), boots=gearColor(p,3,steel);
 int stride=(!paused && h.grounded && mood!=Mood::Attack)?int(t*9)%2:0;
 for(int row=0;row<22;row++) for(int col=0;col<16;col++) {
  char c=heroPixels[row][col]; uint16_t color;
  switch(c) {
   case 'd':color=dark;break; case 's':color=row<6?helm:armor;break;
   case 'h':color=row<6?light:row>=17?boots:armor;break;
   case 'g':color=gold;break; case 'r':color=cape;break; case 'w':color=0xF6D0;break;
   default:continue;
  }
  int shift=(row>=17 && stride)?(col<8?-1:1):0;
  s.drawPixel(x+col-3+shift,y-22+row,color);
 }
 int wx=x+11, wy=y-11;
 if(h.attackFlash>0) {
  s.drawLine(wx,wy,wx+12,wy-3,light); s.drawLine(wx+1,wy+1,wx+12,wy-2,steel);
  s.drawLine(wx+6,wy-10,wx+13,wy-5,gold);
 } else {
  s.drawLine(wx,wy+2,wx+5,wy-11,gearColor(p,0,steel));
  s.drawLine(wx+1,wy+2,wx+6,wy-11,light);
  s.drawLine(wx-2,wy,wx+3,wy+2,gold);
 }
 if(h.hurt>0) s.drawRect(x-3,y-23,17,23,0xF800);
}
}
