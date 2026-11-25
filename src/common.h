// Shared by the game menu (main.cpp) and every game.
#pragma once
#include <M5Unified.h>

// The one screen buffer (320x240, 8 bit). The menu creates it; the games draw into it.
extern M5Canvas cv;

struct Game {
  void (*setup)();  // called once when the game is picked
  void (*loop)();   // called for every frame
  void (*save)();   // called before going back to the menu
};

extern const Game GAME_COURIER, GAME_JALOPY, GAME_JALOPY3D, GAME_PANIC;
