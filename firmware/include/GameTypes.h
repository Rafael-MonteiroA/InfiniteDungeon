#pragma once
#include <cstdint>
namespace dungeon {
constexpr float Floor=126, RoomWidth=560, Tick=1.f/60, Speed=67, Gravity=680, JumpSpeed=300, HeroWidth=12;
enum class Mood : uint8_t { Explore, Approach, Attack, Jump, Loot, Heal, Dead };
enum class Kind : uint8_t { Skeleton, Bat, Slime, King };
enum class Biome : uint8_t { Crypt, Cavern, Castle, Inferno, Frozen };
enum class Profile : uint8_t { Aggressive, Defensive, Treasure, Explorer };
struct Block { float x,width,top; };
struct Enemy { float x,home,hp,maxHp,cooldown,phase; Kind kind; bool alive; float windup=0,hitFlash=0,lastDamage=0; };
struct Hero { float x=18,y=Floor,vy=0,hp=100,maxHp=100; bool grounded=true; float cooldown=0,hurt=0; uint32_t swings=0; uint8_t jumps=0; float attackFlash=0; };
enum class GearKind : uint32_t { Weapon, Helmet, Armor, Boots, Accessory };
struct Gear { uint32_t id=0, kind=0, rarity=0, power=0; };
constexpr int GearCapacity=12, GearSlots=5;
struct Progress {
 uint32_t seed=12345,room=0,level=1,xp=0,gold=0,kills=0,deaths=0,potions=2;
 Gear gear[GearCapacity]{}; uint32_t equipped[GearSlots]{}, nextGearId=1, skillMask=0, appearance=0;
};
struct Room { Block blocks[5]{}; int blockCount=0; Enemy enemies[3]{}; int enemyCount=0; float chestX=468; bool chestOpen=false; Biome biome=Biome::Crypt; };
}
