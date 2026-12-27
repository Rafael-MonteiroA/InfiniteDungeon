#pragma once
#include <cstdint>
namespace dungeon {
constexpr float Floor=126, RoomWidth=560, Tick=1.f/60, Speed=67, Gravity=680, JumpSpeed=300, HeroWidth=12;
enum class Mood : uint8_t { Explore, Approach, Attack, Jump, Loot, Heal, Dead };
enum class Kind : uint8_t { Skeleton, Bat, Slime, King };
enum class Profile : uint8_t { Aggressive, Defensive, Treasure, Explorer };
struct Block { float x,width,top; };
struct Enemy { float x,home,hp,maxHp,cooldown,phase; Kind kind; bool alive; };
struct Hero { float x=18,y=Floor,vy=0,hp=100,maxHp=100; bool grounded=true; float cooldown=0,hurt=0; };
struct Progress { uint32_t seed=12345,room=0,level=1,xp=0,gold=0,kills=0,deaths=0,potions=2; };
struct Room { Block blocks[5]{}; int blockCount=0; Enemy enemies[3]{}; int enemyCount=0; float chestX=468; bool chestOpen=false; };
}