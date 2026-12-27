#pragma once
namespace dungeon {
class Input {
 bool raw[2]{},stable[2]{};
 unsigned long changed[2]{};
public:
 void begin();
 void syncButtons();
 void poll(bool& paused,bool& info);
};
}
