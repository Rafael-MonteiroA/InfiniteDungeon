#include <Arduino.h>
#include "Input.h"
namespace dungeon {
void Input::begin() { pinMode(0,INPUT_PULLUP); pinMode(14,INPUT_PULLUP); }
void Input::poll(bool& paused,bool& info) {
 // Button 2 toggles pause; BOOT toggles info. Separate debouncers.
 static bool raw[2]={}, state[2]={}; static unsigned long since[2]={};
 const int pins[2]={14,0};
 for(int i=0;i<2;i++) {
  bool v=digitalRead(pins[i])==LOW;
  if(v!=raw[i]) { raw[i]=v; since[i]=millis(); }
  if(millis()-since[i]>35 && state[i]!=v) {
   state[i]=v; if(v) { if(i==0) paused=!paused; else info=!info; }
  }
 }
}
}