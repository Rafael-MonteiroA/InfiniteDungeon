#include "SaveManager.h"
#include <Preferences.h>
#include <cstring>
namespace dungeon {
struct Record { uint32_t version, sequence; Progress progress; uint32_t checksum; };
static uint32_t hash(const Record& r) {
 const auto* p=reinterpret_cast<const uint8_t*>(&r);
 uint32_t h=2166136261u;
 for(size_t i=0;i<sizeof(Record)-sizeof(uint32_t);i++) h=(h^p[i])*16777619u;
 return h;
}
static bool read(Preferences& n,const char* key,Record& r) {
 return n.getBytesLength(key)==sizeof(r) && n.getBytes(key,&r,sizeof(r))==sizeof(r)
  && r.version==1 && r.checksum==hash(r) && r.progress.level>=1 && r.progress.level<=10000;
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
 Record r{}; r.version=1; r.sequence=seq+1; r.progress=p; r.checksum=hash(r);
 size_t written=n.putBytes((r.sequence%2)?"a":"b",&r,sizeof(r)); n.end(); return written==sizeof(r);
}
}