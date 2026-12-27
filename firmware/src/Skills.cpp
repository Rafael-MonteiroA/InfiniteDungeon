#include "Skills.h"
namespace dungeon {
static const SkillDefinition definitions[]={
 {"Critical Strike","20% chance to deal double damage",2,-1},
 {"Power Attack","Every third attack deals 50% extra damage",4,0},
 {"Iron Skin","Reduce incoming damage by 2",2,-1},
 {"Regeneration","Recover 1 HP every 3 seconds",4,2},
 {"Fleet Foot","Increase walking speed by 3",3,-1},
 {"Dash","Increase walking speed by 6",5,4},
 {"Treasure Sense","Gain 5 extra gold from chests",2,-1},
 {"Lucky Drop","25% chance for an extra potion in chests",4,6}
};
const SkillDefinition& skillDefinition(unsigned i) { return definitions[i<8?i:0]; }
bool hasSkill(const Progress& p,Skill s) { return (p.skillMask & (1u<<static_cast<unsigned>(s)))!=0; }
unsigned availablePoints(const Progress& p) {
 unsigned used=0; for(unsigned i=0;i<8;i++) if(p.skillMask&(1u<<i)) used++;
 return p.level>used+1?p.level-used-1:0;
}
bool unlockSkill(Progress& p,unsigned i) {
 if(i>=8 || (p.skillMask&(1u<<i)) || !availablePoints(p)) return false;
 auto &d=definitions[i];
 if(p.level<d.level || (d.prerequisite>=0 && !(p.skillMask&(1u<<d.prerequisite)))) return false;
 p.skillMask|=1u<<i; return true;
}
const char* biomeName(Biome b) {
 static const char* names[]={"Forgotten Crypt","Dark Cavern","Ancient Castle","Infernal Depths","Frozen Dungeon"};
 auto i=static_cast<unsigned>(b); return i<5?names[i]:"Unknown";
}
}
