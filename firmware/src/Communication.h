#pragma once
#include "Game.h"
namespace dungeon { class Communication {
 char line[512]{}; unsigned count=0; bool discard=false;
 void respond(Game&,const char*);
public: void poll(Game&);
}; }