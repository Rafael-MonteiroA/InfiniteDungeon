#include "Physics.h"
#include <cmath>
#include <algorithm>
namespace dungeon {
static bool openTile(const Room& r,int x,int y) {
 if(x<0||y<0||x>=MapW||y>=MapH) return false;
 auto t=r.tiles[y*MapW+x]; return t==Tile::Floor||t==Tile::Hazard;
}
bool walkable(const Room& r,float x,float y) {
 return openTile(r,tileX(x-HeroRadius),tileY(y-HeroRadius))
  && openTile(r,tileX(x+HeroRadius),tileY(y-HeroRadius))
  && openTile(r,tileX(x-HeroRadius),tileY(y+HeroRadius))
  && openTile(r,tileX(x+HeroRadius),tileY(y+HeroRadius));
}
bool moveToward(const Room& r,float& x,float& y,float tx,float ty,float distance) {
 float dx=tx-x,dy=ty-y,len=std::sqrt(dx*dx+dy*dy);
 if(len<0.01f || distance<=0) return false;
 float scale=std::min(1.f,distance/len); dx*=scale;dy*=scale;
 bool moved=false;
 if(walkable(r,x+dx,y)) { x+=dx; moved=std::abs(dx)>0.001f; }
 if(walkable(r,x,y+dy)) { y+=dy; moved=moved||std::abs(dy)>0.001f; }
 return moved;
}
bool nextWaypoint(const Room& r,float x,float y,float tx,float ty,float& ox,float& oy) {
 int sx=tileX(x),sy=tileY(y),gx=tileX(tx),gy=tileY(ty);
 if(!openTile(r,sx,sy)||!openTile(r,gx,gy)) return false;
 int start=sy*MapW+sx,goal=gy*MapW+gx;
 if(start==goal) { ox=tx;oy=ty;return true; }
 int16_t prev[TileCount],queue[TileCount]; for(int i=0;i<TileCount;i++) prev[i]=-1;
 int head=0,tail=0; queue[tail++]=start;prev[start]=start;
 static const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
 while(head<tail && prev[goal]<0) {
  int c=queue[head++],cx=c%MapW,cy=c/MapW;
  for(int d=0;d<4;d++) {
   int nx=cx+dx[d],ny=cy+dy[d]; if(!openTile(r,nx,ny)) continue;
   int n=ny*MapW+nx; if(prev[n]>=0) continue;
   prev[n]=c;queue[tail++]=n;
  }
 }
 if(prev[goal]<0) return false;
 int n=goal; while(prev[n]!=start) n=prev[n];
 ox=center(n%MapW);oy=center(n/MapW);return true;
}
}