#pragma once
#include <Arduino.h>
#include "Game.h"
namespace dungeon { class Communication {
 char line[512]{}; unsigned count=0; bool discard=false;
 String outgoing; size_t sent=0; uint32_t lastProgress=0;
 bool flushResponse();
 void respond(Game&,const char*);
public: void poll(Game&); String dispatch(Game&,const char*);
}; }
