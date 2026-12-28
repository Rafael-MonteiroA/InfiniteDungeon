#pragma once
#include "Game.h"
#include "WifiMining.h"
#include "Dashboard.h"
class TFT_eSPI;
class TFT_eSprite;
namespace dungeon {
class Renderer {
 TFT_eSPI* lcd; TFT_eSprite* frame;
public:
 Renderer(); bool begin(); void draw(const Game&,float time,bool info,const char* wifiMessage="",const DashboardAccess* access=nullptr);
 void drawStartupMenu();
 void drawWifiSetup(const WifiDisplay&);
};
}
