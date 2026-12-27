#include "Physics.h"
#include <algorithm>
namespace dungeon {
bool obstacleAhead(const Hero& h,const Room& r) {
 for(int i=0;i<r.blockCount;i++) {
  const auto &b=r.blocks[i]; float gap=b.x-(h.x+HeroWidth);
  if(gap>=-2 && gap<20 && h.y>b.top+1) return true;
 } return false;
}
void stepPhysics(Hero& h,const Room& r,float dt,float velocity,bool jump,bool allowDouble) {
 if(jump && (h.grounded || (allowDouble && h.jumps<2 && h.vy>0))) {
  h.jumps=h.grounded?1:h.jumps+1; h.vy=-JumpSpeed; h.grounded=false;
 }
 float nx=std::clamp(h.x+velocity*dt,0.f,RoomWidth-HeroWidth);
 for(int i=0;i<r.blockCount;i++) {
  const auto &b=r.blocks[i];
  if(h.y>b.top+0.5f && nx+HeroWidth>b.x && nx<b.x+b.width) {
   if(h.x+HeroWidth<=b.x+1) nx=b.x-HeroWidth;
   else if(h.x>=b.x+b.width-1) nx=b.x+b.width;
  }
 }
 h.x=nx; float old=h.y; h.vy+=Gravity*dt; float ny=h.y+h.vy*dt;
 float surface=Floor;
 for(int i=0;i<r.blockCount;i++) {
  const auto &b=r.blocks[i];
  if(h.x+HeroWidth>b.x && h.x<b.x+b.width && old<=b.top+0.5f && ny>=b.top)
   surface=std::min(surface,b.top);
 }
 h.grounded=false;
 if(h.vy>=0 && ny>=surface) { h.y=surface; h.vy=0; h.grounded=true; h.jumps=0; } else h.y=ny;
}
}
