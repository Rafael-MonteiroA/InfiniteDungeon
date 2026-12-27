#include <Arduino.h>
#include "Game.h"
#include "Renderer.h"
#include "Input.h"
#include "SaveManager.h"
#include "Communication.h"
#include "MobileWeb.h"
using namespace dungeon;
static Game game;
static Renderer renderer;
static Input input;
static Communication communication;
static bool info=false;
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
 beginMobileWeb();
}
void loop() {
 static uint32_t last=micros(), renderAt=0;
 static float accumulator=0, elapsed=0;
 uint32_t now=micros(); float dt=(now-last)*0.000001f; last=now;
 if(dt>0.1f) dt=0.1f;
 accumulator+=dt; elapsed+=dt;
 input.poll(game.paused,info);
 communication.poll(game);
 pollMobileWeb(game,communication);
 while(accumulator>=Tick) {
  game.tick(Tick); accumulator-=Tick;
  if(game.checkpoint) saveProgress(game.progress);
 }
 if(now-renderAt>=33333) { renderAt=now; renderer.draw(game,elapsed,info); }
 yield();
}
