#include "SaveManager.h"
#include <Preferences.h>
#include <cstring>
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
static bool read(Preferences& n,const char* key,Record& r) {
 size_t len=n.getBytesLength(key);
 if(len==sizeof(Record)) {
  if(n.getBytes(key,&r,sizeof(r))!=sizeof(r) || r.version!=5 || r.checksum!=hash(&r,sizeof(r))) return false;
 } else if(len==sizeof(RecordV4)) {
  RecordV4 old{};
  if(n.getBytes(key,&old,sizeof(old))!=sizeof(old) || old.version!=4 || old.checksum!=hash(&old,sizeof(old))) return false;
  r={}; r.version=5; r.sequence=old.sequence; copyGear(r.progress,old.progress.base);
  r.progress.skillMask=old.progress.skillMask; r.progress.appearance=old.progress.appearance;
 } else if(len==sizeof(RecordV3)) {
  RecordV3 old{};
  if(n.getBytes(key,&old,sizeof(old))!=sizeof(old) || old.version!=3 || old.checksum!=hash(&old,sizeof(old))) return false;
  r={}; r.version=5; r.sequence=old.sequence;
  copyGear(r.progress,old.progress.base); r.progress.skillMask=old.progress.skillMask;
 } else if(len==sizeof(RecordV2)) {
  RecordV2 old{};
  if(n.getBytes(key,&old,sizeof(old))!=sizeof(old) || old.version!=2 || old.checksum!=hash(&old,sizeof(old))) return false;
  r={}; r.version=5; r.sequence=old.sequence; copyGear(r.progress,old.progress);
 } else if(len==sizeof(LegacyRecord)) {
  LegacyRecord old{};
  if(n.getBytes(key,&old,sizeof(old))!=sizeof(old) || old.version!=1 || old.checksum!=hash(&old,sizeof(old))) return false;
  r={}; r.version=5; r.sequence=old.sequence;
  auto &p=r.progress; auto &q=old.progress;
  p.seed=q.seed; p.room=q.room; p.level=q.level; p.xp=q.xp; p.gold=q.gold;
  p.kills=q.kills; p.deaths=q.deaths; p.potions=q.potions;
 } else return false;
 if(len!=sizeof(Record)) r.progress.mapX=r.progress.room;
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
 Record r{}; r.version=5; r.sequence=seq+1; r.progress=p; r.checksum=hash(&r,sizeof(r));
 size_t written=n.putBytes((r.sequence%2)?"a":"b",&r,sizeof(r)); n.end(); return written==sizeof(r);
}
}
