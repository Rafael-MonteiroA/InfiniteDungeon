#pragma once
#include <cstdint>
#include <vector>
namespace dungeon {
constexpr int MapW=20, MapH=9, TileSize=16, TileCount=MapW*MapH;
constexpr float Tick=1.f/60, Speed=58, HeroRadius=4;
enum class Mood : uint8_t { Explore, Approach, Attack, Loot, Heal, Dead };
enum class Kind : uint8_t { Skeleton, Bat, Slime, King, Wraith, Golem, Stalker, Sentinel, Revenant, Sovereign, Mimic, Briar, Prism, Seraph, Shade };
enum class ClassId : uint32_t { None, Warrior, Assassin, Mage };
enum class Biome : uint8_t { Crypt, Cavern, Castle, Inferno, Frozen, CursedForest, CrystalAbyss, CelestialRuins, ShadowRealm };
enum class Profile : uint8_t { Aggressive, Defensive, Treasure, Explorer };
enum class Tile : uint8_t { Floor, Wall, Pillar, Hazard };
enum class RoomType : uint8_t { Normal, Treasure, Elite, Trap, Rest, Boss, Secret, Portal, PortalBoss, Shrine, Merchant, Challenge };
enum class SideFeature : uint8_t { Normal, Secret, Portal };
enum Door : uint8_t { West=1, East=2, North=4, South=8 };
enum class BossStyle : uint8_t { None, Shield, Regenerate, Summon, Frenzy };
enum class Facing : uint8_t { Down, Up, Left, Right };
struct Enemy {
 float x=0,y=0,hp=0,maxHp=0,cooldown=0,phase=0; Kind kind=Kind::Skeleton; bool alive=false;
 float windup=0,hitFlash=0,lastDamage=0,routeTime=0,wayX=0,wayY=0;
 float damageScale=1,frozen=0; uint32_t attacks=0; bool elite=false;
 BossStyle bossStyle=BossStyle::None; float bossClock=0,shieldTime=0;
 bool bossPhase=false,summoned=false;
};
struct Hero {
 float x=24,y=72,hp=100,maxHp=100,cooldown=0,hurt=0,attackFlash=0,shield=0,aura=0;
 uint32_t swings=0; Facing facing=Facing::Right; bool moving=false;
};
enum class GearKind : uint32_t { Weapon, Helmet, Armor, Boots, Accessory };
struct Gear { uint32_t id=0, kind=0, rarity=0, power=0; };
enum class ItemStat : uint32_t { None, Attack, Critical, Leech, Defense, Health, Recovery, Speed, Evasion, Fortune, Count };
// Only forged pieces need extra save data. Natural affixes are derived from the item ID.
struct GearMod { uint32_t id=0, enchant=0, gem=0; };
constexpr int GearCapacity=20, GearSlots=5;
// Capacity grows at levels 15, 30, 45, ... . Storage is allocated as needed.
inline uint32_t inventoryCapacity(uint32_t level) {
 return GearCapacity*(1+(level>10000?10000:level)/15);
}
struct Progress {
 uint32_t seed=12345,room=0,level=1,xp=0,gold=0,kills=0,deaths=0,potions=2;
 std::vector<Gear> gear=std::vector<Gear>(GearCapacity);
 uint32_t equipped[GearSlots]{}, nextGearId=1, appearance=0;
 uint64_t skillMask=0;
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
 uint32_t fragments=0,forgeAttempts=0;
 std::vector<GearMod> gearMods;
 uint32_t sideFlags=0, portalShards=0, portalAttunement=0;
 uint32_t companionXp[3]{},companionGear[3]{},companionMission[3]{},companionMaterials=0;
 uint32_t companionAccessories[3]{},companionAccessory[3]{};
};
struct Room {
 Tile tiles[TileCount]{}; Enemy enemies[3]{}; int enemyCount=0;
 float chestX=264,chestY=72; bool hasChest=true,chestOpen=false;
 Biome biome=Biome::Crypt; RoomType type=RoomType::Normal; uint8_t doors=0;
 uint8_t hiddenDoors=0; bool eventResolved=false;
 uint32_t foundCompanion=0; float companionX=232,companionY=72;
};
inline int tileX(float x) { return int(x)/TileSize; }
inline int tileY(float y) { return int(y)/TileSize; }
inline float center(int cell) { return cell*TileSize+TileSize/2.f; }
}
