// PAN PANIC - a short-order cooking game for M5Stack
// Heat: Angle unit (knob) or buttons A / C.  Action: button B.
// Salt: shake the M5 (or tap A / C).  Flip: button B (or flick the M5 upward).
// Shaking and flicking are off when GYROSCOPE is switched off in the menu.

#include "common.h"
#include <Preferences.h>

namespace panic {

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

static const uint16_t C_BLACK = rgb(0, 0, 0);
static const uint16_t C_WHITE = rgb(255, 255, 255);
static const uint16_t C_GREY = rgb(140, 140, 150);
static const uint16_t C_DARK = rgb(40, 40, 52);
static const uint16_t C_PANEL = rgb(24, 22, 30);
static const uint16_t C_EDGE = rgb(90, 90, 110);
static const uint16_t C_GREEN = rgb(60, 220, 90);
static const uint16_t C_RED = rgb(235, 50, 40);
static const uint16_t C_YELLOW = rgb(255, 220, 40);
static const uint16_t C_ORANGE = rgb(255, 140, 30);
static const uint16_t C_BLUE = rgb(60, 120, 230);
static const uint16_t C_WALL = rgb(236, 222, 190);
static const uint16_t C_TILE = rgb(214, 198, 164);
static const uint16_t C_COUNTER = rgb(120, 84, 56);
static const uint16_t C_BOARD = rgb(205, 160, 100);
static const uint16_t C_BOARDD = rgb(150, 105, 60);
static const uint16_t C_STOVE = rgb(52, 54, 62);
static const uint16_t C_STOVED = rgb(30, 30, 36);
static const uint16_t C_PAN = rgb(44, 44, 50);
static const uint16_t C_PANRIM = rgb(96, 96, 106);
static const uint16_t C_STEEL = rgb(170, 176, 188);
static const uint16_t C_STEELD = rgb(110, 116, 130);
static const uint16_t C_BURNT = rgb(30, 22, 18);

Preferences prefs;

const int W = 320, H = 240;

// ---------- recipes ----------
enum StepType : uint8_t { CHOP, FRY, BOIL, SEASON };

struct ChopItem {
  const char* name;
  uint16_t skin, inner;
  uint8_t shape;  // 0 = tapered (carrot), 1 = round, 2 = long oval
  uint8_t width;  // length on the board, pixels
  uint8_t cuts;
};
enum : uint8_t { CH_TOMATO, CH_CARROT, CH_ONION, CH_LETTUCE, CH_PEPPER };
const ChopItem CHOPS[] = {
  {"tomato",  rgb(225, 45, 40),   rgb(250, 120, 100), 1, 110, 6},
  {"carrot",  rgb(245, 130, 30),  rgb(255, 180, 90),  0, 200, 9},
  {"onion",   rgb(190, 120, 170), rgb(245, 230, 245), 1, 100, 7},
  {"lettuce", rgb(70, 170, 60),   rgb(170, 230, 130), 1, 130, 6},
  {"pepper",  rgb(60, 160, 60),   rgb(190, 235, 150), 2, 160, 8},
};

struct FryItem {
  const char* name;
  float hot;    // top of the ideal pan temperature band; hotter than this scorches
  float dur;    // seconds per side at ideal temperature
  uint8_t sides;
  uint16_t raw, cooked;
};
enum : uint8_t { F_EGG, F_PANCAKE, F_STEAK, F_PATTY, F_VEG, F_FISH };
const FryItem FRYS[] = {
  {"egg",     0.55f, 7.0f, 1, rgb(205, 205, 180), rgb(255, 255, 255)},
  {"pancake", 0.65f, 6.0f, 2, rgb(250, 232, 170), rgb(215, 140, 50)},
  {"steak",   0.90f, 6.5f, 2, rgb(205, 50, 60),   rgb(120, 66, 36)},
  {"patty",   0.80f, 6.0f, 2, rgb(225, 115, 115), rgb(112, 62, 32)},
  {"veggies", 0.85f, 5.0f, 2, rgb(255, 255, 255), rgb(150, 100, 50)},
  {"fish",    0.60f, 6.0f, 2, rgb(175, 195, 215), rgb(238, 200, 135)},
};

struct BoilItem {
  const char* name;
  uint16_t water;
  float dur;  // seconds needed inside the simmer band
};
enum : uint8_t { B_SOUP, B_PASTA };
const BoilItem BOILS[] = {
  {"soup",  rgb(230, 140, 50),  8.0f},
  {"pasta", rgb(120, 170, 220), 9.0f},
};

enum : uint8_t { D_EGG, D_SALAD, D_PANCAKE, D_SOUP, D_BURGER, D_STEAK, D_PASTA, D_FISH, D_STIRFRY };

struct Step { uint8_t type, item; };
struct Recipe {
  const char* name;
  uint8_t dish, price, unlock, n;
  Step steps[4];
};
const Recipe RECIPES[] = {
  {"Fried Egg",    D_EGG,     8,  1, 1, {{FRY, F_EGG}}},
  {"Garden Salad", D_SALAD,   10, 1, 3, {{CHOP, CH_LETTUCE}, {CHOP, CH_TOMATO}, {SEASON, 0}}},
  {"Pancakes",     D_PANCAKE, 10, 1, 1, {{FRY, F_PANCAKE}}},
  {"Veggie Soup",  D_SOUP,    14, 2, 3, {{CHOP, CH_CARROT}, {BOIL, B_SOUP}, {SEASON, 0}}},
  {"Burger",       D_BURGER,  16, 2, 2, {{CHOP, CH_ONION}, {FRY, F_PATTY}}},
  {"Steak",        D_STEAK,   18, 3, 2, {{FRY, F_STEAK}, {SEASON, 0}}},
  {"Tomato Pasta", D_PASTA,   18, 3, 3, {{CHOP, CH_TOMATO}, {BOIL, B_PASTA}, {SEASON, 0}}},
  {"Grilled Fish", D_FISH,    20, 4, 3, {{CHOP, CH_PEPPER}, {FRY, F_FISH}, {SEASON, 0}}},
  {"Stir Fry",     D_STIRFRY, 24, 5, 4, {{CHOP, CH_CARROT}, {CHOP, CH_PEPPER}, {FRY, F_VEG}, {SEASON, 0}}},
};
const int N_RECIPES = sizeof(RECIPES) / sizeof(RECIPES[0]);

// ---------- input: heat knob (Angle unit) ----------
int candPin[4];
int candMin[4], candMax[4];
int nCand = 0, activeCand = 0;
float knob = 0;         // smoothed knob position 0..1
float knobRef = 0;      // knob position when the buttons last took over
bool knobMode = false;  // true once the knob has really been turned
float heat = 0.3f;      // burner setting 0..1

void addCand(int8_t p) {
  if (p < 0 || nCand >= 4) return;
  if (digitalPinToAnalogChannel(p) < 0) return;
  for (int i = 0; i < nCand; i++)
    if (candPin[i] == p) return;
  candPin[nCand] = p;
  candMin[nCand] = 4095;
  candMax[nCand] = 0;
  nCand++;
}

void setupKnob() {
  addCand(M5.getPin(m5::pin_name_t::port_c_pin1));
  addCand(M5.getPin(m5::pin_name_t::port_b_pin1));
  analogReadResolution(12);
}

void readKnob() {
  if (nCand == 0) return;
  // watch every candidate pin and follow the one that actually moves
  for (int i = 0; i < nCand; i++) {
    int v = analogRead(candPin[i]);
    if (v < candMin[i]) candMin[i] = v;
    if (v > candMax[i]) candMax[i] = v;
  }
  int best = activeCand;
  int bestRange = candMax[activeCand] - candMin[activeCand];
  for (int i = 0; i < nCand; i++) {
    int r = candMax[i] - candMin[i];
    if (r > bestRange + 600) { best = i; bestRange = r; }
  }
  activeCand = best;
  float t = (analogRead(candPin[activeCand]) - 120) / 3500.0f;
  t = constrain(t, 0.0f, 1.0f);
  knob += (t - knob) * 0.3f;
}

// buttons A/C nudge the heat; turning the knob takes over again
void updateHeat(float dt) {
  bool a = M5.BtnA.isPressed() || pad::Left.isPressed() || pad::Down.isPressed();
  bool c = M5.BtnC.isPressed() || pad::Right.isPressed() || pad::Up.isPressed();
  if (a || c) {
    knobMode = false;
    knobRef = knob;
    heat += ((c ? 1.0f : 0.0f) - (a ? 1.0f : 0.0f)) * 0.8f * dt;
  } else if (!knobMode && nCand > 0 && fabsf(knob - knobRef) > 0.15f) {
    knobMode = true;
  }
  if (knobMode) heat = knob;
  heat = constrain(heat, 0.0f, 1.0f);
}

// ---------- input: motion sensor ----------
bool imuOk = false;  // there is a motion sensor, and it is not switched off in the menu (GYROSCOPE)
float jerk = 0;  // how hard the M5 is being shaken, in g

void readImu() {
  if (!imuOk) { jerk = 0; return; }
  float ax, ay, az;
  M5.Imu.update();
  M5.Imu.getAccel(&ax, &ay, &az);
  jerk = fabsf(sqrtf(ax * ax + ay * ay + az * az) - 1.0f);
}

// ---------- game state ----------
enum State { TITLE, DAYINTRO, ORDER, COOK, RESULT, DAYEND, GAMEOVER };
State state = TITLE;
float stateT = 0;

int day = 1, coins = 0, hearts = 3, bestCoins = 0, bestDay = 0;
int ordersLeft = 0, ordersTotal = 0, dayCoins = 0, served = 0;
int cur = 0, lastRecipe = -1, newRecipe = -1;
int stepIdx = 0;
float stepQ[4];
float stepT = 0, timeLeft = 0, timeMax = 1;
float bannerT = 0;
const char* banner = "";
float flash = 0;
int stars = 0, pay = 0;
bool timedOut = false;
uint8_t custSkin = 0, custHair = 0, custShirt = 0;
uint32_t frameNo = 0;

// chopping
int chopN = 0, chopDone = 0, lastBtn = -1;
float chopAnim = 0;
// frying / boiling
float temp = 0;
int side = 0;
float done[2];
float fryQ = 0, charAmt = 0, flipT = 0, flickCool = 0;
bool beeped = false, warned = false;
float foam = 0, prog = 0, phase = 0, bandLo = 0, bandHi = 0;
int spills = 0;
// seasoning
float salt = 0, saltLo = 0, saltHi = 0;

float frand(float a, float b) { return a + (b - a) * (random(10000) / 10000.0f); }
float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

const Recipe& R() { return RECIPES[cur]; }
const Step& S() { return RECIPES[cur].steps[stepIdx]; }

// ---------- particles (steam, smoke, salt) ----------
struct Part { float x, y, vx, vy, life, max; uint8_t kind; };
const int N_PARTS = 36;
Part parts[N_PARTS];

void clearParts() { for (auto& p : parts) p.life = 0; }

void spawn(uint8_t kind, float x, float y, float vx, float vy, float life) {
  for (auto& p : parts) {
    if (p.life > 0) continue;
    p = {x, y, vx, vy, life, life, kind};
    return;
  }
}

void updateParts(float dt) {
  for (auto& p : parts) {
    if (p.life <= 0) continue;
    p.life -= dt;
    if (p.kind == 2) p.vy += 400 * dt;
    p.x += p.vx * dt;
    p.y += p.vy * dt;
  }
}

void drawParts() {
  for (auto& p : parts) {
    if (p.life <= 0) continue;
    float age = 1 - p.life / p.max;
    if (p.kind == 0) cv.drawCircle((int)p.x, (int)p.y, 2 + (int)(age * 6), C_WHITE);
    else if (p.kind == 1) cv.fillCircle((int)p.x, (int)p.y, 3 + (int)(age * 7), rgb(70, 70, 76));
    else cv.fillRect((int)p.x, (int)p.y, 2, 2, C_WHITE);
  }
}

// ---------- save ----------
void saveBest() {
  char line[100];  // for Cat AI
  snprintf(line, sizeof(line), "best run reached day %d with $%d; last seen on day %d with %d hearts",
           max(bestDay, day), max(bestCoins, coins), day, hearts);
  profileStatus(3, line);
  bool ch = false;
  if (coins > bestCoins) { bestCoins = coins; ch = true; }
  if (day > bestDay) { bestDay = day; ch = true; }
  if (ch) {
    prefs.putInt("coins", bestCoins);
    prefs.putInt("day", bestDay);
  }
}

// ---------- flow ----------
float stepPar(const Step& s) {
  switch (s.type) {
    case CHOP: return CHOPS[s.item].cuts * 0.3f + 2.5f;
    case FRY: return FRYS[s.item].sides * FRYS[s.item].dur + 3.0f;
    case BOIL: return BOILS[s.item].dur + 5.0f;
    default: return 5.0f;
  }
}

void startStep() {
  const Step& s = S();
  stepT = 0;
  bannerT = 0;
  clearParts();
  knobRef = knob;
  if (!knobMode) heat = 0.3f;
  temp = 0.25f;
  switch (s.type) {
    case CHOP:
      chopN = CHOPS[s.item].cuts + min(day - 1, 4);
      chopDone = 0; lastBtn = -1; chopAnim = 0;
      break;
    case FRY:
      side = 0; done[0] = done[1] = 0;
      fryQ = 0; charAmt = 0; flipT = 0; flickCool = 0;
      beeped = warned = false;
      break;
    case BOIL:
      foam = 0; prog = 0; spills = 0; phase = frand(0, 6.28f);
      break;
    case SEASON:
      salt = 0;
      saltLo = frand(0.38f, 0.68f);
      saltHi = saltLo + 0.17f;
      break;
  }
}

void finishStep(float q, const char* msg = nullptr) {
  q = clamp01(q);
  stepQ[stepIdx] = q;
  if (msg) banner = msg;
  else banner = q >= 0.85f ? "PERFECT!" : q >= 0.6f ? "GOOD!" : q >= 0.35f ? "OK..." : "OOPS!";
  bannerT = 1.1f;
  if (q >= 0.6f) M5.Speaker.tone(1320, 120); else M5.Speaker.tone(300, 200);
}

void nextOrder() {
  int unlocked = 0;
  for (int i = 0; i < N_RECIPES; i++)
    if (RECIPES[i].unlock <= day) unlocked++;
  do {
    cur = random(unlocked);
  } while (unlocked > 1 && cur == lastRecipe);
  // the day's new recipe is always the first order
  if (newRecipe >= 0 && ordersLeft == ordersTotal) cur = newRecipe;
  lastRecipe = cur;
  custSkin = random(4); custHair = random(4); custShirt = random(5);
  state = ORDER; stateT = 0;
}

void startDay() {
  ordersTotal = min(3 + day, 8);
  ordersLeft = ordersTotal;
  dayCoins = 0;
  served = 0;
  newRecipe = -1;
  for (int i = 0; i < N_RECIPES; i++)
    if (RECIPES[i].unlock == day && day > 1) newRecipe = i;
  state = DAYINTRO; stateT = 0;
  M5.Speaker.tone(880, 100);
}

void newGame() {
  day = 1; coins = 0; hearts = 3; lastRecipe = -1;
  startDay();
}

void startCooking() {
  float par = 0;
  for (int i = 0; i < R().n; i++) par += stepPar(R().steps[i]);
  float scale = max(0.6f, 1.0f - 0.06f * (day - 1));
  timeMax = (par * 2.0f * scale + 4.0f) * (100 + perkPanicPct()) / 100;  // your CAT5 level gives more time
  timeLeft = timeMax;
  stepIdx = 0;
  state = COOK; stateT = 0;
  startStep();
}

void finishDish() {
  float q = 0;
  for (int i = 0; i < R().n; i++) q += stepQ[i];
  q /= R().n;
  stars = q >= 0.85f ? 3 : q >= 0.6f ? 2 : q >= 0.35f ? 1 : 0;
  pay = (R().price * stars + 2) / 3;
  if (stars >= 2) pay += (int)(R().price * 0.3f * (timeLeft / timeMax) + 0.5f);  // speed tip
  if (stars >= 1) pay += perkPanicTip();
  profileXP(4 + stars * 4);
  coins += pay; dayCoins += pay;
  timedOut = false;
  if (stars == 0) hearts--; else served++;
  state = RESULT; stateT = 0;
  if (stars >= 2) M5.Speaker.tone(1568, 250); else M5.Speaker.tone(220, 300);
}

void failDish() {
  stars = 0; pay = 0; timedOut = true;
  hearts--;
  state = RESULT; stateT = 0;
  M5.Speaker.tone(180, 500);
}

// ---------- step logic ----------
void updateChop(float dt) {
  if (chopAnim > 0) chopAnim -= dt / 0.12f;
  int b = -1;
  if (M5.BtnA.wasPressed() || pad::Left.wasPressed() || pad::B.wasPressed()) b = 0;
  else if (M5.BtnC.wasPressed() || pad::Right.wasPressed() || pad::A.wasPressed()) b = 1;
  if (b < 0) return;
  if (b == lastBtn) { M5.Speaker.tone(160, 40); return; }  // must alternate A and C
  lastBtn = b;
  chopDone++;
  chopAnim = 1;
  M5.Speaker.tone(b ? 620 : 520, 25);
  if (chopDone >= chopN) {
    float par = chopN * 0.3f + 1.0f;
    finishStep(1.0f - (stepT - par) / (par * 1.6f));
  }
}

float sideScore(float d) {
  if (d < 0.8f) return clamp01(1 - (0.8f - d) / 0.4f);
  if (d <= 1.0f) return 1;
  return clamp01(1 - (d - 1.0f) / 0.25f);
}

void sideDone(bool burnt) {
  const FryItem& f = FRYS[S().item];
  bool raw = done[side] < 0.5f;
  fryQ += burnt ? 0 : sideScore(done[side]);
  if (side + 1 < f.sides) {
    side++;
    flipT = 0.4f;
    flickCool = 0.8f;
    beeped = warned = false;
    M5.Speaker.tone(burnt ? 200 : 700, burnt ? 200 : 50);
    if (burnt) flash = 0.3f;
  } else {
    float q = fryQ / f.sides - min(charAmt, 0.4f);
    finishStep(q, burnt ? "BURNT!" : charAmt > 0.25f ? "SCORCHED!" : raw ? "STILL RAW!" : nullptr);
  }
}

void updateFry(float dt) {
  const FryItem& f = FRYS[S().item];
  updateHeat(dt);
  temp += (heat - temp) * min(1.0f, dt * 1.5f);
  if (flickCool > 0) flickCool -= dt;
  if (flipT > 0) { flipT -= dt; return; }

  float rate = max(0.0f, (temp - 0.15f) / (f.hot - 0.15f)) / f.dur;
  done[side] += rate * dt;
  bool tooHot = temp > f.hot + 0.04f;
  if (tooHot) charAmt += (temp - f.hot) * dt * 0.35f;

  if (temp > 0.3f && random(100) < (int)(temp * 30))
    spawn((tooHot || done[side] > 1.05f) ? 1 : 0, 108 + frand(-34, 34), 118 + frand(-22, 22),
          frand(-8, 8), frand(-45, -25), 0.8f);

  if (!beeped && done[side] >= 0.8f) { beeped = true; M5.Speaker.tone(1568, 70); }
  if (!warned && done[side] >= 1.0f) { warned = true; M5.Speaker.tone(420, 120); }

  if (done[side] >= 1.3f) { sideDone(true); return; }
  bool flick = imuOk && jerk > 0.9f && flickCool <= 0 && side + 1 < f.sides && done[side] > 0.5f;
  if (okPressed() || flick) sideDone(false);
}

void updateBoil(float dt) {
  const BoilItem& b = BOILS[S().item];
  updateHeat(dt);
  temp += (heat - temp) * min(1.0f, dt * 1.2f);
  // the simmer band wanders, so you have to keep chasing it with the heat
  float c = 0.55f + 0.2f * sinf(stepT * 0.45f + phase) + 0.07f * sinf(stepT * 1.4f + phase * 2);
  bandLo = c - 0.1f;
  bandHi = c + 0.1f;
  if (temp >= bandLo && temp <= bandHi) prog += dt / b.dur;
  if (temp > bandHi) foam += (0.25f + (temp - bandHi) * 3.0f) * dt * 0.9f;
  else foam -= dt * 0.35f;
  if (foam < 0) foam = 0;
  if (foam >= 1) {
    spills++;
    foam = 0.3f;
    flash = 0.3f;
    M5.Speaker.tone(200, 250);
  }
  if (temp > 0.35f && random(100) < (int)(temp * 25))
    spawn(0, 110 + frand(-40, 40), 92, frand(-6, 6), frand(-40, -22), 0.9f);
  if (prog >= 1) {
    float q = (b.dur + 3.5f) / stepT - 0.25f * spills;
    finishStep(q, spills > 1 ? "BOILED OVER!" : nullptr);
  }
}

void updateSeason(float dt) {
  float add = 0;
  if (imuOk && jerk > 0.3f) add += min(jerk, 2.0f) * dt * 0.3f;
  if (M5.BtnA.wasPressed() || M5.BtnC.wasPressed() || pad::B.wasPressed() || pad::Left.wasPressed() || pad::Right.wasPressed()) add += 0.05f;
  if (add > 0) {
    salt += add;
    for (int i = 0; i < 3; i++)
      spawn(2, 112 + frand(-10, 10), 92, frand(-30, 30), frand(20, 80), 0.45f);
    if (frameNo % 3 == 0) M5.Speaker.tone(2400 + random(600), 12);
  }
  if (salt >= 1) { flash = 0.3f; finishStep(0, "TOO SALTY!"); return; }
  if (okPressed() && stepT > 0.3f) {
    float q = 1;
    if (salt < saltLo) q = 1 - (saltLo - salt) / 0.3f;
    else if (salt > saltHi) q = 1 - (salt - saltHi) / 0.25f;
    finishStep(q, salt < saltLo - 0.2f ? "BLAND!" : nullptr);
  }
}

void updateCook(float dt) {
  updateParts(dt);
  if (bannerT > 0) {
    bannerT -= dt;
    if (bannerT <= 0) {
      stepIdx++;
      if (stepIdx >= R().n) finishDish(); else startStep();
    }
    return;
  }
  stepT += dt;
  timeLeft -= dt;
  if (timeLeft <= 0) { failDish(); return; }
  switch (S().type) {
    case CHOP: updateChop(dt); break;
    case FRY: updateFry(dt); break;
    case BOIL: updateBoil(dt); break;
    case SEASON: updateSeason(dt); break;
  }
}

// ---------- drawing helpers ----------
uint16_t mix(uint16_t a, uint16_t b, float t) {
  t = clamp01(t);
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  int r = ar + (int)((br - ar) * t), g = ag + (int)((bg - ag) * t), bl = ab + (int)((bb - ab) * t);
  return (uint16_t)((r << 11) | (g << 5) | bl);
}

// raw -> cooked -> burnt
uint16_t cookCol(uint16_t raw, uint16_t cooked, float d) {
  if (d <= 1) return mix(raw, cooked, d);
  return mix(cooked, C_BURNT, (d - 1) / 0.3f);
}

void text(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col,
          textdatum_t d = textdatum_t::top_center) {
  cv.setFont(f);
  cv.setTextDatum(d);
  cv.setTextColor(col);
  cv.drawString(s, x, y);
}

void drawStar(int cx, int cy, float r, uint16_t col) {
  int px[10], py[10];
  for (int i = 0; i < 10; i++) {
    float a = -1.5708f + i * 0.62832f;
    float rr = (i % 2) ? r * 0.45f : r;
    px[i] = cx + (int)(cosf(a) * rr);
    py[i] = cy + (int)(sinf(a) * rr);
  }
  for (int i = 0; i < 10; i++)
    cv.fillTriangle(cx, cy, px[i], py[i], px[(i + 1) % 10], py[(i + 1) % 10], col);
}

void drawHeart(int x, int y, uint16_t col) {
  cv.fillCircle(x - 3, y, 3, col);
  cv.fillCircle(x + 3, y, 3, col);
  cv.fillTriangle(x - 6, y + 1, x + 6, y + 1, x, y + 8, col);
}

void drawHud(bool timer) {
  cv.fillRect(0, 0, W, 20, C_PANEL);
  char buf[32];
  snprintf(buf, sizeof(buf), "DAY %d", day);
  text(buf, 6, 2, &fonts::Font2, C_WHITE, textdatum_t::top_left);
  cv.fillCircle(84, 10, 6, C_YELLOW);
  cv.drawCircle(84, 10, 6, C_ORANGE);
  snprintf(buf, sizeof(buf), "%d", coins);
  text(buf, 95, 2, &fonts::Font2, C_YELLOW, textdatum_t::top_left);
  if (state == COOK || state == ORDER || state == RESULT) {
    snprintf(buf, sizeof(buf), "order %d/%d", ordersTotal - ordersLeft + 1, ordersTotal);
    text(buf, 200, 6, &fonts::Font0, C_GREY);
  }
  for (int i = 0; i < 3; i++) drawHeart(272 + i * 17, 7, i < hearts ? C_RED : C_DARK);
  cv.fillRect(0, 20, W, 6, C_BLACK);
  if (timer) {
    float f = clamp01(timeLeft / timeMax);
    uint16_t c = f > 0.5f ? C_GREEN : f > 0.25f ? C_YELLOW : C_RED;
    if (f < 0.25f && (frameNo / 4) % 2) c = C_WHITE;
    cv.fillRect(0, 21, (int)(W * f), 4, c);
  }
}

// labels above the three buttons; `hi` highlights one of them
void drawHints(const char* a, const char* b, const char* c, int hi = -1) {
  cv.fillRect(0, 220, W, 20, C_PANEL);
  const char* s[3] = {a, b, c};
  const int xs[3] = {64, 160, 256};
  for (int i = 0; i < 3; i++) {
    if (!s[i]) continue;
    bool on = hi == i;
    cv.fillRoundRect(xs[i] - 40, 222, 80, 16, 5, on ? C_YELLOW : C_DARK);
    text(s[i], xs[i], 226, &fonts::Font0, on ? C_BLACK : C_WHITE);
  }
}

// vertical gauge with a low / ideal / high zone and a pointer
void drawGauge(int x, const char* label, float v, float lo, float hi,
               uint16_t cLow, uint16_t cMid, uint16_t cHigh) {
  const int y = 60, h = 128, w = 18;
  lo = clamp01(lo); hi = clamp01(hi);
  cv.fillRect(x - 2, y - 2, w + 4, h + 4, C_BLACK);
  int yLo = y + h - (int)(lo * h), yHi = y + h - (int)(hi * h);
  cv.fillRect(x, y, w, yHi - y, cHigh);
  cv.fillRect(x, yHi, w, yLo - yHi, cMid);
  cv.fillRect(x, yLo, w, y + h - yLo, cLow);
  int ym = y + h - (int)(clamp01(v) * h);
  cv.fillRect(x - 2, ym - 1, w + 4, 3, C_WHITE);
  cv.fillTriangle(x - 13, ym - 6, x - 13, ym + 6, x - 3, ym, C_WHITE);
  cv.drawTriangle(x - 13, ym - 6, x - 13, ym + 6, x - 3, ym, C_BLACK);
  cv.fillRect(x - 14, y - 15, w + 28, 11, C_BLACK);
  text(label, x + w / 2, y - 13, &fonts::Font0, C_WHITE);
}

void drawKitchenWall() {
  cv.fillRect(0, 26, W, 194, C_WALL);
  for (int x = 0; x < W; x += 40) cv.drawFastVLine(x, 26, 80, C_TILE);
  for (int y = 46; y < 106; y += 40) cv.drawFastHLine(0, y, W, C_TILE);
  cv.fillRect(0, 106, W, 114, C_COUNTER);
  cv.fillRect(0, 106, W, 4, rgb(160, 120, 84));
}

void drawStoveTop() {
  cv.fillRect(0, 26, W, 194, C_STOVE);
  cv.fillRect(226, 26, 94, 194, C_STOVED);
  cv.drawFastVLine(226, 26, 194, C_EDGE);
}

uint16_t flameCol(float h) {
  if (h < 0.35f) return C_BLUE;
  if (h < 0.7f) return C_ORANGE;
  return C_YELLOW;
}

// top-down frying pan with gas flames licking out underneath
void drawPan(int cx, int cy, float h) {
  cv.fillCircle(cx, cy, 70, C_STOVED);
  cv.drawCircle(cx, cy, 70, C_EDGE);
  if (h > 0.04f) {
    for (int i = 0; i < 14; i++) {
      float a = i * 0.4488f + (frameNo % 2) * 0.1f;
      int r = 3 + (int)(h * 7) + random(3);
      cv.fillCircle(cx + (int)(cosf(a) * 63), cy + (int)(sinf(a) * 63), r, flameCol(h));
    }
  }
  cv.fillRoundRect(cx + 56, cy - 8, 60, 16, 6, C_DARK);
  cv.drawRoundRect(cx + 56, cy - 8, 60, 16, 6, C_BLACK);
  cv.fillCircle(cx, cy, 62, C_PANRIM);
  cv.fillCircle(cx, cy, 56, C_PAN);
}

int sc(float v, float s) { int r = (int)(v * s); return r < 1 ? 1 : r; }

const int8_t VEGX[10] = {-28, -14, 2, 18, 30, -22, -6, 10, 24, -2};
const int8_t VEGY[10] = {-10, -22, -14, -20, -4, 10, 4, 12, 16, 24};

// food in the pan; sy squashes it vertically (flip animation), d = how cooked it looks
void drawFood(uint8_t kind, int cx, int cy, float sy, float d) {
  const FryItem& f = FRYS[kind];
  uint16_t c = cookCol(f.raw, f.cooked, d);
  uint16_t edge = mix(c, C_BLACK, 0.3f);
  switch (kind) {
    case F_EGG: {
      cv.fillEllipse(cx - 8, cy + 2, 31, sc(25, sy), edge);
      cv.fillEllipse(cx + 13, cy - 6, 25, sc(21, sy), edge);
      cv.fillEllipse(cx + 4, cy + 12, 23, sc(17, sy), edge);
      cv.fillEllipse(cx - 8, cy + 2, 29, sc(23, sy), c);
      cv.fillEllipse(cx + 13, cy - 6, 23, sc(19, sy), c);
      cv.fillEllipse(cx + 4, cy + 12, 21, sc(15, sy), c);
      uint16_t yolk = cookCol(rgb(255, 200, 30), rgb(255, 165, 20), d);
      cv.fillEllipse(cx + 2, cy - 2, 12, sc(12, sy), yolk);
      cv.fillEllipse(cx - 2, cy - 6, 3, sc(3, sy), C_WHITE);
      break;
    }
    case F_PANCAKE:
      cv.fillEllipse(cx, cy, 43, sc(43, sy), edge);
      cv.fillEllipse(cx, cy, 39, sc(39, sy), c);
      cv.fillEllipse(cx - 12, cy - 10, 5, sc(4, sy), edge);
      cv.fillEllipse(cx + 14, cy + 8, 4, sc(3, sy), edge);
      cv.fillEllipse(cx + 6, cy - 20, 3, sc(3, sy), edge);
      break;
    case F_STEAK:
      cv.fillEllipse(cx - 6, cy, 38, sc(28, sy), rgb(240, 225, 200));
      cv.fillEllipse(cx + 14, cy + 4, 28, sc(24, sy), rgb(240, 225, 200));
      cv.fillEllipse(cx - 6, cy, 34, sc(24, sy), c);
      cv.fillEllipse(cx + 14, cy + 4, 24, sc(20, sy), c);
      if (d > 0.4f && sy > 0.7f)
        for (int i = -1; i <= 1; i++) {
          cv.drawLine(cx - 24 + i * 16, cy + 12, cx - 4 + i * 16, cy - 12, edge);
          cv.drawLine(cx - 23 + i * 16, cy + 12, cx - 3 + i * 16, cy - 12, edge);
        }
      break;
    case F_PATTY:
      cv.fillEllipse(cx, cy, 34, sc(34, sy), edge);
      cv.fillEllipse(cx, cy, 31, sc(31, sy), c);
      for (int i = 0; i < 10; i++)
        cv.fillRect(cx + VEGX[i] * 3 / 4, cy + (int)(VEGY[i] * sy * 3 / 4), 2, 2, edge);
      break;
    case F_VEG: {
      static const uint16_t vc[3] = {rgb(245, 130, 30), rgb(70, 170, 60), rgb(225, 45, 40)};
      float lift = (1 - sy) * 26;  // tossed in the air
      for (int i = 0; i < 10; i++) {
        uint16_t pc = d > 1 ? cookCol(vc[i % 3], vc[i % 3], d) : mix(vc[i % 3], f.cooked, d * 0.45f);
        int px = cx + VEGX[i], py = cy + VEGY[i] - (int)(lift * (0.5f + (i % 4) * 0.25f));
        cv.fillRoundRect(px - 7, py - 4, 14, 9, 3, mix(pc, C_BLACK, 0.3f));
        cv.fillRoundRect(px - 6, py - 3, 12, 7, 3, pc);
      }
      break;
    }
    case F_FISH:
      cv.fillTriangle(cx + 28, cy, cx + 52, cy - sc(16, sy), cx + 52, cy + sc(16, sy), edge);
      cv.fillEllipse(cx - 4, cy, 42, sc(19, sy), edge);
      cv.fillEllipse(cx - 4, cy, 39, sc(16, sy), c);
      cv.fillCircle(cx - 30, cy - sc(4, sy), 2, C_BLACK);
      if (sy > 0.7f)
        for (int i = 0; i < 3; i++) cv.drawLine(cx - 12 + i * 12, cy - 8, cx - 6 + i * 12, cy + 8, edge);
      break;
  }
}

// the finished dish on a plate (order ticket, seasoning, result screen)
void drawDish(uint8_t dish, int cx, int cy) {
  cv.fillEllipse(cx, cy + 2, 58, 22, rgb(150, 150, 160));
  cv.fillEllipse(cx, cy, 58, 22, C_WHITE);
  cv.fillEllipse(cx, cy, 44, 15, rgb(222, 224, 234));
  switch (dish) {
    case D_EGG:
      cv.fillEllipse(cx, cy - 2, 30, 11, C_WHITE);
      cv.drawEllipse(cx, cy - 2, 30, 11, C_GREY);
      cv.fillEllipse(cx + 2, cy - 4, 10, 5, rgb(255, 190, 30));
      break;
    case D_SALAD:
      for (int i = 0; i < 8; i++)
        cv.fillCircle(cx + VEGX[i], cy - 6 + VEGY[i] / 4, 9, (i % 2) ? rgb(70, 170, 60) : rgb(130, 210, 90));
      for (int i = 0; i < 5; i++) cv.fillCircle(cx + VEGX[i + 4] * 3 / 4, cy - 10 + VEGY[i] / 5, 4, rgb(225, 45, 40));
      break;
    case D_PANCAKE:
      for (int i = 0; i < 3; i++) {
        cv.fillEllipse(cx, cy - i * 7, 32, 10, rgb(160, 95, 30));
        cv.fillEllipse(cx, cy - 2 - i * 7, 32, 9, rgb(225, 155, 60));
      }
      cv.fillRect(cx - 6, cy - 20, 12, 6, rgb(255, 235, 130));
      break;
    case D_SOUP:
      cv.fillRoundRect(cx - 32, cy - 12, 64, 22, 11, rgb(190, 60, 50));
      cv.fillEllipse(cx, cy - 12, 34, 9, rgb(220, 90, 70));
      cv.fillEllipse(cx, cy - 12, 29, 6, rgb(235, 150, 50));
      cv.fillRect(cx - 12, cy - 14, 4, 3, rgb(70, 170, 60));
      cv.fillRect(cx + 8, cy - 12, 4, 3, rgb(245, 110, 30));
      break;
    case D_BURGER:
      cv.fillRoundRect(cx - 28, cy - 4, 56, 10, 4, rgb(215, 150, 70));
      cv.fillRoundRect(cx - 30, cy - 11, 60, 8, 3, rgb(105, 58, 30));
      cv.fillRect(cx - 31, cy - 14, 62, 4, rgb(90, 190, 70));
      cv.fillRoundRect(cx - 28, cy - 32, 56, 26, 12, rgb(225, 160, 75));
      cv.fillRect(cx - 28, cy - 16, 56, 10, rgb(225, 160, 75));
      cv.fillRect(cx - 31, cy - 9, 62, 3, rgb(90, 190, 70));
      for (int i = 0; i < 4; i++) cv.fillRect(cx - 16 + i * 10, cy - 26 + (i % 2) * 4, 3, 2, C_WHITE);
      break;
    case D_STEAK:
      cv.fillEllipse(cx - 4, cy - 3, 32, 11, rgb(120, 66, 36));
      for (int i = 0; i < 4; i++) cv.drawLine(cx - 26 + i * 12, cy + 2, cx - 16 + i * 12, cy - 8, rgb(60, 30, 16));
      cv.fillCircle(cx + 34, cy - 2, 5, rgb(70, 170, 60));
      break;
    case D_PASTA:
      cv.fillEllipse(cx, cy - 5, 34, 12, rgb(250, 220, 120));
      for (int i = 0; i < 6; i++) cv.drawEllipse(cx - 18 + i * 7, cy - 5, 10, 6, rgb(215, 170, 70));
      cv.fillEllipse(cx, cy - 10, 16, 6, rgb(215, 50, 40));
      cv.fillRect(cx - 2, cy - 14, 5, 3, rgb(70, 170, 60));
      break;
    case D_FISH:
      cv.fillTriangle(cx + 20, cy - 3, cx + 38, cy - 12, cx + 38, cy + 6, rgb(200, 150, 80));
      cv.fillEllipse(cx - 4, cy - 3, 30, 9, rgb(238, 200, 135));
      cv.fillCircle(cx - 24, cy - 5, 2, C_BLACK);
      cv.fillEllipse(cx - 38, cy + 6, 7, 4, rgb(255, 235, 60));
      break;
    case D_STIRFRY: {
      static const uint16_t vc[3] = {rgb(245, 130, 30), rgb(70, 170, 60), rgb(225, 45, 40)};
      for (int i = 0; i < 10; i++)
        cv.fillRoundRect(cx + VEGX[i] - 6, cy - 6 + VEGY[i] / 3 - 3, 12, 7, 3, vc[i % 3]);
      break;
    }
  }
}

// mood: 0 angry, 1 so-so, 2 happy
void drawCustomer(int cx, int cy, int mood) {
  static const uint16_t skin[4] = {rgb(255, 215, 175), rgb(230, 175, 125), rgb(170, 115, 75), rgb(120, 78, 50)};
  static const uint16_t hair[4] = {rgb(50, 34, 24), rgb(200, 150, 50), rgb(160, 60, 30), rgb(90, 90, 100)};
  static const uint16_t shirt[5] = {rgb(60, 120, 230), rgb(220, 70, 70), rgb(70, 170, 100), rgb(170, 90, 200), rgb(240, 160, 40)};
  cv.fillRoundRect(cx - 32, cy + 24, 64, 60, 14, shirt[custShirt]);
  cv.fillRect(cx - 8, cy + 18, 16, 12, skin[custSkin]);
  cv.fillCircle(cx, cy, 26, skin[custSkin]);
  cv.fillEllipse(cx, cy - 19, 25, 11, hair[custHair]);
  cv.fillRect(cx - 26, cy - 18, 5, 14, hair[custHair]);
  cv.fillRect(cx + 21, cy - 18, 5, 14, hair[custHair]);
  cv.fillCircle(cx - 9, cy - 1, 3, C_BLACK);
  cv.fillCircle(cx + 9, cy - 1, 3, C_BLACK);
  if (mood == 2) cv.fillArc(cx, cy + 5, 9, 12, 20, 160, C_BLACK);
  else if (mood == 0) {
    cv.fillArc(cx, cy + 20, 9, 12, 200, 340, C_BLACK);
    cv.drawLine(cx - 14, cy - 9, cx - 5, cy - 6, C_BLACK);
    cv.drawLine(cx + 14, cy - 9, cx + 5, cy - 6, C_BLACK);
  } else cv.fillRect(cx - 8, cy + 12, 16, 3, C_BLACK);
}

void stepLabel(const Step& s, char* buf, size_t n) {
  switch (s.type) {
    case CHOP: snprintf(buf, n, "Chop the %s", CHOPS[s.item].name); break;
    case FRY: snprintf(buf, n, "Fry the %s", FRYS[s.item].name); break;
    case BOIL: snprintf(buf, n, "Simmer the %s", BOILS[s.item].name); break;
    default: snprintf(buf, n, "Season it"); break;
  }
}

// ---------- scenes ----------
float chopProfile(uint8_t shape, float u) {
  float e = 1 - (2 * u - 1) * (2 * u - 1);
  if (e < 0) e = 0;
  switch (shape) {
    case 0: return (9 + 15 * (1 - u)) * (u < 0.03f ? 0.6f : 1.0f);
    case 1: return max(3.0f, 36 * sqrtf(e));
    default: return max(3.0f, 21 * powf(e, 0.3f));
  }
}

void drawChop() {
  const ChopItem& it = CHOPS[S().item];
  drawKitchenWall();
  cv.fillRoundRect(20, 82, 280, 112, 10, C_BOARDD);
  cv.fillRoundRect(20, 78, 280, 112, 10, C_BOARD);
  for (int i = 0; i < 4; i++) cv.drawFastHLine(34, 96 + i * 26, 252, rgb(190, 145, 88));

  int bw = it.width, x0 = 170 - bw / 2, cy = 136, n = chopN;
  float sw = bw / (float)(n + 1);
  bool all = chopDone >= n;
  int cutX = x0 + (int)(chopDone * sw);
  uint16_t hi = mix(it.skin, C_WHITE, 0.35f);
  if (!all) {
    for (int x = cutX; x < x0 + bw; x++) {
      int h = (int)chopProfile(it.shape, (x - x0) / (float)bw);
      cv.drawFastVLine(x, cy - h, 2 * h, it.skin);
      if (h > 5) cv.drawFastVLine(x, cy - h + 2, 3, hi);
    }
    int h = (int)chopProfile(it.shape, (cutX - x0 + 1) / (float)bw);
    if (chopDone > 0) cv.fillEllipse(cutX, cy, 3, h, it.inner);  // the cut face
  }
  int nSlices = all ? n + 1 : chopDone;
  for (int j = 0; j < nSlices; j++) {
    int h = (int)chopProfile(it.shape, (j + 0.5f) / (n + 1));
    int sx = x0 + (int)((j + 0.5f) * sw) - (nSlices - j) * 2 - 6;
    int rx = max((int)(sw / 2) + 1, 5);
    cv.fillEllipse(sx, cy + 3, rx, h, it.skin);
    cv.fillEllipse(sx, cy + 3, max(rx - 2, 2), max(h - 3, 2), it.inner);
  }
  // knife
  if (!all) {
    int kx = x0 + (int)((chopDone + 1) * sw);
    float a = clamp01(chopAnim);
    int by = cy - 44 + (int)(a * 78);
    cv.fillTriangle(kx, by, kx, by - 74, kx + 18, by - 74, C_STEEL);
    cv.drawLine(kx, by, kx, by - 74, C_WHITE);
    cv.drawLine(kx, by, kx + 18, by - 74, C_STEELD);
    cv.fillRoundRect(kx + 2, by - 106, 13, 34, 4, rgb(70, 40, 24));
  }
  char buf[40];
  snprintf(buf, sizeof(buf), "CHOP THE %s!  %d/%d", it.name, min(chopDone, n), n);
  for (char* p = buf; *p; p++) *p = toupper(*p);
  cv.fillRoundRect(40, 30, 240, 22, 6, C_PANEL);
  text(buf, 160, 33, &fonts::Font2, C_WHITE);
  int next = lastBtn < 0 ? -1 : (lastBtn == 0 ? 2 : 0);
  if (lastBtn < 0 && (frameNo / 8) % 2) next = 0;
  drawHints("CHOP", nullptr, "CHOP", all ? -1 : next);
}

void drawFry() {
  const FryItem& f = FRYS[S().item];
  drawStoveTop();
  const int cx = 108, cy = 126;
  drawPan(cx, cy, heat);
  float sy = 1, lift = 0;
  if (flipT > 0) {
    float p = 1 - flipT / 0.4f;
    sy = fabsf(cosf(p * 3.1416f));
    lift = sinf(p * 3.1416f) * 20;
  }
  drawFood(S().item, cx, cy - (int)lift, sy, done[side]);
  drawParts();

  char buf[40];
  snprintf(buf, sizeof(buf), "FRY THE %s", f.name);
  for (char* p = buf; *p; p++) *p = toupper(*p);
  text(buf, 112, 29, &fonts::Font2, C_WHITE);
  if (f.sides > 1) {
    snprintf(buf, sizeof(buf), "side %d of %d", side + 1, (int)f.sides);
    text(buf, 112, 208, &fonts::Font0, C_GREY);
  }
  bool ready = done[side] >= 0.8f && done[side] <= 1.0f;
  if (done[side] > 1.0f && (frameNo / 4) % 2) text("TOO LONG!", 112, 196, &fonts::Font0, C_RED);
  else if (temp > f.hot + 0.04f && (frameNo / 4) % 2) text("TOO HOT!", 112, 196, &fonts::Font0, C_RED);

  drawGauge(246, "HEAT", temp, f.hot - 0.22f, f.hot, C_BLUE, C_GREEN, C_RED);
  drawGauge(290, "DONE", done[side] / 1.3f, 0.8f / 1.3f, 1.0f / 1.3f, C_GREY, C_GREEN, C_RED);
  bool last = side + 1 >= f.sides;
  drawHints("HEAT -", last ? "SERVE" : "FLIP", "HEAT +", ready && (frameNo / 5) % 2 ? 1 : -1);
}

void drawBoil() {
  const BoilItem& b = BOILS[S().item];
  drawStoveTop();
  const int cx = 110;
  // burner flames under the pot
  cv.fillRect(cx - 62, 196, 124, 8, C_STOVED);
  if (heat > 0.04f)
    for (int i = 0; i < 9; i++) {
      int fx = cx - 48 + i * 12, fh = 5 + (int)(heat * 20) + random(5);
      cv.fillTriangle(fx - 5, 197, fx + 5, 197, fx, 197 - fh, flameCol(heat));
    }
  // pot
  cv.fillRoundRect(cx - 78, 104, 20, 10, 4, C_DARK);
  cv.fillRoundRect(cx + 58, 104, 20, 10, 4, C_DARK);
  cv.fillRoundRect(cx - 60, 92, 120, 96, 10, C_STEELD);
  cv.fillRoundRect(cx - 60, 92, 104, 96, 10, C_STEEL);
  cv.fillRect(cx - 50, 100, 8, 78, rgb(215, 220, 230));
  cv.fillEllipse(cx, 92, 62, 16, C_STEELD);
  cv.fillEllipse(cx, 92, 57, 13, b.water);
  // contents
  if (S().item == B_PASTA) {
    for (int i = 0; i < 7; i++) cv.drawEllipse(cx - 36 + i * 12, 92 + (i % 3) * 3 - 3, 9, 4, rgb(250, 225, 130));
  } else {
    for (int i = 0; i < 8; i++)
      cv.fillRect(cx + VEGX[i] * 3 / 2, 90 + VEGY[i] / 4, 6, 4, (i % 2) ? rgb(250, 190, 60) : rgb(70, 150, 60));
  }
  // bubbles
  int nb = (int)(temp * 12);
  for (int i = 0; i < nb; i++) {
    float a = frand(0, 6.28f), r = frand(0, 1);
    cv.drawCircle(cx + (int)(cosf(a) * r * 50), 92 + (int)(sinf(a) * r * 10), 2 + random(3), C_WHITE);
  }
  // foam climbing over the rim
  if (foam > 0.05f) {
    int fr = 3 + (int)(foam * 11);
    for (int i = 0; i < 9; i++)
      cv.fillCircle(cx - 52 + i * 13, 90 - (int)(foam * 10) + (i % 2) * 3, fr, C_WHITE);
    if (foam > 0.75f) {
      cv.fillRoundRect(cx - 62, 92, 7, (int)((foam - 0.7f) * 120), 3, C_WHITE);
      cv.fillRoundRect(cx + 54, 92, 7, (int)((foam - 0.7f) * 90), 3, C_WHITE);
    }
  }
  drawParts();

  char buf[40];
  snprintf(buf, sizeof(buf), "SIMMER THE %s", b.name);
  for (char* p = buf; *p; p++) *p = toupper(*p);
  text(buf, 112, 29, &fonts::Font2, C_WHITE);
  bool in = temp >= bandLo && temp <= bandHi;
  if (foam > 0.5f && (frameNo / 4) % 2) text("BOILING OVER!", 112, 50, &fonts::Font0, C_RED);
  else if (!in) text(temp < bandLo ? "more heat" : "less heat", 112, 50, &fonts::Font0, C_YELLOW);
  else text("keep it in the green", 112, 50, &fonts::Font0, C_GREEN);

  drawGauge(246, "HEAT", temp, bandLo, bandHi, C_BLUE, C_GREEN, C_RED);
  drawGauge(290, "DONE", prog, 0, prog, C_DARK, C_GREEN, C_DARK);
  drawHints("HEAT -", nullptr, "HEAT +");
}

void drawSeason() {
  drawKitchenWall();
  drawDish(R().dish, 112, 172);
  // salt shaker, wobbling when shaken
  int wob = (salt > 0 && jerk > 0.3f) ? (int)random(-4, 5) : 0;
  int sx = 112 + wob, sy = 58 + (wob ? (int)random(-3, 4) : 0);
  cv.fillRoundRect(sx - 14, sy - 26, 28, 44, 6, C_WHITE);
  cv.drawRoundRect(sx - 14, sy - 26, 28, 44, 6, C_GREY);
  cv.fillRoundRect(sx - 15, sy + 14, 30, 14, 5, C_STEEL);
  for (int i = 0; i < 3; i++) cv.fillCircle(sx - 7 + i * 7, sy + 23, 1, C_BLACK);
  text("S", sx, sy - 14, &fonts::Font2, C_GREY);
  drawParts();

  cv.fillRoundRect(16, 30, 196, 22, 6, C_PANEL);
  text("SEASON IT!", 114, 33, &fonts::Font2, C_WHITE);
  cv.fillRect(226, 26, 94, 194, C_STOVED);
  text(imuOk ? "shake the M5" : pad::present ? "tap B" : "tap A or C", 273, 196, &fonts::Font0, C_YELLOW);
  text("stop in green", 273, 207, &fonts::Font0, C_GREY);
  drawGauge(266, "SALT", salt, saltLo, saltHi, C_GREY, C_GREEN, C_RED);
  bool in = salt >= saltLo && salt <= saltHi;
  drawHints("PINCH", "DONE", "PINCH", in && (frameNo / 5) % 2 ? 1 : -1);
}

void drawBanner() {
  cv.fillRoundRect(30, 96, 260, 48, 10, C_PANEL);
  cv.drawRoundRect(30, 96, 260, 48, 10, C_YELLOW);
  float q = stepQ[stepIdx];
  uint16_t c = q >= 0.85f ? C_GREEN : q >= 0.6f ? C_YELLOW : q >= 0.35f ? C_ORANGE : C_RED;
  text(banner, 160, 121, &fonts::Font4, c, textdatum_t::middle_center);
}

void drawOrder() {
  drawKitchenWall();
  drawHud(false);
  drawCustomer(62, 78, 1);
  cv.fillTriangle(104, 80, 124, 68, 124, 92, C_WHITE);
  cv.fillRoundRect(120, 30, 194, 98, 10, C_WHITE);
  text(R().name, 217, 35, &fonts::Font2, C_BLACK);
  drawDish(R().dish, 196, 98);
  char buf[40];
  snprintf(buf, sizeof(buf), "$%d", (int)R().price);
  text(buf, 284, 88, &fonts::Font2, rgb(30, 130, 50));
  cv.fillRoundRect(118, 134, 196, 82, 8, C_PANEL);
  for (int i = 0; i < R().n; i++) {
    char lab[32];
    stepLabel(R().steps[i], lab, sizeof(lab));
    snprintf(buf, sizeof(buf), "%d. %s", i + 1, lab);
    text(buf, 128, 139 + i * 19, &fonts::Font2, C_WHITE, textdatum_t::top_left);
  }
  drawHints(nullptr, "COOK!", nullptr, (frameNo / 8) % 2 ? 1 : -1);
}

void drawResult() {
  drawKitchenWall();
  drawHud(false);
  drawCustomer(62, 78, stars >= 3 ? 2 : stars >= 1 ? 1 : 0);
  cv.fillRoundRect(120, 30, 194, 186, 10, C_PANEL);
  if (timedOut) {
    text("TOO SLOW!", 217, 60, &fonts::Font4, C_RED);
    text("The customer left.", 217, 100, &fonts::Font2, C_WHITE);
    text("-1 heart", 217, 130, &fonts::Font2, C_RED);
  } else {
    text(R().name, 217, 36, &fonts::Font2, C_WHITE);
    drawDish(R().dish, 217, 92);
    for (int i = 0; i < 3; i++) {
      bool on = i < stars && stateT > 0.25f * (i + 1);
      drawStar(177 + i * 40, 140, 16, on ? C_YELLOW : C_DARK);
    }
    static const char* const say[4] = {"Yuck! -1 heart", "It's edible...", "Tasty!", "Delicious!"};
    text(say[stars], 217, 162, &fonts::Font2, stars ? C_WHITE : C_RED);
    char buf[24];
    snprintf(buf, sizeof(buf), "+$%d", pay);
    text(buf, 217, 184, &fonts::Font4, C_YELLOW);
  }
  drawHints(nullptr, "NEXT", nullptr);
}

void drawTitle() {
  cv.fillRect(0, 0, W, H, C_STOVE);
  float h = 0.5f + 0.4f * sinf(stateT * 1.3f);
  drawPan(160, 138, h);
  float p = fmodf(stateT, 3.0f);
  float sy = 1, lift = 0;
  if (p < 0.5f) { sy = fabsf(cosf(p * 6.2832f)); lift = sinf(p * 6.2832f) * 26; }
  drawFood(F_EGG, 160, 138 - (int)lift, sy, 0.9f);
  cv.setTextSize(2);
  text("PAN PANIC", 162, 8, &fonts::Font4, C_BLACK);
  text("PAN PANIC", 160, 6, &fonts::Font4, C_YELLOW);
  cv.setTextSize(1);
  text("cook the orders before the customers walk out", 160, 60, &fonts::Font0, C_WHITE);
  char buf[48];
  if (bestCoins > 0) {
    snprintf(buf, sizeof(buf), "BEST  $%d  (day %d)", bestCoins, bestDay);
    cv.fillRoundRect(84, 200, 152, 16, 5, C_PANEL);
    text(buf, 160, 204, &fonts::Font0, C_YELLOW);
  }
  drawHints("heat -", "START", "heat +", (frameNo / 8) % 2 ? 1 : -1);
}

void drawDayIntro() {
  cv.fillRect(0, 0, W, H, C_PANEL);
  char buf[48];
  snprintf(buf, sizeof(buf), "DAY %d", day);
  cv.setTextSize(2);
  text(buf, 160, 40, &fonts::Font4, C_YELLOW);
  cv.setTextSize(1);
  snprintf(buf, sizeof(buf), "%d hungry customers", ordersTotal);
  text(buf, 160, 104, &fonts::Font2, C_WHITE);
  if (newRecipe >= 0) {
    text("NEW ON THE MENU", 160, 136, &fonts::Font0, C_GREEN);
    text(RECIPES[newRecipe].name, 160, 148, &fonts::Font2, C_GREEN);
    drawDish(RECIPES[newRecipe].dish, 160, 196);
  } else if (day == 1) {
    // the gamepad's keys are not the M5's: there A is "done" and B is the pinch of salt
    text(pad::present ? "Knob or arrows: stove heat" : "Knob or A/C: stove heat", 160, 140, &fonts::Font2, C_GREY);
    text(pad::present ? "A: flip, serve, done" : "B: flip, serve, done", 160, 160, &fonts::Font2, C_GREY);
    text(imuOk ? "Shake the M5: salt" : pad::present ? "Tap B: salt" : "Tap A/C: salt", 160, 180, &fonts::Font2, C_GREY);
  }
}

void drawDayEnd() {
  cv.fillRect(0, 0, W, H, C_PANEL);
  char buf[48];
  snprintf(buf, sizeof(buf), "DAY %d DONE!", day);
  text(buf, 160, 30, &fonts::Font4, C_GREEN);
  snprintf(buf, sizeof(buf), "Served: %d of %d", served, ordersTotal);
  text(buf, 160, 80, &fonts::Font2, C_WHITE);
  snprintf(buf, sizeof(buf), "Earned today: $%d", dayCoins);
  text(buf, 160, 104, &fonts::Font2, C_YELLOW);
  snprintf(buf, sizeof(buf), "Total: $%d", coins);
  text(buf, 160, 128, &fonts::Font2, C_YELLOW);
  for (int i = 0; i < 3; i++) drawHeart(143 + i * 17, 166, i < hearts ? C_RED : C_DARK);
  drawHints(nullptr, "NEXT DAY", nullptr, (frameNo / 8) % 2 ? 1 : -1);
}

void drawGameOver() {
  cv.fillRect(0, 0, W, H, rgb(50, 12, 12));
  text("YOU'RE FIRED!", 160, 34, &fonts::Font4, C_RED);
  text("Too many unhappy customers.", 160, 74, &fonts::Font2, C_WHITE);
  char buf[48];
  snprintf(buf, sizeof(buf), "You earned $%d in %d day%s", coins, day, day == 1 ? "" : "s");
  text(buf, 160, 110, &fonts::Font2, C_YELLOW);
  snprintf(buf, sizeof(buf), "Best: $%d", bestCoins);
  text(buf, 160, 134, &fonts::Font2, C_GREY);
  drawHints(nullptr, "MENU", nullptr);
}

void render() {
  switch (state) {
    case TITLE: drawTitle(); break;
    case DAYINTRO: drawDayIntro(); break;
    case ORDER: drawOrder(); break;
    case COOK:
      switch (S().type) {
        case CHOP: drawChop(); break;
        case FRY: drawFry(); break;
        case BOIL: drawBoil(); break;
        case SEASON: drawSeason(); break;
      }
      drawHud(true);
      if (bannerT > 0) drawBanner();
      break;
    case RESULT: drawResult(); break;
    case DAYEND: drawDayEnd(); break;
    case GAMEOVER: drawGameOver(); break;
  }
  if (flash > 0 && (frameNo % 2)) cv.drawRect(0, 0, W, H, C_RED), cv.drawRect(1, 1, W - 2, H - 2, C_RED);
  cv.pushSprite(0, 0);
}

// ---------- main ----------
void setup() {
  Serial.println("PAN PANIC boot");
  setupKnob();
  imuOk = M5.Imu.isEnabled() && arcadeTiltWanted();  // off: no salt by shaking, no flip by a flick
  prefs.begin("panpanic", false);
  bestCoins = prefs.getInt("coins", 0);
  bestDay = prefs.getInt("day", 0);
  randomSeed(esp_random());

}

void loop() {
  static uint32_t last = millis();
  uint32_t now = millis();
  float dt = min((now - last) / 1000.0f, 0.05f);
  last = now;
  frameNo++;

  arcadeUpdate();
  readKnob();
  readImu();
  leds::level(state == COOK ? 0.15f + 0.85f * heat : 0.15f);
  leds::tint(state == TITLE ? 0 : day - 1);
  if (flash > 0) leds::flash(255, 0, 0);
  stateT += dt;
  if (flash > 0) flash -= dt;

  switch (state) {
    case TITLE:
      updateHeat(dt);
      if (okPressed()) newGame();
      break;
    case DAYINTRO:
      if (stateT > 3.0f || (stateT > 0.4f && okPressed())) nextOrder();
      break;
    case ORDER:
      if (stateT > 0.3f && okPressed()) { M5.Speaker.tone(880, 60); startCooking(); }
      break;
    case COOK:
      updateCook(dt);
      break;
    case RESULT:
      if ((stateT > 0.8f && okPressed()) || stateT > 6.0f) {
        ordersLeft--;
        if (hearts <= 0) {
          saveBest();
          state = GAMEOVER; stateT = 0;
          M5.Speaker.tone(140, 700);
        } else if (ordersLeft <= 0) {
          if (hearts < 3) hearts++;
          saveBest();
          state = DAYEND; stateT = 0;
          profileXP(25);
          leds::flash(0, 255, 60);
          M5.Speaker.tone(1320, 300);
        } else nextOrder();
      }
      break;
    case DAYEND:
      if (stateT > 0.6f && okPressed()) { day++; startDay(); }
      break;
    case GAMEOVER:
      if (stateT > 1.0f && okPressed()) { state = TITLE; stateT = 0; }
      break;
  }
  render();
}

}  // namespace panic

const Game GAME_PANIC = {panic::setup, panic::loop, panic::saveBest};
