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

extern const Game GAME_COURIER, GAME_JALOPY, GAME_JALOPY3D, GAME_PANIC, GAME_HELPER, GAME_PROFILE;
extern const Game GAME_DASH, GAME_BRICKS, GAME_LANDER, GAME_FISHING, GAME_WORM, GAME_COPYCAT, GAME_TROLL, GAME_GRAVITY, GAME_BREAD;  // the small games, see mini.h
extern const Game GAME_CATLANE;  // build a plane and fly it (catlane.cpp)
extern const Game GAME_PAWS;     // Sneaky Paws, for two players (paws.cpp); uses mini.h too

// ---------- M5 Faces: the GameBoy keypad and the light bar (faces.cpp) ----------
// The keypad buttons work just like M5.BtnA: isPressed(), wasPressed(), wasHold()...
// Without a Faces keypad plugged in they simply never get pressed.
namespace pad {
extern m5::Button_Class Up, Down, Left, Right, A, B, Select, Start;
extern bool present;
}

// The ten coloured lights in the Faces base. Every game has its own theme.
namespace leds {
enum Theme { T_COURIER, T_JALOPY, T_JALOPY3D, T_PANIC, T_AI, T_OFF, T_STANDBY,
             T_DASH, T_BRICKS, T_LANDER, T_FISHING, T_WORM, T_COPYCAT, T_TROLL, T_GRAVITY, T_BREAD,  // the nine small games: keep these together, in this order
             T_CATLANE, T_PAWS };  // these two use the small games' running light, so they come right after them
Theme theme(Theme t);                        // returns the theme it was before
void level(float v);                         // 0..1: how hard the game is working (speed, gas, heat)
void tint(int n);                            // which level you are on: 0 = the theme's own colours,
                                             // every level after that turns them a step round the rainbow
void flash(uint8_t r, uint8_t g, uint8_t b); // a short burst of one colour
void off();                                  // dark, before the M5 switches off
void mode(int m);                            // 0 = animated, 1 = still, 2 = off (the menu's LIGHTS setting)
// A game whose lights are part of the game (Sneaky Paws) paints every light itself. They then also work
// when the menu says STILL or OFF, and do not wait for a sound to fade.
void own(bool on);
void paint(int side, int k, uint8_t r, uint8_t g, uint8_t b);  // side 0 = left, 1 = right; k = 0 (top) .. 4 (bottom)
void wiring(int w);                          // how the ten lights are wired, 0..7, see ledAt() in faces.cpp
#ifdef ARCADE_DEBUG
void print();                                // tests: what was painted, and what was sent to the strip
#endif
}

void arcadeBegin();    // once, after M5.begin()
void arcadeUpdate();   // every frame, instead of M5.update(): buttons, keypad, lights, standby
void arcadeStandby();  // start the standby show right now
bool arcadePoll();     // for screens that stop the game: reads the buttons, true while one is held
void arcadeWaitRelease();  // waits until every button is let go
void arcadeAwake();        // a game says: something is going on although no key is pressed (no standby now)

// The menu's GYROSCOPE setting: may tilting the M5 steer? (Catlane's pause list changes it too.)
// A game that steers by tilt asks arcadeTilt() on every frame, before it reads the sensor.
// Gravity Cat does not ask: turning the M5 is the whole game there.
void arcadeTiltBegin();        // once at start-up: reads what was saved
void arcadeTiltSet(bool on);   // the player's choice; saved at once
bool arcadeTiltWanted();       // the player's choice
bool arcadeTilt();             // steer by tilt now? The choice, but always yes while no gamepad is
                               // plugged in: then tilting is the only way to steer.

// ---------- the log (log.cpp) ----------
// Lines go to the PC over USB, and into a small ring of files on the M5 while no PC listens.
// Log a thing when it happens: lg::add("shop buy item=%d", i). Keep lines short, and never
// log every frame.
namespace lg {
void begin();                    // once, early in setup()
void add(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void tick(bool quiet);           // every frame; quiet = no key is held
void flush();                    // write the waiting lines to flash now: before a restart or power off
bool command(int ch);            // a byte from the PC; true if it was meant for the log
}

// The CAT5 mascot: a neon cat's head, s pixels from the middle to the cheek. t makes the colours run.
void drawNeonCat(int cx, int cy, float s, float t);
// The rest of the standby look, for other screens: rainbow stars rushing past (drawn over
// whatever is on the canvas), and a rainbow colour (h goes round once from 0 to 65535).
void arcadeStars(float t, float dt);
uint16_t arcadeHue(uint32_t h, float v = 1);

// ---------- your CAT5 level (profile.cpp) ----------
void profileBegin();
void profileXP(int xp);          // well done: here is some XP (may show the LEVEL UP screen)
void profileTick(bool active);   // every frame; playing time earns XP too
void profileCheckLevelUp();      // shows LEVEL UP if one is waiting
void profileSave();
int profileLevel();
int perkJalopyMoney();           // extra money for parts
int perkCourierPct();            // extra pay, in percent
int perkPanicPct();              // extra cooking time, in percent
int perkPanicTip();              // extra coins for every order that got a star
int perkAirPct();                // Cat-Airlines: extra mission pay, in percent
bool perkCometLights();
bool perkPartyCats();
void profileColours(uint16_t& back, uint16_t& panel, uint16_t& accent);  // the menu colours you picked
void profileStatus(int slot, const char* line);  // how far you are in a game: 0 courier, 1 jalopy, 2 jalopy 3D, 3 pan panic,
                                                 // 4 cat dash, 5 brick bopper, 6 moon mail, 7 cat catch, 8 wiggle worm, 9 copy cat, 10 troll town, 11 gravity cat, 12 bread cat simulator,
                                                 // 13 catlane, 14 sneaky paws
String profileSummary(bool full);                // all of it in words, for Cat AI

// "yes / go on": the middle button, or A or START on the keypad
inline bool okPressed() { return M5.BtnB.wasPressed() || pad::A.wasPressed() || pad::Start.wasPressed(); }
