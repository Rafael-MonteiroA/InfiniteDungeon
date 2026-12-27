#include <Arduino.h>
#include "Input.h"
namespace dungeon {
static const int pins[2]={14,0};
void Input::begin() {
 pinMode(0,INPUT_PULLUP); pinMode(14,INPUT_PULLUP);
 syncButtons();
}
void Input::syncButtons() {
 unsigned long now=millis();
 for(int i=0;i<2;i++) {
  raw[i]=stable[i]=digitalRead(pins[i])==LOW;
  changed[i]=now;
 }
}
void Input::poll(bool& paused,bool& info) {
 // Button 2 toggles pause; BOOT toggles info. Separate debouncers.
 for(int i=0;i<2;i++) {
  bool v=digitalRead(pins[i])==LOW;
  if(v!=raw[i]) { raw[i]=v; changed[i]=millis(); }
  if(millis()-changed[i]>35 && stable[i]!=v) {
   stable[i]=v; if(v) { if(i==0) paused=!paused; else info=!info; }
  }
 }
}
}
