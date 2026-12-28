#include <Arduino.h>
#include "Game.h"
#include "Renderer.h"
#include "Input.h"
#include "SaveManager.h"
#include "Communication.h"
#include "Mining.h"
#include "WifiMining.h"
#include "Diagnostics.h"
#include "Dashboard.h"
#include "Equipment.h"
// Saving and migrating a full inventory uses nested calls on the Arduino loop task.
SET_LOOP_TASK_STACK_SIZE(32768);
using namespace dungeon;
static Game game;
static Renderer renderer;
static Input input;
static Communication communication;
static bool info=false;
// 0 = selection, 1 = USB, 2 = standalone Wi-Fi.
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
 else if(pressB) startupMode=2;
 if(startupMode==0 && uint32_t(now-menuStarted)>=30000) startupMode=wifiDefaultMode()?2:1;
}
void setup() {
 Serial.begin(115200);
 diagnosticsBegin();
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
 static bool wifiWasConnected=false;
 static uint32_t retrySaveAt=0;
 uint32_t now=micros(); float dt=(now-last)*0.000001f; last=now;
 if(dt>0.1f) dt=0.1f;
 accumulator+=dt; elapsed+=dt;
 if(startupMode!=2) communication.poll(game);
 if(startupMode==0) {
  pollStartupMenu(); accumulator=0;
  if(startupMode!=0) {
   // Consume the selection press. Pause requires a fresh press after release.
   input.syncButtons();
   game.paused=false;
   wifiRememberMode(startupMode==2);
   if(startupMode==2) wifiBegin();
  }
  if(now-renderAt>=33333) {renderAt=now;renderer.drawStartupMenu();}
  yield();return;
 }
 input.poll(game.paused,info);
 if(startupMode==2) {
  wifiButtonPoll();
  bool connected=wifiDisplay().connected;
  if(connected && !wifiWasConnected) {
   game.paused=false;
   if(game.progress.classId && !game.progress.autoGear) {
    setAutoGear(game.progress,true);
    if(!saveProgress(game.progress)){game.saveFailed=true;game.paused=true;retrySaveAt=millis();}
   }
  }
  wifiWasConnected=connected;
 }
 miningPoll();
 diagnosticsTick(game);
 if(game.saveFailed) {
  game.paused=true;
  if(uint32_t(millis()-retrySaveAt)>=10000) {
   retrySaveAt=millis();
   if(saveProgress(game.progress)){game.saveFailed=false;game.paused=false;}
  }
 }
 while(accumulator>=Tick) {
  game.tick(Tick); accumulator-=Tick;
  if(game.checkpoint && !saveProgress(game.progress)) {
   game.saveFailed=true;game.paused=true;retrySaveAt=millis();
  }
 }
 if(now-renderAt>=33333) {
  renderAt=now;
  if(startupMode==2) {
   WifiDisplay d=wifiDisplay();
   if(d.setup || !d.connected) renderer.drawWifiSetup(d);
   else {
    auto access=dashboardAccess();
    renderer.draw(game,elapsed,info,game.saveFailed?"Falha ao salvar":miningActive()?"":d.message,&access);
   }
  } else renderer.draw(game,elapsed,info,game.saveFailed?"Falha ao salvar":"");
 }
 yield();
}
