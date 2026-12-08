// CAT-AIRLINES (called "catlane" in the code and the save) - build a plane out of parts, then really fly it.
// Like Junk Jalopy, but only planes, in 3D, and the physics takes every part seriously: each wing,
// tail plane, engine, wheel and float pushes on the plane at the place where you built it on.
//
// You own parts. The shop sells single parts, and whole planes: a bought plane goes into the hangar
// and all its parts are yours to build with. Missions pay money: rings, landings, catombs (cat
// bombs), water landings with floats, deliveries, races. FREE FLIGHT has no goal at all.
//
// The files:
//   catlane_data.h    the parts, the islands, the shop planes and the missions
//                     (written by tools/catlane_levels.py: do not edit it by hand)
//   catlane_sim.h     the flight physics (tools/catlane_sim.py is the same thing in Python)
//   catlane_view.h    the 3D picture
//   catlane_pilot.h   the rules of a mission, the co-pilot and the robot pilot (tools/catlane_pilot.py)
//   catlane_hangar.h  the hangar and the shop
//   catlane_fly.h     flying: keys and tilt, camera, instruments, pause, result
//   catlane.cpp       what you own, saving, the menus, the test hook
//
// Flying with the gamepad: the arrows are the stick (UP climbs), or tilt the M5 itself like a stick.
//   A / B = more / less gas, B with the gas off = brakes, A + B = rockets,
//   START = drop a catomb, or fold the wheels in and out (planes with both: hold START for the wheels), SELECT = flaps, hold SELECT = pause.
// Without the gamepad: tilt steers, C / A = more / less gas, B = catomb, wheels or flaps, hold B = pause.
// Tilt can be switched off for the whole arcade: main menu, GYROSCOPE, or the pause list here.
// A co-pilot holds the plane steady and keeps it from stalling. The pause list can send it home.

#include "mini.h"
#include <Preferences.h>
#include <LittleFS.h>

#ifdef ARCADE_DEBUG
extern char dbgLine[700];  // the test hook hands the game a line of text (faces.cpp)
extern bool dbgLineReady;
#endif

namespace catlane {
using namespace mini;

#include "catlane_data.h"
#include "catlane_sim.h"
#include "catlane_view.h"
#include "catlane_pilot.h"

// ---------- what you own ----------
const int N_SLOTS = 12;           // planes that fit in the hangar
const int CELLS = LAYERS * GH * GW;  // the squares of a design: floor 1, what hangs under it, floor 2, floor 3
                                     // (252: a square must fit a byte of the plane file)
uint8_t designs[N_SLOTS][CELLS];
uint8_t owned[N_PARTS];           // how many of every part you have. Each plane may use that many.
int money = 0;
uint8_t stars[N_MISSIONS];        // 0 = not done yet
uint16_t bestT[N_MISSIONS];       // seconds, 0 = none
uint8_t slot = 0;                 // the plane you fly
bool easy = true;                 // the co-pilot helps
uint8_t camMode = 0;              // 0 = from behind, 1 = out of the cockpit
bool mirror = true;               // the hangar puts a part on both sides at once
bool flat = false;                // the hangar shows the building table in 2D, not in 3D
bool noSave = false;              // the test hook switches saving off
bool dirtyDesigns = false;
Preferences prefs;
bool prefsOpen = false;

static const uint16_t SLOT_COL[N_SLOTS] = {rgb(255, 73, 36), rgb(36, 109, 255), rgb(255, 219, 0),  rgb(36, 182, 36),
                                           rgb(255, 146, 0), rgb(255, 109, 170), rgb(73, 219, 255), rgb(182, 182, 170),
                                           rgb(146, 73, 255), rgb(146, 255, 85), rgb(255, 182, 170), rgb(182, 109, 0)};

enum Screen : uint8_t { S_HOME, S_MISSIONS, S_BRIEF, S_HANGAR, S_HMENU, S_LOOK, S_SHOP, S_HELP, S_FLY, S_PAUSE, S_RESULT, S_PICK };
Screen screen = S_HOME;
float screenT = 0;  // seconds on this screen
uint32_t lastMs = 0;

// ---------- small things every screen uses ----------
void beep(int f, int ms) { M5.Speaker.tone(f, ms); }

const char* sayMsg = "";
float sayT = 0;
uint16_t sayCol = 0;
void say(const char* m, uint16_t col = C_YELLOW, int freq = 0) {
  sayMsg = m;
  sayT = 2.8f;
  sayCol = col;
  if (freq) beep(freq, 80);
}

void drawSay(int y) {
  cv.setFont(&fonts::Font0);
  int w = cv.textWidth(sayMsg) + 14;
  cv.fillRoundRect(160 - w / 2, y, w, 16, 5, C_BLACK);
  cv.drawRoundRect(160 - w / 2, y, w, 16, 5, sayCol);
  text(sayMsg, 160, y + 4, &fonts::Font0, sayCol);
}

// text with a black edge, to be read over the sky and the sea
void label(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col, textdatum_t d = textdatum_t::top_left) {
  text(s, x + 1, y + 1, f, C_BLACK, d);
  text(s, x, y, f, col, d);
}

// text over several lines: it breaks at spaces, cols letters to a line. Returns the y under the last line.
int wrapText(const char* s, int x, int y, int cols, int lineH, const lgfx::IFont* f, uint16_t col,
             textdatum_t d = textdatum_t::top_left) {
  char line[56];
  if (cols > 55) cols = 55;
  while (*s) {
    int n = 0, lastSp = -1;
    while (s[n] && n < cols) {
      if (s[n] == ' ') lastSp = n;
      n++;
    }
    if (s[n] && s[n] != ' ' && lastSp > 0) n = lastSp;
    memcpy(line, s, n);
    line[n] = 0;
    text(line, x, y, f, col, d);
    y += lineH;
    s += n;
    while (*s == ' ') s++;
  }
  return y;
}

void fmtTime(char* s, size_t n, int secs) { snprintf(s, n, "%d:%02d", secs / 60, secs % 60); }

void drawStar(int x, int y, int r, uint16_t c) {
  for (int k = 0; k < 5; k++) {
    float a = -1.5708f + k * 1.2566f, b = a + 0.6283f, d = a - 0.6283f;
    cv.fillTriangle(x + (int)(cosf(a) * r), y + (int)(sinf(a) * r), x + (int)(cosf(b) * r * 0.45f), y + (int)(sinf(b) * r * 0.45f),
                    x + (int)(cosf(d) * r * 0.45f), y + (int)(sinf(d) * r * 0.45f), c);
  }
  cv.fillCircle(x, y, (int)(r * 0.45f), c);
}

void panel(int x, int y, int w, int h, uint16_t edge = C_CYAN) {
  cv.fillRoundRect(x, y, w, h, 8, C_BLACK);
  cv.drawRoundRect(x, y, w, h, 8, edge);
}

// a key that repeats while it is held
bool rep(m5::Button_Class& b) { return b.wasPressed() || (b.pressedFor(350) && frameNo % 3 == 0); }
bool kUp() { return rep(pad::Up) || rep(M5.BtnA); }
bool kDown() { return rep(pad::Down) || rep(M5.BtnC); }
bool kLeft() { return rep(pad::Left); }
bool kRight() { return rep(pad::Right); }
bool kBack() { return pad::B.wasPressed(); }

// A list to pick from. Returns the line that was picked, -1 for nothing yet, -2 for "back".
// Every list also has a line to go back, for players without the gamepad.
int listKeys(int& cur, int n) {
  if (kUp()) { cur = (cur + n - 1) % n; beep(600, 15); }
  if (kDown()) { cur = (cur + 1) % n; beep(600, 15); }
  if (okPressed()) { beep(800, 30); return cur; }
  if (kBack()) { beep(500, 30); return -2; }
  return -1;
}

// A switch that is saved wants the gamepad's A, or the M5's B on its own. START is half of
// SELECT + START (back to the menu) and B is one of A + B + C: on the way out of the game they must
// not flip a switch. Ask this before listKeys(), on the same frame.
bool surePick() { return pad::A.wasPressed() || (M5.BtnB.wasPressed() && !M5.BtnA.isPressed() && !M5.BtnC.isPressed()); }

void drawList(const char* const* lines, int n, int cur, int x, int y, int w, int lineH = 18) {
  for (int i = 0; i < n; i++) {
    bool on = i == cur;
    if (on) cv.fillRoundRect(x, y + i * lineH, w, lineH - 2, 5, C_YELLOW);
    text(lines[i], x + w / 2, y + i * lineH + (lineH - 18) / 2, &fonts::Font2, on ? C_BLACK : C_WHITE);
  }
}

// ---------- designs ----------
uint8_t letterPart(char ch) {
  for (int t = 1; t < N_PARTS; t++)
    if (PARTS[t].letter == ch) return t;
  return 0;
}

// the letters of catlane_data.h -> part numbers. out has room for CELLS
void parseDesign(const char* s, uint8_t* out) {
  bool end = false;
  for (int i = 0; i < CELLS; i++) {
    if (!end && !s[i]) end = true;
    out[i] = end ? 0 : letterPart(s[i]);
  }
}

int countIn(int s, uint8_t t) {
  int n = 0;
  for (int i = 0; i < CELLS; i++) n += designs[s][i] == t ? 1 : 0;
  return n;
}
int partsIn(int s) {
  int n = 0;
  for (int i = 0; i < CELLS; i++) n += designs[s][i] ? 1 : 0;
  return n;
}
bool slotEmpty(int s) { return partsIn(s) == 0; }

// the name of a plane: the shop's name, as long as it is built just like the shop built it
void planeName(int s, char* out, size_t n) {
  uint8_t tmp[CELLS];
  for (int k = 0; k < N_PLANES; k++) {
    parseDesign(PLANES[k].design, tmp);
    if (!memcmp(tmp, designs[s], CELLS)) {
      snprintf(out, n, "%s", PLANES[k].name);
      return;
    }
  }
  if (slotEmpty(s)) snprintf(out, n, "EMPTY");
  else snprintf(out, n, "MY PLANE %d", s + 1);
}

// ---------- saving ----------
// The small save memory (namespace "catlane") holds the money, the parts, the stars, the best
// times and the settings. The designs of the planes are a file on the flash file system, packed:
// for every plane a count, then a (square, part) pair for each part.
const char* const PLANE_FILE = "/catlane.pln";
const char* const PLANE_TMP = "/catlane.tmp";  // written first, then renamed

void saveProgress() {
  if (noSave) return;
  prefs.putInt("money", money);
  prefs.putBytes("owned", owned, sizeof(owned));
  prefs.putBytes("stars", stars, sizeof(stars));
  prefs.putBytes("best", bestT, sizeof(bestT));
  prefs.putUChar("slot", slot);
  // (the 2 was Catlane's own tilt switch. That is the arcade's GYROSCOPE setting now: leave the 2 free.)
  prefs.putUChar("set", (easy ? 0 : 1) | (camMode ? 4 : 0) | (mirror ? 0 : 8) | (flat ? 16 : 0));
}

void saveDesigns() {
  if (noSave || !dirtyDesigns) return;
  static uint8_t buf[4 + N_SLOTS * (1 + 2 * MAXP)];
  size_t n = 0;
  buf[n++] = 'C'; buf[n++] = 'P'; buf[n++] = 1; buf[n++] = N_SLOTS;
  for (int s = 0; s < N_SLOTS; s++) {
    size_t at = n++;
    int cnt = 0;
    for (int i = 0; i < CELLS && cnt < MAXP; i++)
      if (designs[s][i]) {
        buf[n++] = i;
        buf[n++] = designs[s][i];
        cnt++;
      }
    buf[at] = cnt;
  }
  const char* tmp = PLANE_TMP;
  File f = LittleFS.open(tmp, "w");
  bool ok = (bool)f;
  if (ok) ok = f.write(buf, n) == n;
  if (f) f.close();
  if (ok) {
    LittleFS.remove(PLANE_FILE);
    ok = LittleFS.rename(tmp, PLANE_FILE);
  }
  if (!ok) { lg::add("catlane planes NOT saved"); return; }
  dirtyDesigns = false;
  lg::add("catlane planes saved bytes=%d", (int)n);
}

bool loadDesigns() {
  // The power may go between "remove the old file" and "rename the new one" in saveDesigns(): then
  // the planes are still there, under the temporary name.
  if (!LittleFS.exists(PLANE_FILE) && LittleFS.exists(PLANE_TMP)) {
    bool ok = LittleFS.rename(PLANE_TMP, PLANE_FILE);
    lg::add("catlane planes found in the temporary file ok=%d", (int)ok);
  }
  if (!LittleFS.exists(PLANE_FILE)) return false;
  File f = LittleFS.open(PLANE_FILE, "r");
  if (!f) return false;
  bool ok = f.read() == 'C' && f.read() == 'P' && f.read() == 1;
  int ns = ok ? f.read() : 0;
  for (int s = 0; ok && s < ns; s++) {
    int cnt = f.read();
    if (cnt < 0) break;
    for (int k = 0; k < cnt; k++) {
      int i = f.read(), t = f.read();
      if (t < 0) { ok = false; break; }
      if (s < N_SLOTS && i < CELLS && t > 0 && t < N_PARTS) designs[s][i] = t;
    }
  }
  f.close();
  return ok;
}

// reads an array that may have been saved shorter (an older game with fewer parts or missions)
void loadBytes(const char* key, void* to, size_t size) {
  size_t n = prefs.getBytesLength(key);
  if (n > 0 && n <= size) prefs.getBytes(key, to, n);
}

void loadAll() {
  memset(designs, 0, sizeof(designs));
  memset(owned, 0, sizeof(owned));
  memset(stars, 0, sizeof(stars));
  memset(bestT, 0, sizeof(bestT));
  money = 300;
  if (prefs.isKey("owned")) {
    money = prefs.getInt("money", 300);
    loadBytes("owned", owned, sizeof(owned));
    loadBytes("stars", stars, sizeof(stars));
    loadBytes("best", bestT, sizeof(bestT));
    slot = prefs.getUChar("slot", 0) % N_SLOTS;
    uint8_t st = prefs.getUChar("set", 0);
    easy = !(st & 1);
    if (st & 2) {  // an old save with Catlane's own "tilt off": hand it to the arcade's setting, once
      arcadeTiltSet(false);
      prefs.putUChar("set", st & ~2);
    }
    camMode = (st & 4) ? 1 : 0;
    mirror = !(st & 8);
    flat = st & 16;
  }
  loadDesigns();  // (also when the small save memory was wiped: the planes are a file)
  bool any = false;
  for (int s = 0; s < N_SLOTS; s++) any = any || !slotEmpty(s);
  if (!any) {  // a new game (or the planes got lost): the KITTEN stands in the hangar
    parseDesign(PLANES[0].design, designs[0]);
    slot = 0;
    dirtyDesigns = true;
  }
  // you own at least the parts your planes are made of
  for (int s = 0; s < N_SLOTS; s++)
    for (int t = 1; t < N_PARTS; t++) {
      int c = countIn(s, t);
      if (c > owned[t]) owned[t] = c;
    }
}

void openBrief(int m);
int missionPay(int m);
void openHangar();
void openMissions();
void openHome();

#include "catlane_hangar.h"
#include "catlane_fly.h"

// ---------- the plane on the ground, with the camera going round it ----------
void parkPlane() {
  pl.build(designs[slot]);
  const Runway& r = RUNWAYS[0];
  pl.placeOnGround(r.cx - cosf(r.hdg) * (r.len / 2 - 15), r.cz - sinf(r.hdg) * (r.len / 2 - 15), r.hdg);
  flyPaint = SLOT_COL[slot];
  misN = 0;
  mis = &MISSIONS[0];
  gi = 0;
  result = RES_NONE;
  robotOn = false;
  windX = windZ = windGust = 0;
  for (Bomb& b : bombs) b.on = false;
  for (Puff& p : puffs) p.life = 0;
  memset(targetHit, 0, sizeof(targetHit));
}

// a: where the camera is on its way round. side: how far right of the middle the plane stands (metres)
void drawParked(float a, float dist, float side) {
  float cx = pl.p[0] + cosf(a) * dist, cz = pl.p[2] + sinf(a) * dist, cy = pl.p[1] + dist * 0.28f;
  lookAt(cx, cy, cz, pl.p[0] - sinf(a) * side, pl.p[1] + 0.3f, pl.p[2] + cosf(a) * side);
  drawTerrain();
  if (pl.cock >= 0) drawShadow(pl);
  addWorldItems(true, false);
  drawItems();
}

// ---------- the first screen ----------
int homeSel = 0;

void openHome() {
  parkPlane();
  screen = S_HOME;
  screenT = 0;
}

void homeLoop(float dt) {
  static char tl[16];  // the arcade's GYROSCOPE switch, here too. It shows what really happens.
  snprintf(tl, sizeof(tl), "TILT: %s", !M5.Imu.isEnabled() ? "NONE" : arcadeTilt() ? "ON" : "OFF");
  static const char* const lines[] = {"FLY", "HANGAR", "SHOP", "HOW TO FLY", tl};
  flightT += dt;  // the pirate ship sails on
  bool sure = surePick();
  int pick = listKeys(homeSel, 5);
  if (pick == 0) { openMissions(); return; }
  if (pick == 1) { openHangar(); return; }
  if (pick == 2) { openShop(); return; }
  if (pick == 3) {
    screen = S_HELP;
    screenT = 0;
    lg::add("catlane help page=1");
    return;
  }
  if (pick == 4 && sure) {  // the list stays open
    if (!M5.Imu.isEnabled()) say("This M5 has no motion sensor.", C_GREY);
    else if (!pad::present) say("No gamepad: tilt has to steer.", C_GREY);
    else {
      arcadeTiltSet(!arcadeTiltWanted());  // saved and logged there
      say(arcadeTiltWanted() ? "Tilt steers again, in every game." : "Tilt is off in every game: the arrows steer.");
    }
  }
  drawParked(screenT * 0.35f + 2.4f, 17, 5);
  char s[40], nm[24];
  label("CAT-AIRLINES", 8, 6, &fonts::Font4, C_YELLOW);
  label("build a plane, then really fly it", 9, 34, &fonts::Font0, C_WHITE);
  snprintf(s, sizeof(s), "$%d", money);
  label(s, 312, 8, &fonts::Font2, C_YELLOW, textdatum_t::top_right);
  panel(6, 52, 116, 5 * 20 + 12);
  drawList(lines, 5, homeSel, 12, 58, 104, 20);
  planeName(slot, nm, sizeof(nm));
  label(nm, 312, 198, &fonts::Font2, C_WHITE, textdatum_t::top_right);
  if (sayT > 0) drawSay(170);
  hints("", pad::present ? "A: GO" : "B: GO", "");
}

// ---------- the list of missions ----------
int misSel = 1, misTop = 0;

// what a mission pays now: in full the first time, a fifth after that, and more at a high CAT5 level
int missionPay(int m) {
  int p = stars[m] ? MISSIONS[m].reward / 5 : MISSIONS[m].reward;
  return p + p * perkAirPct() / 100;
}

// Two missions are open at the start. Every mission you finish opens one more.
bool missionOpen(int m) {
  if (m == 0) return true;
  int done = 0;
  for (int i = 1; i < N_MISSIONS; i++) done += stars[i] > 0 ? 1 : 0;
  return done >= m - 2;
}

void openMissions() {
  screen = S_MISSIONS;
  screenT = 0;
}

void missionsLoop() {
  const int n = N_MISSIONS + 1, rows = 9, lh = 21, y0 = 24;
  char s[40];
  int pick = listKeys(misSel, n);
  if (pick == -2 || pick == N_MISSIONS) { openHome(); return; }
  if (pick >= 0) {
    if (!missionOpen(pick)) {
      say("Locked. Do the missions before it first.", C_RED, 200);
      lg::add("catlane locked m=%d", pick);
    }
    else { openBrief(pick); return; }
  }
  cv.fillRect(0, 0, W, H, C_BLACK);
  text("MISSIONS", 4, 2, &fonts::Font2, C_CYAN, textdatum_t::top_left);
  snprintf(s, sizeof(s), "$%d", money);
  text(s, 316, 2, &fonts::Font2, C_YELLOW, textdatum_t::top_right);
  if (misSel < misTop) misTop = misSel;
  if (misSel >= misTop + rows) misTop = misSel - rows + 1;
  for (int k = 0; k < rows && misTop + k < n; k++) {
    int i = misTop + k, y = y0 + k * lh;
    bool on = i == misSel;
    if (on) cv.fillRoundRect(2, y, 316, lh - 2, 5, C_YELLOW);
    if (i == N_MISSIONS) {
      text("BACK", 160, y + 1, &fonts::Font2, on ? C_BLACK : C_CYAN);
      continue;
    }
    bool open = missionOpen(i);
    uint16_t col = on ? C_BLACK : open ? C_WHITE : C_GREY;
    if (i) {
      snprintf(s, sizeof(s), "%d", i);
      text(s, 20, y + 6, &fonts::Font0, col, textdatum_t::top_right);
    }
    text(MISSIONS[i].name, 26, y + 1, &fonts::Font2, col, textdatum_t::top_left);
    if (!open) text("locked", 314, y + 6, &fonts::Font0, col, textdatum_t::top_right);
    else if (i) {
      // on the yellow line: black stars are yours, pale ones are still to get
      for (int st = 0; st < 3; st++)
        drawStar(236 + st * 14, y + 9, 5, st < stars[i] ? (on ? C_BLACK : C_YELLOW) : (on ? rgb(219, 182, 85) : C_DARK));
      snprintf(s, sizeof(s), "$%d", missionPay(i));
      text(s, 314, y + 6, &fonts::Font0, on ? C_BLACK : C_YELLOW, textdatum_t::top_right);
    }
  }
  if (sayT > 0) drawSay(200);
  if (pad::present) hints("B: BACK", "A: PICK", "");
  else hints("UP", "PICK", "DOWN");
}

// ---------- before a mission: what to do, and with which plane ----------
int briefM = 1, briefSel = 0;
const char* briefWhy = nullptr;  // why this plane cannot fly this mission
uint8_t robotDesign[CELLS];

// nullptr: this plane may fly mission m. (It uses the plane "pl" to count the parts that are joined on.)
const char* cantFly(int m, const uint8_t* d) {
  pl.build(d);
  const Mission& M = MISSIONS[m];
  if (pl.cock < 0) return "This plane has no cockpit";
  if (m == 0) return nullptr;
  if ((M.need & NEED_BAY) && pl.nBays == 0) return "It needs a CATOMB BAY";
  if ((M.need & NEED_FLOAT) && pl.nFloats == 0) return "It needs FLOATS";
  if ((M.need & NEED_CARGO) && pl.nCargo == 0) return "It needs a CARGO BOX";
  if ((M.need & NO_ENGINE) && pl.nEngines > 0) return "Engines are not allowed here";
  if (M.start == START_RUNWAY && pl.nWheels == 0) return "It needs WHEELS";
  return nullptr;
}

void nextSlot(int dir) {
  for (int k = 0; k < N_SLOTS; k++) {
    slot = (slot + dir + N_SLOTS) % N_SLOTS;
    if (!slotEmpty(slot)) return;
  }
}

void openBrief(int m) {
  briefM = m;
  briefSel = 0;
  screen = S_BRIEF;
  screenT = 0;
  if (slotEmpty(slot)) nextSlot(1);
  briefWhy = cantFly(m, designs[slot]);
  lg::add("catlane brief m=%d plane=%d", m, slot + 1);
}

void briefLoop() {
  const Mission& M = MISSIONS[briefM];
  char s[64], d[16], nm[24];
  const char* lines[3];
  int n = 0;
  lines[n++] = "FLY";
  if (briefM > 0) lines[n++] = "WATCH A ROBOT CAT";
  lines[n++] = "BACK";
  if (kLeft() || kRight()) {
    nextSlot(kLeft() ? -1 : 1);
    briefWhy = cantFly(briefM, designs[slot]);
    beep(600, 15);
    lg::add("catlane plane=%d", slot + 1);
  }
  int pick = listKeys(briefSel, n);
  if (pick == -2 || pick == n - 1) { openMissions(); return; }
  if (pick == 0) {
    if (briefWhy) {
      say(briefWhy, C_RED, 200);
      lg::add("catlane cannot fly m=%d: %s", briefM, briefWhy);
    } else {
      cameFrom = 0;
      demo = false;
      speedX = 1;
      startFlight(briefM, designs[slot], false, SLOT_COL[slot]);
      return;
    }
  } else if (pick == 1) {  // the robot shows how, with the plane the mission was tried with
    parseDesign(M.test, robotDesign);
    cameFrom = 0;
    demo = true;
    speedX = 1;
    startFlight(briefM, robotDesign, true, SLOT_COL[M.plane % N_SLOTS]);
    lg::add("catlane watch m=%d", briefM);
    return;
  }

  cv.fillRect(0, 0, W, H, C_BLACK);
  text(M.name, 4, 2, &fonts::Font2, C_YELLOW, textdatum_t::top_left);
  snprintf(s, sizeof(s), "$%d", money);
  text(s, 316, 2, &fonts::Font2, C_YELLOW, textdatum_t::top_right);

  // the map: the start (green) and the goals in their order
  drawMap(6, 24, 50);
  float sx = M.sx, sz = M.sz;
  if (M.start == START_RUNWAY) {
    const Runway& r = RUNWAYS[(int)M.sx];
    sx = r.cx - cosf(r.hdg) * r.len / 2;
    sz = r.cz - sinf(r.hdg) * r.len / 2;
  }
  if (briefM > 0) cv.fillRect(mapX(sz) - 2, mapY(sx) - 2, 5, 5, C_GREEN);
  for (int i = 0; i < M.nGoals; i++) {
    const Goal& g = GOALS[M.goal0 + i];
    float x, y, z;
    if (!goalPlace(g, x, y, z)) continue;
    if (g.type == G_BOMB && TARGETS[(int)g.a].orbit > 0) {  // it sails in a circle
      x = TARGETS[(int)g.a].cx;
      z = TARGETS[(int)g.a].cz;
      cv.drawCircle(mapX(z), mapY(x), (int)(TARGETS[(int)g.a].orbit / 50), C_RED);
    }
    int px = mapX(z), py = mapY(x);
    cv.fillCircle(px, py, 5, g.type == G_BOMB ? C_RED : g.type == G_RING ? C_YELLOW : C_WHITE);
    snprintf(s, sizeof(s), "%d", i + 1);
    text(s, px + 1, py - 3, &fonts::Font0, C_BLACK);
  }
  // what the marks on the map mean
  static const char* const key[4] = {"start", "ring", "land", "catomb"};
  const uint16_t keyCol[4] = {C_GREEN, C_YELLOW, C_WHITE, C_RED};
  for (int k = 0; k < 4; k++) {
    int kx = 6 + (k % 2) * 58, ky = 174 + (k / 2) * 11;
    cv.fillRect(kx, ky + 1, 5, 5, keyCol[k]);
    text(key[k], kx + 8, ky, &fonts::Font0, C_GREY, textdatum_t::top_left);
  }
  if (briefM > 0) text("1 2 3: in this order", 6, 197, &fonts::Font0, C_GREY, textdatum_t::top_left);

  // the words
  const int px = 132;
  int y = wrapText(M.hint, px, 24, 30, 10, &fonts::Font0, C_WHITE) + 4;
  if (briefM > 0) {
    if (stars[briefM]) snprintf(s, sizeof(s), "PAY $%d (done before)", missionPay(briefM));
    else snprintf(s, sizeof(s), "PAY $%d", missionPay(briefM));
    text(s, px, y, &fonts::Font0, C_YELLOW, textdatum_t::top_left);
    y += 11;
    fmtTime(d, sizeof(d), starTime(briefM));
    snprintf(s, sizeof(s), "3 stars: %s, nothing broken", d);
    text(s, px, y, &fonts::Font0, C_GREY, textdatum_t::top_left);
    y += 11;
    if (bestT[briefM]) {
      fmtTime(d, sizeof(d), bestT[briefM]);
      snprintf(s, sizeof(s), "YOUR BEST %s", d);
      text(s, px, y, &fonts::Font0, C_WHITE, textdatum_t::top_left);
      for (int st = 0; st < 3; st++) drawStar(px + 110 + st * 12, y + 3, 4, st < stars[briefM] ? C_YELLOW : C_DARK);
      y += 11;
    }
    if (M.limit) {
      fmtTime(d, sizeof(d), M.limit);
      snprintf(s, sizeof(s), "TIME LIMIT %s", d);
      text(s, px, y, &fonts::Font0, C_ORANGE, textdatum_t::top_left);
      y += 11;
    }
    if (fabsf(M.windX) + fabsf(M.windZ) > 0.5f) {
      snprintf(s, sizeof(s), "WIND %d km/h, in gusts", (int)(hyp(M.windX, M.windZ) * 3.6f + 0.5f));
      text(s, px, y, &fonts::Font0, C_CYAN, textdatum_t::top_left);
      y += 11;
    }
  } else text("Stop on a runway for new fuel.", px, y, &fonts::Font0, C_GREY, textdatum_t::top_left);

  // the plane
  planeName(slot, nm, sizeof(nm));
  cv.drawRoundRect(px, 110, 184, 38, 6, SLOT_COL[slot]);
  snprintf(s, sizeof(s), pad::present ? "<  %s  >" : "%s", nm);
  text(s, px + 92, 113, &fonts::Font2, SLOT_COL[slot]);
  if (briefWhy) text(briefWhy, px + 92, 133, &fonts::Font0, C_RED);
  else text("ready to fly", px + 92, 133, &fonts::Font0, C_GREEN);
  drawList(lines, n, briefSel, px, 156, 184, 20);
  if (sayT > 0) drawSay(200);
  if (pad::present) hints("< > OTHER PLANE", "A: PICK", "B: BACK");
  else hints("UP", "PICK", "DOWN");
}

// ---------- how to fly ----------
int helpPage = 0;
const int HELP_PAGES = 4;
static const char* const HELP_TITLE[HELP_PAGES] = {"HOW TO FLY", "TAKE OFF AND LAND", "HOW TO BUILD", "FLOORS AND FOLDING WHEELS"};
static const char* const HELP_PAD[HELP_PAGES][5] = {
  {"THE ARROWS are the stick: UP climbs, DOWN dives, LEFT and RIGHT turn. Or tilt the M5 itself like a stick.",
   "A: more gas.  B: less gas.  B with the gas off: the brakes.",
   "START: drop a catomb.  SELECT: flaps.  A + B: rockets.",
   "A co-pilot cat keeps the plane steady and out of a stall. Gas makes it climb: with too little gas it sinks.",
   "Hold SELECT: pause. There you can send the co-pilot home (loops and rolls!) and switch tilt off."},
  {"TAKE OFF: hold A until the gas is full, then hold UP. The plane lifts off when it is fast enough.",
   "LAND: come from far away, in line with the runway, low and slow, the gas at about a third.",
   "Over the start of the runway take the gas off (hold B) and let it sink. Keep B held: brakes.",
   "Stop on any runway and you get new fuel and new catombs.",
   "Planes with floats take off from the water and land between the buoys."},
  {"Every plane needs a cockpit, wings, an aileron far out on each side, a tail plane and a fin at the back, and wheels or floats under it.",
   "The red dot (the weight) must be a little in front of the blue arrow (the lift).",
   "A propeller needs free air in front of it, a jet behind it.",
   "Buy a plane in the shop and all its parts are yours: take it apart and build your own.",
   "The hangar tells you what is wrong with a plane. Then try it: TEST FLIGHT. Hold SELECT there to build in 2D or in 3D."},
  {"A plane has three floors. SELECT goes to the next floor: build a second wing on top, or a tail on the fin.",
   "A part must touch another one: beside it, above it or below it. Wheels and floats hang under floor 1.",
   "FOLD WHEELS and WHEEL FLOATS: YOU work them. START puts them in and out (with a catomb bay: hold START).",
   "Wheels OUT before you land on a runway, IN before you land on water. The horn warns you.",
   "An AUTO COCKPIT (in the shop, at PARTS) works the wheels by itself."},
};

void helpLoop() {
  int pageWas = helpPage;
  if (kRight() || okPressed()) { helpPage++; beep(600, 15); }
  if (kLeft() && helpPage > 0) { helpPage--; beep(600, 15); }
  if (helpPage != pageWas && helpPage < HELP_PAGES) lg::add("catlane help page=%d", helpPage + 1);
  if (kBack() || helpPage >= HELP_PAGES) {
    helpPage = 0;
    openHome();
    return;
  }
  char s[24];
  cv.fillRect(0, 0, W, H, C_BLACK);
  text(HELP_TITLE[helpPage], 6, 4, &fonts::Font2, C_CYAN, textdatum_t::top_left);
  snprintf(s, sizeof(s), "%d of %d", helpPage + 1, HELP_PAGES);
  text(s, 314, 8, &fonts::Font0, C_GREY, textdatum_t::top_right);
  int y = 28;
  for (int i = 0; i < 5; i++) {
    const char* t = HELP_PAD[helpPage][i];
    if (helpPage == 0 && i == 0 && !arcadeTiltWanted())  // tilt is switched off (and it says where)
      t = "THE ARROWS are the stick: UP climbs, DOWN dives, LEFT and RIGHT turn. (Tilt is off: TILT on the first screen.)";
    if (helpPage == 0 && i == 0 && !pad::present)
      t = "Tilt the M5 like a stick: tip it away to dive, towards you to climb, lean it to turn.";
    if (helpPage == 0 && i == 1 && !pad::present) t = "C: more gas.  A: less gas, and then the brakes.";
    if (helpPage == 0 && i == 2 && !pad::present) t = "B: drop a catomb, or the flaps.  A + C: rockets.";
    if (helpPage == 0 && i == 4 && !pad::present) t = "Hold B: pause. There you can send the co-pilot home.";
    if (helpPage == 1 && i == 0 && !pad::present)
      t = "TAKE OFF: hold C until the gas is full, then tip the M5 towards you. The plane lifts off when it is fast enough.";
    if (helpPage == 1 && i == 2 && !pad::present)
      t = "Over the start of the runway take the gas off (hold A) and let it sink. Keep A held: brakes.";
    if (helpPage == 2 && i == 4 && !pad::present)
      t = "The hangar tells you what is wrong with a plane. Then try it: TEST FLIGHT. Hold B there, then BUILD IN: 2D or 3D.";
    if (helpPage == 3 && i == 0 && !pad::present)
      t = "A plane has three floors. Hold B, then BUILD ON FLOOR: build a second wing on top, or a tail on the fin.";
    if (helpPage == 3 && i == 2 && !pad::present)
      t = "FOLD WHEELS and WHEEL FLOATS: YOU work them. B puts them in and out (with catombs on board: hold B, then WHEELS).";
    y = wrapText(t, 8, y, 50, 11, &fonts::Font0, i % 2 ? C_WHITE : C_YELLOW) + 7;
  }
  if (pad::present) hints(helpPage ? "< BEFORE" : "", "A: NEXT", "B: BACK");
  else hints("", "B: NEXT", "");
}

// ---------- the hangar's "look at it" and "test flight" ----------
void openLook() {
  parkPlane();
  screen = S_LOOK;
  screenT = 0;
}

void lookLoop() {
  if (screenT > 0.3f && (okPressed() || kBack() || M5.BtnA.wasPressed() || M5.BtnC.wasPressed())) {
    openHangar();
    return;
  }
  drawParked(screenT * 0.6f + 2.4f, 11 + pl.span, 0);
  char nm[24];
  planeName(slot, nm, sizeof(nm));
  label(nm, 160, 6, &fonts::Font2, C_WHITE, textdatum_t::top_center);
  hints("", "ANY KEY: BACK", "");
}

void testFlight() {
  const char* why = cantFly(0, designs[slot]);
  if (why) {
    say(why, C_RED, 200);
    lg::add("catlane cannot fly: %s", why);
    openHangar();  // (with it the key that picked this does not build)
    return;
  }
  cameFrom = 1;
  demo = false;
  speedX = 1;
  startFlight(0, designs[slot], false, SLOT_COL[slot]);
}

// ---------- the test hook: lines the PC sends as "g..." (tools/m5test.py) ----------
// After any of them nothing is saved until the M5 restarts.
//   g<n> [speed]  the robot flies mission n with the plane the mission was tried with (speed 50 = as fast as it can)
//   gh<n>         a person flies mission n with that plane       gp<n>  the numbers of shop plane n
//   gs<x>         go to a screen: o home, m missions, h hangar, s shop, ? help, b<n> the briefing of mission n
//   ge<0|1>       co-pilot off / on     gv<0|1> view     gm<n> money     gt  say where the game is
//   gw<k> <m>    the robot flies mission m with shop plane k, as fast as it can     gd<k>  shop plane k stands in the hangar
//   gr<n>         print the flight every n pilot frames (25 = once a second, 0 = never)
//   gf<n>         the tank is n hundredths full (gf0: out of fuel, now)
#ifdef ARCADE_DEBUG
int fpsCount = 0, fpsNow = 0;  // pictures in the last second
uint32_t fpsT = 0;

void dbgGo(const char* s) {
  noSave = true;
  while (*s == ' ') s++;
  if (*s == 'p') {
    int k = constrain(atoi(s + 1), 0, N_PLANES - 1);
    parseDesign(PLANES[k].design, robotDesign);
    pl.build(robotDesign);
    apSpeeds();
    Serial.printf("CATLANE plane %s kg=%.1f wing=%.2f slowest=%.2f climb=%.2f at=%.2f tail=%.4f comx=%.3f comy=%.3f fuel=%.0f "
                  "I=%.1f %.1f %.1f slope=%.3f kind=%.4f f=%.3f\n",
                  PLANES[k].name, pl.mass, pl.area, ap.vs, apClimbs(ap.vy) * ap.vy, ap.vy, pl.tailSet, pl.com[0], pl.com[1],
                  pl.fuelMax, pl.I[0][0], pl.I[1][1], pl.I[2][2], pl.slope, pl.kInd, ap.f);
  } else if (*s == 'd') {
    parseDesign(PLANES[constrain(atoi(s + 1), 0, N_PLANES - 1)].design, designs[slot]);
    for (int t = 1; t < N_PARTS; t++) owned[t] = max((int)owned[t], countIn(slot, t) + 2);
    openHangar();
    Serial.printf("CATLANE screen=%d\n", (int)screen);
  } else if (*s == 'w' || *s == 'q') {  // (gq: the same plane, but a person flies it)
    bool person = *s++ == 'q';
    int k = constrain(atoi(s), 0, N_PLANES - 1);
    while (isdigit((unsigned char)*s)) s++;
    int m = constrain(atoi(s), 0, N_MISSIONS - 1);
    parseDesign(PLANES[k].design, robotDesign);
    cameFrom = 0;
    demo = false;
    speedX = person ? 1 : 50;
    startFlight(m, robotDesign, !person, SLOT_COL[k % N_SLOTS]);
    traceEvery = 25;
    Serial.printf("CATLANE start m=%d %s plane=%s\n", m, mis->name, PLANES[k].name);
  } else if (*s == 'h' || isdigit((unsigned char)*s)) {
    bool person = *s == 'h';
    if (person) s++;
    int m = constrain(atoi(s), 0, N_MISSIONS - 1);
    while (isdigit((unsigned char)*s)) s++;
    int sp = atoi(s);
    parseDesign(MISSIONS[m].test, robotDesign);
    cameFrom = 0;
    demo = false;
    speedX = person ? 1 : max(1, sp);
    startFlight(m, robotDesign, !person, SLOT_COL[MISSIONS[m].plane % N_SLOTS]);
    traceEvery = 25;
    Serial.printf("CATLANE start m=%d %s %s kg=%.1f slowest=%.2f\n", m, mis->name, person ? "person" : "robot", pl.mass, ap.vs);
  } else if (*s == 's') {
    robotOn = demo = false;
    traceEvery = 0;
    speedX = 1;
    switch (s[1]) {
      case 'm': openMissions(); break;
      case 'h': openHangar(); break;
      case 's': openShop(); break;
      case '?': screen = S_HELP; screenT = 0; helpPage = atoi(s + 2); break;
      case 'b': openBrief(constrain(atoi(s + 2), 0, N_MISSIONS - 1)); break;
      default: openHome(); break;
    }
    Serial.printf("CATLANE screen=%d\n", (int)screen);
  } else if (*s == 'e') {
    easy = s[1] != '0';
    Serial.printf("CATLANE copilot=%d\n", (int)easy);
  } else if (*s == 'v') {
    camMode = s[1] == '1' ? 1 : 0;
    Serial.printf("CATLANE view=%d\n", (int)camMode);
  } else if (*s == 'm') {
    money = atoi(s + 1);
    Serial.printf("CATLANE money=%d\n", money);
  } else if (*s == 'f') {
    pl.fuel = pl.fuelMax * constrain(atoi(s + 1), 0, 100) / 100.0f;
    Serial.printf("CATLANE fuel=%.1f\n", pl.fuel);
  } else if (*s == 'r') {
    traceEvery = max(0, atoi(s + 1));
    Serial.printf("CATLANE trace=%d\n", traceEvery);
  } else {
    Serial.printf("CATLANE state screen=%d slot=%d money=%d m=%d goal=%d t=%.1f result=%d x=%.0f y=%.1f z=%.0f v=%.1f gas=%.2f "
                  "fuel=%.1f catombs=%d lost=%d down=%d hdg=%.0f fps=%d gear=%.2f tilt=%d\n",
                  (int)screen, slot + 1, money, misN, gi, flightT, (int)result, pl.p[0], pl.p[1], pl.p[2], pl.airspeed, ctl.thr,
                  pl.fuel, pl.bombs, lostParts, (int)(pl.onGround || pl.onWater), pl.heading() * 57.2958f, fpsNow, pl.gear,
                  (int)(M5.Imu.isEnabled() && arcadeTilt()));
  }
}
#endif

// ---------- the game ----------
void setup() {
  frameNo = 0;
  randomSeed(esp_random());
  if (!prefsOpen) {
    prefs.begin("catlane", false);
    prefsOpen = true;
  }
  viewBegin();
  findZones();
  loadAll();
  lastMs = millis();
  openHome();
  lg::add("catlane start money=%d plane=%d", money, slot + 1);
}

void loop() {
  uint32_t now = millis();
  float dt = (now - lastMs) / 1000.0f;
  lastMs = now;
  if (dt > 0.1f) dt = 0.1f;  // after a pause, or when the M5 is slow, the game does not jump ahead
  frameNo++;
  arcadeUpdate();
#ifdef ARCADE_DEBUG
  fpsCount++;
  if (now - fpsT >= 1000) {
    fpsNow = fpsCount * 1000 / (now - fpsT);
    fpsCount = 0;
    fpsT = now;
  }
  if (dbgLineReady) {
    dbgLineReady = false;
    dbgGo(dbgLine);
  }
#endif
  screenT += dt;
  if (sayT > 0) sayT -= dt;
  skipDraw = false;
  switch (screen) {
    case S_HOME: homeLoop(dt); break;
    case S_MISSIONS: missionsLoop(); break;
    case S_BRIEF: briefLoop(); break;
    case S_HANGAR: hangarLoop(); break;
    case S_HMENU: hangarMenuLoop(); break;
    case S_LOOK: lookLoop(); break;
    case S_SHOP: shopLoop(); break;
    case S_HELP: helpLoop(); break;
    case S_FLY: flyLoop(dt); break;
    case S_PAUSE: pauseLoop(); break;
    case S_RESULT: resultLoop(dt); break;
    case S_PICK: pickLoop(); break;
  }
  leds::level(screen == S_FLY || screen == S_PAUSE ? ctl.thr : 0.2f);
  if (!skipDraw) cv.pushSprite(0, 0);
}

void save() {
  saveDesigns();
  saveProgress();
  if (noSave) return;
  int done = 0, st = 0, planes = 0;
  for (int i = 1; i < N_MISSIONS; i++) {
    done += stars[i] > 0 ? 1 : 0;
    st += stars[i];
  }
  for (int s = 0; s < N_SLOTS; s++) planes += slotEmpty(s) ? 0 : 1;
  char line[96];  // for Cat AI
  snprintf(line, sizeof(line), "%d of %d missions done, %d of %d stars, $%d, %d planes in the hangar", done, N_MISSIONS - 1, st,
           3 * (N_MISSIONS - 1), money, planes);
  profileStatus(13, line);
}

}  // namespace catlane

const Game GAME_CATLANE = {catlane::setup, catlane::loop, catlane::save};
