#pragma once
#include "GameTypes.h"
namespace dungeon {
bool obstacleAhead(const Hero&,const Room&);
void stepPhysics(Hero&,const Room&,float dt,float velocity,bool jump,bool allowDouble=false);
}
