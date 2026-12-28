#include "Skills.h"
namespace dungeon {
static const SkillDefinition definitions[]={
 {"Golpe crítico","20% de chance de causar dano dobrado.",2,-1,0},
 {"Ataque poderoso","Cada terceiro ataque causa 50% de dano extra.",4,0,0},
 {"Pele de ferro","Reduz o dano recebido em 2.",2,-1,1},
 {"Regeneração","Recupera 1 de vida a cada 3 segundos.",4,2,1},
 {"Passos leves","Aumenta a velocidade em 3.",3,-1,2},
 {"Investida","Aumenta a velocidade em 6.",5,4,2},
 {"Faro de tesouro","Recebe 5 de ouro extra em baús.",2,-1,3},
 {"Sorte","25% de chance de uma poção extra em baús.",4,6,3},
 {"Precisão","Aumenta a chance de crítico para 30%.",5,0,0},
 {"Execução","Causa 20% de dano extra contra inimigos com pouca vida.",6,1,0},
 {"Fúria","Causa 15% de dano extra com menos de 40% de vida.",8,8,0},
 {"Golpe duplo","Cada quinto ataque causa 50% de dano extra.",10,9,0},
 {"Fortitude","Aumenta a vida máxima em 10.",5,2,1},
 {"Guarda vital","Reduz o dano recebido em 15% abaixo de 35% de vida.",6,3,1},
 {"Segundo fôlego","Recupera 20 de vida uma vez por sala abaixo de 20%.",8,12,1},
 {"Bastião","Reduz o dano recebido em mais 1.",10,14,1},
 {"Corrida","Aumenta a velocidade em mais 4.",6,4,2},
 {"Trilha segura","Reduz o dano de armadilhas pela metade.",8,16,2},
 {"Passo veloz","Aumenta a velocidade em 5 abaixo de 40% de vida.",9,5,2},
 {"Combatente ágil","Reduz o intervalo entre ataques para 0,48 s.",11,18,2},
 {"Saqueador","Recebe 4 de ouro extra por inimigo derrotado.",5,6,3},
 {"Alquimista","Poções recuperam 15 de vida adicional.",6,7,3},
 {"Prospector","Baús concedem 25% de ouro adicional.",8,20,3},
 {"Fortuna","Melhora a chance de equipamentos raros e épicos.",10,22,3},
 {"Matador de reis","Causa 25% de dano extra contra chefes.",13,11,0},
 {"Ritmo de batalha","Cada quarto ataque causa 25% de dano extra.",14,10,0},
 {"Guarda real","Reduz em 20% o dano recebido de chefes.",13,15,1},
 {"Vigor ancestral","A regeneração recupera mais 2 de vida a cada ciclo.",14,13,1},
 {"Marcha de guerra","Aumenta a velocidade em 5 enquanto houver inimigos.",13,19,2},
 {"Mestre das armadilhas","Anula o dano das armadilhas.",14,17,2},
 {"Mercador de guerra","Baús concedem mais 50% do ouro base.",13,23,3},
 {"Ervas antigas","Poções recuperam mais 20 de vida.",14,21,3},
 {"Aço temperado","Aumenta todo o dano em 8%.",16,24,0},
 {"Quebrador de reis","Causa 10% de dano extra contra chefes.",20,32,0},
 {"Mestre crítico","Críticos causam mais 0,25 vezes o dano base.",18,8,0},
 {"Última resistência","Causa 10% de dano extra abaixo de 40% de vida.",22,10,0},
 {"Coração de ferro","Aumenta a vida máxima em 20.",16,26,1},
 {"Aço ancestral","Reduz o dano recebido em mais 2.",20,36,1},
 {"Restauração","A regeneração recupera mais 1 de vida.",18,27,1},
 {"Elixires aprimorados","Poções recuperam mais 10 de vida.",20,31,1},
 {"Trilha dos ventos","Aumenta a velocidade em 5.",16,28,2},
 {"Arrancada","Aumenta a velocidade em 4 durante o combate.",20,40,2},
 {"Fuga veloz","Aumenta a velocidade em 4 abaixo de 40% de vida.",22,18,2},
 {"Passagem do vento","Aumenta a velocidade de movimento em 10%.",26,41,2},
 {"Caçador de segredos","Chefes têm mais 0,5 ponto percentual de chance de item secreto.",18,30,3},
 {"Caçador cósmico","Chefes têm mais 0,1 ponto percentual de chance de item cósmico.",24,44,3},
 {"Segredos profundos","Adiciona mais 0,5 ponto percentual à chance de item secreto.",28,44,3},
 {"Ressonância cósmica","Adiciona mais 0,2 ponto percentual à chance de item cósmico.",35,45,3}
};
static_assert(sizeof(definitions)/sizeof(definitions[0])==static_cast<unsigned>(Skill::Count),"skill count");
static_assert(static_cast<unsigned>(Skill::Count)<=64,"skill mask capacity");
const SkillDefinition& skillDefinition(unsigned i) { return definitions[i<static_cast<unsigned>(Skill::Count)?i:0]; }
bool hasSkill(const Progress& p,Skill s) {
 unsigned i=static_cast<unsigned>(s);return i<64 && (p.skillMask & (uint64_t(1)<<i))!=0;
}
unsigned availablePoints(const Progress& p) {
 unsigned used=0; for(unsigned i=0;i<static_cast<unsigned>(Skill::Count);i++) if(p.skillMask&(uint64_t(1)<<i)) used++;
 return p.level>used+1?p.level-used-1:0;
}
bool unlockSkill(Progress& p,unsigned i) {
 if(i>=static_cast<unsigned>(Skill::Count) || (p.skillMask&(uint64_t(1)<<i)) || !availablePoints(p)) return false;
 const auto &d=definitions[i];
 if(p.level<d.level || (d.prerequisite>=0 && !(p.skillMask&(uint64_t(1)<<d.prerequisite)))) return false;
 p.skillMask|=uint64_t(1)<<i; return true;
}
bool autoSpendSkills(Progress& p) {
 // Early survivability, then treasure talents and the remaining combat paths.
 static const unsigned priority[]={0,1,2,3,6,7,20,22,23,30,44,45,46,47,12,13,14,15,26,27,36,37,38,
  8,9,10,11,24,25,32,33,34,35,4,5,16,17,18,19,28,29,40,41,42,43,21,31,39};
 bool changed=false,progress=true;
 while(availablePoints(p) && progress) {
  progress=false;
  for(unsigned i:priority) if(unlockSkill(p,i)){changed=true;progress=true;break;}
 }
 return changed;
}
const char* biomeName(Biome b) {
 static const char* names[]={"Forgotten Crypt","Dark Cavern","Ancient Castle","Infernal Depths","Frozen Dungeon","Floresta Amaldicoada","Abismo Cristalino","Ruinas Celestiais","Reino Sombrio"};
 auto i=static_cast<unsigned>(b); return i<9?names[i]:"Unknown";
}
}
