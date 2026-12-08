// Shared by the small games: Cat Dash, Brick Bopper, Moon Mail, Cat Catch, Wiggle Worm,
// Copy Cat, Troll Town, Gravity Cat, Bread Cat Simulator and Sneaky Paws. Colours, text, the title and game-over panels, the best scores.
#pragma once
#include "common.h"

namespace mini {

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

static const uint16_t C_BLACK = rgb(0, 0, 0), C_WHITE = rgb(255, 255, 255), C_GREY = rgb(140, 140, 150);
static const uint16_t C_DARK = rgb(44, 46, 58), C_RED = rgb(235, 50, 40), C_GREEN = rgb(60, 220, 90);
static const uint16_t C_YELLOW = rgb(255, 220, 40), C_ORANGE = rgb(255, 140, 30), C_CYAN = rgb(60, 220, 255);
static const uint16_t C_BLUE = rgb(60, 120, 230), C_PINK = rgb(255, 90, 180), C_BROWN = rgb(150, 100, 50);

const int W = 320, H = 240;

extern uint32_t frameNo;  // counts the frames, for things that blink

void begin();   // once, in the game's setup()
float frame();  // every frame: reads the buttons and returns the seconds since the frame before

// Best scores are kept in the save memory under a short name. slot is the game's line for
// Cat AI (see profileStatus). newBest() is true when the score beat the old best.
int best(const char* key);
bool newBest(const char* key, int slot, int score);
void keep(const char* key, int v);  // saves any other number; best() reads it back

void text(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col, textdatum_t d = textdatum_t::top_center);
void number(int v, int x, int y, const lgfx::IFont* f, uint16_t col, textdatum_t d = textdatum_t::top_center);
void hints(const char* a, const char* b, const char* c);  // what the three buttons do, along the bottom
void title(const char* name, uint16_t col, const char* how1, const char* how2, int bestScore);
void over(const char* head, int score, int bestScore, bool isNew);

// the three buttons under the screen, or the same thing on the gamepad
inline bool leftHeld() { return M5.BtnA.isPressed() || pad::Left.isPressed(); }
inline bool rightHeld() { return M5.BtnC.isPressed() || pad::Right.isPressed(); }
inline bool midHeld() { return M5.BtnB.isPressed() || pad::A.isPressed(); }
inline bool leftHit() { return M5.BtnA.wasPressed() || pad::Left.wasPressed(); }
inline bool rightHit() { return M5.BtnC.wasPressed() || pad::Right.wasPressed(); }
inline bool midHit() { return M5.BtnB.wasPressed() || pad::A.wasPressed(); }

}  // namespace mini
