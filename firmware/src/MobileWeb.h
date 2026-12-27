#pragma once
#include <Arduino.h>
namespace dungeon {
class Game;
class Communication;
void beginMobileWeb();
void pollMobileWeb(Game&,Communication&);
const char* mobileNetworkName();
const char* mobileNetworkPassword();
bool mobileWebReady();
}
