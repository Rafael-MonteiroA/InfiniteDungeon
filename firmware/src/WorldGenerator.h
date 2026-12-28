#pragma once
#include "GameTypes.h"
namespace dungeon {
Room generateRoom(uint32_t seed,uint32_t x,int32_t y=0,uint32_t heroLevel=1);
const char* roomTypeName(RoomType);
uint8_t oppositeDoor(uint8_t);
SideFeature sideFeature(uint32_t seed,uint32_t x,uint8_t direction);
}
