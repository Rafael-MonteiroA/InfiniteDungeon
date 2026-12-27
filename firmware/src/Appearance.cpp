#include "Appearance.h"
namespace dungeon {
const char* appearanceName(unsigned i) {
 static const char* names[]={"Crimson","Amber","Glacier","Violet"};
 return i<AppearanceCount?names[i]:"Unknown";
}
const char* appearanceRequirement(unsigned i) {
 static const char* requirements[]={"Default","Level 5","Room 64","50 victories"};
 return i<AppearanceCount?requirements[i]:"Unknown";
}
bool appearanceUnlocked(const Progress& p,unsigned i) {
 switch(i) {case 0:return true; case 1:return p.level>=5; case 2:return p.room>=64; case 3:return p.kills>=50; default:return false;}
}
bool selectAppearance(Progress& p,unsigned i) {
 if(!appearanceUnlocked(p,i)) return false;
 p.appearance=i; return true;
}
}