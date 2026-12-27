#pragma once
#include "GameTypes.h"
namespace dungeon {
class Game {
 float navTime=0,wayX=0,wayY=0,goalX=-1,goalY=-1,regenTime=0,hazardTime=0;
 bool secondWindUsed=false;
 float potionCooldown=0,companionTime=0;
 void enterDoor(uint8_t);
public:
 Progress progress; Hero hero; Room room; Mood mood=Mood::Explore;
 Profile profile=Profile::Explorer; bool paused=false,checkpoint=false;
 uint8_t requestedDoor=0;
 void begin(const Progress&);
 void tick(float dt);
 void restartRoom(uint8_t entrance=0);
 bool requestDoor(uint8_t door);
 const char* moodName() const;
}; 
}
