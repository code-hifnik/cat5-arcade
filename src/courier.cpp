// STAR COURIER - first-person package delivery game for M5Stack
// Throttle: Angle unit (knob) on Port C.  Steer: buttons A / C.  Start: button B.

#include "common.h"
#include <Preferences.h>

namespace courier {

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

static const uint16_t C_BLACK = rgb(0, 0, 0);
static const uint16_t C_WHITE = rgb(255, 255, 255);
static const uint16_t C_GREY = rgb(130, 130, 140);
static const uint16_t C_DARK = rgb(36, 40, 52);
static const uint16_t C_PANEL = rgb(20, 22, 30);
static const uint16_t C_EDGE = rgb(90, 100, 120);
static const uint16_t C_GREEN = rgb(60, 230, 90);
static const uint16_t C_RED = rgb(240, 50, 40);
static const uint16_t C_YELLOW = rgb(255, 220, 40);
static const uint16_t C_CYAN = rgb(60, 220, 255);
static const uint16_t C_ORANGE = rgb(255, 140, 30);
static const uint16_t C_ROCK = rgb(125, 105, 90);
static const uint16_t C_ROCKD = rgb(70, 58, 50);
static const uint16_t C_ROCKC = rgb(50, 42, 36);

Preferences prefs;

const int W = 320, H = 240;
const float VCX = 160, VCY = 84;   // centre of the cockpit window
const float FOCAL = 160;
const int DASH_Y = 164;

struct Ship {
  const char* name;
  int price;
  float maxSpeed, fuelCap;
  float armor;    // damage multiplier: lower = tougher
  float cooling;  // higher = engines run cooler
  int cargo;      // packages per run = pay multiplier
};
const Ship SHIPS[] = {
  {"Rusty Hauler", 0,    400, 100, 1.00f, 1.0f, 1},  // starter
  {"Pack Mule",    600,  380, 110, 1.00f, 1.0f, 2},  // more packages
  {"Tanker",       800,  400, 230, 0.90f, 1.0f, 1},  // more fuel
  {"Bulwark",      1000, 380, 120, 0.45f, 1.1f, 1},  // more defence
  {"Comet",        1300, 560, 120, 1.00f, 1.6f, 1},  // more speed
  {"Leviathan",    2600, 430, 200, 0.70f, 1.2f, 3},  // big freighter
  {"Nova Prime",   5000, 600, 260, 0.50f, 1.8f, 3},  // best of everything
};
const int N_SHIPS = sizeof(SHIPS) / sizeof(SHIPS[0]);
// every ship's cockpit has its own colours: hull frame, trim lines, panel background
const uint16_t SHIP_BODY[] = {
  rgb(76, 40, 22),   // Rusty Hauler: rust brown
  rgb(38, 62, 28),   // Pack Mule: olive green
  rgb(84, 70, 16),   // Tanker: industrial yellow
  rgb(30, 44, 78),   // Bulwark: steel blue
  rgb(96, 14, 18),   // Comet: racing red
  rgb(58, 26, 88),   // Leviathan: purple
  rgb(64, 64, 70),   // Nova Prime: silver
};
const uint16_t SHIP_EDGE[] = {
  rgb(200, 110, 50), rgb(130, 190, 70), rgb(240, 200, 40), rgb(100, 150, 240),
  rgb(255, 80, 60), rgb(180, 110, 255), rgb(255, 215, 90),
};
const uint16_t SHIP_PANEL[] = {
  rgb(36, 20, 10), rgb(14, 30, 12), rgb(36, 30, 8), rgb(10, 18, 40),
  rgb(40, 6, 8), rgb(26, 10, 44), rgb(24, 24, 30),
};
const float FUEL_BURN = 3.0f;  // fuel per second at full throttle
float MAX_SPEED = 400;         // top speed of the current ship
const float DOCK_SPEED = 120;
const float ACCEL = 220;
const float BRAKE = 260;
const float LANE = 220;       // how far you can slide left/right
const float YLANE = 130;      // how far you can climb/dive
const float DOCK_ALIGN = 70;  // how well lined-up you must be to dock
const float HEAT_SAFE_THROTTLE = 0.6f;  // above this the engines heat up

// ---------- throttle (angle sensor) ----------
int candPin[4];
int candMin[4], candMax[4];
int nCand = 0;
int activeCand = 0;
bool portCAnalog = false;
float throttle = 0;
int throttleRaw = 0;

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

void setupThrottle() {
  // the Angle unit's signal is on the yellow wire (pin 1 of the port)
  addCand(M5.getPin(m5::pin_name_t::port_c_pin1));
  portCAnalog = nCand > 0;
  // fallback: Port B, in case this model's Port C has no analog input
  addCand(M5.getPin(m5::pin_name_t::port_b_pin1));
  analogReadResolution(12);
}

// scanAll: on the title screen, watch every candidate pin and pick the one
// that actually moves when the knob is turned.
// Gamepad: A = more throttle, B = less. Turning the knob takes over again.
bool padThrMode = false;
float padThr = 0, padThrRef = 0;

void readThrottle(bool scanAll) {
  float t = 0;
  if (nCand > 0) {
    if (scanAll) {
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
    }
    throttleRaw = analogRead(candPin[activeCand]);
    // the knob tops out around 3790 on this board; small dead zone at both ends
    t = constrain((throttleRaw - 120) / 3500.0f, 0.0f, 1.0f);
  }
  bool up = pad::A.isPressed(), down = pad::B.isPressed();
  if (up || down) {
    if (!padThrMode) { padThrMode = true; padThr = throttle; }
    padThrRef = t;
    padThr = constrain(padThr + (up ? 0.02f : 0.0f) - (down ? 0.03f : 0.0f), 0.0f, 1.0f);
  } else if (padThrMode && fabsf(t - padThrRef) > 0.15f) {
    padThrMode = false;
  }
  if (padThrMode) t = padThr;
  throttle += (t - throttle) * 0.3f;
}

// ---------- tilt (built-in motion sensor): forward = dive, back = climb ----------
const float TILT_SIGN = -1;  // flip to +1 if up/down feel reversed
bool imuOk = false;
float tiltRef = 0;  // the angle you were holding the M5 at when you launched
float tilt = 0;     // -1 (climb) .. +1 (dive)

float readPitchDeg() {
  float ax, ay, az;
  M5.Imu.update();
  M5.Imu.getAccel(&ax, &ay, &az);
  return atan2f(ay, az) * 57.2958f;
}

void calibrateTilt() {
  if (imuOk) tiltRef = readPitchDeg();
}

// may tilting steer now? Not when it is switched off in the menu (GYROSCOPE) and a gamepad is there
bool tiltSteers() { return imuOk && arcadeTilt(); }

void readTilt() {
  float t = 0;  // 4 degree dead zone, full deflection at 26 degrees
  static bool was = true;
  bool on = tiltSteers();
  if (on && !was) calibrateTilt();  // tilt has just come on (the gamepad went away): this is "level" now
  was = on;
  if (on) {
    float d = readPitchDeg() - tiltRef;
    if (d > 180) d -= 360;
    if (d < -180) d += 360;
    d *= TILT_SIGN;
    if (d > 4) t = min((d - 4) / 22.0f, 1.0f);
    else if (d < -4) t = max((d + 4) / 22.0f, -1.0f);
  }
  // the gamepad's up and down beat the tilt
  if (pad::Up.isPressed()) t = -1;
  if (pad::Down.isPressed()) t = 1;
  tilt += (t - tilt) * 0.3f;
}

// ---------- world ----------
struct Star { float x, y, z; };
const int N_STARS = 70;
Star stars[N_STARS];

struct Rock { float x, y, z, r; bool alive; uint8_t seed; };
const int N_ROCKS = 12;
Rock rocks[N_ROCKS];

enum State { TITLE, PLAY, DELIVERED, SHOP, CODE, GAMEOVER };
State state = TITLE;

float speed = 0, px = 0, pvx = 0, py = 0, pvy = 0;
float dist = 0, totalDist = 0, stationX = 0, stationY = 0;
float timeLeft = 0, hull = 100, heat = 0;
bool overheated = false;
float fuel = 100;
int shipIdx = 0, shopSel = 0, earned = 0;
bool owned[N_SHIPS];
float hullS[N_SHIPS], fuelS[N_SHIPS];  // every ship keeps its own hull and fuel
int nextLevel = 1;
bool hasSave = false;
void saveGame();
void newGame();
const char* shopMsg = "";
float shopMsgT = 0;
float spawnAcc = 0, stateT = 0, shake = 0, flash = 0, msgT = 0;
const char* msg = "";
const char* overReason = "";
int level = 1, credits = 0, best = 0, lastPay = 0, delivered = 0;
uint32_t frameNo = 0;

float frand(float a, float b) { return a + (b - a) * (random(10000) / 10000.0f); }

void resetStar(Star& s, bool anyZ) {
  s.x = frand(-500, 500);
  s.y = frand(-350, 350);
  s.z = anyZ ? frand(20, 800) : 800;
}

void startDelivery() {
  totalDist = min(2500.0f + 600.0f * level, 9000.0f);
  dist = totalDist;
  timeLeft = totalDist / 180.0f + 12.0f;
  stationX = frand(-150, 150);
  stationY = frand(-70, 70);
  spawnAcc = 0;
  for (auto& r : rocks) r.alive = false;
}

void newGame() {
  level = 1; credits = 0; delivered = 0;
  hull = 100; speed = 0; px = 0; pvx = 0; py = 0; pvy = 0;
  calibrateTilt();
  heat = 0; overheated = false;
  earned = 0; shipIdx = 0;
  for (int i = 0; i < N_SHIPS; i++) { owned[i] = (i == 0); hullS[i] = 100; fuelS[i] = SHIPS[i].fuelCap; }
  nextLevel = 1;
  MAX_SPEED = SHIPS[0].maxSpeed;
  fuel = SHIPS[0].fuelCap;
  startDelivery();
  state = PLAY;
  M5.Speaker.tone(880, 80);
}

void spawnRock() {
  for (auto& r : rocks) {
    if (r.alive) continue;
    r.alive = true;
    // about half of them are aimed right at you
    r.x = (random(100) < 50) ? px + frand(-40, 40) : frand(-LANE - 40, LANE + 40);
    r.y = (random(100) < 50) ? py + frand(-30, 30) : frand(-YLANE - 30, YLANE + 30);
    r.z = 1300;
    r.r = frand(14, 34);
    r.seed = random(256);
    return;
  }
}

void endGame(const char* why) {
  overReason = why;
  state = GAMEOVER;
  stateT = 0;
  speed = 0;
  nextLevel = level;  // the same delivery gets another try
  // stranded with an empty tank: the tow ship leaves you a quarter tank
  if (fuel <= 0) fuel = SHIPS[shipIdx].fuelCap * 0.25f;
  saveGame();
  M5.Speaker.tone(180, 500);
}

void update(float dt) {
  // steering
  float want = 0;
  if (M5.BtnA.isPressed() || pad::Left.isPressed()) want -= 170;
  if (M5.BtnC.isPressed() || pad::Right.isPressed()) want += 170;
  pvx += (want - pvx) * min(1.0f, dt * 8);
  px = constrain(px + pvx * dt, -LANE, LANE);
  pvy += (tilt * 170 - pvy) * min(1.0f, dt * 8);
  py = constrain(py + pvy * dt, -YLANE, YLANE);

  // engine: speed chases the throttle knob
  // engine heat: flying above the safe throttle mark heats the engines;
  // at 100% they shut down until they have cooled off
  if (state == PLAY) {
    if (overheated) {
      heat -= 18 * SHIPS[shipIdx].cooling * dt;
      if (heat < 45) overheated = false;
    } else if (throttle > HEAT_SAFE_THROTTLE) {
      heat += (throttle - HEAT_SAFE_THROTTLE) * 40 / SHIPS[shipIdx].cooling * dt;
      if (heat >= 100) {
        heat = 100; overheated = true;
        hull -= 5;
        msg = "ENGINE OVERHEAT! SHUT DOWN"; msgT = 2.5f;
        M5.Speaker.tone(220, 400);
      }
    } else {
      heat -= (6 + (HEAT_SAFE_THROTTLE - throttle) * 30) * SHIPS[shipIdx].cooling * dt;
    }
    heat = max(heat, 0.0f);
  }

  // fuel: burned by the throttle; an empty tank means dead engines
  bool engineOff = overheated || fuel <= 0;
  if (state == PLAY && !engineOff) {
    fuel -= FUEL_BURN * throttle * dt;
    if (fuel <= 0) {
      fuel = 0;
      msg = "OUT OF FUEL!"; msgT = 3.0f;
      M5.Speaker.tone(160, 400);
    }
  }

  float target = engineOff ? 0 : throttle * MAX_SPEED;
  if (speed < target) speed = min(target, speed + ACCEL * dt);
  else speed = max(target, speed - (engineOff ? 120 : BRAKE) * dt);

  // docking tractor beam: slow and close -> the station pulls you into line
  if (state == PLAY && dist < 450 && speed <= DOCK_SPEED)
  {
    px += (stationX - px) * min(1.0f, dt * 2.5f);
    py += (stationY - py) * min(1.0f, dt * 2.5f);
  }

  // stars
  for (auto& s : stars) {
    s.z -= speed * 0.7f * dt;
    if (s.z < 8) resetStar(s, false);
  }

  if (state != PLAY) return;

  timeLeft -= dt;
  dist -= speed * dt;

  // asteroids
  float gap = max(85.0f, 215.0f - level * 17.0f);
  spawnAcc += speed * dt;
  if (spawnAcc > gap && dist > 500) { spawnAcc = 0; spawnRock(); }
  for (auto& r : rocks) {
    if (!r.alive) continue;
    r.z -= (speed + 40) * dt;
    if (r.z < 10) {
      r.alive = false;
      if (hypotf(r.x - px, r.y - py) < r.r + 12) {
        hull -= (10 + 25 * speed / MAX_SPEED) * SHIPS[shipIdx].armor;
        speed *= 0.5f;
        shake = 0.4f; flash = 0.25f;
        M5.Speaker.tone(120, 180);
      }
    }
  }

  // arrival at the station
  if (dist <= 0) {
    bool slow = speed <= DOCK_SPEED;
    bool lined = hypotf(stationX - px, stationY - py) <= DOCK_ALIGN;
    if (slow && lined) {
      lastPay = (100 * level + (int)timeLeft * 5 + (int)hull) * SHIPS[shipIdx].cargo;
      lastPay = lastPay * (100 + perkCourierPct()) / 100;  // your CAT5 level pays a bonus
      profileXP(20 + 5 * level);
      credits += lastPay;
      earned += lastPay;
      delivered += SHIPS[shipIdx].cargo;
      nextLevel = level + 1;
      saveGame();
      state = DELIVERED; stateT = 0;
      leds::flash(0, 255, 60);
      M5.Speaker.tone(1320, 120);
    } else {
      msg = slow ? "MISSED DOCK! GOING AROUND" : "TOO FAST! GOING AROUND";
      msgT = 2.2f;
      dist = 500;  // loop back for another attempt
      M5.Speaker.tone(300, 200);
    }
  }

  if (hull <= 0) { hull = 0; endGame("SHIP WRECKED!"); }
  else if (timeLeft <= 0) { timeLeft = 0; endGame("DELIVERY TOO LATE"); }
  else if (fuel <= 0 && speed < 1) endGame("OUT OF FUEL - STRANDED");
}

// ---------- drawing ----------
void drawStars(float cx, float cy) {
  for (auto& s : stars) {
    float x = s.x - px * 0.25f;
    float sx = cx + x * FOCAL / s.z;
    float y = s.y - py * 0.25f;
    float sy = cy + y * FOCAL / s.z;
    uint8_t b = (uint8_t)constrain(280 - s.z * 0.28f, 70.0f, 255.0f);
    uint16_t c = rgb(b, b, b);
    float z2 = s.z + speed * 0.035f;
    if (speed > 30) {
      cv.drawLine(sx, sy, cx + x * FOCAL / z2, cy + y * FOCAL / z2, c);
    } else {
      cv.drawPixel(sx, sy, c);
    }
  }
}

void drawStation(float cx, float cy) {
  if (state != PLAY && state != DELIVERED) return;
  float z = max(dist, 16.0f);
  if (state == DELIVERED) z = 60;
  float sx = cx + (stationX - px) * FOCAL / z;
  float sy = cy + (stationY - py) * FOCAL / z;
  float R = min(70 * FOCAL / z, 300.0f);
  bool blink = (frameNo / 6) % 2;
  if (R < 4) {
    cv.fillRect(sx - 1, sy - 1, 3, 3, blink ? C_GREEN : C_CYAN);
  } else {
    int thick = max(1, (int)(R / 7));
    for (int i = 0; i < thick; i++) cv.drawCircle(sx, sy, R - i, i == 0 ? C_WHITE : C_GREY);
    cv.drawLine(sx - R, sy, sx + R, sy, C_GREY);
    cv.drawLine(sx, sy - R, sx, sy + R, C_GREY);
    cv.fillCircle(sx, sy, R * 0.32f, C_EDGE);
    cv.fillCircle(sx, sy, R * 0.22f, C_DARK);
    float d = max(1.0f, R * 0.12f);
    cv.fillRect(sx - d, sy - d, d * 2, d * 2, blink ? C_GREEN : rgb(20, 90, 40));
  }
  if (state == PLAY && R < 40) {  // target bracket
    int b = max(8, (int)R + 5);
    cv.drawRect(sx - b, sy - b, b * 2, b * 2, C_CYAN);
    cv.setFont(&fonts::Font0);
    cv.setTextDatum(textdatum_t::top_center);
    cv.setTextColor(C_CYAN);
    cv.drawString("DROP-OFF", sx, sy + b + 3);
  }
}

void drawRocks(float cx, float cy) {
  // far ones first
  int order[N_ROCKS], n = 0;
  for (int i = 0; i < N_ROCKS; i++) if (rocks[i].alive) order[n++] = i;
  for (int i = 1; i < n; i++)
    for (int j = i; j > 0 && rocks[order[j]].z > rocks[order[j - 1]].z; j--)
      std::swap(order[j], order[j - 1]);
  for (int k = 0; k < n; k++) {
    Rock& r = rocks[order[k]];
    float sx = cx + (r.x - px) * FOCAL / r.z;
    float sy = cy + (r.y - py) * FOCAL / r.z;
    float R = min(r.r * FOCAL / r.z, 260.0f);
    if (R < 1) { cv.drawPixel(sx, sy, C_ROCK); continue; }
    cv.fillCircle(sx, sy, R, C_ROCKD);
    cv.fillCircle(sx - R * 0.15f, sy - R * 0.15f, R * 0.8f, C_ROCK);
    if (R > 7) {
      float a = r.seed * 0.0246f;
      cv.fillCircle(sx + cosf(a) * R * 0.4f, sy + sinf(a) * R * 0.4f, R * 0.18f, C_ROCKC);
      cv.fillCircle(sx + cosf(a + 2.3f) * R * 0.45f, sy + sinf(a + 2.3f) * R * 0.45f, R * 0.12f, C_ROCKC);
      cv.fillCircle(sx + cosf(a + 4.1f) * R * 0.3f, sy + sinf(a + 4.1f) * R * 0.3f, R * 0.09f, C_ROCKC);
    }
  }
}

void bar(int x, int y, int w, int h, float f, uint16_t col) {
  cv.drawRect(x, y, w, h, C_EDGE);
  f = constrain(f, 0.0f, 1.0f);
  cv.fillRect(x + 1, y + 1, (int)((w - 2) * f), h - 2, col);
}

// ---------- cockpit panels ----------
// Every ship has its own cockpit: which panels it has and where they sit.
// Panels can be on the dashboard (bottom), in side consoles (left / right)
// and in overhead consoles (top corners, either side of the timer).
enum PanelType : uint8_t {
  P_SPEED, P_HEAT, P_FUEL, P_HULL, P_DIST, P_DOCK, P_CARGO, P_CREDITS,
  P_RANGE, P_RADAR, P_SHIELD, P_THRUST, P_PITCH
};
struct Slot { uint8_t type; int16_t x, y, w; };
struct Layout {
  int16_t dashY;                 // where the bottom dashboard starts
  uint8_t topH, leftW, rightW;   // size of the overhead / side consoles (0 = none)
  uint8_t n;
  Slot s[14];
};
const int RY1 = 169, RY2 = 204;            // dashboard rows
const int TY = 3, SY1 = 38, SY2 = 73, SY3 = 108;  // overhead row, side console rows
const int COL_L = 3, COL_R = 261, NW = 56;       // side console columns, narrow panel width
const Layout LAYOUTS[N_SHIPS] = {
  // Rusty Hauler (6): everything on a big two-row dashboard
  {164, 0, 0, 0, 6,
   {{P_SPEED, 4, RY1, 102}, {P_HEAT, 109, RY1, 102}, {P_FUEL, 214, RY1, 102},
    {P_HULL, 4, RY2, 102}, {P_DIST, 109, RY2, 102}, {P_DOCK, 214, RY2, 102}}},
  // Pack Mule (7): engine gauges in a left console, the rest below
  {199, 0, 62, 0, 7,
   {{P_SPEED, COL_L, SY1, NW}, {P_HEAT, COL_L, SY2, NW}, {P_FUEL, COL_L, SY3, NW},
    {P_HULL, 3, RY2, 76}, {P_DIST, 82, RY2, 76}, {P_DOCK, 161, RY2, 76}, {P_CARGO, 240, RY2, 76}}},
  // Tanker (7): fuel console on the right
  {199, 0, 0, 62, 7,
   {{P_FUEL, COL_R, SY1, NW}, {P_RANGE, COL_R, SY2, NW}, {P_HEAT, COL_R, SY3, NW},
    {P_SPEED, 3, RY2, 76}, {P_HULL, 82, RY2, 76}, {P_DIST, 161, RY2, 76}, {P_DOCK, 240, RY2, 76}}},
  // Bulwark (8): defence panels overhead
  {199, 38, 0, 0, 8,
   {{P_HULL, 3, TY, NW}, {P_SHIELD, 62, TY, NW}, {P_RADAR, 202, TY, NW}, {P_HEAT, 261, TY, NW},
    {P_SPEED, 3, RY2, 76}, {P_FUEL, 82, RY2, 76}, {P_DIST, 161, RY2, 76}, {P_DOCK, 240, RY2, 76}}},
  // Comet (6): racer, gauges either side of the pilot, slim dashboard
  {199, 0, 62, 62, 6,
   {{P_SPEED, COL_L, 60, NW}, {P_HEAT, COL_L, 95, NW}, {P_FUEL, COL_R, 60, NW}, {P_HULL, COL_R, 95, NW},
    {P_DOCK, 3, RY2, 155}, {P_DIST, 162, RY2, 155}}},
  // Leviathan (10): overhead, both sides and the dashboard
  {199, 38, 62, 62, 10,
   {{P_CREDITS, 3, TY, 115}, {P_RADAR, 202, TY, 115},
    {P_HEAT, COL_L, SY1 + 6, NW}, {P_FUEL, COL_L, SY2 + 6, NW}, {P_HULL, COL_R, SY1 + 6, NW}, {P_RANGE, COL_R, SY2 + 6, NW},
    {P_SPEED, 3, RY2, 76}, {P_DIST, 82, RY2, 76}, {P_DOCK, 161, RY2, 76}, {P_CARGO, 240, RY2, 76}}},
  // Nova Prime (13): panels all the way round
  {199, 38, 62, 62, 13,
   {{P_THRUST, 3, TY, NW}, {P_PITCH, 62, TY, NW}, {P_RADAR, 202, TY, NW}, {P_CREDITS, 261, TY, NW},
    {P_HEAT, COL_L, SY1 + 4, NW}, {P_FUEL, COL_L, SY2 + 4, NW}, {P_RANGE, COL_L, SY3 + 4, NW},
    {P_HULL, COL_R, SY1 + 4, NW}, {P_SHIELD, COL_R, SY2 + 4, NW}, {P_CARGO, COL_R, SY3 + 4, NW},
    {P_SPEED, 4, RY2, 102}, {P_DIST, 109, RY2, 102}, {P_DOCK, 214, RY2, 102}}},
};

// centre of the window you look through (moves when a ship has side consoles)
float viewCX() {
  const Layout& L = LAYOUTS[shipIdx];
  return L.leftW + (W - L.leftW - L.rightW) / 2.0f;
}

// panel frame + label (+ right-aligned value); narrow panels use the short label
void panel(int x, int y, int w, const char* label, const char* shortLabel, const char* value, uint16_t valCol) {
  cv.fillRoundRect(x, y, w, 33, 3, SHIP_PANEL[shipIdx]);
  cv.drawRoundRect(x, y, w, 33, 3, SHIP_EDGE[shipIdx]);
  cv.setFont(&fonts::Font0);
  cv.setTextDatum(textdatum_t::top_left);
  cv.setTextColor(C_GREY);
  cv.drawString(w < 70 ? shortLabel : label, x + 5, y + 4);
  if (value) {
    cv.setTextDatum(textdatum_t::top_right);
    cv.setTextColor(valCol);
    cv.drawString(value, x + w - 4, y + 4);
  }
}

void drawSlot(const Slot& sl) {
  char buf[24];
  const int x = sl.x, y = sl.y, w = sl.w, bw = sl.w - 10;
  const bool narrow = w < 70;
  const bool blink = (frameNo / 5) % 2;
  const Ship& sh = SHIPS[shipIdx];
  const uint16_t edge = SHIP_EDGE[shipIdx];
  switch (sl.type) {
    case P_SPEED: {
      bool dockOk = speed <= DOCK_SPEED;
      snprintf(buf, sizeof(buf), "%d", (int)speed);
      panel(x, y, w, "SPEED", "SPD", buf, dockOk ? C_GREEN : C_WHITE);
      bar(x + 5, y + 15, bw, 9, speed / MAX_SPEED, dockOk ? C_GREEN : C_ORANGE);
      cv.drawFastVLine(x + 5 + (int)(bw * DOCK_SPEED / MAX_SPEED), y + 13, 13, C_CYAN);
      int thrX = x + 6 + (int)((bw - 2) * throttle);
      cv.fillTriangle(thrX, y + 25, thrX - 3, y + 30, thrX + 3, y + 30, C_WHITE);
      break;
    }
    case P_HEAT: {
      uint16_t c = heat < 60 ? C_GREEN : (heat < 85 ? C_YELLOW : C_RED);
      if (overheated) panel(x, y, w, "HEAT", "HEAT", blink ? "HOT!" : "", C_RED);
      else { snprintf(buf, sizeof(buf), "%d%%", (int)heat); panel(x, y, w, "HEAT", narrow ? "HT" : "HEAT", buf, c); }
      bar(x + 5, y + 15, bw, 9, heat / 100.0f, c);
      cv.drawFastVLine(x + 5 + (int)(bw * HEAT_SAFE_THROTTLE), y + 26, 4, C_GREY);  // safe cruise mark
      break;
    }
    case P_FUEL: {
      float ff = fuel / sh.fuelCap;
      uint16_t c = ff > 0.25f ? C_CYAN : (ff > 0.1f ? C_YELLOW : C_RED);
      if (ff <= 0.25f && blink) panel(x, y, w, "FUEL", "FUEL", "LOW!", c);
      else { snprintf(buf, sizeof(buf), "%d", (int)ceilf(fuel)); panel(x, y, w, "FUEL", "FUEL", buf, c); }
      bar(x + 5, y + 15, bw, 9, ff, c);
      break;
    }
    case P_HULL: {
      uint16_t c = hull > 35 ? C_GREEN : C_RED;
      snprintf(buf, sizeof(buf), "%d%%", (int)hull);
      panel(x, y, w, "HULL", "HL", buf, c);
      bar(x + 5, y + 15, bw, 9, hull / 100.0f, c);
      break;
    }
    case P_DIST: {
      snprintf(buf, sizeof(buf), "%d", (int)max(dist, 0.0f));
      panel(x, y, w, "DISTANCE", "DST", buf, C_WHITE);
      bar(x + 5, y + 15, bw, 9, totalDist > 0 ? 1.0f - dist / totalDist : 0, C_CYAN);
      break;
    }
    case P_DOCK: {  // 2D scope: the dot is the dock, the centre is you
      float dx = stationX - px, dy = stationY - py;
      bool lined = hypotf(dx, dy) <= DOCK_ALIGN;
      panel(x, y, w, "DOCK", "DOCK", lined ? "OK" : (narrow ? "<>" : "ALIGN"), lined ? C_GREEN : C_YELLOW);
      int sx0 = x + 5, sy0 = y + 14, sh2 = 15;
      int mx = x + w / 2, my = sy0 + sh2 / 2;
      cv.drawRect(sx0, sy0, bw, sh2, edge);
      cv.drawFastVLine(mx, sy0 + 1, sh2 - 2, rgb(20, 90, 40));
      cv.drawFastHLine(sx0 + 1, my, bw - 2, rgb(20, 90, 40));
      int dotx = mx + (int)(constrain(dx / LANE, -1.0f, 1.0f) * (bw / 2 - 3));
      int doty = my + (int)(constrain(dy / YLANE, -1.0f, 1.0f) * (sh2 / 2 - 2));
      cv.fillRect(dotx - 1, doty - 1, 3, 3, lined ? C_GREEN : C_YELLOW);
      break;
    }
    case P_CARGO: {
      snprintf(buf, sizeof(buf), "x%d", sh.cargo);
      panel(x, y, w, "CARGO", "CARGO", buf, C_WHITE);
      snprintf(buf, sizeof(buf), "RUN #%d", level);
      cv.setTextDatum(textdatum_t::top_left);
      cv.setTextColor(C_CYAN);
      cv.drawString(buf, x + 5, y + 18);
      break;
    }
    case P_CREDITS: {
      panel(x, y, w, "CREDITS", "CREDITS", nullptr, C_WHITE);
      if (credits >= 1000000) snprintf(buf, sizeof(buf), "$%.1fM", credits / 1000000.0f);
      else snprintf(buf, sizeof(buf), "$%d", credits);
      if (narrow && credits > 9999) cv.setFont(&fonts::Font0); else cv.setFont(&fonts::Font2);
      cv.setTextDatum(textdatum_t::top_left);
      cv.setTextColor(C_YELLOW);
      cv.drawString(buf, x + 5, y + 14);
      break;
    }
    case P_RANGE: {  // how far the fuel in the tank will take you
      float range = fuel * MAX_SPEED / FUEL_BURN;
      bool ok = range >= dist;
      if (narrow && range >= 10000) snprintf(buf, sizeof(buf), "%dk", (int)(range / 1000));
      else snprintf(buf, sizeof(buf), "%d", (int)range);
      panel(x, y, w, "RANGE", "RNG", buf, ok ? C_GREEN : (blink ? C_RED : C_YELLOW));
      bar(x + 5, y + 15, bw, 9, range / max(dist, 1.0f), ok ? C_GREEN : C_RED);
      break;
    }
    case P_RADAR: {  // nearest asteroid, and whether it is on a collision course
      float nz = 9999; bool threat = false;
      for (auto& r : rocks) {
        if (!r.alive || r.z >= nz) continue;
        nz = r.z;
        threat = hypotf(r.x - px, r.y - py) < r.r + 20;
      }
      if (nz > 9000) panel(x, y, w, "RADAR", "RDR", narrow ? "OK" : "CLEAR", C_GREEN);
      else if (threat) panel(x, y, w, "RADAR", "RDR", blink ? (narrow ? "!!!" : "DANGER") : "", C_RED);
      else { snprintf(buf, sizeof(buf), "%d", (int)nz); panel(x, y, w, "RADAR", "RDR", buf, C_GREEN); }
      bar(x + 5, y + 15, bw, 9, nz > 9000 ? 0 : 1.0f - nz / 1300.0f, threat ? C_RED : C_GREEN);
      break;
    }
    case P_SHIELD: {
      snprintf(buf, sizeof(buf), "%d%%", (int)((1 - sh.armor) * 100 + 0.5f));
      panel(x, y, w, "SHIELD", "SHLD", buf, C_CYAN);
      bar(x + 5, y + 15, bw, 9, 1 - sh.armor, C_CYAN);
      break;
    }
    case P_THRUST: {
      snprintf(buf, sizeof(buf), "%d%%", (int)(throttle * 100));
      panel(x, y, w, "THRUST", "THR", buf, C_WHITE);
      bar(x + 5, y + 15, bw, 9, throttle, throttle > HEAT_SAFE_THROTTLE ? C_ORANGE : C_GREEN);
      break;
    }
    case P_PITCH: {
      const char* v = tilt > 0.1f ? (narrow ? "DN" : "DIVE") : (tilt < -0.1f ? (narrow ? "UP" : "CLIMB") : (narrow ? "--" : "LEVEL"));
      panel(x, y, w, "PITCH", "PITCH", v, C_WHITE);
      int mx = x + w / 2;
      cv.drawFastHLine(x + 5, y + 21, bw, edge);
      cv.drawFastVLine(mx, y + 16, 11, edge);
      int m = mx + (int)(py / YLANE * (bw / 2 - 3));
      cv.fillTriangle(m, y + 16, m - 4, y + 27, m + 4, y + 27, C_CYAN);
      break;
    }
  }
}

void drawCockpit() {
  const Layout& L = LAYOUTS[shipIdx];
  const int dy = L.dashY;
  const uint16_t body = SHIP_BODY[shipIdx], edge = SHIP_EDGE[shipIdx];
  // corner struts, where there is no console in the way
  if (!L.leftW && !L.topH) {
    cv.fillTriangle(0, 0, 34, 0, 0, 70, body);
    cv.drawLine(34, 0, 0, 70, edge);
  }
  if (!L.rightW && !L.topH) {
    cv.fillTriangle(W - 1, 0, W - 35, 0, W - 1, 70, body);
    cv.drawLine(W - 35, 0, W - 1, 70, edge);
  }
  // side consoles
  if (L.leftW) {
    cv.fillRect(0, 0, L.leftW, dy, body);
    cv.drawFastVLine(L.leftW, 0, dy - 8, edge);
  }
  if (L.rightW) {
    cv.fillRect(W - L.rightW, 0, L.rightW, dy, body);
    cv.drawFastVLine(W - L.rightW - 1, 0, dy - 8, edge);
  }
  // overhead consoles, either side of the timer
  if (L.topH) {
    cv.fillRect(0, 0, 121, L.topH, body);
    cv.fillRect(199, 0, 121, L.topH, body);
    cv.drawFastHLine(L.leftW, L.topH, 121 - L.leftW, edge);
    cv.drawFastHLine(199, L.topH, 121 - L.rightW, edge);
    cv.drawFastVLine(121, 0, L.topH, edge);
    cv.drawFastVLine(198, 0, L.topH, edge);
  }
  // crosshair
  const int cx = (int)viewCX();
  cv.drawFastHLine(cx - 10, VCY, 7, C_GREEN);
  cv.drawFastHLine(cx + 4, VCY, 7, C_GREEN);
  cv.drawFastVLine(cx, VCY - 10, 7, C_GREEN);
  cv.drawFastVLine(cx, VCY + 4, 7, C_GREEN);
  // dashboard body
  cv.fillTriangle(0, dy + 4, 30, dy - 8, 30, dy + 4, body);
  cv.fillTriangle(W - 1, dy + 4, W - 31, dy - 8, W - 31, dy + 4, body);
  cv.fillRect(30, dy - 8, W - 60, 12, body);
  cv.fillRect(0, dy + 4, W, H - dy - 4, body);
  cv.drawLine(0, dy + 4, 30, dy - 8, edge);
  cv.drawLine(30, dy - 8, W - 31, dy - 8, edge);
  cv.drawLine(W - 31, dy - 8, W - 1, dy + 4, edge);

  for (int i = 0; i < L.n; i++) drawSlot(L.s[i]);

  // timer: head-up display at the top of the window
  if (state == PLAY || state == DELIVERED) {
    char buf[16];
    bool blink = (frameNo / 5) % 2;
    bool hurry = timeLeft < 8;
    int t = (int)ceilf(timeLeft);
    snprintf(buf, sizeof(buf), "%d:%02d", t / 60, t % 60);
    cv.fillRoundRect(W / 2 - 38, 0, 76, 26, 4, SHIP_PANEL[shipIdx]);
    cv.drawRoundRect(W / 2 - 38, -4, 76, 30, 4, hurry ? C_RED : edge);
    cv.setFont(&fonts::Font4);
    cv.setTextDatum(textdatum_t::top_center);
    cv.setTextColor((hurry && blink) ? C_RED : C_YELLOW);
    cv.drawString(buf, W / 2, 2);
  }
}

void centerText(const char* s, int y, const lgfx::IFont* f, uint16_t c) {
  cv.setFont(f);
  cv.setTextDatum(textdatum_t::middle_center);
  cv.setTextColor(C_BLACK);
  cv.drawString(s, W / 2 + 1, y + 1);
  cv.setTextColor(c);
  cv.drawString(s, W / 2, y);
}

// ---------- save game (kept in the M5's flash memory) ----------
struct SaveData {
  uint32_t magic;
  int32_t credits, earned, level, delivered;
  uint8_t ship;
  uint8_t owned[N_SHIPS];
  float hull[N_SHIPS], fuel[N_SHIPS];
};
const uint32_t SAVE_MAGIC = 0x53430002;

void saveGame() {
  SaveData d = {};
  d.magic = SAVE_MAGIC;
  d.credits = credits; d.earned = earned; d.level = nextLevel; d.delivered = delivered;
  d.ship = shipIdx;
  hullS[shipIdx] = hull; fuelS[shipIdx] = fuel;
  for (int i = 0; i < N_SHIPS; i++) { d.owned[i] = owned[i]; d.hull[i] = hullS[i]; d.fuel[i] = fuelS[i]; }
  prefs.putBytes("save", &d, sizeof(d));
  hasSave = true;
}

bool loadGame() {
  SaveData d;
  if (prefs.getBytesLength("save") != sizeof(d)) return false;
  prefs.getBytes("save", &d, sizeof(d));
  if (d.magic != SAVE_MAGIC || d.ship >= N_SHIPS) return false;
  credits = d.credits; earned = d.earned; nextLevel = max(1, (int)d.level); delivered = d.delivered;
  level = max(1, nextLevel - 1);
  for (int i = 0; i < N_SHIPS; i++) { owned[i] = d.owned[i]; hullS[i] = d.hull[i]; fuelS[i] = d.fuel[i]; }
  owned[0] = true;
  shipIdx = d.ship;
  MAX_SPEED = SHIPS[shipIdx].maxSpeed;
  hull = hullS[shipIdx]; fuel = fuelS[shipIdx];
  return true;
}

// pick up a saved career: you start docked at the station
void continueGame() {
  if (!loadGame()) { newGame(); return; }
  heat = 0; overheated = false; speed = 0; px = 0; py = 0; pvx = 0; pvy = 0;
  dist = 0; totalDist = 0;
  state = SHOP; shopSel = 0; shopMsgT = 0;
  M5.Speaker.tone(880, 80);
}

// ---------- code machine ----------
// A / C scroll through the letters, B picks one. DEL removes a letter, OK enters the code.
const int CODE_DEL = 26, CODE_OK = 27, CODE_CHOICES = 28;
char codeBuf[9] = "";
int codeLen = 0, codeSel = 0;

void codeLabel(int idx, char* out, size_t n) {
  if (idx == CODE_DEL) snprintf(out, n, "DEL");
  else if (idx == CODE_OK) snprintf(out, n, "OK");
  else snprintf(out, n, "%c", 'A' + idx);
}

void openCodeMachine() {
  codeLen = 0; codeBuf[0] = 0; codeSel = 0;
  state = CODE;
  M5.Speaker.tone(900, 40);
}

void codeInput() {
  bool prev = M5.BtnA.wasPressed() || (M5.BtnA.pressedFor(400) && frameNo % 3 == 0) ||
              pad::Left.wasPressed() || (pad::Left.pressedFor(400) && frameNo % 3 == 0);
  bool next = M5.BtnC.wasPressed() || (M5.BtnC.pressedFor(400) && frameNo % 3 == 0) ||
              pad::Right.wasPressed() || (pad::Right.pressedFor(400) && frameNo % 3 == 0);
  if (prev) codeSel = (codeSel + CODE_CHOICES - 1) % CODE_CHOICES;
  if (next) codeSel = (codeSel + 1) % CODE_CHOICES;
  if (!okPressed()) return;
  if (codeSel == CODE_DEL) {
    if (codeLen > 0) codeBuf[--codeLen] = 0;
    M5.Speaker.tone(500, 30);
  } else if (codeSel == CODE_OK) {
    if (strcmp(codeBuf, "MEOW") == 0) {
      credits = (credits > 2000000000 - 10000000) ? 2000000000 : credits + 10000000;
      saveGame();
      shopMsg = "CODE ACCEPTED!  +$10,000,000";
      M5.Speaker.tone(1500, 250);
    } else if (codeLen > 0) {
      shopMsg = "WRONG CODE";
      M5.Speaker.tone(200, 250);
    } else {
      shopMsg = "";
    }
    shopMsgT = 3.0f;
    state = SHOP;
  } else if (codeLen < 8) {
    codeBuf[codeLen++] = 'A' + codeSel;
    codeBuf[codeLen] = 0;
    M5.Speaker.tone(900, 30);
  }
}

void drawCodeMachine() {
  char buf[16];
  cv.fillRoundRect(6, 2, 308, 150, 5, C_PANEL);
  cv.drawRoundRect(6, 2, 308, 150, 5, C_YELLOW);
  cv.setFont(&fonts::Font2);
  cv.setTextDatum(textdatum_t::top_center);
  cv.setTextColor(C_YELLOW);
  cv.drawString("CODE MACHINE", 160, 6);
  // the code typed so far
  cv.fillRoundRect(60, 28, 200, 34, 4, C_BLACK);
  cv.drawRoundRect(60, 28, 200, 34, 4, C_EDGE);
  snprintf(buf, sizeof(buf), "%s%s", codeBuf, (codeLen < 8 && (frameNo / 8) % 2) ? "_" : "");
  cv.setFont(&fonts::Font4);
  cv.setTextDatum(textdatum_t::middle_center);
  cv.setTextColor(C_GREEN);
  cv.drawString(buf, 160, 46);
  // letter wheel: two before, the current one, two after
  for (int d = -2; d <= 2; d++) {
    codeLabel((codeSel + d + CODE_CHOICES) % CODE_CHOICES, buf, sizeof(buf));
    int x = 160 + d * 56;
    if (d == 0) {
      cv.fillRoundRect(x - 28, 76, 56, 34, 4, rgb(30, 55, 95));
      cv.drawRoundRect(x - 28, 76, 56, 34, 4, C_CYAN);
    }
    cv.setFont(d == 0 ? &fonts::Font4 : &fonts::Font2);
    cv.setTextColor(d == 0 ? C_WHITE : C_GREY);
    cv.drawString(buf, x, 94);
  }
  cv.setFont(&fonts::Font0);
  cv.setTextDatum(textdatum_t::top_center);
  cv.setTextColor(C_GREY);
  cv.drawString("A = previous    B = choose    C = next", 160, 122);
  cv.drawString("Choose OK to enter the code, DEL to erase", 160, 134);
}

// ---------- station shop ----------
// items: 0 launch, 1 fuel +25, 2 fill tank, 3 repair, 4.. ships, last = code machine
const int CODE_ITEM = 4 + N_SHIPS;
const int POWER_ITEM = CODE_ITEM + 1;
const int N_ITEMS = POWER_ITEM + 1;
const float FUEL_PRICE = 1.5f;

int shopPrice(int i) {
  const Ship& sh = SHIPS[shipIdx];
  if ((i == 1 || i == 2) && shipIdx == 0) return 0;  // Rusty Hauler: free fuel
  if (i == 1) return (int)ceilf(min(25.0f, sh.fuelCap - fuel) * FUEL_PRICE);
  if (i == 2) return (int)ceilf((sh.fuelCap - fuel) * FUEL_PRICE);
  if (i == 3) return shipIdx == 0 ? 0 : (int)ceilf(min(25.0f, 100 - hull) * 2.5f);  // Rusty Hauler: free
  if (i >= 4 && i < CODE_ITEM) return owned[i - 4] ? 0 : SHIPS[i - 4].price;
  return 0;
}

void selectShip(int n, bool isNew) {
  hullS[shipIdx] = hull; fuelS[shipIdx] = fuel;  // park the old ship as it is
  if (isNew) { hullS[n] = 100; fuelS[n] = SHIPS[n].fuelCap; }
  shipIdx = n;
  MAX_SPEED = SHIPS[n].maxSpeed;
  hull = hullS[n]; fuel = fuelS[n];
}

void shopBuy() {
  int i = shopSel;
  if (i == 0) {
    if (hull <= 0) {
      shopMsg = "SHIP WRECKED: repair it or pick another ship";
      shopMsgT = 2.5f; M5.Speaker.tone(200, 150);
      return;
    }
    level = nextLevel;
    heat = 0; overheated = false; px = 0; py = 0; pvx = 0; pvy = 0;
    saveGame();
    startDelivery();
    calibrateTilt();
    state = PLAY;
    M5.Speaker.tone(880, 80);
    return;
  }
  if (i == CODE_ITEM) { openCodeMachine(); return; }
  if (i == POWER_ITEM) {  // save, say goodbye, switch the M5 off
    saveGame();
    M5.Speaker.tone(600, 150);
    M5.Display.fillScreen(C_BLACK);
    M5.Display.setFont(&fonts::Font4);
    M5.Display.setTextDatum(textdatum_t::middle_center);
    M5.Display.setTextColor(C_CYAN);
    M5.Display.drawString("Game saved", W / 2, H / 2 - 16);
    M5.Display.setFont(&fonts::Font2);
    M5.Display.setTextColor(C_GREY);
    M5.Display.drawString("Powering off...", W / 2, H / 2 + 16);
    delay(1200);
    leds::off();
    lg::add("power off");
    lg::flush();
    M5.Power.powerOff();
    return;
  }
  int price = shopPrice(i);
  const Ship& sh = SHIPS[shipIdx];
  bool nothing = (i == 1 || i == 2) ? fuel >= sh.fuelCap - 0.5f
               : (i == 3) ? hull >= 99.5f
               : (i - 4 == shipIdx);
  if (nothing) { shopMsg = "Nothing to do here"; shopMsgT = 1.5f; M5.Speaker.tone(400, 60); return; }
  if (price > credits) { shopMsg = "NOT ENOUGH CREDITS"; shopMsgT = 1.5f; M5.Speaker.tone(200, 150); return; }
  credits -= price;
  if (i == 1) fuel = min(sh.fuelCap, fuel + 25);
  else if (i == 2) fuel = sh.fuelCap;
  else if (i == 3) hull = min(100.0f, hull + 25);
  else {
    bool isNew = !owned[i - 4];
    owned[i - 4] = true;
    selectShip(i - 4, isNew);  // a new ship comes with a full tank
    shopMsg = isNew ? "NEW SHIP! Full tank included" : "Ship switched";
    shopMsgT = 2.0f;
  }
  saveGame();
  M5.Speaker.tone(1200, 80);
}

void drawShop() {
  char name[32], right[16], buf[64];
  cv.fillRoundRect(6, 2, 308, 150, 5, C_PANEL);
  cv.drawRoundRect(6, 2, 308, 150, 5, C_CYAN);
  cv.setFont(&fonts::Font2);
  cv.setTextDatum(textdatum_t::top_left);
  cv.setTextColor(C_CYAN);
  cv.drawString("STATION SHOP", 14, 6);
  cv.setTextDatum(textdatum_t::top_right);
  cv.setTextColor(C_YELLOW);
  snprintf(buf, sizeof(buf), "$ %d", credits);
  cv.drawString(buf, 306, 6);

  int top = constrain(shopSel - 2, 0, N_ITEMS - 5);
  for (int r = 0; r < 5; r++) {
    int i = top + r, y = 27 + r * 21;
    bool sel = i == shopSel;
    uint16_t col = C_WHITE, rcol = C_YELLOW;
    int price = shopPrice(i);
    if (i == 0) { snprintf(name, sizeof(name), nextLevel == level ? "RETRY DELIVERY" : "LAUNCH NEXT DELIVERY"); snprintf(right, sizeof(right), ">>"); col = C_GREEN; rcol = C_GREEN; }
    else if (i == 1) { snprintf(name, sizeof(name), "Fuel +25"); snprintf(right, sizeof(right), "$%d", price); }
    else if (i == 2) { snprintf(name, sizeof(name), "Fill tank"); snprintf(right, sizeof(right), "$%d", price); }
    else if (i == 3) { snprintf(name, sizeof(name), "Repair hull +25"); snprintf(right, sizeof(right), "$%d", price); }
    else if (i == POWER_ITEM) { snprintf(name, sizeof(name), "Power off"); snprintf(right, sizeof(right), "OFF"); col = C_RED; rcol = C_RED; }
    else if (i == CODE_ITEM) { snprintf(name, sizeof(name), "Code machine"); snprintf(right, sizeof(right), "***"); col = C_YELLOW; }
    else {
      int n = i - 4;
      snprintf(name, sizeof(name), "%s", SHIPS[n].name);
      if (n == shipIdx) { snprintf(right, sizeof(right), hull <= 0 ? "WRECKED" : "FLYING"); rcol = hull <= 0 ? C_RED : C_GREEN; }
      else if (owned[n]) { snprintf(right, sizeof(right), hullS[n] <= 0 ? "WRECKED" : "OWNED"); rcol = hullS[n] <= 0 ? C_RED : C_CYAN; }
      else snprintf(right, sizeof(right), "$%d", price);
      col = SHIP_EDGE[n];
    }
    if (price > credits) rcol = C_RED;
    if (sel) cv.fillRoundRect(10, y, 300, 20, 3, rgb(30, 55, 95));
    cv.setFont(&fonts::Font2);
    cv.setTextDatum(textdatum_t::top_left);
    cv.setTextColor(col);
    const bool isShip = i >= 4 && i < CODE_ITEM;
    if (isShip) {  // colour swatch of the ship
      cv.fillRoundRect(16, y + 4, 12, 12, 2, SHIP_BODY[i - 4]);
      cv.drawRoundRect(16, y + 4, 12, 12, 2, SHIP_EDGE[i - 4]);
    }
    cv.drawString(name, isShip ? 34 : 16, y + 2);
    cv.setTextDatum(textdatum_t::top_right);
    cv.setTextColor(rcol);
    cv.drawString(right, 304, y + 2);
  }
  // scroll hints
  if (top > 0) cv.fillTriangle(160, 22, 155, 26, 165, 26, C_GREY);
  if (top < N_ITEMS - 5) cv.fillTriangle(160, 135, 155, 131, 165, 131, C_GREY);

  // details for the selected item
  const Ship& cur = SHIPS[shipIdx];
  if (shopSel == 0) snprintf(buf, sizeof(buf), "Run #%d  -  check fuel and hull first!", nextLevel);
  else if (shopSel <= 2) snprintf(buf, sizeof(buf), shipIdx == 0 ? "Tank: %d / %d  -  Rusty Hauler fuel is free" : "Tank: %d / %d", (int)fuel, (int)cur.fuelCap);
  else if (shopSel == 3) snprintf(buf, sizeof(buf), shipIdx == 0 ? "Hull: %d%%  -  Rusty Hauler repairs are free" : "Hull: %d%%", (int)hull);
  else if (shopSel == POWER_ITEM) snprintf(buf, sizeof(buf), "Saves your game and switches the M5 off.");
  else if (shopSel == CODE_ITEM) snprintf(buf, sizeof(buf), "Know a secret code? Type it in here.");
  else {
    const Ship& t = SHIPS[shopSel - 4];
    snprintf(buf, sizeof(buf), "SPEED %d  FUEL %d  SHIELD %d%%  CARGO x%d",
             (int)t.maxSpeed, (int)t.fuelCap, (int)((1 - t.armor) * 100 + 0.5f), t.cargo);
  }
  cv.setFont(&fonts::Font0);
  cv.setTextDatum(textdatum_t::top_center);
  cv.setTextColor(C_WHITE);
  cv.drawString(buf, 160, 135);
  if (shopMsgT > 0) { cv.setTextColor(C_ORANGE); cv.drawString(shopMsg, 160, 144); }
  else { cv.setTextColor(C_GREY); cv.drawString("A = up    B = buy / select    C = down", 160, 144); }
}

void drawOverlays() {
  char buf[48];
  if (state == PLAY) {
    if (msgT > 0) {
      centerText(msg, 46, &fonts::Font2, C_ORANGE);
    } else if (dist < 900 && speed > DOCK_SPEED) {
      if ((frameNo / 5) % 2) centerText("BRAKE!", 46, &fonts::Font4, C_RED);
    } else if (dist < 900 && hypotf(stationX - px, stationY - py) > DOCK_ALIGN) {
      centerText("LINE UP WITH THE DOCK", 46, &fonts::Font2, C_YELLOW);
    } else if (dist < 900) {
      centerText("DOCKING...", 46, &fonts::Font2, C_GREEN);
    } else if (totalDist - dist < 500 && speed < 60) {
      centerText("TURN THE KNOB TO FLY", 46, &fonts::Font2, C_CYAN);
    }
  } else if (state == DELIVERED) {
    cv.fillRoundRect(50, 30, 220, 96, 6, C_PANEL);
    cv.drawRoundRect(50, 30, 220, 96, 6, C_GREEN);
    centerText("PACKAGE DELIVERED!", 50, &fonts::Font2, C_GREEN);
    snprintf(buf, sizeof(buf), "+ $%d", lastPay);
    centerText(buf, 80, &fonts::Font4, C_YELLOW);
    centerText("Docking at the station shop...", 110, &fonts::Font0, C_GREY);
  } else if (state == SHOP) {
    drawShop();
  } else if (state == CODE) {
    drawCodeMachine();
  } else if (state == GAMEOVER) {
    cv.fillRoundRect(40, 20, 240, 130, 6, C_PANEL);
    cv.drawRoundRect(40, 20, 240, 130, 6, C_RED);
    centerText(overReason, 42, &fonts::Font2, C_RED);
    centerText("PACKAGE LOST", 72, &fonts::Font4, C_ORANGE);
    centerText("A tow ship takes you back to the station.", 100, &fonts::Font0, C_WHITE);
    snprintf(buf, sizeof(buf), "Career: $%d earned, %d packages", earned, delivered);
    centerText(buf, 112, &fonts::Font0, C_GREY);
    if (stateT > 1 && (frameNo / 8) % 2) centerText("Press B to continue", 134, &fonts::Font2, C_CYAN);
  } else if (state == TITLE) {
    centerText("STAR COURIER", 26, &fonts::Font4, C_CYAN);
    centerText("Deliver packages before time runs out", 52, &fonts::Font0, C_WHITE);
    centerText(tiltSteers() ? "KNOB = speed  A/C = left/right  TILT = up/down"
               : pad::present ? "KNOB or A/B = speed   ARROWS = steer"
                              : "KNOB = speed   A/C = left/right", 70, &fonts::Font0, C_YELLOW);
    centerText("Watch engine heat and fuel. Dock to", 86, &fonts::Font0, C_GREY);
    centerText("refuel, repair and buy new ships.", 97, &fonts::Font0, C_GREY);
    if (nCand == 0) {
      centerText("No analog pin found for the knob!", 116, &fonts::Font0, C_RED);
    } else {
      if (!portCAnalog)
        centerText("Plug the knob into PORT B (black)", 114, &fonts::Font0, C_RED);
      snprintf(buf, sizeof(buf), "Throttle test (G%d)", candPin[activeCand]);
      centerText(buf, portCAnalog ? 116 : 126, &fonts::Font0, C_GREY);
      bar(100, 132, 120, 9, throttle, C_GREEN);
    }
    if (hasSave) {
      if ((frameNo / 8) % 2) centerText("Press B to continue", 148, &fonts::Font2, C_GREEN);
      centerText("Hold A for 2 seconds = new game (erases save)", 162, &fonts::Font0, C_GREY);
    } else if ((frameNo / 8) % 2) centerText("Press B to launch", 154, &fonts::Font2, C_GREEN);
  }
}

void render() {
  float cx = viewCX(), cy = VCY;
  if (shake > 0) { cx += frand(-6, 6) * shake * 2.5f; cy += frand(-6, 6) * shake * 2.5f; }
  cv.fillSprite(flash > 0 ? rgb(110, 0, 0) : C_BLACK);
  drawStars(cx, cy);
  drawStation(cx, cy);
  drawRocks(cx, cy);
  drawCockpit();
  drawOverlays();
  cv.pushSprite(0, 0);
}

void setup() {
  Serial.println("STAR COURIER boot");
  setupThrottle();
  imuOk = M5.Imu.isEnabled();
  prefs.begin("courier", false);
  hasSave = loadGame();
  randomSeed(esp_random());

  for (auto& s : stars) resetStar(s, true);
  for (auto& r : rocks) r.alive = false;
}

void loop() {
  static uint32_t last = millis();
  uint32_t now = millis();
  float dt = min((now - last) / 1000.0f, 0.05f);
  last = now;
  frameNo++;

  arcadeUpdate();
  readThrottle(state == TITLE);
  readTilt();
  leds::level(state == PLAY || state == TITLE ? throttle : 0);
  leds::tint(state == TITLE ? 0 : level - 1);
  if (flash > 0) leds::flash(255, 0, 0);
  if (frameNo % 30 == 0) {
    Serial.printf("board=%d portC=%d,%d portB=%d,%d active=%d |", (int)M5.getBoard(),
                  (int)M5.getPin(m5::pin_name_t::port_c_pin1), (int)M5.getPin(m5::pin_name_t::port_c_pin2),
                  (int)M5.getPin(m5::pin_name_t::port_b_pin1), (int)M5.getPin(m5::pin_name_t::port_b_pin2),
                  nCand ? candPin[activeCand] : -1);
    for (int i = 0; i < nCand; i++) Serial.printf(" G%d=%d", candPin[i], analogRead(candPin[i]));
    Serial.printf(" imu=%d tilt=%.2f\n", (int)imuOk, tilt);
  }

  stateT += dt;
  if (shake > 0) shake -= dt;
  if (flash > 0) flash -= dt;
  if (msgT > 0) msgT -= dt;

  switch (state) {
    case TITLE:
      update(dt);
      if (okPressed()) { if (hasSave) continueGame(); else newGame(); }
      else if (hasSave && (M5.BtnA.pressedFor(2000) || pad::Select.pressedFor(2000))) newGame();
      break;
    case PLAY:
      update(dt);
      break;
    case DELIVERED:
      update(dt);
      if (stateT > 2.5f) { state = SHOP; shopSel = 0; speed = 0; shopMsgT = 0; }
      break;
    case SHOP:
      if (shopMsgT > 0) shopMsgT -= dt;
      if (M5.BtnA.wasPressed() || pad::Up.wasPressed() || pad::Left.wasPressed()) { shopSel = (shopSel + N_ITEMS - 1) % N_ITEMS; M5.Speaker.tone(700, 20); }
      if (M5.BtnC.wasPressed() || pad::Down.wasPressed() || pad::Right.wasPressed()) { shopSel = (shopSel + 1) % N_ITEMS; M5.Speaker.tone(700, 20); }
      if (okPressed()) shopBuy();
      break;
    case CODE:
      codeInput();
      break;
    case GAMEOVER:
      throttle = 0;
      padThr = 0;
      update(dt);
      if (stateT > 1 && okPressed()) { state = SHOP; shopSel = 0; shopMsgT = 0; }
      break;
  }
  render();
}

void save() {
  if (state == SHOP || state == CODE) saveGame();
  char line[120];  // for Cat AI
  snprintf(line, sizeof(line), "on delivery %d, has $%d, flies the %s, has delivered %d packages",
           nextLevel, credits, SHIPS[shipIdx].name, delivered);
  profileStatus(0, line);
}

}  // namespace courier

const Game GAME_COURIER = {courier::setup, courier::loop, courier::save};
