#include "SaveManager.h"
#include "ItemEnchant.h"
#include <Preferences.h>
#include <cstring>
#include <algorithm>
#include <utility>
#ifdef ARDUINO
#include <Arduino.h>
#include <LittleFS.h>
#include <esp_partition.h>
#elif defined(DUNGEON_TEST_FILES)
#include <map>
#include <string>
#endif
namespace dungeon {
constexpr int LegacyGearCapacity=12;
struct LegacyProgress { uint32_t seed,room,level,xp,gold,kills,deaths,potions; };
struct LegacyRecord { uint32_t version,sequence; LegacyProgress progress; uint32_t checksum; };
struct GearProgressV2 {
 uint32_t seed,room,level,xp,gold,kills,deaths,potions;
 Gear gear[LegacyGearCapacity]; uint32_t equipped[GearSlots], nextGearId;
};
struct RecordV2 { uint32_t version,sequence; GearProgressV2 progress; uint32_t checksum; };
struct ProgressV3 { GearProgressV2 base; uint32_t skillMask; };
struct RecordV3 { uint32_t version,sequence; ProgressV3 progress; uint32_t checksum; };
struct ProgressV4 { GearProgressV2 base; uint32_t skillMask,appearance; };
struct RecordV4 { uint32_t version,sequence; ProgressV4 progress; uint32_t checksum; };
struct ProgressV5 {
 uint32_t seed,room,level,xp,gold,kills,deaths,potions;
 Gear gear[LegacyGearCapacity]; uint32_t equipped[GearSlots],nextGearId,skillMask,appearance;
 uint32_t mapX; int32_t mapY; uint32_t branchMask,spineFlags;
};
struct RecordV5 { uint32_t version,sequence; ProgressV5 progress; uint32_t checksum; };
struct ProgressV6 { ProgressV5 base; uint32_t bestFloor,bossKills; Gear pendingBossLoot; };
struct RecordV6 { uint32_t version,sequence; ProgressV6 progress; uint32_t checksum; };
struct ProgressV7 { ProgressV6 base; Gear queuedBossLoot[7]; };
struct RecordV7 { uint32_t version,sequence; ProgressV7 progress; uint32_t checksum; };
struct ProgressV8 { ProgressV7 base; uint32_t autoDiscardMask,autoDiscardBoss,autoDiscarded; };
struct RecordV8 { uint32_t version,sequence; ProgressV8 progress; uint32_t checksum; };
struct ProgressV9 { ProgressV8 base; uint32_t classId,companion,essence,relics[24],relicSlots[3]; };
struct RecordV9 { uint32_t version,sequence; ProgressV9 progress; uint32_t checksum; };
struct ProgressV10 { ProgressV9 base; uint32_t companionOwned,rescueValid,rescueX; int32_t rescueY; uint32_t rescueDeaths; };
struct RecordV10 { uint32_t version,sequence; ProgressV10 progress; uint32_t checksum; };
struct ProgressV11 { ProgressV10 base; uint32_t autoGear; };
struct RecordV11 {uint32_t version,sequence;ProgressV11 progress;uint32_t checksum;};
struct HeaderV12 {uint32_t version,sequence;ProgressV11 progress;uint32_t extraCount;};
struct HeaderV14 {HeaderV12 base;uint32_t skillHigh;};
struct HeaderV15 {HeaderV14 base;uint32_t fragments,forgeAttempts,modCount;};
struct HeaderV16 {HeaderV15 base;uint32_t sideFlags,portalShards,portalAttunement;
 uint32_t companionXp[3],companionGear[3],companionMission[3],companionMaterials;
 uint32_t companionAccessories[3],companionAccessory[3];};
static size_t maxSaveSize() {
 return sizeof(HeaderV16)+size_t(inventoryCapacity(10000))*(sizeof(Gear)+sizeof(GearMod))+4;
}
struct FileReference {uint32_t version,sequence,checksum;};
struct Loaded {uint32_t sequence=0;Progress progress;};
static uint32_t lastSequence=0;
static bool sequenceKnown=false;
static const char* storageError="none";
const char* saveErrorName() {return storageError;}
static bool mountInventoryStore(bool allowFormat) {
#ifdef ARDUINO
 static int state=0;
 if(state)return state>0;
 if(LittleFS.begin(false,"/dungeon-store",5,"spiffs")) {state=1;return true;}
 if(!allowFormat)return false;
 // Only initialize a completely erased partition. Preserve any existing filesystem.
 const esp_partition_t* part=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"spiffs");
 if(!part){state=-1;return false;}
 static uint8_t block[4096];
 for(size_t pos=0;pos<part->size;pos+=sizeof(block)) {
  if((pos/sizeof(block))%64==0)delay(1);
  size_t len=std::min(sizeof(block),part->size-pos);
  if(esp_partition_read(part,pos,block,len)!=ESP_OK){state=-1;return false;}
  for(size_t i=0;i<len;i++)if(block[i]!=0xff){state=-1;return false;}
 }
 if(LittleFS.begin(true,"/dungeon-store",5,"spiffs")){state=1;return true;}
 state=-1;
#else
 (void)allowFormat;
#endif
 return false;
}
#ifdef DUNGEON_TEST_FILES
static std::map<std::string,std::vector<uint8_t>> testFiles;
static bool testFileWriteFailure=false;
#endif
static const char* inventoryPath(const char* key) {return key[0]=='a'?"/dungeon-save-a.bin":"/dungeon-save-b.bin";}
static bool readInventoryFile(const char* key,std::vector<uint8_t>& bytes) {
#ifdef ARDUINO
 if(!mountInventoryStore(false))return false;
 File f=LittleFS.open(inventoryPath(key),"r");
 if(!f || f.size()>maxSaveSize())return false;
 bytes.resize(f.size());return f.read(bytes.data(),bytes.size())==bytes.size();
#elif defined(DUNGEON_TEST_FILES)
 auto it=testFiles.find(key);if(it==testFiles.end())return false;
 bytes=it->second;return true;
#else
 (void)key;(void)bytes;return false;
#endif
}
static bool writeInventoryFile(const char* key,const std::vector<uint8_t>& bytes) {
#ifdef ARDUINO
 if(!mountInventoryStore(true))return false;
 File f=LittleFS.open(inventoryPath(key),"w");
 if(!f)return false;
 size_t written=f.write(bytes.data(),bytes.size());f.flush();f.close();
 return written==bytes.size();
#elif defined(DUNGEON_TEST_FILES)
 if(testFileWriteFailure)return false;
 testFiles[key]=bytes;return true;
#else
 (void)key;(void)bytes;return false;
#endif
}
static uint32_t hash(const void* data,size_t size) {
 const auto* p=static_cast<const uint8_t*>(data); uint32_t h=2166136261u;
 for(size_t i=0;i<size-4;i++) h=(h^p[i])*16777619u;
 return h;
}
static void copyGear(Progress& p,const GearProgressV2& q) {
 p.seed=q.seed; p.room=q.room; p.level=q.level; p.xp=q.xp; p.gold=q.gold;
 p.kills=q.kills; p.deaths=q.deaths; p.potions=q.potions; p.nextGearId=q.nextGearId;
 for(int i=0;i<LegacyGearCapacity;i++) p.gear[i]=q.gear[i];
 for(int i=0;i<GearSlots;i++) p.equipped[i]=q.equipped[i];
}
static void copyV5(Progress& p,const ProgressV5& a) {
 p.seed=a.seed; p.room=a.room; p.level=a.level; p.xp=a.xp; p.gold=a.gold;
 p.kills=a.kills; p.deaths=a.deaths; p.potions=a.potions; p.nextGearId=a.nextGearId;
 for(int i=0;i<LegacyGearCapacity;i++) p.gear[i]=a.gear[i];
 for(int i=0;i<GearSlots;i++) p.equipped[i]=a.equipped[i];
 p.skillMask=a.skillMask; p.appearance=a.appearance; p.mapX=a.mapX; p.mapY=a.mapY;
 p.branchMask=a.branchMask; p.spineFlags=a.spineFlags;
}
template<class T> static bool readOld(Preferences& n,const char* key,T& r,uint32_t version) {
 return n.getBytes(key,&r,sizeof(r))==sizeof(r) && r.version==version && r.checksum==hash(&r,sizeof(r));
}
static void copyV9(Progress& p,const ProgressV9& a) {
 const auto &b=a.base;
 copyV5(p,b.base.base.base);
 p.bestFloor=b.base.base.bestFloor; p.bossKills=b.base.base.bossKills;
 p.pendingBossLoot=b.base.base.pendingBossLoot;
 for(int i=0;i<7;i++) p.queuedBossLoot[i]=b.base.queuedBossLoot[i];
 p.autoDiscardMask=b.autoDiscardMask; p.autoDiscardBoss=b.autoDiscardBoss; p.autoDiscarded=b.autoDiscarded;
 p.classId=a.classId; p.companion=a.companion; p.essence=a.essence;
 for(int i=0;i<24;i++) p.relics[i]=a.relics[i];
 for(int i=0;i<3;i++) p.relicSlots[i]=a.relicSlots[i];
}
static void copyV11(Progress& p,const ProgressV11& q) {
 copyV9(p,q.base.base);
 p.companionOwned=q.base.companionOwned;p.rescueValid=q.base.rescueValid;p.rescueX=q.base.rescueX;
 p.rescueY=q.base.rescueY;p.rescueDeaths=q.base.rescueDeaths;p.autoGear=q.autoGear;
}
static ProgressV11 encodeV11(const Progress& p) {
 ProgressV11 q{};
 auto &v10=q.base;auto &v9=v10.base;auto &v8=v9.base;auto &v7=v8.base;auto &v6=v7.base;auto &v5=v6.base;
 v5.seed=p.seed;v5.room=p.room;v5.level=p.level;v5.xp=p.xp;v5.gold=p.gold;v5.kills=p.kills;
 v5.deaths=p.deaths;v5.potions=p.potions;v5.nextGearId=p.nextGearId;v5.skillMask=p.skillMask;
 v5.appearance=p.appearance;v5.mapX=p.mapX;v5.mapY=p.mapY;v5.branchMask=p.branchMask;v5.spineFlags=p.spineFlags;
 std::copy(p.equipped,p.equipped+GearSlots,v5.equipped);
 unsigned slot=0;for(const auto &g:p.gear) if(g.id && slot<LegacyGearCapacity)v5.gear[slot++]=g;
 v6.bestFloor=p.bestFloor;v6.bossKills=p.bossKills;v6.pendingBossLoot=p.pendingBossLoot;
 std::copy(p.queuedBossLoot,p.queuedBossLoot+7,v7.queuedBossLoot);
 v8.autoDiscardMask=p.autoDiscardMask;v8.autoDiscardBoss=p.autoDiscardBoss;v8.autoDiscarded=p.autoDiscarded;
 v9.classId=p.classId;v9.companion=p.companion;v9.essence=p.essence;
 std::copy(p.relics,p.relics+24,v9.relics);std::copy(p.relicSlots,p.relicSlots+3,v9.relicSlots);
 v10.companionOwned=p.companionOwned;v10.rescueValid=p.rescueValid;v10.rescueX=p.rescueX;
 v10.rescueY=p.rescueY;v10.rescueDeaths=p.rescueDeaths;q.autoGear=p.autoGear;
 return q;
}
static bool decodeV12(const std::vector<uint8_t>& bytes,Loaded& r) {
 size_t len=bytes.size();
 if(len<sizeof(HeaderV12)+4 || len>maxSaveSize())return false;
  HeaderV12 h{};uint32_t checksum=0;
  memcpy(&h,bytes.data(),sizeof(h));memcpy(&checksum,bytes.data()+len-4,4);
  size_t headerSize=sizeof(h);uint32_t high=0;HeaderV15 newest{};HeaderV16 v16{};
  if(h.version==16) {
   if(len<sizeof(HeaderV16)+4)return false;
   memcpy(&v16,bytes.data(),sizeof(v16));newest=v16.base;
   high=newest.base.skillHigh;headerSize=sizeof(v16);
  } else if(h.version==15) {
   if(len<sizeof(HeaderV15)+4)return false;
   memcpy(&newest,bytes.data(),sizeof(newest));high=newest.base.skillHigh;headerSize=sizeof(newest);
  } else if(h.version==14) {
   if(len<sizeof(HeaderV14)+4)return false;
   HeaderV14 newer{};memcpy(&newer,bytes.data(),sizeof(newer));high=newer.skillHigh;headerSize=sizeof(newer);
  } else if(h.version!=12)return false;
  if(h.extraCount>inventoryCapacity(10000) || newest.modCount>inventoryCapacity(10000) ||
     len!=headerSize+size_t(h.extraCount)*sizeof(Gear)+size_t(newest.modCount)*sizeof(GearMod)+4 ||
     checksum!=hash(bytes.data(),len))return false;
  copyV11(r.progress,h.progress);r.sequence=h.sequence;
  r.progress.skillMask|=uint64_t(high)<<32;
  if(h.extraCount) {
   r.progress.gear.resize(LegacyGearCapacity+h.extraCount);
   for(uint32_t i=0;i<h.extraCount;i++)memcpy(&r.progress.gear[LegacyGearCapacity+i],bytes.data()+headerSize+i*sizeof(Gear),sizeof(Gear));
  }
  if(h.version>=15) {
   r.progress.fragments=newest.fragments;r.progress.forgeAttempts=newest.forgeAttempts;
   if(h.version==16){r.progress.sideFlags=v16.sideFlags;r.progress.portalShards=v16.portalShards;r.progress.portalAttunement=std::min(10u,v16.portalAttunement);
    std::copy(v16.companionXp,v16.companionXp+3,r.progress.companionXp);
    std::copy(v16.companionGear,v16.companionGear+3,r.progress.companionGear);
    std::copy(v16.companionMission,v16.companionMission+3,r.progress.companionMission);
    r.progress.companionMaterials=v16.companionMaterials;
    std::copy(v16.companionAccessories,v16.companionAccessories+3,r.progress.companionAccessories);
    std::copy(v16.companionAccessory,v16.companionAccessory+3,r.progress.companionAccessory);}
   size_t pos=headerSize+size_t(h.extraCount)*sizeof(Gear);
   for(uint32_t i=0;i<newest.modCount;i++) {
    GearMod mod{};memcpy(&mod,bytes.data()+pos,sizeof(mod));pos+=sizeof(mod);
    for(const auto &g:r.progress.gear) if(g.id && g.id==mod.id) {
     if(!validItemStat(g.kind,static_cast<ItemStat>(mod.enchant)))mod.enchant=0;
     if(!validItemStat(g.kind,static_cast<ItemStat>(mod.gem)))mod.gem=0;
     if(mod.enchant || mod.gem)r.progress.gearMods.push_back(mod);
     break;
    }
   }
  }
 return r.progress.level>=1 && r.progress.level<=10000;
}
static bool read(Preferences& n,const char* key,Loaded& r) {
 size_t len=n.getBytesLength(key); r={}; bool old=true;
 if(len==sizeof(FileReference)) {
  FileReference ref{};
  if(n.getBytes(key,&ref,sizeof(ref))!=sizeof(ref) || ref.version!=13 || ref.checksum!=hash(&ref,sizeof(ref)))return false;
  std::vector<uint8_t> bytes;
  return readInventoryFile(key,bytes) && decodeV12(bytes,r) && r.sequence==ref.sequence;
 } else if(len>=sizeof(HeaderV12)+sizeof(uint32_t) && len<=maxSaveSize()) {
  std::vector<uint8_t> bytes(len);
  if(n.getBytes(key,bytes.data(),len)!=len || !decodeV12(bytes,r))return false;
  old=false;
 } else if(len==sizeof(RecordV11)) {
  RecordV11 q{};if(!readOld(n,key,q,11))return false;
  copyV11(r.progress,q.progress);r.sequence=q.sequence;old=false;
 } else if(len==sizeof(RecordV10)) {
  RecordV10 q{}; if(!readOld(n,key,q,10)) return false;
  copyV9(r.progress,q.progress.base); r.sequence=q.sequence;
  r.progress.companionOwned=q.progress.companionOwned; r.progress.rescueValid=q.progress.rescueValid;
  r.progress.rescueX=q.progress.rescueX; r.progress.rescueY=q.progress.rescueY;
  r.progress.rescueDeaths=q.progress.rescueDeaths; old=false;
 } else if(len==sizeof(RecordV9)) {
  RecordV9 q{}; if(!readOld(n,key,q,9)) return false;
  copyV9(r.progress,q.progress); r.sequence=q.sequence;
  if(q.progress.companion>=1 && q.progress.companion<=3) r.progress.companionOwned=1u<<(q.progress.companion-1);
  old=false;
 } else if(len==sizeof(RecordV8)) {
  RecordV8 q{}; if(!readOld(n,key,q,8)) return false;
  copyV5(r.progress,q.progress.base.base.base); r.sequence=q.sequence;
  r.progress.bestFloor=q.progress.base.base.bestFloor; r.progress.bossKills=q.progress.base.base.bossKills;
  r.progress.pendingBossLoot=q.progress.base.base.pendingBossLoot;
  for(int i=0;i<7;i++) r.progress.queuedBossLoot[i]=q.progress.base.queuedBossLoot[i];
  r.progress.autoDiscardMask=q.progress.autoDiscardMask; r.progress.autoDiscardBoss=q.progress.autoDiscardBoss;
  r.progress.autoDiscarded=q.progress.autoDiscarded; old=false;
 } else if(len==sizeof(RecordV7)) {
  RecordV7 q{}; if(!readOld(n,key,q,7)) return false;
  copyV5(r.progress,q.progress.base.base); r.sequence=q.sequence;
  r.progress.bestFloor=q.progress.base.bestFloor; r.progress.bossKills=q.progress.base.bossKills;
  r.progress.pendingBossLoot=q.progress.base.pendingBossLoot;
  for(int i=0;i<7;i++) r.progress.queuedBossLoot[i]=q.progress.queuedBossLoot[i];
  old=false;
 } else if(len==sizeof(RecordV6)) {
  RecordV6 q{}; if(!readOld(n,key,q,6)) return false;
  copyV5(r.progress,q.progress.base); r.sequence=q.sequence;
  r.progress.bestFloor=q.progress.bestFloor; r.progress.bossKills=q.progress.bossKills;
  r.progress.pendingBossLoot=q.progress.pendingBossLoot; old=false;
 } else if(len==sizeof(RecordV5)) {
  RecordV5 q{}; if(!readOld(n,key,q,5)) return false;
  copyV5(r.progress,q.progress); r.sequence=q.sequence;
 } else if(len==sizeof(RecordV4)) {
  RecordV4 q{}; if(!readOld(n,key,q,4)) return false;
  r.sequence=q.sequence; copyGear(r.progress,q.progress.base);
  r.progress.skillMask=q.progress.skillMask; r.progress.appearance=q.progress.appearance; r.progress.mapX=r.progress.room;
 } else if(len==sizeof(RecordV3)) {
  RecordV3 q{}; if(!readOld(n,key,q,3)) return false;
  r.sequence=q.sequence; copyGear(r.progress,q.progress.base);
  r.progress.skillMask=q.progress.skillMask; r.progress.mapX=r.progress.room;
 } else if(len==sizeof(RecordV2)) {
  RecordV2 q{}; if(!readOld(n,key,q,2)) return false;
  r.sequence=q.sequence; copyGear(r.progress,q.progress); r.progress.mapX=r.progress.room;
 } else if(len==sizeof(LegacyRecord)) {
  LegacyRecord q{}; if(!readOld(n,key,q,1)) return false;
  r.sequence=q.sequence; auto &p=r.progress; auto &a=q.progress;
  p.seed=a.seed; p.room=a.room; p.level=a.level; p.xp=a.xp; p.gold=a.gold;
  p.kills=a.kills; p.deaths=a.deaths; p.potions=a.potions; p.mapX=p.room;
 } else return false;
 if(old) r.progress.bestFloor=std::max(1u,r.progress.mapX+1);
 return r.progress.level>=1 && r.progress.level<=10000;
}
static bool readFileSlot(const char* key,Loaded& result) {
 std::vector<uint8_t> bytes;
 return readInventoryFile(key,bytes) && decodeV12(bytes,result);
}
bool loadProgress(Progress& p) {
 Loaded best{},candidate{};bool found=false;
 auto consider=[&](bool valid) {
  if(valid && (!found || candidate.sequence>best.sequence)) {best=std::move(candidate);found=true;}
  candidate=Loaded{};
 };
 Preferences n;
 if(n.begin("dungeon",true)) {consider(read(n,"a",candidate));consider(read(n,"b",candidate));n.end();}
 consider(readFileSlot("a",candidate));consider(readFileSlot("b",candidate));
 sequenceKnown=true;lastSequence=found?best.sequence:0;
 if(!found)return false;
 p=std::move(best.progress);return true;
}
bool saveProgress(const Progress& p) {
 if(!sequenceKnown) {Progress ignored;loadProgress(ignored);}
 uint32_t seq=lastSequence;
 HeaderV16 v16{};HeaderV15 &newer=v16.base;HeaderV12 &h=newer.base.base;
 h.version=16;h.sequence=seq+1;h.progress=encodeV11(p);v16.sideFlags=p.sideFlags;v16.portalShards=p.portalShards;v16.portalAttunement=p.portalAttunement;
 std::copy(p.companionXp,p.companionXp+3,v16.companionXp);
 std::copy(p.companionGear,p.companionGear+3,v16.companionGear);
 std::copy(p.companionMission,p.companionMission+3,v16.companionMission);
 v16.companionMaterials=p.companionMaterials;
 std::copy(p.companionAccessories,p.companionAccessories+3,v16.companionAccessories);
 std::copy(p.companionAccessory,p.companionAccessory+3,v16.companionAccessory);
 newer.base.skillHigh=uint32_t(p.skillMask>>32);newer.fragments=p.fragments;newer.forgeAttempts=p.forgeAttempts;
 size_t count=0;for(const auto &g:p.gear)if(g.id)count++;
 h.extraCount=count>LegacyGearCapacity?count-LegacyGearCapacity:0;
 std::vector<GearMod> mods;
 for(const auto &m:p.gearMods) if(m.id && (m.enchant || m.gem)) {
  for(const auto &g:p.gear) if(g.id==m.id) {mods.push_back(m);break;}
 }
 newer.modCount=mods.size();
 size_t size=sizeof(v16)+size_t(h.extraCount)*sizeof(Gear)+mods.size()*sizeof(GearMod)+4;
 std::vector<uint8_t> bytes(size);memcpy(bytes.data(),&v16,sizeof(v16));
 size_t seen=0,offset=sizeof(v16);
 for(const auto &g:p.gear) if(g.id && seen++>=LegacyGearCapacity) {
  memcpy(bytes.data()+offset,&g,sizeof(g));offset+=sizeof(g);
 }
 for(const auto &m:mods) {memcpy(bytes.data()+offset,&m,sizeof(m));offset+=sizeof(m);}
 uint32_t checksum=hash(bytes.data(),size);memcpy(bytes.data()+size-4,&checksum,4);
 const char* key=(h.sequence%2)?"a":"b";
 // Each save is written to the inactive slot and verified before it becomes current.
 // Scanning both slots on boot avoids a dependency on free NVS entries.
 if(writeInventoryFile(key,bytes)) {
  std::vector<uint8_t> verify;
  if(!readInventoryFile(key,verify) || verify!=bytes) {storageError="file_verify_failed";return false;}
  lastSequence=h.sequence;storageError="none";return true;
 }
 // Retain compatibility with boards where the filesystem is unavailable.
 Preferences n;
 if(!n.begin("dungeon",false)) {storageError="storage_unavailable";return false;}
 size_t written=n.putBytes(key,bytes.data(),size);n.end();
 if(written!=size) {storageError="storage_full_or_unavailable";return false;}
 lastSequence=h.sequence;storageError="none";return true;
}
bool clearProgress() {
#ifdef ARDUINO
 if(!mountInventoryStore(true))return false;
 for(const char* key:{"a","b"}) {
  const char* path=inventoryPath(key);
  if(LittleFS.exists(path) && !LittleFS.remove(path))return false;
 }
#elif defined(DUNGEON_TEST_FILES)
 testFiles.clear();
#endif
 Preferences n; if(!n.begin("dungeon",false)) return false;
 bool ok=n.clear(); n.end();
 if(ok) {lastSequence=0;sequenceKnown=true;storageError="none";}
 return ok;
}
}
