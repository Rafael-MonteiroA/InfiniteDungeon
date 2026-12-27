#include <Arduino.h>
#include "Game.h"
#include "Renderer.h"
#include "Input.h"
#include "SaveManager.h"
#include "Communication.h"
#include "Mining.h"
using namespace dungeon;
static Game game;
static Renderer renderer;
static Input input;
static Communication communication;
static bool info=false;
// 0 = selection, 1 = USB, 2 = Wi-Fi information.
static int startupMode=0;
static uint32_t menuStarted=0;
static void pollStartupMenu() {
 static bool rawA=false,rawB=false,stableA=false,stableB=false;
 static uint32_t changedA=0,changedB=0;
 uint32_t now=millis();
 bool a=digitalRead(14)==LOW,b=digitalRead(0)==LOW;
 if(a!=rawA){rawA=a;changedA=now;}
 if(b!=rawB){rawB=b;changedB=now;}
 bool pressA=false,pressB=false;
 if(uint32_t(now-changedA)>=35 && stableA!=a){stableA=a;pressA=a;}
 if(uint32_t(now-changedB)>=35 && stableB!=b){stableB=b;pressB=b;}
 if(pressA) startupMode=1;
 else if(pressB) startupMode=startupMode==2?0:2;
 if(startupMode==0 && uint32_t(now-menuStarted)>=30000) startupMode=1;
}
void setup() {
 Serial.begin(115200);
#if ARDUINO_USB_MODE && ARDUINO_USB_CDC_ON_BOOT
 Serial.setTxTimeoutMs(0);
#endif
 input.begin();
 Progress p; if(!loadProgress(p)) {p.classId=0; p.seed=esp_random(); if(!p.seed) p.seed=12345;} game.begin(p);
 if(!renderer.begin()) {
  Serial.println("Display framebuffer allocation failed");
  while(true) delay(1000);
 }
 menuStarted=millis();
}
void loop() {
 static uint32_t last=micros(), renderAt=0;
 static float accumulator=0, elapsed=0;
 uint32_t now=micros(); float dt=(now-last)*0.000001f; last=now;
 if(dt>0.1f) dt=0.1f;
 accumulator+=dt; elapsed+=dt;
 communication.poll(game);
 if(startupMode!=1) {
  pollStartupMenu(); accumulator=0;
  if(startupMode==1) {
   // Consume the selection press. Pause requires a fresh press after release.
   input.syncButtons();
   game.paused=false;
  }
  if(now-renderAt>=33333) {renderAt=now;renderer.drawStartupMenu(startupMode==2);}
  yield();return;
 }
 input.poll(game.paused,info);
 miningPoll();
 while(accumulator>=Tick) {
  game.tick(Tick); accumulator-=Tick;
  if(game.checkpoint) saveProgress(game.progress);
 }
 if(now-renderAt>=33333) { renderAt=now; renderer.draw(game,elapsed,info); }
 yield();
}
