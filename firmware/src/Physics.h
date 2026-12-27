#pragma once
#include "GameTypes.h"
namespace dungeon {
bool walkable(const Room&,float x,float y);
bool moveToward(const Room&,float& x,float& y,float targetX,float targetY,float distance);
bool nextWaypoint(const Room&,float x,float y,float targetX,float targetY,float& outX,float& outY);
}