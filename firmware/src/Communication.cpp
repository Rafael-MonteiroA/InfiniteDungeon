#include <Arduino.h>
#include <ArduinoJson.h>
#include "Communication.h"
#include <cstring>
namespace dungeon {
void Communication::poll(Game& g) {
 unsigned budget=96;
 while(Serial.available() && budget--) {
  char c=char(Serial.read());
  if(c=='\n') {
   if(!discard && count) { line[count]=0; respond(g,line); }
   count=0; discard=false;
  } else if(c!='\r' && !discard) {
   if(count<sizeof(line)-1) line[count++]=c; else discard=true;
  }
 }
}
void Communication::respond(Game& g,const char* line) {
 JsonDocument req,out;
 auto err=deserializeJson(req,line);
 const char* type=req["type"]|"";
 out["type"]="RESPONSE"; out["requestId"]=req["requestId"]|0;
 bool ok=!err; JsonObject data=out["data"].to<JsonObject>();
 if(!ok) out["error"]="invalid_json";
 else if(!strcmp(type,"GET_STATUS")||!strcmp(type,"GET_CHARACTER")) {
  data["protocol"]="1.0"; data["firmware"]="0.1.0"; data["level"]=g.progress.level;
  data["hp"]=g.hero.hp; data["maxHp"]=g.hero.maxHp; data["xp"]=g.progress.xp;
  data["room"]=g.progress.room; data["gold"]=g.progress.gold; data["kills"]=g.progress.kills;
  data["deaths"]=g.progress.deaths; data["potions"]=g.progress.potions;
  data["paused"]=g.paused; data["state"]=g.moodName(); data["profile"]=int(g.profile);
 } else if(!strcmp(type,"GET_INVENTORY")) {
  data["potions"]=g.progress.potions;
 } else if(!strcmp(type,"PAUSE_GAME")) g.paused=true;
 else if(!strcmp(type,"RESUME_GAME")) g.paused=false;
 else if(!strcmp(type,"SET_BEHAVIOR")) {
  int p=req["payload"]["profile"]|-1;
  if(p<0||p>3) { ok=false; out["error"]="invalid_profile"; }
  else g.profile=static_cast<Profile>(p);
 } else { ok=false; out["error"]="unsupported_command"; }
 out["success"]=ok; if(!ok) out.remove("data");
 serializeJson(out,Serial); Serial.println();
}
}