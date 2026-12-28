#include "SaveManager.h"
#include <Preferences.h>
#include <cassert>
#include <cstdio>
using namespace dungeon;
struct Old1 { uint32_t seed,room,level,xp,gold,kills,deaths,potions; };
struct Old2 { Old1 base; Gear gear[12]; uint32_t equipped[GearSlots],nextGearId; };
struct Old3 { Old2 base; uint32_t skillMask; };
struct Old4 { Old2 base; uint32_t skillMask,appearance; };
struct Old5 { Old2 base; uint32_t skillMask,appearance,mapX; int32_t mapY; uint32_t branchMask,spineFlags; };
struct Old6 { Old5 base; uint32_t bestFloor,bossKills; Gear pendingBossLoot; };
struct Old7 { Old6 base; Gear queuedBossLoot[7]; };
struct Old8 { Old7 base; uint32_t autoDiscardMask,autoDiscardBoss,autoDiscarded; };
struct Old9 { Old8 base; uint32_t classId,companion,essence,relics[24],relicSlots[3]; };
struct Old10 { Old9 base; uint32_t companionOwned,rescueValid,rescueX; int32_t rescueY; uint32_t rescueDeaths; };
struct Old11 { Old10 base; uint32_t autoGear; };
template<class T> struct Record { uint32_t version,sequence; T progress; uint32_t checksum; };
template<class T> static void put(uint32_t version,const T& p) {
 Preferences::store.clear(); Record<T> r{};r.version=version;r.sequence=1;r.progress=p;
 auto bytes=reinterpret_cast<const uint8_t*>(&r);uint32_t hash=2166136261u;
 for(size_t i=0;i<sizeof(r)-4;i++) hash=(hash^bytes[i])*16777619u;
 r.checksum=hash;Preferences n;n.putBytes("a",&r,sizeof(r));
}
int main() {
 Old1 one{42,159,12,20,80,90,1,2}; Progress p;
 put(1,one); assert(loadProgress(p)); assert(p.mapX==159 && p.level==12 && p.nextGearId==1);
 Old2 two{};two.base=one;two.nextGearId=8;two.gear[0]={7,0,2,3};two.equipped[0]=7;
 put(2,two);assert(loadProgress(p));assert(p.mapX==159 && p.gear[0].id==7 && p.equipped[0]==7);
 Old3 three{two,5};put(3,three);assert(loadProgress(p));assert(p.skillMask==5 && p.mapX==159);
 Old4 four{two,5,2};put(4,four);assert(loadProgress(p));assert(p.appearance==2 && p.skillMask==5 && p.mapX==159);
 Old5 five{two,5,2,22,-1,4,3}; put(5,five); assert(loadProgress(p));
 assert(p.mapX==22 && p.mapY==-1 && p.bestFloor==23 && p.skillMask==5);
 Old6 six{five,44,3,{99,1,6,7}}; put(6,six); assert(loadProgress(p));
 assert(p.bestFloor==44 && p.bossKills==3 && p.pendingBossLoot.id==99);
 Old7 seven{six,{}}; seven.queuedBossLoot[0]={100,2,7,8}; put(7,seven); assert(loadProgress(p));
 assert(p.bestFloor==44 && p.pendingBossLoot.id==99 && p.queuedBossLoot[0].id==100 && p.autoDiscardMask==0);
 Old8 eight{seven,129,1,37}; put(8,eight); assert(loadProgress(p));
 assert(p.classId==1 && p.autoDiscardMask==129 && p.autoDiscarded==37 && p.queuedBossLoot[0].id==100);
 Old9 nine{eight,2,3,7,{}, {0,0,0}}; nine.relics[15]=2;
 put(9,nine); assert(loadProgress(p));
 assert(p.classId==2 && p.companion==3 && p.companionOwned==4 && p.essence==7 && p.relics[15]==2);
 Old10 ten{nine,7,1,45,-1,3};put(10,ten);assert(loadProgress(p));
 assert(p.companionOwned==7 && p.rescueX==45 && p.rescueY==-1 && !p.autoGear);
 Old11 eleven{ten,1};put(11,eleven);assert(loadProgress(p));
 assert(p.autoGear && p.gear[0].id==7 && p.relics[15]==2 && p.companionOwned==7);
 p.mapX=160;p.mapY=-1;p.branchMask=4;p.spineFlags=3;p.skillMask=0x80000005u;assert(saveProgress(p));Progress q;assert(loadProgress(q));
 assert(q.mapX==160 && q.mapY==-1 && q.branchMask==4 && q.spineFlags==3 && q.gear[0].id==7 && q.appearance==2 && q.skillMask==0x80000005u);
 q.bestFloor=200; q.bossKills=12; q.pendingBossLoot={42,1,7,8}; assert(saveProgress(q)); Progress latest;
 q.autoDiscardMask=129; q.autoDiscardBoss=1; q.autoDiscarded=37; assert(saveProgress(q));
 assert(loadProgress(latest) && latest.bestFloor==200 && latest.bossKills==12 && latest.pendingBossLoot.rarity==7);
 assert(latest.autoDiscardMask==129 && latest.autoDiscardBoss==1 && latest.autoDiscarded==37);
 latest.level=60;latest.skillMask=(uint64_t(1)<<47)|0x80000005u;latest.gear.resize(60);
 for(unsigned i=0;i<60;i++) latest.gear[i]={i+1,i%GearSlots,i%8,i%10+1};
 latest.fragments=42;latest.forgeAttempts=17;latest.sideFlags=3;latest.portalShards=7;latest.companionXp[0]=160;
 latest.companionGear[1]=2;latest.companionMission[2]=4;latest.companionMaterials=19;
 latest.companionAccessories[0]=3;latest.companionAccessory[0]=2;latest.gearMods.push_back({1,2,3});
 latest.equipped[0]=1;assert(saveProgress(latest));Progress expanded;assert(loadProgress(expanded));
 unsigned count=0;for(const auto &g:expanded.gear)if(g.id)count++;
 assert(count==60 && expanded.level==60 && expanded.skillMask==latest.skillMask && expanded.equipped[0]==1 && expanded.gear[59].id==60);
 assert(expanded.fragments==42 && expanded.forgeAttempts==17 && expanded.gearMods.size()==1);
 assert(expanded.sideFlags==3 && expanded.portalShards==7);
 assert(expanded.companionXp[0]==160 && expanded.companionGear[1]==2 && expanded.companionMission[2]==4);
 assert(expanded.companionMaterials==19 && expanded.companionAccessories[0]==3 && expanded.companionAccessory[0]==2);
 assert(expanded.gearMods[0].id==1 && expanded.gearMods[0].enchant==2 && expanded.gearMods[0].gem==3);
 assert(clearProgress() && !loadProgress(latest));
 std::puts("Save migration v1-v10, v11 roundtrip and reset passed.");
}
