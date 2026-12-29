#include <Arduino.h>
#include <ArduinoJson.h>
#include "Communication.h"
#include "Equipment.h"
#include "ItemEnchant.h"
#include "SaveManager.h"
#include "Skills.h"
#include "Appearance.h"
#include "WorldGenerator.h"
#include "AdventureSystems.h"
#include "Mining.h"
#include "Diagnostics.h"
#include <cstring>
#include <esp_system.h>
#include <sys/time.h>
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
 else if(!strcmp(type,"SET_CLOCK")) {
  uint64_t epoch=req["payload"]["epoch"]|uint64_t(0);
  if(epoch<1700000000ULL || epoch>4102444800ULL) {ok=false;out["error"]="invalid_clock";}
  else {timeval tv{time_t(epoch),0};if(settimeofday(&tv,nullptr)!=0){ok=false;out["error"]="clock_failed";}}
 }
 else if(!strcmp(type,"REPORT_SHARE")) {
  if(!req["payload"]["accepted"].is<bool>()) {ok=false;out["error"]="invalid_share";}
  else diagnosticsShare(req["payload"]["accepted"].as<bool>());
 }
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
 else if(!strcmp(type,"GET_HISTORY")) {
  static HistoryPoint points[HistoryCapacity];
  size_t count=diagnosticsHistory(points,HistoryCapacity);
  size_t offset=req["payload"]["offset"]|0u;
  data["total"]=count;
  JsonArray rows=data["points"].to<JsonArray>();
  for(size_t i=offset;i<count && i<offset+24;i++) {
   JsonArray row=rows.add<JsonArray>();
   row.add(points[i].epoch);row.add(points[i].rate);
   if(points[i].temperatureDeci==INT16_MIN)row.add(nullptr);
   else row.add(points[i].temperatureDeci/10.0);
  }
 }
 else if(!strcmp(type,"GET_DIAGNOSTICS")) {
  auto s=diagnosticsSnapshot();
  data["uptimeMs"]=s.uptimeMs;data["sessionMs"]=s.sessionMs;data["miningMs"]=s.miningMs;
  data["sessionActive"]=s.sessionActive;data["hashing"]=s.hashing;
  data["poolConnected"]=s.poolConnected;data["difficulty"]=s.difficulty;
  data["accepted"]=s.accepted;data["rejected"]=s.rejected;
  data["rate"]=s.rate;data["temperature"]=s.temperature;
  data["heap"]=s.heap;data["minimumHeap"]=s.minimumHeap;
  data["largestHeap"]=s.largestHeap;data["totalHeap"]=s.totalHeap;
  data["freePsram"]=s.freePsram;data["totalPsram"]=s.totalPsram;
 }
 else if(!strcmp(type,"GET_EVENTS")) {
  static DiagnosticEvent events[EventCapacity];
  size_t count=diagnosticsEvents(events,EventCapacity),offset=req["payload"]["offset"]|0u;
  data["total"]=count;JsonArray rows=data["events"].to<JsonArray>();
  for(size_t i=offset;i<count && i<offset+16;i++) {
   JsonObject row=rows.add<JsonObject>();row["epoch"]=events[i].epoch;
   row["uptime"]=events[i].uptimeSeconds;row["count"]=events[i].count;
   row["name"]=diagnosticsEventName(events[i].code);
  }
 }
 else if(!strcmp(type,"GET_DAILY")) {
  auto r=diagnosticsDailyReport();
  data["clockReady"]=r.clockReady;data["observedSeconds"]=r.observedSeconds;
  data["hashingSeconds"]=r.hashingSeconds;data["accepted"]=r.accepted;data["rejected"]=r.rejected;
  data["failures"]=r.failures;data["averageRate"]=r.averageRate;
  data["hasTemperature"]=r.hasTemperature;data["averageTemperature"]=r.averageTemperature;
  data["minimumTemperature"]=r.minimumTemperature;data["maximumTemperature"]=r.maximumTemperature;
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
 else if(!strcmp(type,"ATTUNE_PORTAL")) {
  if(!attunePortal(g.progress)){ok=false;out["error"]="portal_attunement_unavailable";}
  else if(!saveProgress(g.progress)){ok=false;out["error"]="save_failed";}
 }
 else if(!strcmp(type,"EXCHANGE_PORTAL")) {
  if(!exchangePortalReward(g.progress)){ok=false;out["error"]="portal_exchange_unavailable";}
  else if(!saveProgress(g.progress)){ok=false;out["error"]="save_failed";}
 }
 else if(!strcmp(type,"CRAFT_COMPANION_ACCESSORY") || !strcmp(type,"EQUIP_COMPANION_ACCESSORY") || !strcmp(type,"UPGRADE_COMPANION_GEAR")) {
  uint32_t id=req["payload"]["id"]|0u, accessory=req["payload"]["accessory"]|0u;
  bool changed=!strcmp(type,"CRAFT_COMPANION_ACCESSORY")?craftCompanionAccessory(g.progress,id,accessory):
   !strcmp(type,"EQUIP_COMPANION_ACCESSORY")?equipCompanionAccessory(g.progress,id,accessory):upgradeCompanionGear(g.progress,id);
  if(!changed){ok=false;out["error"]="companion_gear_unavailable";}
  else if(!saveProgress(g.progress)){ok=false;out["error"]="save_failed";}
 }
 else if(!strcmp(type,"SET_COMPANION_MISSION")) {
  if(!setCompanionMission(g.progress,req["payload"]["id"]|0u,req["payload"]["start"]|false)) {ok=false;out["error"]="companion_mission_unavailable";}
  else if(!saveProgress(g.progress)){ok=false;out["error"]="save_failed";}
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
 else if(!strcmp(type,"FORGE_ENCHANT") || !strcmp(type,"FORGE_GEM")) {
  int result=forgeItem(g.progress,req["payload"]["id"]|0u,req["payload"]["choice"]|99u,!strcmp(type,"FORGE_GEM"));
  if(result<0) {ok=false;out["error"]="forge_unavailable";}
  else {
   data["forged"]=result==1;
   if(result==1 && g.progress.autoGear)setAutoGear(g.progress,true);
   if(!saveProgress(g.progress)){ok=false;out["error"]="save_failed";}
  }
 }
 else if(!strcmp(type,"FUSE_GEAR")) {
  if(!fuseGear(g.progress,req["payload"]["a"]|0u,req["payload"]["b"]|0u,req["payload"]["c"]|0u)) {ok=false;out["error"]="invalid_fusion";}
  else saveProgress(g.progress);
 }
 else if(!strcmp(type,"GET_STATUS")||!strcmp(type,"GET_CHARACTER")) {
  data["protocol"]="1.0"; data["firmware"]="0.9.26";
  data["uptimeMs"]=millis();data["loopStackFree"]=uxTaskGetStackHighWaterMark(nullptr);
  data["resetReason"]=int(esp_reset_reason()); data["level"]=g.progress.level;
  data["classId"]=g.progress.classId; data["companion"]=g.progress.companion; data["essence"]=g.progress.essence;
  data["fragments"]=g.progress.fragments;
  data["autoGear"]=bool(g.progress.autoGear);
  data["workshopRevision"]=g.workshopRevision;data["skillPoints"]=availablePoints(g.progress);
  JsonArray levels=data["companionLevels"].to<JsonArray>();
  JsonArray gear=data["companionGear"].to<JsonArray>();
  JsonArray missions=data["companionMissions"].to<JsonArray>();
  for(unsigned id=1;id<=3;id++){levels.add(companionLevel(g.progress,id));gear.add(g.progress.companionGear[id-1]);missions.add(g.progress.companionMission[id-1]);}
  data["portalShards"]=g.progress.portalShards;data["companionMaterials"]=g.progress.companionMaterials;
  JsonArray accessories=data["companionAccessories"].to<JsonArray>();
  JsonArray equippedAccessories=data["companionAccessory"].to<JsonArray>();
  for(unsigned i=0;i<3;i++){accessories.add(g.progress.companionAccessories[i]);equippedAccessories.add(g.progress.companionAccessory[i]);}
  data["companionOwned"]=g.progress.companionOwned; data["foundCompanion"]=g.room.foundCompanion;
  data["characterRequired"]=!g.progress.classId;
  data["hp"]=g.hero.hp; data["maxHp"]=g.hero.maxHp; data["xp"]=g.progress.xp;
  data["room"]=g.progress.room; data["gold"]=g.progress.gold; data["kills"]=g.progress.kills;
  data["floor"]=g.progress.mapX+1; data["chapter"]=g.progress.mapX/10+1;
  data["bestFloor"]=g.progress.bestFloor; data["bossKills"]=g.progress.bossKills;
  data["deaths"]=g.progress.deaths; data["potions"]=g.progress.potions;
  data["paused"]=g.paused;data["saveFailed"]=g.saveFailed;data["saveError"]=saveErrorName(); data["state"]=g.moodName(); data["profile"]=int(g.profile);
  data["biome"]=biomeName(g.room.biome);
  data["roomType"]=roomTypeName(g.room.type); data["mapX"]=g.progress.mapX; data["mapY"]=g.progress.mapY;
  data["specialBoss"]=(g.room.type==RoomType::Boss || g.room.type==RoomType::PortalBoss) && g.room.enemies[0].kind==Kind::Sovereign;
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
  data["doors"]=g.room.doors;data["routes"]=g.availableDoors();
  data["biome"]=biomeName(g.room.biome);
  data["event"]=!g.room.eventResolved && (g.room.type==RoomType::Shrine || g.room.type==RoomType::Merchant || g.room.type==RoomType::Challenge); data["heroX"]=int(g.hero.x/TileSize); data["heroY"]=int(g.hero.y/TileSize);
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
  data["portalShards"]=g.progress.portalShards;data["portalAttunement"]=g.progress.portalAttunement;
  data["potionPrice"]=PotionPrice; data["gearPrice"]=GearPrice;
  data["maxPotions"]=MaxPotions; data["maxPower"]=MaxGearPower;
  data["gearSpace"]=g.progress.autoGear || inventoryHasSpace(g.progress);
  JsonArray upgrades=data["upgrades"].to<JsonArray>();
  // Current clients receive upgrade prices with each inventory page.
 } else if(!strcmp(type,"BUY_MAX_POTIONS")) {
  uint32_t count=buyMaxPotions(g.progress);
  if(!count){ok=false;out["error"]="purchase_unavailable";}
  else {data["purchased"]=count;if(!saveProgress(g.progress)){ok=false;out["error"]="save_failed";}}
 } else if(!strcmp(type,"UPGRADE_GEAR_MAX")) {
  uint32_t levels=upgradeGearMax(g.progress,req["payload"]["id"]|0u);
  if(!levels){ok=false;out["error"]="upgrade_unavailable";}
  else {data["levelsUpgraded"]=levels;if(!saveProgress(g.progress)){ok=false;out["error"]="save_failed";}}
 } else if(!strcmp(type,"BUY_POTION") || !strcmp(type,"BUY_GEAR") || !strcmp(type,"UPGRADE_GEAR")) {
  bool changed=!strcmp(type,"BUY_POTION") ? buyPotion(g.progress)
   :!strcmp(type,"BUY_GEAR") ? buyGear(g.progress)
   :upgradeGear(g.progress,req["payload"]["id"]|0u);
  if(!changed) { ok=false; out["error"]="purchase_unavailable"; }
  else saveProgress(g.progress);
 } else if(!strcmp(type,"GET_INVENTORY")) {
  data["potions"]=g.progress.potions;
  data["fragments"]=g.progress.fragments;
  data["capacity"]=inventoryCapacity(g.progress.level);
  uint32_t total=0;for(const auto &item:g.progress.gear)if(item.id)total++;
  data["totalItems"]=total;
  uint32_t offset=req["payload"]["offset"]|0u,index=0,returned=0;
  data["autoGear"]=bool(g.progress.autoGear);
  data["relicSlots"].to<JsonArray>();
  for(auto slot:g.progress.relicSlots) data["relicSlots"].add(slot);
  JsonArray relics=data["relics"].to<JsonArray>();
  for(unsigned i=0;i<24;i++) if(g.progress.relics[i]) {
   JsonObject row=relics.add<JsonObject>(); row["index"]=i+1; row["family"]=i/8;
   row["rarity"]=rarityName(i%8); row["count"]=g.progress.relics[i];
  }
  data["autoDiscardMask"]=g.progress.autoDiscardMask; data["autoDiscardBoss"]=true;
  data["autoDiscarded"]=g.progress.autoDiscarded;
  if(g.progress.pendingBossLoot.id) {
   const auto &item=g.progress.pendingBossLoot; JsonObject row=data["pendingBossLoot"].to<JsonObject>();
   row["id"]=item.id; row["kind"]=item.kind; row["name"]=classGearName(g.progress.classId,item.kind);
   row["rarity"]=rarityName(item.rarity); row["power"]=item.power; row["effectivePower"]=effectivePower(item); row["equipped"]=false;
   unsigned count=1; for(const auto &queued:g.progress.queuedBossLoot) if(queued.id) count++;
   data["pendingBossCount"]=count;
  }
  JsonArray items=data["items"].to<JsonArray>();
  for(const auto &item:g.progress.gear) if(item.id) {
   if(index++<offset)continue;
   if(returned++>=16)break;
   JsonObject row=items.add<JsonObject>(); row["id"]=item.id; row["kind"]=item.kind;
   row["name"]=classGearName(g.progress.classId,item.kind); row["rarity"]=rarityName(item.rarity); row["power"]=item.power;
   row["effectivePower"]=effectivePower(item);
   auto details=itemDetails(g.progress,item);
   row["affix"]=static_cast<uint32_t>(details.affix);row["gem"]=static_cast<uint32_t>(details.gem);
   row["set"]=details.set;row["forged"]=hasItemMod(g.progress,item.id);
   row["enchantChance"]=forgeChance(item.rarity,false);row["gemChance"]=forgeChance(item.rarity,true);
   if(item.kind==0 && item.rarity>=4) row["effect"]=(item.id%2)?"leech":"frost";
   row["equipped"]=item.kind<GearSlots && g.progress.equipped[item.kind]==item.id;
   row["upgradePrice"]=upgradePrice(item);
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
