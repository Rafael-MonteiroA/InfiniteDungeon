#include "SaveManager.h"
#include <Preferences.h>
#include <cstring>
#include <algorithm>
namespace dungeon {
struct LegacyProgress { uint32_t seed,room,level,xp,gold,kills,deaths,potions; };
struct LegacyRecord { uint32_t version,sequence; LegacyProgress progress; uint32_t checksum; };
struct GearProgressV2 {
 uint32_t seed,room,level,xp,gold,kills,deaths,potions;
 Gear gear[GearCapacity]; uint32_t equipped[GearSlots], nextGearId;
};
struct RecordV2 { uint32_t version,sequence; GearProgressV2 progress; uint32_t checksum; };
struct ProgressV3 { GearProgressV2 base; uint32_t skillMask; };
struct RecordV3 { uint32_t version,sequence; ProgressV3 progress; uint32_t checksum; };
struct ProgressV4 { GearProgressV2 base; uint32_t skillMask,appearance; };
struct RecordV4 { uint32_t version,sequence; ProgressV4 progress; uint32_t checksum; };
struct ProgressV5 {
 uint32_t seed,room,level,xp,gold,kills,deaths,potions;
 Gear gear[GearCapacity]; uint32_t equipped[GearSlots],nextGearId,skillMask,appearance;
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
struct Record { uint32_t version,sequence; Progress progress; uint32_t checksum; };
static uint32_t hash(const void* data,size_t size) {
 const auto* p=static_cast<const uint8_t*>(data); uint32_t h=2166136261u;
 for(size_t i=0;i<size-4;i++) h=(h^p[i])*16777619u;
 return h;
}
static void copyGear(Progress& p,const GearProgressV2& q) {
 p.seed=q.seed; p.room=q.room; p.level=q.level; p.xp=q.xp; p.gold=q.gold;
 p.kills=q.kills; p.deaths=q.deaths; p.potions=q.potions; p.nextGearId=q.nextGearId;
 for(int i=0;i<GearCapacity;i++) p.gear[i]=q.gear[i];
 for(int i=0;i<GearSlots;i++) p.equipped[i]=q.equipped[i];
}
static void copyV5(Progress& p,const ProgressV5& a) {
 p.seed=a.seed; p.room=a.room; p.level=a.level; p.xp=a.xp; p.gold=a.gold;
 p.kills=a.kills; p.deaths=a.deaths; p.potions=a.potions; p.nextGearId=a.nextGearId;
 for(int i=0;i<GearCapacity;i++) p.gear[i]=a.gear[i];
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
static bool read(Preferences& n,const char* key,Record& r) {
 size_t len=n.getBytesLength(key); r={}; r.version=11; bool old=true;
 if(len==sizeof(Record)) {
  if(n.getBytes(key,&r,sizeof(r))!=sizeof(r) || r.version!=11 || r.checksum!=hash(&r,sizeof(r))) return false;
  old=false;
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
bool loadProgress(Progress& p) {
 Preferences n; if(!n.begin("dungeon",true)) return false;
 Record a{},b{}; bool va=read(n,"a",a),vb=read(n,"b",b); n.end();
 if(!va&&!vb) return false;
 p=(!vb||(va&&a.sequence>=b.sequence))?a.progress:b.progress; return true;
}
bool saveProgress(const Progress& p) {
 Preferences n; if(!n.begin("dungeon",false)) return false;
 Record a{},b{}; bool va=read(n,"a",a),vb=read(n,"b",b);
 uint32_t seq=va?a.sequence:0; if(vb&&b.sequence>seq) seq=b.sequence;
 Record r{}; r.version=11; r.sequence=seq+1; r.progress=p; r.checksum=hash(&r,sizeof(r));
 size_t written=n.putBytes((r.sequence%2)?"a":"b",&r,sizeof(r)); n.end(); return written==sizeof(r);
}
bool clearProgress() {
 Preferences n; if(!n.begin("dungeon",false)) return false;
 bool ok=n.clear(); n.end(); return ok;
}
}
