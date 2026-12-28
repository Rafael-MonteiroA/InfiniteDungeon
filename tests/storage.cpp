#define DUNGEON_TEST_FILES
#include "../firmware/src/SaveManager.cpp"
#include <cassert>
#include <cstdio>
using namespace dungeon;
int main() {
 Preferences::store.clear();testFiles.clear();
 Preferences::failWrites=true;
 Progress p;p.level=72;p.mapX=123;p.gold=700;p.gear[0]={17,0,3,8};
 assert(saveProgress(p));assert(testFiles.count("a")==1);
 p.mapX=124;p.gold=750;assert(saveProgress(p));assert(testFiles.count("b")==1);
 Progress q;assert(loadProgress(q) && q.mapX==124 && q.gold==750 && q.gear[0].id==17);
 // A damaged newest slot must fall back to the previous complete checkpoint.
 testFiles["b"].resize(10);
 assert(loadProgress(q) && q.mapX==123 && q.gold==700);
 testFileWriteFailure=true;
 assert(!saveProgress(q));assert(std::strcmp(saveErrorName(),"storage_full_or_unavailable")==0);
 assert(loadProgress(q) && q.mapX==123);
 testFileWriteFailure=false;assert(saveProgress(q));
 assert(loadProgress(q) && q.mapX==123);
 Preferences::failWrites=false;assert(clearProgress());assert(testFiles.empty());assert(!loadProgress(q));
 // Legacy NVS checkpoint remains readable and migrates without writing NVS.
 HeaderV16 h{};h.base.base.base.version=16;h.base.base.base.sequence=12;
 h.base.base.base.progress.base.base.base.base.base.base.level=5;
 std::vector<uint8_t> bytes(sizeof(h)+4);std::memcpy(bytes.data(),&h,sizeof(h));
 uint32_t c=hash(bytes.data(),bytes.size());std::memcpy(bytes.data()+bytes.size()-4,&c,4);
 Preferences n;n.putBytes("b",bytes.data(),bytes.size());
 assert(loadProgress(q) && q.level==5);
 Preferences::failWrites=true;q.gold=9;assert(saveProgress(q));
 assert(loadProgress(q) && q.gold==9 && q.level==5);
 std::puts("storage tests passed");
}
