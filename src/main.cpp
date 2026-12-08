// CAT5 ARCADE - pick a game: Star Courier, Junk Jalopy, Junk Jalopy 3D, Pan Panic, Cat-Airlines, or one of the
// nine small ones (Cat Dash, Brick Bopper, Moon Mail, Cat Catch, Wiggle Worm, Copy Cat, Troll Town,
// Gravity Cat, Bread Cat Simulator), or Sneaky Paws for two players,
// or ask CAT AI a question about them.
// Menu: A = up, C = down, B = play. GYROSCOPE switches steering by tilting the M5 on and off,
// LIGHTS and SOUND set the lights and how loud it is; the last entry switches the M5 off.
// The menu is drawn in the look of the standby show: black, rainbow stars, neon outlines.
// In any game: hold A + B + C for one second to come back to this menu.
// With the Faces gamepad: arrows and A / START in the menu, SELECT = standby show,
// and SELECT + START held for one second comes back to the menu.

#include "common.h"
#include <Preferences.h>

M5Canvas cv(&M5.Display);

namespace {

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

const uint16_t C_BLACK = rgb(0, 0, 0), C_WHITE = rgb(255, 255, 255), C_GREY = rgb(140, 140, 150);
const uint16_t C_DARK = rgb(44, 46, 58), C_RED = rgb(235, 50, 40), C_CYAN = rgb(60, 220, 255);
// the menu colours; MY CAT5 lets you pick other ones once you have unlocked them
uint16_t C_PANEL = rgb(24, 26, 34), C_BACK = rgb(36, 40, 72), C_YELLOW = rgb(255, 220, 40);

const int W = 320, H = 240;

struct Entry {
  const char* name;
  const char* blurb;
  const Game* game;
  leds::Theme lights;
};
const Entry GAMES[] = {
  {"STAR COURIER", "Fly packages through the asteroids", &GAME_COURIER, leds::T_COURIER},
  {"JUNK JALOPY", "Build a vehicle, drive it to the flag", &GAME_JALOPY, leds::T_JALOPY},
  {"JUNK JALOPY 3D", "Build it, then steer it in 3D", &GAME_JALOPY3D, leds::T_JALOPY3D},
  {"PAN PANIC", "Cook the orders before they walk out", &GAME_PANIC, leds::T_PANIC},
  {"CAT DASH", "Run, jump the crates, duck the bats", &GAME_DASH, leds::T_DASH},
  {"BRICK BOPPER", "Bounce the ball, knock out the bricks", &GAME_BRICKS, leds::T_BRICKS},
  {"MOON MAIL", "Land the mail rocket on the pad", &GAME_LANDER, leds::T_LANDER},
  {"CAT CATCH", "Go fishing, mind the jellyfish", &GAME_FISHING, leds::T_FISHING},
  {"WIGGLE WORM", "Eat apples, grow, do not bump", &GAME_WORM, leds::T_WORM},
  {"COPY CAT", "Sing the tune back to the cats", &GAME_COPYCAT, leds::T_COPYCAT},
  {"TROLL TOWN", "Very hard. It cheats. You will shout", &GAME_TROLL, leds::T_TROLL},
  {"GRAVITY CAT", "Turn the M5 to turn gravity. A puzzle", &GAME_GRAVITY, leds::T_GRAVITY},
  {"BREAD CAT SIMULATOR", "Knead, bake, wear the bread", &GAME_BREAD, leds::T_BREAD},
  {"CAT-AIRLINES", "Build a plane, then really fly it", &GAME_CATLANE, leds::T_CATLANE},
  {"SNEAKY PAWS", "For 2! Your lights show your paw", &GAME_PAWS, leds::T_PAWS},
  {"CAT AI", "Ask the cat anything about the games", &GAME_HELPER, leds::T_AI},
  {"MY CAT5", "Your level, and what it unlocks", &GAME_PROFILE, leds::T_STANDBY},
  {"GYROSCOPE", "", nullptr, leds::T_STANDBY},  // not a game: tilting the M5 steers, or not
  {"LIGHTS", "", nullptr, leds::T_STANDBY},  // not a game either: animated, still or off
  {"SOUND", "", nullptr, leds::T_STANDBY},  // not a game: pressing it changes the loudness
  {"POWER OFF", "Switch the M5 off", nullptr, leds::T_OFF},
};
const int N_GAMES = sizeof(GAMES) / sizeof(GAMES[0]);
const int ROWS = 5;  // menu rows on the screen at once
// The last four rows are not games. drawIcon() knows them by their number: keep both in step.
const int I_TILT = N_GAMES - 4, I_LIGHTS = N_GAMES - 3, I_SOUND = N_GAMES - 2, I_OFF = N_GAMES - 1;

// how loud: the number goes to the speaker, 0 is silent
const uint8_t VOLUMES[] = {0, 30, 70, 130, 220};
const char* const VOLUME_NAMES[] = {"OFF", "QUIET", "NORMAL", "LOUD", "VERY LOUD"};
const int N_VOLUMES = sizeof(VOLUMES);
int volume = 2;

// The lights make the speaker buzz a little while they move. STILL shows one picture per game
// that never changes; OFF is completely dark and silent.
const char* const LIGHT_NAMES[] = {"ANIMATED", "STILL", "OFF"};
int lights = 0;

Preferences menuPrefs;
const Game* running = nullptr;
int sel = 0;
bool armed = false;   // the menu waits until every button has been let go
uint32_t comboT = 0;  // when A + B + C were first held together
uint32_t frameNo = 0;

void text(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col, textdatum_t d = textdatum_t::top_center) {
  cv.setFont(f);
  cv.setTextDatum(d);
  cv.setTextColor(col);
  cv.drawString(s, x, y);
}

// a little picture of each game, 52 x 32 pixels
void drawIcon(int i, int x, int y) {
  cv.setClipRect(x, y, 52, 32);
  switch (i) {
    case 0:  // space, a station and an asteroid
      cv.fillRect(x, y, 52, 32, C_BLACK);
      for (int k = 0; k < 9; k++) cv.drawPixel(x + (k * 23) % 50 + 1, y + (k * 13) % 30 + 1, C_WHITE);
      cv.drawCircle(x + 34, y + 13, 9, C_WHITE);
      cv.drawCircle(x + 34, y + 13, 8, C_GREY);
      cv.fillCircle(x + 34, y + 13, 3, rgb(60, 230, 90));
      cv.fillCircle(x + 11, y + 22, 7, rgb(125, 105, 90));
      cv.fillCircle(x + 9, y + 20, 2, rgb(70, 58, 50));
      break;
    case 1:  // a cart seen from the side
      cv.fillRect(x, y, 52, 32, rgb(130, 200, 250));
      cv.fillRect(x, y + 26, 52, 6, rgb(80, 180, 60));
      cv.fillRect(x + 11, y + 9, 30, 11, rgb(214, 160, 90));
      cv.drawRect(x + 11, y + 9, 30, 11, rgb(140, 96, 50));
      cv.fillRect(x + 27, y + 3, 9, 6, rgb(200, 50, 50));
      cv.fillCircle(x + 16, y + 22, 5, rgb(34, 34, 40));
      cv.fillCircle(x + 36, y + 22, 5, rgb(34, 34, 40));
      cv.fillCircle(x + 16, y + 22, 2, rgb(176, 182, 196));
      cv.fillCircle(x + 36, y + 22, 2, rgb(176, 182, 196));
      break;
    case 2:  // a road going into the distance
      cv.fillRect(x, y, 52, 12, rgb(130, 200, 250));
      cv.fillRect(x, y + 12, 52, 20, rgb(72, 180, 40));
      cv.fillTriangle(x + 26, y + 10, x + 2, y + 32, x + 50, y + 32, rgb(216, 182, 110));
      cv.fillTriangle(x + 26, y + 14, x + 24, y + 32, x + 28, y + 32, C_WHITE);
      cv.fillRect(x + 17, y + 14, 18, 10, rgb(214, 160, 90));
      cv.fillRect(x + 17, y + 14, 18, 3, rgb(240, 200, 130));
      cv.fillRect(x + 13, y + 20, 5, 8, rgb(34, 34, 40));
      cv.fillRect(x + 34, y + 20, 5, 8, rgb(34, 34, 40));
      break;
    case 3:  // a pan with a fried egg
      cv.fillRect(x, y, 52, 32, rgb(52, 54, 62));
      cv.fillRoundRect(x + 34, y + 13, 18, 6, 3, rgb(30, 30, 36));
      cv.fillCircle(x + 22, y + 16, 15, rgb(96, 96, 106));
      cv.fillCircle(x + 22, y + 16, 13, rgb(44, 44, 50));
      cv.fillEllipse(x + 21, y + 17, 9, 7, C_WHITE);
      cv.fillEllipse(x + 26, y + 13, 6, 5, C_WHITE);
      cv.fillCircle(x + 22, y + 16, 4, rgb(255, 200, 30));
      break;
    case 4:  // Cat Dash: the cat jumps a crate at night
      cv.fillRect(x, y, 52, 32, rgb(12, 10, 44));
      cv.fillRect(x, y + 27, 52, 5, rgb(20, 20, 30));
      cv.drawFastHLine(x, y + 27, 52, rgb(255, 90, 180));
      cv.fillRect(x + 34, y + 17, 10, 10, rgb(190, 130, 60));
      cv.drawRect(x + 34, y + 17, 10, 10, rgb(90, 55, 20));
      cv.fillRoundRect(x + 9, y + 9, 15, 8, 3, rgb(255, 140, 30));
      cv.fillCircle(x + 25, y + 8, 5, rgb(255, 140, 30));
      cv.fillTriangle(x + 21, y + 5, x + 22, y, x + 25, y + 4, rgb(255, 140, 30));
      cv.fillTriangle(x + 25, y + 4, x + 28, y, x + 29, y + 5, rgb(255, 140, 30));
      cv.drawLine(x + 9, y + 12, x + 4, y + 6, rgb(200, 90, 10));
      cv.drawLine(x + 12, y + 17, x + 8, y + 21, rgb(200, 90, 10));
      cv.drawLine(x + 21, y + 17, x + 25, y + 21, rgb(200, 90, 10));
      break;
    case 5:  // Brick Bopper: bricks, a ball and the bat
      cv.fillRect(x, y, 52, 32, rgb(8, 8, 24));
      for (int r = 0; r < 3; r++)
        for (int c = 0; c < 5; c++)
          if (r < 2 || c != 2) cv.fillRect(x + 2 + c * 10, y + 3 + r * 6, 8, 4, arcadeHue(r * 14000 + 2000));
      cv.fillCircle(x + 24, y + 22, 2, C_YELLOW);
      cv.fillRoundRect(x + 16, y + 27, 20, 4, 2, C_WHITE);
      break;
    case 6:  // Moon Mail: a rocket coming down on the pad
      cv.fillRect(x, y, 52, 32, C_BLACK);
      for (int k = 0; k < 7; k++) cv.drawPixel(x + (k * 23) % 50 + 1, y + (k * 13) % 18 + 1, C_WHITE);
      cv.fillTriangle(x, y + 32, x + 14, y + 20, x + 22, y + 32, rgb(96, 96, 108));
      cv.fillRect(x + 20, y + 27, 32, 5, rgb(96, 96, 108));
      cv.fillRect(x + 26, y + 25, 20, 3, C_YELLOW);
      cv.fillTriangle(x + 36, y + 4, x + 31, y + 16, x + 41, y + 16, C_WHITE);
      cv.fillTriangle(x + 36, y + 4, x + 34, y + 9, x + 38, y + 9, C_RED);
      cv.fillTriangle(x + 34, y + 17, x + 38, y + 17, x + 36, y + 22 + (frameNo / 3) % 3, rgb(255, 140, 30));
      break;
    case 7:  // Cat Catch: a fish and the hook
      cv.fillRect(x, y, 52, 9, rgb(140, 210, 255));
      cv.fillRect(x, y + 9, 52, 23, rgb(25, 95, 185));
      cv.fillRect(x + 6, y + 5, 16, 4, rgb(150, 100, 50));
      cv.drawFastVLine(x + 30, y + 2, 16, C_WHITE);
      cv.drawFastHLine(x + 27, y + 18, 4, C_WHITE);
      cv.fillEllipse(x + 16, y + 22, 8, 5, C_YELLOW);
      cv.fillTriangle(x + 8, y + 22, x + 2, y + 17, x + 2, y + 27, rgb(255, 140, 30));
      cv.drawPixel(x + 20, y + 21, C_BLACK);
      cv.fillCircle(x + 42, y + 20, 4, rgb(255, 90, 180));
      cv.drawFastVLine(x + 40, y + 22, 5, rgb(255, 90, 180));
      cv.drawFastVLine(x + 44, y + 22, 5, rgb(255, 90, 180));
      break;
    case 8:  // Wiggle Worm: the worm and an apple
      cv.fillRect(x, y, 52, 32, rgb(30, 110, 40));
      for (int k = 0; k < 4; k++) cv.fillRoundRect(x + 5 + k * 8, y + 17, 8, 8, 3, k % 2 ? rgb(255, 150, 190) : rgb(235, 110, 160));
      cv.fillRoundRect(x + 29, y + 9, 8, 8, 3, rgb(235, 110, 160));
      cv.fillRoundRect(x + 29, y + 17, 8, 8, 3, rgb(255, 150, 190));
      cv.drawPixel(x + 31, y + 11, C_BLACK);
      cv.drawPixel(x + 34, y + 11, C_BLACK);
      cv.fillCircle(x + 43, y + 9, 4, C_RED);
      cv.drawLine(x + 43, y + 5, x + 45, y + 3, rgb(60, 220, 90));
      break;
    case 9:  // Copy Cat: three cats, one of them singing
      cv.fillRect(x, y, 52, 32, rgb(18, 8, 36));
      for (int k = 0; k < 3; k++) {
        bool on = (int)(frameNo / 12) % 3 == k;
        uint16_t c = k == 0 ? rgb(255, 90, 180) : k == 1 ? rgb(90, 230, 90) : rgb(70, 170, 255);
        if (!on) c = k == 0 ? rgb(96, 32, 64) : k == 1 ? rgb(32, 96, 32) : rgb(32, 64, 96);
        int cx = x + 10 + k * 16;
        cv.fillCircle(cx, y + 18, 6, c);
        cv.fillTriangle(cx - 6, y + 16, cx - 5, y + 9, cx - 1, y + 13, c);
        cv.fillTriangle(cx + 6, y + 16, cx + 5, y + 9, cx + 1, y + 13, c);
        if (on) cv.fillCircle(cx, y + 20, 2, C_BLACK);
      }
      break;
    case 10: {  // Troll Town: the cat, a gap, a spike, the door, and a block with a mean face coming down
      const uint16_t sky = rgb(120, 20, 30), brick = rgb(176, 100, 50);
      int drop = (int)(frameNo / 3 % 12);
      cv.fillRect(x, y, 52, 32, sky);
      cv.fillRect(x, y + 24, 52, 8, brick);
      for (int k = 0; k < 52; k += 13) cv.drawFastVLine(x + k, y + 24, 8, rgb(100, 50, 24));
      cv.fillRect(x + 16, y + 24, 9, 8, sky);
      cv.fillRoundRect(x + 39, y + 8, 10, 16, 3, rgb(120, 70, 30));
      cv.drawRoundRect(x + 39, y + 8, 10, 16, 3, C_YELLOW);
      cv.fillTriangle(x + 28, y + 23, x + 31, y + 15, x + 34, y + 23, C_WHITE);
      cv.fillRect(x + 25, y + 1 + drop / 2, 12, 10, brick);
      cv.fillRect(x + 27, y + 4 + drop / 2, 3, 2, C_RED);
      cv.fillRect(x + 32, y + 4 + drop / 2, 3, 2, C_RED);
      cv.fillCircle(x + 8, y + 19, 4, rgb(255, 140, 30));
      cv.fillTriangle(x + 4, y + 17, x + 5, y + 12, x + 8, y + 16, rgb(255, 140, 30));
      cv.fillTriangle(x + 12, y + 17, x + 11, y + 12, x + 8, y + 16, rgb(255, 140, 30));
      break;
    }
    case 11: {  // Gravity Cat: the robot cat stands on the wall, the charger is round the corner
      cv.fillRect(x, y, 52, 32, rgb(14, 18, 40));
      cv.fillRect(x, y, 8, 32, rgb(52, 62, 96));
      cv.fillRect(x, y + 26, 52, 6, rgb(52, 62, 96));
      cv.drawFastVLine(x + 8, y, 26, rgb(120, 140, 200));
      cv.drawFastHLine(x + 8, y + 26, 44, rgb(120, 140, 200));
      int cy = y + 6 + (int)(frameNo / 4 % 8);
      cv.fillRect(x + 9, cy, 10, 10, rgb(200, 210, 225));
      cv.fillTriangle(x + 19, cy, x + 23, cy + 1, x + 19, cy + 3, rgb(200, 210, 225));
      cv.fillTriangle(x + 19, cy + 9, x + 23, cy + 8, x + 19, cy + 6, rgb(200, 210, 225));
      cv.fillRect(x + 11, cy + 2, 6, 6, rgb(16, 30, 40));
      cv.drawPixel(x + 15, cy + 3, rgb(60, 220, 90));
      cv.drawPixel(x + 15, cy + 6, rgb(60, 220, 90));
      cv.fillRoundRect(x + 38, y + 14, 9, 12, 2, rgb(60, 220, 90));
      cv.fillRect(x + 41, y + 12, 3, 2, rgb(60, 220, 90));
      cv.drawLine(x + 44, y + 16, x + 41, y + 20, C_BLACK);
      cv.drawLine(x + 41, y + 20, x + 44, y + 20, C_BLACK);
      cv.drawLine(x + 44, y + 20, x + 41, y + 24, C_BLACK);
      cv.fillRect(x + 27, y + 18, 8, 8, rgb(190, 130, 60));
      cv.drawRect(x + 27, y + 18, 8, 8, rgb(90, 55, 20));
      break;
    }
    case 12: {  // Bread Cat Simulator: a cat's face in a slice of bread
      cv.fillRect(x, y, 52, 32, rgb(255, 236, 200));
      cv.fillRect(x, y + 27, 52, 5, rgb(150, 100, 50));
      const uint16_t crust = rgb(170, 105, 40), crumb = rgb(250, 228, 170), cat = rgb(255, 165, 60);
      int bob = (frameNo / 10) % 2;
      cv.fillCircle(x + 20, y + 10 + bob, 8, crust);
      cv.fillCircle(x + 32, y + 10 + bob, 8, crust);
      cv.fillRoundRect(x + 12, y + 10 + bob, 28, 18, 3, crust);
      cv.fillCircle(x + 20, y + 10 + bob, 6, crumb);
      cv.fillCircle(x + 32, y + 10 + bob, 6, crumb);
      cv.fillRoundRect(x + 14, y + 10 + bob, 24, 16, 2, crumb);
      cv.fillCircle(x + 26, y + 17 + bob, 8, cat);
      cv.fillRect(x + 22, y + 15 + bob, 2, 2, C_BLACK);
      cv.fillRect(x + 29, y + 15 + bob, 2, 2, C_BLACK);
      cv.drawPixel(x + 26, y + 19 + bob, C_RED);
      break;
    }
    case 13: {  // Cat-Airlines: a little red plane with a cat in it, over the sea
      cv.fillRect(x, y, 52, 32, rgb(110, 190, 255));
      cv.fillRect(x, y + 26, 52, 6, rgb(30, 90, 200));
      int cl = x + (frameNo / 2) % 80 - 16;  // a cloud drifts by
      cv.fillCircle(cl, y + 7, 4, C_WHITE);
      cv.fillCircle(cl + 6, y + 6, 5, C_WHITE);
      cv.fillCircle(cl + 12, y + 8, 3, C_WHITE);
      const uint16_t cat = rgb(255, 165, 60);
      int px = x + 12, py = y + 14 + (int)(2 * sinf(frameNo * 0.12f));
      cv.fillTriangle(px + 1, py + 2, px - 4, py - 6, px + 7, py + 1, C_RED);  // the fin
      cv.fillCircle(px + 17, py - 1, 4, cat);                                 // the pilot
      cv.fillTriangle(px + 13, py - 3, px + 14, py - 7, px + 16, py - 4, cat);
      cv.fillTriangle(px + 18, py - 4, px + 20, py - 7, px + 21, py - 3, cat);
      cv.drawPixel(px + 19, py - 2, C_BLACK);
      cv.fillRoundRect(px, py, 26, 7, 3, C_RED);                              // the body
      cv.fillRect(px + 9, py + 3, 13, 3, C_YELLOW);                           // the wing
      cv.fillRect(px + 26, py + 1, 2, 5, C_DARK);                             // the propeller
      if (frameNo % 2) cv.drawFastVLine(px + 28, py - 3, 13, C_WHITE);
      else cv.drawFastVLine(px + 28, py + 1, 5, C_WHITE);
      break;
    }
    case 14: {  // Sneaky Paws: two paws, a wall of bricks between them and a ball of yarn
      const uint16_t orange = rgb(255, 150, 40), blue = rgb(90, 160, 255);
      cv.fillRect(x, y, 52, 32, rgb(28, 16, 48));
      for (int r = 0; r < 5; r++)
        for (int c = 0; c < 2; c++) cv.fillRect(x + 20 + c * 6, y + 1 + r * 6, 5, 5, arcadeHue(r * 11000 + c * 5000));
      int up = (int)(5 * sinf(frameNo * 0.1f));
      for (int s = 0; s < 2; s++) {
        int px = s ? x + 51 : x, d = s ? -1 : 1, py = y + 16 + (s ? -up : up);
        uint16_t c = s ? blue : orange;
        cv.fillRect(s ? x + 46 : x, py - 7, 6, 15, c);
        for (int k = -1; k <= 1; k++) cv.fillCircle(px + d * 6, py + k * 5, 3, c);
      }
      int t = (int)(frameNo / 2 % 14);
      cv.fillCircle(x + (t < 7 ? 11 + t / 2 : 17 - t / 2 + 1), y + 8 + t, 2, rgb(255, 90, 180));
      break;
    }
    case 15:  // Cat AI: the neon cat from the standby show, flying through the stars
      cv.fillRect(x, y, 52, 32, C_BLACK);
      for (int k = 0; k < 8; k++) {
        int sx = x + (k * 23 + frameNo * (1 + k % 3)) % 52, sy = y + (k * 13) % 30 + 1;
        cv.drawFastHLine(sx, sy, 2 + k % 3, k % 2 ? C_CYAN : rgb(255, 120, 200));
      }
      drawNeonCat(x + 26, y + 17, 12, frameNo * 0.05f);
      break;
    case 16:  // MY CAT5: a medal
      cv.fillRect(x, y, 52, 32, rgb(20, 20, 40));
      cv.fillTriangle(x + 18, y, x + 26, y + 14, x + 22, y, C_RED);
      cv.fillTriangle(x + 34, y, x + 26, y + 14, x + 30, y, C_CYAN);
      cv.fillCircle(x + 26, y + 19, 10, rgb(255, 200, 30));
      cv.fillCircle(x + 26, y + 19, 7, rgb(200, 140, 10));
      cv.fillTriangle(x + 26, y + 13, x + 21, y + 24, x + 31, y + 24, rgb(255, 230, 120));
      cv.fillTriangle(x + 20, y + 17, x + 32, y + 17, x + 26, y + 23, rgb(255, 230, 120));
      break;
    case 17: {  // GYROSCOPE: the M5 itself, tipping from side to side; grey, still and crossed out when off
      cv.fillRect(x, y, 52, 32, C_BLACK);
      bool on = arcadeTiltWanted();
      float a = on ? 0.4f * sinf(frameNo * 0.15f) : 0, ca = cosf(a), sa = sinf(a);
      auto px = [&](float u, float v) { return x + 26 + (int)lroundf(u * ca - v * sa); };
      auto py = [&](float u, float v) { return y + 16 + (int)lroundf(u * sa + v * ca); };
      auto quad = [&](float u0, float v0, float u1, float v1, uint16_t c) {  // a turned rectangle
        cv.fillTriangle(px(u0, v0), py(u0, v0), px(u1, v0), py(u1, v0), px(u1, v1), py(u1, v1), c);
        cv.fillTriangle(px(u0, v0), py(u0, v0), px(u1, v1), py(u1, v1), px(u0, v1), py(u0, v1), c);
      };
      quad(-10, -10, 10, 10, on ? C_CYAN : C_GREY);  // the case
      quad(-8, -8, 8, 3, C_BLACK);                   // its screen
      for (int k = -1; k <= 1; k++) cv.fillCircle(px(k * 6, 7), py(k * 6, 7), 1, C_BLACK);  // the three buttons
      if (on) {
        cv.drawArc(x + 26, y + 16, 15, 16, 325, 35, C_YELLOW);
        cv.drawArc(x + 26, y + 16, 15, 16, 145, 215, C_YELLOW);
      } else {
        cv.drawLine(x + 12, y + 3, x + 40, y + 29, C_RED);
        cv.drawLine(x + 40, y + 3, x + 12, y + 29, C_RED);
      }
      break;
    }
    case 18: {  // a row of lights: rainbow when animated, one colour when still, grey when off
      cv.fillRect(x, y, 52, 32, C_BLACK);
      for (int k = 0; k < 5; k++) {
        uint16_t c = lights == 2 ? C_DARK : lights == 1 ? C_CYAN : arcadeHue(frameNo * 500 + k * 12000);
        cv.fillCircle(x + 8 + k * 9, y + 16 + (lights == 0 ? (int)(4 * sinf(frameNo * 0.2f + k)) : 0), 3, c);
      }
      break;
    }
    case 19: {  // a loudspeaker; the louder, the more waves
      cv.fillRect(x, y, 52, 32, C_BLACK);
      uint16_t c = volume ? C_CYAN : C_GREY;
      cv.fillRect(x + 10, y + 12, 7, 9, c);
      cv.fillTriangle(x + 17, y + 12, x + 17, y + 20, x + 26, y + 27, c);
      cv.fillTriangle(x + 17, y + 12, x + 26, y + 5, x + 26, y + 27, c);
      for (int k = 1; k <= volume; k++) cv.drawArc(x + 26, y + 16, 3 + k * 4, 4 + k * 4, 310, 50, arcadeHue(frameNo * 400 + k * 9000));
      if (!volume) { cv.drawLine(x + 32, y + 10, x + 44, y + 22, C_RED); cv.drawLine(x + 44, y + 10, x + 32, y + 22, C_RED); }
      break;
    }
    default:  // the power sign
      cv.fillRect(x, y, 52, 32, C_BLACK);
      cv.fillCircle(x + 26, y + 17, 11, C_RED);
      cv.fillCircle(x + 26, y + 17, 8, C_BLACK);
      cv.fillRect(x + 22, y + 3, 9, 12, C_BLACK);
      cv.fillRect(x + 24, y + 3, 5, 13, C_RED);
      break;
  }
  cv.clearClipRect();
  cv.drawRect(x - 1, y - 1, 54, 34, C_BLACK);
}

void drawMenu() {
  profileColours(C_BACK, C_PANEL, C_YELLOW);
  cv.fillRect(0, 0, W, H, C_BLACK);
  arcadeStars(frameNo * 0.03f, 0.012f);  // the standby stars, drifting slowly behind everything
  text("CAT5 ARCADE", 160, 3, &fonts::Font4, C_YELLOW);
  char lv[12];
  snprintf(lv, sizeof(lv), "LV %d", profileLevel());
  cv.fillRoundRect(274, 5, 42, 14, 5, C_YELLOW);
  text(lv, 295, 8, &fonts::Font0, C_BLACK);
  text(pad::present ? "in a game: hold SELECT + START to come back here"
                    : "in a game: hold A + B + C to come back here", 160, 25, &fonts::Font0, C_GREY);
  // five rows fit on the screen; the list slides to keep the chosen one in view
  int top = constrain(sel - 2, 0, N_GAMES - ROWS);
  for (int i = top; i < top + ROWS; i++) {
    int y = 37 + (i - top) * 36;
    bool on = i == sel, off = i == I_OFF;
    cv.fillRoundRect(6, y, 308, 34, 6, on ? (off ? C_RED : C_YELLOW) : rgb(8, 8, 16));
    if (!on) cv.drawRoundRect(6, y, 308, 34, 6, arcadeHue(frameNo * 250 + i * 9000, 0.75f));  // a neon frame
    if (on && (frameNo / 8) % 2) cv.drawRoundRect(6, y, 308, 34, 6, C_WHITE);
    drawIcon(i, 11, y + 1);
    uint16_t tc = on ? (off ? C_WHITE : C_BLACK) : (off ? C_RED : C_WHITE);
    char blurb[48];
    snprintf(blurb, sizeof(blurb), "Loudness: %s  (press to change)", VOLUME_NAMES[volume]);
    text(GAMES[i].name, 74, y + 2, &fonts::Font2, tc, textdatum_t::top_left);
    if (i == I_LIGHTS) snprintf(blurb, sizeof(blurb), "%s  (still or off: quieter speaker)", LIGHT_NAMES[lights]);
    if (i == I_TILT)  // switched off, it only counts while the gamepad is there to steer with
      snprintf(blurb, sizeof(blurb), "%s", !M5.Imu.isEnabled() ? "This M5 has no motion sensor"
                                         : arcadeTiltWanted() ? "Tilt to steer: ON  (press to change)"
                                         : pad::present ? "Tilt to steer: OFF  (press to change)"
                                                        : "OFF  (no gamepad: tilt still steers)");
    text(i == I_SOUND || i == I_LIGHTS || i == I_TILT ? blurb : GAMES[i].blurb, 74, y + 21, &fonts::Font0, on ? (off ? C_WHITE : C_DARK) : C_GREY, textdatum_t::top_left);
    if (on) cv.fillTriangle(296, y + 9, 296, y + 25, 306, y + 17, off ? C_WHITE : C_BLACK);
  }
  if (top > 0) cv.fillTriangle(314, 38, 310, 44, 318, 44, C_WHITE);
  if (top + ROWS < N_GAMES) cv.fillTriangle(314, 218, 310, 212, 318, 212, C_WHITE);
  cv.fillRect(0, 220, W, 20, C_BLACK);
  const char* hint[3] = {"UP", sel == I_OFF ? "POWER OFF" : (sel == I_SOUND || sel == I_LIGHTS || sel == I_TILT) ? "CHANGE" : "PLAY", "DOWN"};
  for (int i = 0; i < 3; i++) {
    bool on = i == 1 && (frameNo / 8) % 2;
    cv.fillRoundRect(64 + i * 96 - 40, 222, 80, 16, 5, on ? C_YELLOW : C_DARK);
    text(hint[i], 64 + i * 96, 226, &fonts::Font0, on ? C_BLACK : C_WHITE);
  }
  cv.pushSprite(0, 0);
}

// Says goodbye and switches off. On USB power the M5Stack cannot cut its own power,
// so it sleeps instead; the red side button wakes it.
void powerOff() {
  cv.fillRect(0, 0, W, H, C_BLACK);
  profileSave();
  text("Bye!", 160, 90, &fonts::Font4, C_YELLOW);
  text("Press the red button to turn on.", 160, 130, &fonts::Font2, C_GREY);
  cv.pushSprite(0, 0);
  M5.Speaker.tone(660, 120);
  delay(180);
  M5.Speaker.tone(440, 200);
  delay(1200);
  M5.Display.sleep();
  leds::off();
  lg::add("power off");
  lg::flush();
  M5.Power.powerOff();
  esp_deep_sleep_start();  // only reached if the board could not power itself off
}

void setVolume(int v) {
  volume = (v + N_VOLUMES) % N_VOLUMES;
  M5.Speaker.setVolume(VOLUMES[volume]);
  menuPrefs.putUChar("vol", volume);
  M5.Speaker.tone(880, 120);  // so you hear how loud that is
}

void startGame(int i) {
  lg::add("menu ok item=%d %s", i, GAMES[i].name);
  if (i == I_SOUND) { setVolume(volume + 1); return; }
  if (i == I_TILT) {  // saved and logged by arcadeTiltSet()
    arcadeTiltSet(!arcadeTiltWanted());
    M5.Speaker.tone(arcadeTiltWanted() ? 880 : 500, 60);
    return;
  }
  if (i == I_LIGHTS) {
    lights = (lights + 1) % 3;
    leds::mode(lights);
    menuPrefs.putUChar("lights", lights);
    M5.Speaker.tone(700, 40);
    return;
  }
  if (i == I_OFF) { powerOff(); return; }
  menuPrefs.putUChar("sel", i);
  M5.Speaker.tone(880, 80);
  cv.fillRect(0, 0, W, H, C_BLACK);
  text(GAMES[i].name, 160, 104, &fonts::Font4, C_YELLOW);
  cv.pushSprite(0, 0);
  delay(350);
  leds::theme(GAMES[i].lights);
  leds::level(0);
  leds::tint(0);
  GAMES[i].game->setup();
  running = GAMES[i].game;
}

// Going back to the menu restarts the M5, so every game starts fresh the next time.
void backToMenu() {
  if (running->save) running->save();
  profileSave();
  M5.Speaker.tone(500, 100);
  cv.clearClipRect();
  cv.fillRect(0, 0, W, H, C_BLACK);
  text("Back to the menu...", 160, 108, &fonts::Font4, C_CYAN);
  cv.pushSprite(0, 0);
  delay(500);
  lg::add("back to menu");
  lg::flush();
  ESP.restart();
}

}  // namespace

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  Serial.printf("CAT5 ARCADE boot: board=%d imu=%d\n", (int)M5.getBoard(), (int)M5.Imu.isEnabled());
  lg::begin();

  cv.setColorDepth(8);
  if (!cv.createSprite(W, H)) {
    M5.Display.setTextSize(2);
    M5.Display.print("Out of memory");
    while (true) delay(1000);
  }
  arcadeBegin();
  profileBegin();
  menuPrefs.begin("arcade", false);
  sel = menuPrefs.getUChar("sel", 0) % I_TILT;  // start on the game played last
  arcadeTiltBegin();
  volume = menuPrefs.getUChar("vol", 2) % N_VOLUMES;
  M5.Speaker.setVolume(VOLUMES[volume]);
  lights = menuPrefs.getUChar("lights", 0) % 3;
  leds::mode(lights);
}

void loop() {
  if (running) {
    running->loop();  // the game reads the buttons itself
    bool all = (M5.BtnA.isPressed() && M5.BtnB.isPressed() && M5.BtnC.isPressed()) ||
               (pad::Select.isPressed() && pad::Start.isPressed());
    if (!all) comboT = 0;
    else if (comboT == 0) comboT = millis();
    else if (millis() - comboT > 1000) backToMenu();
    return;
  }

  frameNo++;
  arcadeUpdate();
  profileCheckLevelUp();  // playing time may have earned a level
  leds::theme(GAMES[sel].lights);  // the lights show a taste of the game you are pointing at
  leds::tint(0);
  leds::level(0.4f);
  if (!armed) {
    armed = !M5.BtnA.isPressed() && !M5.BtnB.isPressed() && !M5.BtnC.isPressed() &&
            !pad::A.isPressed() && !pad::Start.isPressed() && !pad::Select.isPressed();
  } else {
    int selWas = sel;
    if (M5.BtnA.wasPressed() || pad::Up.wasPressed()) { sel = (sel + N_GAMES - 1) % N_GAMES; M5.Speaker.tone(600, 20); }
    if (M5.BtnC.wasPressed() || pad::Down.wasPressed()) { sel = (sel + 1) % N_GAMES; M5.Speaker.tone(600, 20); }
    if (sel != selWas) lg::add("menu move %d>%d %s", selWas, sel, GAMES[sel].name);
    if (pad::Select.wasPressed()) { arcadeStandby(); return; }
    if (sel == I_SOUND && pad::Right.wasPressed()) setVolume(min(volume + 1, N_VOLUMES - 1));
    if (sel == I_SOUND && pad::Left.wasPressed()) setVolume(max(volume - 1, 0));
    if (okPressed()) { startGame(sel); return; }
  }
  drawMenu();
}
