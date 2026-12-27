#pragma once
#include <cstdint>
namespace dungeon {
constexpr int MapW=20, MapH=9, TileSize=16, TileCount=MapW*MapH;
constexpr float Tick=1.f/60, Speed=58, HeroRadius=4;
enum class Mood : uint8_t { Explore, Approach, Attack, Loot, Heal, Dead };
enum class Kind : uint8_t { Skeleton, Bat, Slime, King, Wraith, Golem, Stalker, Sentinel, Revenant, Sovereign };
enum class ClassId : uint32_t { None, Warrior, Assassin, Mage };
enum class Biome : uint8_t { Crypt, Cavern, Castle, Inferno, Frozen };
enum class Profile : uint8_t { Aggressive, Defensive, Treasure, Explorer };
enum class Tile : uint8_t { Floor, Wall, Pillar, Hazard };
enum class RoomType : uint8_t { Normal, Treasure, Elite, Trap, Rest, Boss };
enum Door : uint8_t { West=1, East=2, North=4, South=8 };
enum class Facing : uint8_t { Down, Up, Left, Right };
struct Enemy {
 float x=0,y=0,hp=0,maxHp=0,cooldown=0,phase=0; Kind kind=Kind::Skeleton; bool alive=false;
 float windup=0,hitFlash=0,lastDamage=0,routeTime=0,wayX=0,wayY=0;
 float damageScale=1,frozen=0; uint32_t attacks=0; bool elite=false;
};
struct Hero {
 float x=24,y=72,hp=100,maxHp=100,cooldown=0,hurt=0,attackFlash=0;
 uint32_t swings=0; Facing facing=Facing::Right; bool moving=false;
};
enum class GearKind : uint32_t { Weapon, Helmet, Armor, Boots, Accessory };
struct Gear { uint32_t id=0, kind=0, rarity=0, power=0; };
constexpr int GearCapacity=12, GearSlots=5;
struct Progress {
 uint32_t seed=12345,room=0,level=1,xp=0,gold=0,kills=0,deaths=0,potions=2;
 Gear gear[GearCapacity]{}; uint32_t equipped[GearSlots]{}, nextGearId=1, skillMask=0, appearance=0;
 uint32_t mapX=0; int32_t mapY=0; uint32_t branchMask=0,spineFlags=0;
 uint32_t bestFloor=1,bossKills=0; Gear pendingBossLoot{};
 Gear queuedBossLoot[7]{};
 uint32_t autoDiscardMask=0,autoDiscardBoss=0,autoDiscarded=0;
 uint32_t classId=1, companion=0, essence=0;
 // Three relic families, eight rarities each. Counts allow duplicate drops.
 uint32_t relics[24]{}, relicSlots[3]{};
 uint32_t companionOwned=0, rescueValid=0, rescueX=0;
 int32_t rescueY=0; uint32_t rescueDeaths=0;
 uint32_t autoGear=0;
};
struct Room {
 Tile tiles[TileCount]{}; Enemy enemies[3]{}; int enemyCount=0;
 float chestX=264,chestY=72; bool hasChest=true,chestOpen=false;
 Biome biome=Biome::Crypt; RoomType type=RoomType::Normal; uint8_t doors=0;
 uint32_t foundCompanion=0; float companionX=232,companionY=72;
};
inline int tileX(float x) { return int(x)/TileSize; }
inline int tileY(float y) { return int(y)/TileSize; }
inline float center(int cell) { return cell*TileSize+TileSize/2.f; }
}
