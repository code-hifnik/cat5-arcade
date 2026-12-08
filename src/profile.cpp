// Your CAT5 level. Playing earns XP, XP makes you level up, and every level
// unlocks something: menu colours, extra money or time in the games, standby extras.
//
// XP: 1 for every 20 seconds of playing, plus a chunk for every delivery, finished
// level, cooked order and question to Cat AI. Level L needs 15 x L x (L - 1) XP in total.
//
// This file also remembers one line per game about how far you are ("on delivery 7,
// flies the Comet"), so Cat AI can tell you.

#include "common.h"
#include <Preferences.h>

namespace {

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
const uint16_t C_BLACK = rgb(0, 0, 0), C_WHITE = rgb(255, 255, 255), C_GREY = rgb(140, 140, 150);
const uint16_t C_DARK = rgb(44, 46, 58), C_YELLOW = rgb(255, 220, 40), C_GREEN = rgb(60, 220, 90);
const uint16_t C_CYAN = rgb(60, 220, 255);
const int W = 320, H = 240;

const int MAX_LEVEL = 40;

// what each level unlocks (level 1 is where everybody starts)
const char* const UNLOCKS[MAX_LEVEL + 1] = {
  "",
  "Rank KITTEN",
  "Menu colour: Ocean",
  "Junk Jalopy: +$10 for parts",
  "Star Courier: +10% pay",
  "Rank ALLEY CAT + comet lights in standby",
  "Pan Panic: +10% cooking time",
  "Menu colour: Jungle",
  "Junk Jalopy: +$20 for parts",
  "Star Courier: +20% pay",
  "Rank COOL CAT + party cats in standby",
  "Pan Panic: +20% cooking time",
  "Menu colour: Sunset",
  "Junk Jalopy: +$30 for parts",
  "Star Courier: +30% pay",
  "Rank TOP CAT + $2 tips in Pan Panic",
  "Menu colour: Candy",
  "Junk Jalopy: +$40 for parts",
  "Star Courier: +40% pay",
  "Pan Panic: +30% cooking time",
  "Rank LION + menu colour: Gold",
  "Junk Jalopy: +$50 for parts",
  "Star Courier: +50% pay",
  "Pan Panic: +40% cooking time",
  "Menu colour: Rainbow",
  "Rank CAT5 LEGEND",
  "Menu colour: Arctic",
  "Cat-Airlines: +10% mission pay",
  "Junk Jalopy: +$60 for parts",
  "Star Courier: +60% pay",
  "Rank SKY CAT + menu colour: Lava",
  "Pan Panic: +50% cooking time",
  "Cat-Airlines: +20% mission pay",
  "Menu colour: Neon",
  "Junk Jalopy: +$70 for parts",
  "Rank COSMIC CAT + Courier: +70% pay",
  "Cat-Airlines: +30% mission pay",
  "Menu colour: Galaxy",
  "Pan Panic: $4 tips",
  "Cat-Airlines: +40% mission pay",
  "Rank CAT5 IMMORTAL + colour: Disco",
};

struct Colours { const char* name; uint8_t level; uint16_t back, panel, accent; uint8_t anim; };  // anim: 1 rainbow, 2 disco (fast)
const Colours COLOURS[] = {
  {"Night",   1,  rgb(36, 40, 72),  rgb(24, 26, 34), rgb(255, 220, 40)},
  {"Ocean",   2,  rgb(10, 60, 96),  rgb(6, 30, 52),  rgb(60, 220, 255)},
  {"Jungle",  7,  rgb(20, 70, 30),  rgb(10, 36, 16), rgb(170, 240, 60)},
  {"Sunset",  12, rgb(96, 36, 50),  rgb(52, 18, 30), rgb(255, 150, 40)},
  {"Candy",   16, rgb(96, 30, 96),  rgb(50, 16, 56), rgb(255, 130, 200)},
  {"Gold",    20, rgb(60, 46, 10),  rgb(30, 22, 4),  rgb(255, 200, 30)},
  {"Rainbow", 24, rgb(20, 20, 30),  rgb(10, 10, 16), rgb(255, 255, 255), 1},  // the accent keeps changing
  {"Arctic",  26, rgb(70, 100, 130), rgb(30, 50, 70), rgb(220, 250, 255)},
  {"Lava",    30, rgb(80, 16, 0),   rgb(40, 8, 0),   rgb(255, 120, 0)},
  {"Neon",    33, rgb(10, 10, 20),  rgb(0, 0, 0),    rgb(57, 255, 20)},
  {"Galaxy",  37, rgb(30, 10, 60),  rgb(12, 4, 30),  rgb(200, 160, 255)},
  {"Disco",   40, rgb(16, 16, 24),  rgb(6, 6, 10),   rgb(255, 255, 255), 2},  // the accent changes fast
};
const int N_COLOURS = sizeof(COLOURS) / sizeof(COLOURS[0]);

Preferences pp;
int xp = 0;
int shownLevel = 1;      // the last level the LEVEL UP screen was shown for
int colourSel = 0;
uint32_t playMs = 0, tickT = 0;
int unsavedXp = 0;

int needFor(int L) { return 15 * L * (L - 1); }
int levelOf(int x) {
  int L = 1;
  while (L < MAX_LEVEL && x >= needFor(L + 1)) L++;
  return L;
}
// how many of these levels L has reached
int steps(int L, std::initializer_list<int> at) {
  int n = 0;
  for (int a : at) n += L >= a ? 1 : 0;
  return n;
}

const char* rankOf(int L) {
  return L >= 40 ? "CAT5 Immortal" : L >= 35 ? "Cosmic Cat" : L >= 30 ? "Sky Cat" : L >= 25 ? "CAT5 Legend" : L >= 20 ? "Lion" : L >= 15 ? "Top Cat" : L >= 10 ? "Cool Cat" : L >= 5 ? "Alley Cat" : "Kitten";
}

void text(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col, textdatum_t d = textdatum_t::top_center) {
  cv.setFont(f);
  cv.setTextDatum(d);
  cv.setTextColor(col);
  cv.drawString(s, x, y);
}

uint16_t rainbow(uint32_t t) {
  float a = t * 0.004f;
  return rgb((uint8_t)(128 + 127 * sinf(a)), (uint8_t)(128 + 127 * sinf(a + 2.1f)), (uint8_t)(128 + 127 * sinf(a + 4.2f)));
}

void showLevelUp(int L) {
  arcadeWaitRelease();
  leds::Theme was = leds::theme(leds::T_STANDBY);
  static const int notes[] = {523, 659, 784, 1047, 1319};
  uint32_t t0 = millis();
  int note = 0;
  for (;;) {
    uint32_t t = millis() - t0;
    if (note < 5 && t > (uint32_t)note * 110) M5.Speaker.tone(notes[note++], 100);
    cv.clearClipRect();
    cv.fillRect(0, 0, W, H, C_BLACK);
    for (int i = 0; i < 40; i++) {  // confetti
      int x = (i * 67 + (int)(t * (0.02f + i * 0.001f))) % W, y = (i * 41 + (int)(t * (0.05f + i * 0.004f))) % H;
      cv.fillRect(x, y, 3, 3, rainbow(t + i * 200));
    }
    drawNeonCat(160, 62, 34, t / 1000.0f);
    text("LEVEL UP!", 160, 112, &fonts::Font4, rainbow(t));
    char s[48];
    snprintf(s, sizeof(s), "CAT5 LEVEL %d  -  %s", L, rankOf(L));
    text(s, 160, 146, &fonts::Font2, C_WHITE);
    text("UNLOCKED:", 160, 172, &fonts::Font0, C_GREY);
    text(UNLOCKS[L], 160, 186, &fonts::Font2, C_YELLOW);
    if (t > 1200 && (t / 400) % 2) text("press a button", 160, 222, &fonts::Font0, C_GREY);
    cv.pushSprite(0, 0);
    if (arcadePoll() && t > 1200) break;
    if (t > 9000) break;
  }
  leds::theme(was);
  arcadeWaitRelease();
}

}  // namespace

// ---------- for the menu and the games ----------
void profileBegin() {
  pp.begin("cat5", false);
  xp = pp.getInt("xp", 0);
  shownLevel = pp.getInt("shown", 1);
  colourSel = pp.getInt("colour", 0);
  if (colourSel < 0 || colourSel >= N_COLOURS || COLOURS[colourSel].level > levelOf(xp)) colourSel = 0;
  tickT = millis();
}

void profileSave() {
  if (unsavedXp) { pp.putInt("xp", xp); unsavedXp = 0; }
}

int profileLevel() { return levelOf(xp); }

void profileCheckLevelUp() {
  int L = levelOf(xp);
  if (L <= shownLevel) return;
  profileSave();
  while (shownLevel < L) showLevelUp(++shownLevel);  // one screen for every level gained
  pp.putInt("shown", shownLevel);
}

void profileXP(int n) {
  if (n <= 0) return;
  xp += n;
  unsavedXp += n;
  profileSave();
  profileCheckLevelUp();
}

// Called every frame. Playing time counts too, but quietly: the LEVEL UP screen
// waits for a calm moment (the menu, or the next delivery, finish or order).
void profileTick(bool active) {
  uint32_t now = millis();
  uint32_t d = now - tickT;
  tickT = now;
  if (!active || d > 1000) return;
  playMs += d;
  if (playMs >= 20000) {
    playMs -= 20000;
    xp++;
    if (++unsavedXp >= 15) profileSave();  // every five minutes, to go easy on the memory chip
  }
}

int perkJalopyMoney() { return 10 * steps(profileLevel(), {3, 8, 13, 17, 21, 28, 34}); }
int perkCourierPct() { return 10 * steps(profileLevel(), {4, 9, 14, 18, 22, 29, 35}); }
int perkPanicPct() { return 10 * steps(profileLevel(), {6, 11, 19, 23, 31}); }
int perkPanicTip() { return profileLevel() >= 38 ? 4 : profileLevel() >= 15 ? 2 : 0; }
int perkAirPct() { return 10 * steps(profileLevel(), {27, 32, 36, 39}); }
bool perkCometLights() { return profileLevel() >= 5; }
bool perkPartyCats() { return profileLevel() >= 10; }

void profileColours(uint16_t& back, uint16_t& panel, uint16_t& accent) {
  const Colours& c = COLOURS[colourSel];
  back = c.back; panel = c.panel;
  accent = c.anim == 2 ? rainbow(millis() * 4) : c.anim == 1 ? rainbow(millis()) : c.accent;
}

// one line per game about how far the player is; slot 0 courier, 1 jalopy, 2 jalopy 3D, 3 pan panic, 4-11 the small games
void profileStatus(int slot, const char* line) {
  char key[4] = {'s', 't', (char)('0' + slot), 0};
  if (pp.getString(key, "") != line) pp.putString(key, line);
}

String profileSummary(bool full) {
  int L = profileLevel();
  String s = String(full ? "The player is" : "You are") + " CAT5 level " + String(L) + " of " + String(MAX_LEVEL) +
             " (rank " + rankOf(L) + ") with " + String(xp) + " XP";
  if (L < MAX_LEVEL)
    s += "; level " + String(L + 1) + " comes at " + String(needFor(L + 1)) + " XP and unlocks: " + UNLOCKS[L + 1];
  s += ". ";
  static const char* const names[15] = {"Star Courier", "Junk Jalopy", "Junk Jalopy 3D", "Pan Panic", "Cat Dash",
                                        "Brick Bopper", "Moon Mail", "Cat Catch", "Wiggle Worm", "Copy Cat", "Troll Town", "Gravity Cat", "Bread Cat Simulator",
                                        "Cat-Airlines", "Sneaky Paws"};
  for (int i = 0; i < 15; i++) {
    char key[4] = {'s', 't', (char)('0' + i), 0};
    String st = pp.getString(key, "");
    s += String(names[i]) + ": " + (st.length() ? st : String("not played yet")) + ". ";
  }
  if (full) {
    s += "XP comes from playing (1 per 20 seconds), deliveries, finished levels, cooked orders and questions "
         "to Cat AI. Unlocks by level: ";
    for (int i = 2; i <= MAX_LEVEL; i++) s += String(i) + " " + UNLOCKS[i] + "; ";
  }
  return s;
}

// ---------- the MY CAT5 screen ----------
namespace mycat {

int scroll = 0;
uint32_t frameNo = 0;
bool step(m5::Button_Class& b) { return b.wasPressed() || (b.pressedFor(350) && frameNo % 3 == 0); }

void setup() { scroll = constrain(profileLevel() - 3, 0, MAX_LEVEL - 6); }

void nextColour(int dir) {
  int L = profileLevel();
  for (int i = 0; i < N_COLOURS; i++) {
    colourSel = (colourSel + dir + N_COLOURS) % N_COLOURS;
    if (COLOURS[colourSel].level <= L) break;
  }
  pp.putInt("colour", colourSel);
  M5.Speaker.tone(700 + colourSel * 60, 30);
}

void loop() {
  frameNo++;
  arcadeUpdate();
  profileCheckLevelUp();
  leds::level(0.3f);
  if (step(M5.BtnA) || step(pad::Up)) scroll = max(0, scroll - 1);
  if (step(M5.BtnC) || step(pad::Down)) scroll = min(MAX_LEVEL - 6, scroll + 1);
  if (M5.BtnB.wasPressed() || pad::Right.wasPressed() || pad::A.wasPressed()) nextColour(1);
  if (pad::Left.wasPressed()) nextColour(-1);

  uint16_t back, panel, accent;
  profileColours(back, panel, accent);
  int L = profileLevel();
  cv.fillRect(0, 0, W, H, back);
  cv.fillRect(0, 0, W, 62, C_BLACK);
  drawNeonCat(34, 32, 22, frameNo * 0.04f);
  char s[64];
  snprintf(s, sizeof(s), "CAT5 LEVEL %d", L);
  text(s, 72, 4, &fonts::Font4, accent, textdatum_t::top_left);
  text(rankOf(L), 74, 30, &fonts::Font2, C_WHITE, textdatum_t::top_left);
  // the XP bar
  int lo = needFor(L), hi = L < MAX_LEVEL ? needFor(L + 1) : lo + 1;
  cv.drawRoundRect(72, 48, 180, 10, 4, C_GREY);
  cv.fillRoundRect(74, 50, (int)(176.0f * constrain(xp - lo, 0, hi - lo) / (hi - lo)), 6, 3, accent);
  if (L < MAX_LEVEL) snprintf(s, sizeof(s), "%d / %d XP", xp, hi);
  else snprintf(s, sizeof(s), "%d XP  MAX", xp);
  text(s, 314, 49, &fonts::Font0, C_WHITE, textdatum_t::top_right);

  for (int i = 0; i < 6; i++) {  // six unlock rows
    int lv = scroll + 2 + i;
    if (lv > MAX_LEVEL) break;
    int y = 66 + i * 22;
    bool got = lv <= L, next = lv == L + 1;
    cv.fillRoundRect(6, y, 308, 20, 5, got ? panel : C_DARK);
    if (next && (frameNo / 10) % 2) cv.drawRoundRect(6, y, 308, 20, 5, accent);
    snprintf(s, sizeof(s), "%d", lv);
    text(s, 22, y + 3, &fonts::Font2, got ? accent : C_GREY);
    text(UNLOCKS[lv], 42, y + 3, &fonts::Font2, got ? C_WHITE : C_GREY, textdatum_t::top_left);
    if (got) cv.fillCircle(302, y + 10, 4, C_GREEN);
  }
  snprintf(s, sizeof(s), "menu colour: %s", COLOURS[colourSel].name);
  text(s, 160, 204, &fonts::Font0, C_CYAN);
  cv.fillRect(0, 220, W, 20, panel);
  const char* h[3] = {"UP", "COLOUR", "DOWN"};
  for (int i = 0; i < 3; i++) {
    cv.fillRoundRect(64 + i * 96 - 40, 222, 80, 16, 5, C_DARK);
    text(h[i], 64 + i * 96, 226, &fonts::Font0, C_WHITE);
  }
  cv.pushSprite(0, 0);
}

}  // namespace mycat

const Game GAME_PROFILE = {mycat::setup, mycat::loop, nullptr};
