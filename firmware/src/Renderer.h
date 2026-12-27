#pragma once
#include "Game.h"
class TFT_eSPI;
class TFT_eSprite;
namespace dungeon {
class Renderer {
 TFT_eSPI* lcd; TFT_eSprite* frame;
public:
 Renderer(); bool begin(); void draw(const Game&,float time,bool info);
 void drawStartupMenu(bool wifiUnavailable);
};
}
