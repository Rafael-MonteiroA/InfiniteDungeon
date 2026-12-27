#pragma once
#include "GameTypes.h"
namespace dungeon {
class Game {
public:
 Progress progress; Hero hero; Room room; Mood mood=Mood::Explore;
 Profile profile=Profile::Explorer; bool paused=false, checkpoint=false;
 float regenTime=0;
 void begin(const Progress& p);
 void tick(float dt);
 void restartRoom();
 const char* moodName() const;
};
}
