#include <Arduino.h>
#include <ArduinoJson.h>
#include "Communication.h"
#include "Equipment.h"
#include "SaveManager.h"
#include "Skills.h"
#include "Appearance.h"
#include "WorldGenerator.h"
#include "AdventureSystems.h"
#include "Mining.h"
#include <cstring>
#include <esp_system.h>
namespace dungeon {
bool Communication::flushResponse() {
 if(!outgoing.length()) return true;
 int available=Serial.availableForWrite();
 if(available>0) {
  size_t amount=outgoing.length()-sent;
  if(amount>size_t(available)) amount=available;
  if(amount>96) amount=96;
  size_t written=Serial.write(reinterpret_cast<const uint8_t*>(outgoing.c_str()+sent),amount);
  if(written) { sent+=written; lastProgress=millis(); }
 }
 if(sent>=outgoing.length() || uint32_t(millis()-lastProgress)>1800) {
  outgoing=""; sent=0; return true;
 }
 return false;
}
void Communication::poll(Game& g) {
 if(!flushResponse()) return;
 unsigned budget=96;
 while(Serial.available() && budget--) {
  char c=char(Serial.read());
  if(c=='\n') {
   if(!discard && count) { line[count]=0; respond(g,line); }
   count=0; discard=false;
   if(outgoing.length()) break;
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
 else if(!strcmp(type,"MINING_STOP")) miningStop();
 else if(!strcmp(type,"MINING_JOB")) {
  if(!miningJob(req["payload"]["header"]|"",req["payload"]["target"]|"",req["payload"]["nonce"]|0u)) {
   ok=false;out["error"]="invalid_mining_job";
  }
 }
 else if(!strcmp(type,"MINING_STATUS")) {
  miningHeartbeat();
  data["active"]=miningActive();data["thermalPause"]=miningThermalPause();
  data["found"]=miningFound();data["nonce"]=miningNonce();data["nextNonce"]=miningNextNonce();
  data["hashes"]=miningHashes();data["temperature"]=temperatureRead();data["uptimeMs"]=millis();
 }
 else if(!g.progress.classId && strncmp(type,"GET_",4) && strcmp(type,"CREATE_CHARACTER") && strcmp(type,"RESET_CHARACTER")) {
  ok=false; out["error"]="character_required";
 }
 else if(!strcmp(type,"CREATE_CHARACTER")) {
  if(!createCharacter(g.progress,req["payload"]["classId"]|0u)) {ok=false;out["error"]="class_locked";}
  else {setAutoGear(g.progress,req["payload"]["autoGear"]|false); g.begin(g.progress); if(!saveProgress(g.progress)) {ok=false;out["error"]="save_failed";}}
 }
 else if(!strcmp(type,"NEW_CHARACTER")) {
  unsigned id=req["payload"]["classId"]|0u;
  const char* confirmation=req["payload"]["confirmation"]|"";
  if(id<1 || id>3 || strcmp(confirmation,"APAGAR")) {ok=false;out["error"]="confirmation_required";}
  else {
   Progress fresh; fresh.classId=0; fresh.seed=esp_random(); if(!fresh.seed) fresh.seed=12345;
   createCharacter(fresh,id);
   setAutoGear(fresh,req["payload"]["autoGear"]|false);
   if(!clearProgress() || !saveProgress(fresh)) {ok=false;out["error"]="save_failed";}
   else {g=Game{};g.begin(fresh);}
  }
 }
 else if(!strcmp(type,"SET_COMPANION")) {
  if(!selectCompanion(g.progress,req["payload"]["id"]|99u)) {ok=false;out["error"]="invalid_companion";}
  else saveProgress(g.progress);
 }
 else if(!strcmp(type,"SET_AUTO_GEAR")) {
  bool enabled=req["payload"]["enabled"]|false;
  if(enabled && !(req["payload"]["confirmed"]|false)) {ok=false;out["error"]="confirmation_required";}
  else {setAutoGear(g.progress,enabled); if(!saveProgress(g.progress)) {ok=false;out["error"]="save_failed";}}
 }
 else if(!strcmp(type,"EQUIP_RELIC")) {
  if(!equipRelic(g.progress,req["payload"]["index"]|0u,req["payload"]["slot"]|99u)) {ok=false;out["error"]="invalid_relic";}
  else saveProgress(g.progress);
 }
 else if(!strcmp(type,"FUSE_GEAR")) {
  if(!fuseGear(g.progress,req["payload"]["a"]|0u,req["payload"]["b"]|0u,req["payload"]["c"]|0u)) {ok=false;out["error"]="invalid_fusion";}
  else saveProgress(g.progress);
 }
 else if(!strcmp(type,"GET_STATUS")||!strcmp(type,"GET_CHARACTER")) {
  data["protocol"]="1.0"; data["firmware"]="0.9.10"; data["level"]=g.progress.level;
  data["classId"]=g.progress.classId; data["companion"]=g.progress.companion; data["essence"]=g.progress.essence;
  data["autoGear"]=bool(g.progress.autoGear);
  data["companionOwned"]=g.progress.companionOwned; data["foundCompanion"]=g.room.foundCompanion;
  data["characterRequired"]=!g.progress.classId;
  data["hp"]=g.hero.hp; data["maxHp"]=g.hero.maxHp; data["xp"]=g.progress.xp;
  data["room"]=g.progress.room; data["gold"]=g.progress.gold; data["kills"]=g.progress.kills;
  data["floor"]=g.progress.mapX+1; data["chapter"]=g.progress.mapX/10+1;
  data["bestFloor"]=g.progress.bestFloor; data["bossKills"]=g.progress.bossKills;
  data["deaths"]=g.progress.deaths; data["potions"]=g.progress.potions;
  data["paused"]=g.paused; data["state"]=g.moodName(); data["profile"]=int(g.profile);
  data["biome"]=biomeName(g.room.biome);
  data["roomType"]=roomTypeName(g.room.type); data["mapX"]=g.progress.mapX; data["mapY"]=g.progress.mapY;
  data["specialBoss"]=g.room.type==RoomType::Boss && g.room.enemies[0].kind==Kind::Sovereign;
  data["requestedDoor"]=g.requestedDoor;
  data["appearance"]=g.progress.appearance;
  JsonArray looks=data["appearances"].to<JsonArray>();
  for(unsigned i=0;i<AppearanceCount;i++) {
   JsonObject row=looks.add<JsonObject>(); row["id"]=i; row["name"]=appearanceName(i);
   row["requirement"]=appearanceRequirement(i); row["unlocked"]=appearanceUnlocked(g.progress,i);
  }
 } else if(!strcmp(type,"GET_MAP")) {
  char tiles[TileCount+1];
  for(int i=0;i<TileCount;i++) {
   Tile t=g.room.tiles[i]; tiles[i]=t==Tile::Wall?'#':t==Tile::Pillar?'P':t==Tile::Hazard?'!':'.';
  }
  tiles[TileCount]=0; data["tiles"]=String(tiles); data["width"]=MapW; data["height"]=MapH;
  data["x"]=g.progress.mapX; data["y"]=g.progress.mapY; data["type"]=roomTypeName(g.room.type);
  data["doors"]=g.room.doors; data["heroX"]=int(g.hero.x/TileSize); data["heroY"]=int(g.hero.y/TileSize);
  data["companion"]=g.room.foundCompanion;
  data["companionX"]=int(g.room.companionX/TileSize); data["companionY"]=int(g.room.companionY/TileSize);
  data["chest"]=g.room.hasChest&&!g.room.chestOpen; data["chestX"]=int(g.room.chestX/TileSize); data["chestY"]=int(g.room.chestY/TileSize);
  JsonArray enemies=data["enemies"].to<JsonArray>();
  for(int i=0;i<g.room.enemyCount;i++) if(g.room.enemies[i].alive) {
   JsonObject e=enemies.add<JsonObject>(); e["x"]=int(g.room.enemies[i].x/TileSize); e["y"]=int(g.room.enemies[i].y/TileSize);
  }
 } else if(!strcmp(type,"SET_ROUTE")) {
  if(!g.requestDoor(req["payload"]["door"]|0)) { ok=false; out["error"]="door_unavailable"; }
 } else if(!strcmp(type,"SET_APPEARANCE")) {
  if(!selectAppearance(g.progress,req["payload"]["id"]|99u)) { ok=false; out["error"]="appearance_locked"; }
  else saveProgress(g.progress);
 } else if(!strcmp(type,"GET_SKILLS")) {
  data["points"]=availablePoints(g.progress);
  JsonArray skills=data["skills"].to<JsonArray>();
  for(unsigned i=0;i<static_cast<unsigned>(Skill::Count);i++) {
   const auto &d=skillDefinition(i); JsonObject row=skills.add<JsonObject>();
   row["id"]=i; row["name"]=d.name; row["description"]=d.description;
   row["level"]=d.level; row["prerequisite"]=d.prerequisite; row["branch"]=d.branch;
   row["unlocked"]=hasSkill(g.progress,static_cast<Skill>(i));
  }
 } else if(!strcmp(type,"UNLOCK_SKILL")) {
  if(!unlockSkill(g.progress,req["payload"]["id"]|99u)) { ok=false; out["error"]="skill_unavailable"; }
  else saveProgress(g.progress);
 } else if(!strcmp(type,"GET_MARKET")) {
  data["potionPrice"]=PotionPrice; data["gearPrice"]=GearPrice;
  data["maxPotions"]=MaxPotions; data["maxPower"]=MaxGearPower;
  bool space=false; for(const auto &item:g.progress.gear) if(!item.id) space=true;
  data["gearSpace"]=space;
  JsonArray upgrades=data["upgrades"].to<JsonArray>();
  for(const auto &item:g.progress.gear) if(item.id) {
   JsonObject row=upgrades.add<JsonObject>(); row["id"]=item.id; row["price"]=upgradePrice(item);
  }
 } else if(!strcmp(type,"BUY_POTION") || !strcmp(type,"BUY_GEAR") || !strcmp(type,"UPGRADE_GEAR")) {
  bool changed=!strcmp(type,"BUY_POTION") ? buyPotion(g.progress)
   :!strcmp(type,"BUY_GEAR") ? buyGear(g.progress)
   :upgradeGear(g.progress,req["payload"]["id"]|0u);
  if(!changed) { ok=false; out["error"]="purchase_unavailable"; }
  else saveProgress(g.progress);
 } else if(!strcmp(type,"GET_INVENTORY")) {
  data["potions"]=g.progress.potions;
  data["autoGear"]=bool(g.progress.autoGear);
  data["relicSlots"].to<JsonArray>();
  for(auto slot:g.progress.relicSlots) data["relicSlots"].add(slot);
  JsonArray relics=data["relics"].to<JsonArray>();
  for(unsigned i=0;i<24;i++) if(g.progress.relics[i]) {
   JsonObject row=relics.add<JsonObject>(); row["index"]=i+1; row["family"]=i/8;
   row["rarity"]=rarityName(i%8); row["count"]=g.progress.relics[i];
  }
  data["autoDiscardMask"]=g.progress.autoDiscardMask; data["autoDiscardBoss"]=bool(g.progress.autoDiscardBoss);
  data["autoDiscarded"]=g.progress.autoDiscarded;
  if(g.progress.pendingBossLoot.id) {
   const auto &item=g.progress.pendingBossLoot; JsonObject row=data["pendingBossLoot"].to<JsonObject>();
   row["id"]=item.id; row["kind"]=item.kind; row["name"]=classGearName(g.progress.classId,item.kind);
   row["rarity"]=rarityName(item.rarity); row["power"]=item.power; row["equipped"]=false;
   unsigned count=1; for(const auto &queued:g.progress.queuedBossLoot) if(queued.id) count++;
   data["pendingBossCount"]=count;
  }
  JsonArray items=data["items"].to<JsonArray>();
  for(const auto &item:g.progress.gear) if(item.id) {
   JsonObject row=items.add<JsonObject>(); row["id"]=item.id; row["kind"]=item.kind;
   row["name"]=classGearName(g.progress.classId,item.kind); row["rarity"]=rarityName(item.rarity); row["power"]=item.power;
   if(item.kind==0 && item.rarity>=4) row["effect"]=(item.id%2)?"leech":"frost";
   row["equipped"]=item.kind<GearSlots && g.progress.equipped[item.kind]==item.id;
  }
 } else if(!strcmp(type,"SET_AUTO_DISCARD")) {
  uint32_t mask=req["payload"]["mask"]|256u;
  bool boss=req["payload"]["includeBoss"]|false, purge=req["payload"]["purgeExisting"]|false;
  if(!setAutoDiscard(g.progress,mask,boss,purge)) {ok=false;out["error"]="invalid_rarity_filter";}
  else saveProgress(g.progress);
 } else if(g.progress.autoGear && (!strcmp(type,"EQUIP_ITEM") || !strcmp(type,"UNEQUIP_ITEM"))) {
  ok=false;out["error"]="automatic_equipment_enabled";
 } else if(!strcmp(type,"EQUIP_ITEM") || !strcmp(type,"UNEQUIP_ITEM") || !strcmp(type,"DISCARD_ITEM")) {
  bool changed=!strcmp(type,"EQUIP_ITEM") ? equipGear(g.progress,req["payload"]["id"]|0u)
   :!strcmp(type,"DISCARD_ITEM") ? discardGear(g.progress,req["payload"]["id"]|0u)
   :unequipGear(g.progress,req["payload"]["slot"]|99u);
  if(!changed) { ok=false; out["error"]="invalid_item"; }
  else saveProgress(g.progress);
 } else if(!strcmp(type,"RESET_CHARACTER")) {
  const char* confirmation=req["payload"]["confirmation"]|"";
  if(strcmp(confirmation,"APAGAR")) { ok=false; out["error"]="confirmation_required"; }
  else {
   Progress fresh; fresh.classId=0; fresh.seed=esp_random(); if(!fresh.seed) fresh.seed=12345;
   if(!clearProgress() || !saveProgress(fresh)) { ok=false; out["error"]="save_failed"; }
   else { g=Game{}; g.begin(fresh); }
  }
 } else if(!strcmp(type,"PAUSE_GAME")) g.paused=true;
 else if(!strcmp(type,"RESUME_GAME")) g.paused=false;
 else if(!strcmp(type,"SET_BEHAVIOR")) {
  int p=req["payload"]["profile"]|-1;
  if(p<0||p>3) { ok=false; out["error"]="invalid_profile"; }
  else g.profile=static_cast<Profile>(p);
 } else { ok=false; out["error"]="unsupported_command"; }
 out["success"]=ok; if(!ok) out.remove("data");
 // A leading newline also resynchronizes the host after an interrupted frame.
 outgoing="\n"; serializeJson(out,outgoing); outgoing+="\n";
 sent=0; lastProgress=millis();
}
}
