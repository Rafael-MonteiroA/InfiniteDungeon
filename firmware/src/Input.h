#pragma once
namespace dungeon { class Input { bool last=false,stable=false; unsigned long changed=0; public: void begin(); void poll(bool& paused,bool& info); }; }