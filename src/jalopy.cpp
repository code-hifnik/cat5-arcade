// JUNK JALOPY - build a vehicle out of parts, then drive it to the flag (M5Stack)
// The same code is also JUNK JALOPY 3D (mode3d): there you steer by tilting the M5.
// Garage: A = cursor right, C = cursor down, B = change part, hold B = GO, hold A = levels,
//         hold C = workshop (build every part yourself, out of pieces)
// Driving: C = gas, A = reverse, tap B = rockets (then: dive / come up, with a Sub tank),
//          hold B = back to the garage
//
// With the Faces gamepad:
// Garage:  arrows = cursor, A = next part, B = the part before, hold A = take the part away,
//          hold B (twice) = clear the whole vehicle,
//          SELECT = workshop, hold SELECT = levels, START = GO.
//          3D: hold B and press up / down to change lane.
// Driving: 2D: right = gas, left = reverse, up / down = lean in the air, B = brake.
//          3D: up = gas, down = reverse, left / right = steer, B = camera.
//          A = rockets (then: dive / come up), SELECT = try again from the start, START = back to the garage.
// Space ships (2D game only, see space.h) have their own list of levels: SELECT in the level list goes there.

#include "common.h"
#include <Preferences.h>
#include <LittleFS.h>
#include "sim.h"
#include "space_tex.h"

#ifdef ARCADE_DEBUG
extern char dbgLine[700];  // the test hook in faces.cpp
extern bool dbgLineReady;
#endif

namespace jalopy {

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

static const uint16_t C_BLACK = rgb(0, 0, 0);
static const uint16_t C_WHITE = rgb(255, 255, 255);
static const uint16_t C_GREY = rgb(140, 140, 150);
static const uint16_t C_DARK = rgb(44, 46, 58);
static const uint16_t C_PANEL = rgb(24, 26, 34);
static const uint16_t C_GREEN = rgb(60, 220, 90);
static const uint16_t C_RED = rgb(235, 50, 40);
static const uint16_t C_YELLOW = rgb(255, 220, 40);
static const uint16_t C_ORANGE = rgb(255, 140, 30);
static const uint16_t C_SKY = rgb(130, 200, 250);
static const uint16_t C_CLOUD = rgb(240, 248, 255);
static const uint16_t C_GRASS = rgb(80, 180, 60);
static const uint16_t C_DIRT = rgb(140, 96, 56);
static const uint16_t C_DIRTD = rgb(104, 70, 40);
static const uint16_t C_WATER = rgb(40, 110, 220);
static const uint16_t C_WATERL = rgb(120, 190, 255);
static const uint16_t C_WOOD = rgb(214, 160, 90);
static const uint16_t C_WOODD = rgb(140, 96, 50);
static const uint16_t C_TYRE = rgb(34, 34, 40);
static const uint16_t C_STEEL = rgb(176, 182, 196);
static const uint16_t C_GARAGE = rgb(58, 64, 80);
static const uint16_t C_GRID = rgb(84, 92, 112);

Preferences prefs;
Sim bodies[MAX_BODIES];    // the vehicle, plus any loose pieces that were not attached
Sim& sim = bodies[0];      // the vehicle you drive: the heaviest group of parts
int nBodies = 1;
bool bodyGone[MAX_BODIES];
int totalRockets = 0;
bool rocketsFired = false;
uint8_t partLabel[GD][GH][GW]; // which group each grid cell belongs to (0 = empty)
int mainLabel = 0;

const int W = 320, H = 240;
bool mode3d = false;  // set by the game menu before setup()
uint8_t starBest[N_LEVELS];  // 3D only: most stars collected on every level
bool partOk[N_PTYPES];        // true once you have built a working one in the workshop
int bank = 0;                // 3D only: coins you brought home; they are extra money for parts
const int BANK_MAX = 300;
void start3D();
void startSpace();  // space.h
const char* shipMissing();
void calibrateLane();
extern bool imuOk;
bool tiltSteers();  // 3D: tilting the M5 steers now (see jalopy3d.h)
enum State { TITLE, LEVELS_MENU, BUILD, WORKSHOP, DRIVE, WIN, CRASH };
State state = TITLE;
float stateT = 0;
uint32_t frameNo = 0;

int level = 0, menuSel = 0;
// The level list shows one world at a time: the levels on the ground, or the space levels (not in the 3D game).
bool inSpace = false;
int worldFirst() { return inSpace ? N_LAND : 0; }
int worldCount() { return inSpace ? N_SPACE : N_LAND; }
int rowWorld() { return mode3d ? -1 : worldCount(); }            // the row that goes to the other world
int rowOff() { return worldCount() + (mode3d ? 0 : 1); }         // the last row: POWER OFF
int menuItems() { return rowOff() + 1; }
// Every level remembers its own design. A design has three lanes side by side; the 2D
// game only uses the middle one (lane 1), the 3D game uses all three.
uint8_t grids[N_LEVELS][GD][GH][GW];
uint8_t doneBits[(N_LEVELS + 7) / 8];  // one bit per finished level
bool isDone(int i) { return (doneBits[i >> 3] >> (i & 7)) & 1; }
bool gridsDirty = false;  // a design was changed and is not saved yet
int listTop = 0;          // garage: the first row of the parts list that is on the screen
uint32_t clearAsk = 0;    // garage: when "hold B again to clear" was asked
float pushSpin = 0;   // propellers and rotors turn while the gas is held
bool jetOn = false;
const char* crashWhy = "";
float bestTime[N_LEVELS];
int curX = 1, curY = 2, curZ = 1;  // garage cursor: column, row, lane
bool laneByPad = false;            // 3D: the gamepad picked the lane, so tilting no longer does
const char* msg = "";
float msgT = 0;
float camX = 0, camY = 0;
float winTime = 0;
bool newBest = false, floodShown = false;
bool bArmed = false;  // B only counts in the garage once it was pressed there

const Level& L() { return levelAt(level); }
// the 3D game has three lanes to fill, so it gets twice the money, plus the coins in the bank
int budget() { return (mode3d ? L().budget * 2 + bank : L().budget) + perkJalopyMoney(); }  // + your CAT5 level bonus
const int TURRET_LEVEL = N_LAND + 25;  // S26, the first level with turrets: open from the start, like S1
bool unlocked(int i) { return i == 0 || i == N_LAND || i == TURRET_LEVEL || isDone(i - 1); }  // (space is open from the start)
// "12" on the ground, "S3" in space
const char* levelNo(int i) {
  static char s[8];
  snprintf(s, sizeof(s), i < N_LAND ? "%d" : "S%d", i < N_LAND ? i + 1 : i - N_LAND + 1);
  return s;
}

void say(const char* m, int freq = 200) {
  msg = m; msgT = 2.0f;
  M5.Speaker.tone(freq, 120);
}

// ---------- save ----------
bool noSave = false;  // the test hook switches saving off, so that tests leave the saved game alone

void saveProgress() {
  if (noSave) return;
  prefs.putBytes("doneB", doneBits, sizeof(doneBits));
  prefs.putBytes("best", bestTime, sizeof(bestTime));
  if (mode3d) prefs.putBytes("stars", starBest, sizeof(starBest));
  if (mode3d) prefs.putInt("bank", bank);
  else prefs.putUChar("world", inSpace ? 1 : 0);
}
// The designs are saved packed: for every level the number of parts, then a (square, part)
// pair for each. An empty level is one byte. With 200 levels that is still too much for the
// small save memory, so the designs live in a file on the flash file system (the one the log
// uses). Older versions kept them in the save memory, under "gridsP": that is still read.
const int CELLS = GD * GH * GW;
const char* gridFile() { return mode3d ? "/jalopy3d.grd" : "/jalopy.grd"; }

void saveGrids() {
  if (noSave || !gridsDirty) return;
  const char* tmp = "/jalopy.tmp";
  File f = LittleFS.open(tmp, "w");
  bool ok = (bool)f;
  for (int lv = 0; lv < N_LEVELS && ok; lv++) {
    const uint8_t* g = &grids[lv][0][0][0];
    uint8_t buf[2 + CELLS];
    size_t n = 0;
    int cnt = 0;
    for (int i = 0; i < CELLS; i++)
      if (g[i]) cnt++;
    if (cnt * 2 < CELLS) {
      buf[n++] = cnt;
      for (int i = 0; i < CELLS; i++)
        if (g[i]) { buf[n++] = i; buf[n++] = g[i]; }
    } else {  // nearly full: the whole grid as it is
      buf[n++] = 255;
      memcpy(buf + n, g, CELLS);
      n += CELLS;
    }
    ok = f.write(buf, n) == n;
  }
  if (f) f.close();
  if (ok) {
    LittleFS.remove(gridFile());
    ok = LittleFS.rename(tmp, gridFile());
  }
  if (!ok) { lg::add("jalopy designs NOT saved"); return; }
  gridsDirty = false;
  // saved: the older copies in the small save memory can go
  if (prefs.isKey("gridsP")) prefs.remove("gridsP");
  if (prefs.isKey("grids3")) prefs.remove("grids3");
  if (prefs.isKey("grids")) prefs.remove("grids");
}

// reads packed designs; next() gives the next byte, or -1 at the end
template <class F> void unpackGrids(F next) {
  for (int lv = 0; lv < N_LEVELS; lv++) {
    uint8_t* g = &grids[lv][0][0][0];
    int cnt = next();
    if (cnt < 0) return;
    if (cnt == 255) {
      for (int i = 0; i < CELLS; i++) {
        int v = next();
        if (v < 0) return;
        g[i] = v;
      }
    } else {
      for (int k = 0; k < cnt; k++) {
        int i = next(), part = next();
        if (part < 0) return;
        if (i < CELLS) g[i] = part;
      }
    }
  }
}

bool loadPackedGrids() {
  File f = LittleFS.open(gridFile(), "r");
  if (f) {
    unpackGrids([&]() { return f.read(); });
    f.close();
    return true;
  }
  size_t len = prefs.getBytesLength("gridsP");  // a save from before the file
  if (len == 0) return false;
  uint8_t* buf = (uint8_t*)malloc(len);
  if (!buf) return false;
  prefs.getBytes("gridsP", buf, len);
  size_t n = 0;
  unpackGrids([&]() { return n < len ? (int)buf[n++] : -1; });
  free(buf);
  gridsDirty = true;  // so that it moves into the file
  return true;
}

void loadAll() {
  // older saves had fewer levels: their data still fits at the start of the arrays
  memset(doneBits, 0, sizeof(doneBits));
  size_t dl = prefs.getBytesLength("doneB");
  if (dl > 0 && dl <= sizeof(doneBits)) {
    prefs.getBytes("doneB", doneBits, dl);
  } else {  // from when there were at most 64 levels: the same bits, in one number
    uint64_t m = 0;
    if (prefs.getBytesLength("done64") == sizeof(m)) prefs.getBytes("done64", &m, sizeof(m));
    else m = prefs.getULong("done32", prefs.getUShort("done16", prefs.getUChar("done", 0)));
    memcpy(doneBits, &m, sizeof(m));
  }
  for (auto& b : bestTime) b = 0;
  size_t len = prefs.getBytesLength("best");
  if (len > 0 && len <= sizeof(bestTime)) prefs.getBytes("best", bestTime, len);
  inSpace = !mode3d && prefs.getUChar("world", 0) == 1;
  memset(starBest, 0, sizeof(starBest));
  bank = constrain(prefs.getInt("bank", 0), 0, BANK_MAX);
  len = prefs.getBytesLength("stars");
  if (len > 0 && len <= sizeof(starBest)) prefs.getBytes("stars", starBest, len);
  memset(grids, 0, sizeof(grids));
  len = prefs.getBytesLength("grids3");
  if (loadPackedGrids()) {
  } else if (len > 0 && len <= sizeof(grids)) {  // a save from when there were fewer levels still fits at the start
    prefs.getBytes("grids3", grids, len);
    gridsDirty = true;
  } else {  // a save from before the lanes: those designs go into the middle lane
    static uint8_t old[26][GH][GW];  // there were 26 levels then
    memset(old, 0, sizeof(old));
    len = prefs.getBytesLength("grids");
    if (len > 0 && len <= sizeof(old)) { prefs.getBytes("grids", old, len); gridsDirty = true; }
    for (int i = 0; i < 26; i++) memcpy(grids[i][1], old[i], sizeof(old[i]));
  }
  for (auto& lv : grids)
    for (auto& lane : lv)
      for (auto& row : lane)
        for (auto& p : row)
          if (p >= N_PTYPES) p = P_NONE;
}

// ---------- garage logic ----------
// runs the code for every cell of this level's design: z = lane, y = row, x = column
#define EACH_CELL for (int z = 0; z < GD; z++) for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++)

int spent() {
  int s = 0;
  EACH_CELL s += PARTS[grids[level][z][y][x]].cost;
  return s;
}

int partCount() {
  int n = 0;
  EACH_CELL if (grids[level][z][y][x]) n++;
  return n;
}

// Groups parts that touch (side by side, above/below, or in the next lane). The heaviest
// group is the vehicle; everything else is a loose piece. Returns the number of groups.
int labelParts() {
  memset(partLabel, 0, sizeof(partLabel));
  static int8_t stack[MAX_PARTS][3];
  int groups = 0;
  float bestMass = -1;
  mainLabel = 0;
  for (int z0 = 0; z0 < GD; z0++)
   for (int y0 = 0; y0 < GH; y0++)
    for (int x0 = 0; x0 < GW; x0++) {
      if (!grids[level][z0][y0][x0] || partLabel[z0][y0][x0]) continue;
      groups++;
      float m = 0;
      int sp = 0;
      stack[sp][0] = x0; stack[sp][1] = y0; stack[sp][2] = z0; sp++;
      partLabel[z0][y0][x0] = groups;
      while (sp > 0) {
        sp--;
        int x = stack[sp][0], y = stack[sp][1], z = stack[sp][2];
        m += PARTS[grids[level][z][y][x]].mass;
        static const int8_t dx[6] = {1, -1, 0, 0, 0, 0}, dy[6] = {0, 0, 1, -1, 0, 0}, dz[6] = {0, 0, 0, 0, 1, -1};
        for (int d = 0; d < 6; d++) {
          int nx = x + dx[d], ny = y + dy[d], nz = z + dz[d];
          if (nx < 0 || ny < 0 || nz < 0 || nx >= GW || ny >= GH || nz >= GD) continue;
          if (partLabel[nz][ny][nx] || !grids[level][nz][ny][nx]) continue;
          partLabel[nz][ny][nx] = groups;
          stack[sp][0] = nx; stack[sp][1] = ny; stack[sp][2] = nz; sp++;
        }
      }
      if (m > bestMass) { bestMass = m; mainLabel = groups; }
    }
  return groups;
}

// B in the garage: swap the part under the cursor for the next one you can afford
// (dir = -1 goes through the parts the other way round)
void cyclePart(int dir = 1) {
  uint8_t& cell = grids[level][curZ][curY][curX];
  int freeMoney = budget() - spent() + PARTS[cell].cost;
  uint8_t p = cell;
  for (int i = 0; i < N_PTYPES; i++) {
    p = (p + N_PTYPES + dir) % N_PTYPES;
    if (p == P_NONE) break;
    if (!(L().allowed & PBIT(p))) continue;
    if (!partOk[p]) continue;  // you have to build it first
    if (PARTS[p].cost > freeMoney) continue;
    break;
  }
  if (p == P_NONE && cell == P_NONE) {
    bool any = false;
    for (int q = 1; q < N_PTYPES; q++)
      if ((L().allowed & PBIT(q)) && partOk[q]) any = true;
    say(any ? "Not enough money!" : "Hold C: build that part first!");
    return;
  }
  cell = p;
  gridsDirty = true;
  M5.Speaker.tone(p ? 700 + p * 60 : 400, 30);
}

void enterBuild(int lv) {
  level = lv;
  inSpace = lv >= N_LAND;
  // drop anything this level does not allow (saved designs from older versions)
  EACH_CELL
    if (grids[level][z][y][x] && !(L().allowed & PBIT(grids[level][z][y][x]))) { grids[level][z][y][x] = P_NONE; gridsDirty = true; }
  listTop = 0; clearAsk = 0;
  if (mode3d) calibrateLane();
  else curZ = 1;
  state = BUILD; stateT = 0; msgT = 0;
  bArmed = false;
  jetOn = false;
  for (int p = 1; p < N_PTYPES; p++)
    if ((L().allowed & PBIT(p)) && !partOk[p]) {  // usually the engine
      static char todo[40];
      snprintf(todo, sizeof(todo), "Hold C: build your %s first!", PARTS[p].name);
      msg = todo; msgT = 4.0f;
      break;
    }
}

void startDrive() {
  if (partCount() == 0) { say("Put some parts on the grid!"); return; }
  EACH_CELL
    if (grids[level][z][y][x] && !partOk[grids[level][z][y][x]]) {
      static char why[40];
      snprintf(why, sizeof(why), "Build your %s first! (hold C)", PARTS[grids[level][z][y][x]].name);
      curX = x; curY = y;  // the cursor jumps to it, so hold C opens its bench
      if (!mode3d || !tiltSteers() || laneByPad) curZ = z;  // (with tilt, the hand picks the lane)
      say(why);
      return;
    }
  if (spent() > budget()) { say("Too expensive!"); return; }
  if (L().theme == 3)
    if (const char* why = shipMissing()) {  // without fuel a ship just hangs there: say what it needs
      say(why);
      msgT = 3.5f;
      lg::add("jalopy space not ready level=%d: %s", level + 1, why);
      return;
    }
  lg::add("jalopy%s go level=%d parts=%d", mode3d ? "3d" : "", level + 1, partCount());
  saveGrids();
  // parts that are not attached to the vehicle become loose pieces of their own
  int groups = labelParts();
  float m = 0, cx = 0;
  EACH_CELL
    if (partLabel[z][y][x] == mainLabel) {
      m += PARTS[grids[level][z][y][x]].mass;
      cx += PARTS[grids[level][z][y][x]].mass * x;
    }
  cx /= m;
  bodies[0].lv = &L();
  float yBase = 1e9f;  // everything keeps its place on the grid; the lowest part rests on the ground
  EACH_CELL {
    uint8_t p = grids[level][z][y][x];
    if (!p) continue;
    float v = bodies[0].groundY(START_X + (x - cx) * CELL) - y * CELL - (isWheel(p) ? 9.0f : 8.0f);
    if (v < yBase) yBase = v;
  }
  yBase -= 2;
  if (L().theme == 3) {  // in space the ship floats in the middle of the way
    int lo = GH, hi = 0;
    EACH_CELL if (partLabel[z][y][x] == mainLabel) { lo = min(lo, y); hi = max(hi, y); }
    yBase = (bodies[0].groundY(START_X) + bodies[0].topY(START_X)) / 2 - (lo + hi) / 2.0f * CELL;
  }
  nBodies = 0;
  bodies[nBodies++].build(grids[level], partLabel, mainLabel, &L(), cx, yBase);
  for (int id = 1; id <= groups && nBodies < MAX_BODIES; id++)
    if (id != mainLabel) bodies[nBodies++].build(grids[level], partLabel, id, &L(), cx, yBase);
  totalRockets = 0;
  for (int i = 0; i < nBodies; i++) { bodyGone[i] = false; totalRockets += bodies[i].nRockets; }
  rocketsFired = false;
  camX = sim.x - 110; camY = sim.y - 120;
  floodShown = false;
  state = DRIVE; stateT = 0; msgT = 0;
  if (mode3d) start3D();
  if (sim.space()) startSpace();
  M5.Speaker.tone(880, 120);
  // the building rules of the new vehicles: say so when this one breaks them
  bool bareFan = false;
  for (int i = 0; i < sim.n; i++)
    if (sim.type[i] == P_HOVER && !sim.special[i]) bareFan = true;
  if (bareFan) { msg = "A fan needs a part on top!"; msgT = 3.5f; }
  else if (sim.nSubs > 0 && sim.nSealed == 0) { msg = "Sub: no sealed engine!"; msgT = 3.5f; }
}

// ---------- drawing helpers ----------
void text(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col,
          textdatum_t d = textdatum_t::top_center) {
  cv.setFont(f);
  cv.setTextDatum(d);
  cv.setTextColor(col);
  cv.drawString(s, x, y);
}

void drawHints(const char* a, const char* b, const char* c, int hi = -1) {
  cv.fillRect(0, 220, W, 20, C_PANEL);
  const char* s[3] = {a, b, c};
  const int xs[3] = {64, 160, 256};
  for (int i = 0; i < 3; i++) {
    if (!s[i]) continue;
    bool on = hi == i;
    cv.fillRoundRect(xs[i] - 46, 222, 92, 16, 5, on ? C_YELLOW : C_DARK);
    text(s[i], xs[i], 226, &fonts::Font0, on ? C_BLACK : C_WHITE);
  }
}

// A part drawn at (cx, cy), `size` pixels wide, rotated by the body angle.
struct PartPen {
  float cx, cy, size, c, s;
  int X(float u, float v) const { return (int)lroundf(cx + (u * c - v * s) * size); }
  int Y(float u, float v) const { return (int)lroundf(cy + (u * s + v * c) * size); }
  void quad(float u0, float v0, float u1, float v1, uint16_t col) const {
    int ax = X(u0, v0), ay = Y(u0, v0), bx = X(u1, v0), by = Y(u1, v0);
    int dx = X(u1, v1), dy = Y(u1, v1), ex = X(u0, v1), ey = Y(u0, v1);
    cv.fillTriangle(ax, ay, bx, by, dx, dy, col);
    cv.fillTriangle(ax, ay, dx, dy, ex, ey, col);
  }
  void tri(float u0, float v0, float u1, float v1, float u2, float v2, uint16_t col) const {
    cv.fillTriangle(X(u0, v0), Y(u0, v0), X(u1, v1), Y(u1, v1), X(u2, v2), Y(u2, v2), col);
  }
  void line(float u0, float v0, float u1, float v1, uint16_t col) const {
    cv.drawLine(X(u0, v0), Y(u0, v0), X(u1, v1), Y(u1, v1), col);
  }
  void dot(float u, float v, float r, uint16_t col) const {
    int rr = (int)(r * size);
    cv.fillCircle(X(u, v), Y(u, v), rr < 1 ? 1 : rr, col);
  }
};

// The parts of a space ship have textures. This draws one at (cx, cy), `size` pixels wide, turned by the
// angle with the cosine c and the sine s.
const Sim* partOf = nullptr;  // the ship that is being drawn (its fuel and heat show on the parts), or none in the garage

void drawTex(int tex, float cx, float cy, float size, float c, float s) {
  const int n = size >= 20 ? 24 : size >= 14 ? 16 : 12;
  const uint8_t* t = n == 24 ? TEX24[tex] : n == 16 ? TEX16[tex] : TEX12[tex];
  uint8_t* buf = (uint8_t*)cv.getBuffer();  // 320 x 240, one byte for every pixel
  float r = size * 0.5f * (fabsf(c) + fabsf(s));
  int x0 = max(0, (int)floorf(cx - r)), x1 = min(W - 1, (int)ceilf(cx + r));
  int y0 = max(0, (int)floorf(cy - r)), y1 = min(H - 1, (int)ceilf(cy + r));
  const float k = 65536.0f * n / size;
  const int32_t uStep = (int32_t)(c * k), vStep = (int32_t)(-s * k), end = n << 16;
  for (int y = y0; y <= y1; y++) {
    float dx = x0 + 0.5f - cx, dy = y + 0.5f - cy;
    int32_t u = (int32_t)((dx * c + dy * s) * k) + end / 2, v = (int32_t)((dy * c - dx * s) * k) + end / 2;
    uint8_t* out = buf + y * W + x0;
    for (int x = x0; x <= x1; x++, u += uStep, v += vStep, out++) {
      if ((uint32_t)u >= (uint32_t)end || (uint32_t)v >= (uint32_t)end) continue;
      uint8_t q = t[(v >> 16) * n + (u >> 16)];
      if (q != TEX_CLEAR) *out = q;
    }
  }
}

// spin = wheel rotation, flame = rocket burning, wind = which way sails billow, dead = flooded engine
void drawPart(uint8_t type, float cx, float cy, float size, float ang, float spin = 0,
              bool flame = false, int wind = 1, bool dead = false) {
  PartPen p{cx, cy, size, cosf(ang), sinf(ang)};
  switch (type) {
    case P_BLOCK:
      p.quad(-0.5f, -0.5f, 0.5f, 0.5f, C_WOODD);
      p.quad(-0.4f, -0.4f, 0.4f, 0.4f, C_WOOD);
      p.line(-0.4f, -0.4f, 0.4f, 0.4f, C_WOODD);
      p.line(-0.4f, 0.4f, 0.4f, -0.4f, C_WOODD);
      break;
    case P_WHEEL: {
      p.dot(0, 0, 0.56f, C_TYRE);
      p.dot(0, 0, 0.34f, C_STEEL);
      float a = spin;
      for (int i = 0; i < 2; i++, a += 1.5708f) {
        float u = cosf(a) * 0.32f, v = sinf(a) * 0.32f;
        p.line(-u, -v, u, v, C_TYRE);
      }
      p.dot(0, 0, 0.1f, C_TYRE);
      break;
    }
    case P_ENGINE: {
      uint16_t body = dead ? rgb(70, 90, 130) : rgb(190, 50, 50);
      p.quad(-0.5f, -0.3f, 0.5f, 0.5f, rgb(60, 62, 72));
      p.quad(-0.42f, -0.22f, 0.42f, 0.42f, body);
      p.quad(-0.34f, -0.5f, -0.1f, -0.25f, C_STEEL);
      p.quad(0.1f, -0.5f, 0.34f, -0.25f, C_STEEL);
      p.quad(-0.3f, 0.02f, 0.3f, 0.14f, rgb(60, 62, 72));
      break;
    }
    case P_SAIL: {
      float d = wind >= 0 ? 1.0f : -1.0f;
      p.tri(0, -0.5f, 0, 0.32f, 0.48f * d, 0.2f, rgb(250, 244, 220));
      p.tri(0, -0.5f, 0, 0.32f, 0.2f * d, -0.1f, C_WHITE);
      p.quad(-0.05f, -0.5f, 0.05f, 0.5f, C_WOODD);
      p.quad(-0.3f, 0.38f, 0.3f, 0.5f, C_WOODD);
      break;
    }
    case P_FLOAT:
      p.quad(-0.5f, -0.36f, 0.5f, 0.36f, rgb(230, 120, 30));
      p.quad(-0.5f, -0.36f, 0.5f, -0.2f, rgb(250, 160, 70));
      p.quad(-0.3f, -0.36f, -0.2f, 0.36f, C_DARK);
      p.quad(0.2f, -0.36f, 0.3f, 0.36f, C_DARK);
      break;
    case P_WING:
      p.tri(-0.5f, 0.04f, 0.5f, -0.2f, 0.5f, 0.12f, rgb(120, 150, 190));
      p.tri(-0.5f, 0.04f, 0.5f, -0.2f, 0.2f, -0.2f, rgb(190, 215, 240));
      p.quad(-0.5f, 0.0f, 0.5f, 0.1f, rgb(210, 228, 248));
      p.quad(-0.06f, 0.1f, 0.06f, 0.5f, C_STEEL);
      break;
    case P_BALLOON:
      p.line(0, 0.5f, 0, 0.2f, C_WHITE);
      p.dot(0, -0.08f, 0.42f, rgb(230, 50, 90));
      p.dot(-0.12f, -0.2f, 0.12f, rgb(255, 150, 170));
      p.tri(-0.08f, 0.36f, 0.08f, 0.36f, 0, 0.26f, rgb(230, 50, 90));
      break;
    case P_PROP: {
      float sq = fabsf(cosf(pushSpin));  // blades seen edge-on, so they squash as they turn
      p.quad(-0.3f, -0.16f, 0.3f, 0.16f, rgb(70, 74, 88));
      p.quad(0.3f, -0.08f, 0.42f, 0.08f, C_STEEL);
      p.quad(0.36f, -0.5f * sq, 0.46f, 0.5f * sq, rgb(250, 210, 60));
      p.dot(0.42f, 0, 0.09f, C_RED);
      break;
    }
    case P_ROTOR: {
      float sq = fabsf(cosf(pushSpin));
      p.quad(-0.06f, -0.3f, 0.06f, 0.5f, C_STEEL);
      p.quad(-0.25f, 0.2f, 0.25f, 0.5f, rgb(70, 74, 88));
      p.quad(-0.5f * sq - 0.06f, -0.4f, 0.5f * sq + 0.06f, -0.3f, rgb(250, 210, 60));
      p.dot(0, -0.35f, 0.1f, C_RED);
      break;
    }
    case P_JET:
      if (jetOn && flame) {
        float len = 0.3f + (random(100) / 100.0f) * 0.3f;
        p.tri(-0.5f, -0.14f, -0.5f, 0.14f, -0.5f - len, 0, rgb(120, 190, 255));
      }
      p.quad(-0.5f, -0.2f, 0.4f, 0.2f, rgb(90, 110, 150));
      p.quad(-0.5f, -0.26f, -0.3f, 0.26f, rgb(60, 62, 72));
      p.quad(0.3f, -0.28f, 0.5f, 0.28f, C_STEEL);
      p.quad(0.42f, -0.2f, 0.5f, 0.2f, C_TYRE);
      p.quad(-0.1f, -0.2f, 0.0f, 0.2f, C_ORANGE);
      break;
    case P_PADDLE: {
      p.dot(0, 0, 0.56f, rgb(40, 90, 160));
      p.dot(0, 0, 0.44f, rgb(20, 40, 80));
      float a = spin;
      for (int i = 0; i < 3; i++, a += 1.0472f) {
        float u = cosf(a) * 0.54f, v = sinf(a) * 0.54f;
        p.line(-u, -v, u, v, C_WHITE);
      }
      p.dot(0, 0, 0.14f, C_STEEL);
      break;
    }
    case P_GYRO:
      p.quad(-0.42f, -0.42f, 0.42f, 0.42f, rgb(60, 62, 72));
      p.dot(0, 0, 0.36f, rgb(250, 210, 60));
      p.dot(0, 0, 0.26f, rgb(60, 62, 72));
      p.quad(-0.36f, -0.05f, 0.36f, 0.05f, rgb(250, 210, 60));
      p.dot(0, 0, 0.1f, C_RED);
      break;
    case P_MWHEEL: {
      p.dot(0, 0, 0.56f, C_TYRE);
      p.dot(0, 0, 0.36f, rgb(250, 210, 60));
      float u = cosf(spin) * 0.3f, v = sinf(spin) * 0.3f;
      p.line(-u, -v, u, v, C_TYRE);
      p.line(v, -u, -v, u, C_TYRE);
      p.dot(0, 0, 0.14f, rgb(60, 120, 230));
      break;
    }
    case P_SUB:  // a little yellow submarine
      p.quad(-0.5f, -0.2f, 0.5f, 0.4f, rgb(200, 160, 20));
      p.quad(-0.44f, -0.14f, 0.44f, 0.34f, rgb(250, 210, 50));
      p.quad(-0.2f, -0.34f, 0.2f, -0.2f, rgb(200, 160, 20));
      p.quad(0.04f, -0.5f, 0.12f, -0.34f, C_STEEL);
      p.quad(0.04f, -0.5f, 0.28f, -0.43f, C_STEEL);
      p.dot(-0.2f, 0.1f, 0.11f, rgb(120, 200, 255));
      p.dot(0.2f, 0.1f, 0.11f, rgb(120, 200, 255));
      break;
    case P_HOVER: {  // a fan on a deck, with a black skirt underneath
      float sq = fabsf(cosf(frameNo * 0.9f));
      p.quad(-0.5f, 0.16f, 0.5f, 0.5f, C_TYRE);
      p.quad(-0.44f, -0.08f, 0.44f, 0.18f, rgb(230, 90, 40));
      p.quad(-0.05f, -0.4f, 0.05f, -0.08f, C_STEEL);
      p.quad(-0.42f * sq - 0.05f, -0.5f, 0.42f * sq + 0.05f, -0.4f, rgb(250, 210, 60));
      break;
    }
    case P_TRACK: {  // a tank track: a belt round two small wheels
      const uint16_t green = rgb(90, 140, 70);
      p.dot(-0.26f, 0.14f, 0.42f, C_TYRE);
      p.dot(0.26f, 0.14f, 0.42f, C_TYRE);
      p.quad(-0.26f, -0.27f, 0.26f, 0.55f, C_TYRE);
      for (int k = -1; k <= 1; k += 2) {
        float u = cosf(spin) * 0.2f, v = sinf(spin) * 0.2f;
        p.dot(k * 0.26f, 0.14f, 0.22f, green);
        p.line(k * 0.26f - u, 0.14f - v, k * 0.26f + u, 0.14f + v, C_TYRE);
      }
      break;
    }
    case P_GOUP: case P_GODOWN: case P_GOLEFT: case P_GORIGHT:  // a space engine, with its fire in the square behind it
      if (flame) {
        static const float turn[4] = {-1.5708f, 1.5708f, 3.1416f, 0};
        float a = ang + turn[type - P_GOUP], ca = cosf(a), sa = sinf(a);
        drawTex(TX_FLAME + random(3), cx - ca * size, cy - sa * size, size, ca, sa);
      }
      drawTex(TX_GOUP + type - P_GOUP, cx, cy, size, p.c, p.s);
      break;
    case P_COOLER: case P_ARMOR: case P_SHIELD: case P_TURRET: case P_FIXBOT: case P_SOLAR:
      drawTex(TX_GOUP + type - P_GOUP, cx, cy, size, p.c, p.s);
      break;
    case P_TANK: {  // the window shows how much fuel is left
      drawTex(TX_TANK, cx, cy, size, p.c, p.s);
      float f = partOf && partOf->tankMax > 0 ? partOf->tank / partOf->tankMax : 1.0f;
      if (size >= 14 && f > 0.02f) p.quad(0.09f, 0.2f - 0.4f * f, 0.17f, 0.2f, f < 0.25f ? C_RED : C_YELLOW);
      break;
    }
    case P_PUMP:  // its wheel turns while an engine burns
      drawTex(TX_PUMP, cx, cy, size, p.c, p.s);
      if (flame) {
        float u = cosf(frameNo * 0.8f) * 0.27f, v = sinf(frameNo * 0.8f) * 0.27f;
        p.line(-u, -v, u, v, C_WHITE);
        p.line(v, -u, -v, u, C_WHITE);
      }
      break;
    case P_REACTOR:  // the core goes from green to yellow to red
      drawTex(TX_REACTOR, cx, cy, size, p.c, p.s);
      if (partOf && partOf->hot) p.dot(0, 0, 0.28f, (frameNo / 3) % 2 ? C_RED : C_WHITE);
      else if (partOf && partOf->heat > 0.5f) p.dot(0, 0, 0.16f, partOf->heat > 0.75f ? C_RED : C_YELLOW);
      break;
    case P_ROCKET:
      if (flame) {
        float len = 0.5f + (random(100) / 100.0f) * 0.5f;
        p.tri(-0.5f, -0.18f, -0.5f, 0.18f, -0.5f - len, 0, C_ORANGE);
        p.tri(-0.5f, -0.1f, -0.5f, 0.1f, -0.5f - len * 0.6f, 0, C_YELLOW);
      }
      p.tri(-0.5f, -0.42f, -0.5f, 0.42f, -0.15f, 0, C_RED);
      p.quad(-0.42f, -0.22f, 0.2f, 0.22f, rgb(232, 236, 244));
      p.tri(0.2f, -0.22f, 0.2f, 0.22f, 0.5f, 0, C_RED);
      p.quad(-0.1f, -0.22f, 0.0f, 0.22f, C_RED);
      break;
  }
}

const int GX0 = 8, GY0 = 28, GC = 26;  // where the vehicle is shown in the garage

#include "jalopy3d.h"
#include "workshop.h"
#include "space.h"

// ---------- garage screen ----------

void drawBuild() {
  cv.fillRect(0, 0, W, H, C_GARAGE);
  cv.fillRect(0, 0, W, 22, C_PANEL);
  char buf[48];
  snprintf(buf, sizeof(buf), "%s. %s", levelNo(level), L().name);
  text(buf, 6, 3, &fonts::Font2, C_WHITE, textdatum_t::top_left);
  int left = budget() - spent();
  snprintf(buf, sizeof(buf), "$%d left", left);
  text(buf, 314, 3, &fonts::Font2, left < 10 ? C_ORANGE : C_YELLOW, textdatum_t::top_right);

  // the vehicle: flat in the 2D game, a model you can look around in the 3D game
  bool loose = labelParts() > 1;
  if (mode3d) {
    drawGarage3D(GX0, GY0, GW * GC + 1, GH * GC + 1);
  } else {
    cv.fillRect(GX0, GY0, GW * GC, GH * GC, rgb(40, 44, 58));
    for (int i = 0; i <= GW; i++) cv.drawFastVLine(GX0 + i * GC, GY0, GH * GC, C_GRID);
    for (int i = 0; i <= GH; i++) cv.drawFastHLine(GX0, GY0 + i * GC, GW * GC, C_GRID);
    for (int y = 0; y < GH; y++)
      for (int x = 0; x < GW; x++)
        if (grids[level][1][y][x])
          drawPart(grids[level][1][y][x], GX0 + x * GC + GC / 2, GY0 + y * GC + GC / 2, GC - 2, 0, 0, false,
                   L().wind);
    for (int y = 0; y < GH; y++)  // a sealed engine gets a blue frame, a fan without a deck a red "!"
      for (int x = 0; x < GW; x++) {
        uint8_t p = grids[level][1][y][x];
        int lx = GX0 + x * GC, ly = GY0 + y * GC;
        auto full = [&](int xx, int yy) { return xx >= 0 && yy >= 0 && xx < GW && yy < GH && grids[level][1][yy][xx]; };
        auto is = [&](int xx, int yy, uint8_t q) { return full(xx, yy) && grids[level][1][yy][xx] == q; };
        auto touches = [&](uint8_t q) { return is(x - 1, y, q) || is(x + 1, y, q) || is(x, y - 1, q) || is(x, y + 1, q); };
        if (p == P_ENGINE && full(x - 1, y) && full(x + 1, y) && full(x, y - 1) && full(x, y + 1)) {
          cv.drawRect(lx + 1, ly + 1, GC - 1, GC - 1, rgb(60, 220, 255));
          cv.drawRect(lx + 2, ly + 2, GC - 3, GC - 3, rgb(60, 220, 255));
        }
        bool shut = (p == P_GOUP && full(x, y + 1)) || (p == P_GODOWN && full(x, y - 1)) || (p == P_GOLEFT && full(x + 1, y)) ||
                    (p == P_GORIGHT && full(x - 1, y)) ||  // a space engine whose flame has no way out
                    (p == P_PUMP && !touches(P_TANK)) || (p == P_COOLER && !touches(P_REACTOR)) ||
                    (p == P_TURRET && full(x + 1, y)) || (p == P_SOLAR && full(x, y - 1));
        if (shut) {
          cv.drawRect(lx + 1, ly + 1, GC - 1, GC - 1, C_RED);
          cv.drawRect(lx + 2, ly + 2, GC - 3, GC - 3, C_RED);
          cv.fillRect(lx + GC - 11, ly + 2, 9, 12, C_BLACK);  // (the arrow is red too, so the "!" gets its own badge)
          cv.fillRect(lx + GC - 10, ly + 3, 8, 10, C_RED);
          cv.fillRect(lx + GC - 7, ly + 4, 2, 5, C_WHITE);
          cv.fillRect(lx + GC - 7, ly + 10, 2, 2, C_WHITE);
        }
        if (p == P_HOVER && !full(x, y - 1)) text("!", lx + GC / 2, ly + 1, &fonts::Font2, C_RED);
      }
    if (loose) {
      for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++)
          if (partLabel[1][y][x] && partLabel[1][y][x] != mainLabel) {
            int lx = GX0 + x * GC, ly = GY0 + y * GC;
            cv.drawRect(lx + 1, ly + 1, GC - 1, GC - 1, C_RED);
            cv.drawLine(lx + 2, ly + 2, lx + 9, ly + 9, C_RED);
            cv.drawLine(lx + 9, ly + 2, lx + 2, ly + 9, C_RED);
          }
    }
    int cx = GX0 + curX * GC, cy = GY0 + curY * GC;
    uint16_t cc = (frameNo / 6) % 2 ? C_YELLOW : C_WHITE;
    cv.drawRect(cx, cy, GC + 1, GC + 1, cc);
    cv.drawRect(cx + 1, cy + 1, GC - 1, GC - 1, cc);
  }

  if (loose) text("red = not attached", GX0 + GW * GC - 2, GY0 + GH * GC + 3, &fonts::Font0, C_RED, textdatum_t::top_right);
  else text("FRONT >", GX0 + GW * GC - 2, GY0 + GH * GC + 3, &fonts::Font0, C_GREY, textdatum_t::top_right);

  // parts list: eight rows. With more parts than that it scrolls, and follows the part under the cursor.
  const int ROWS = 8, rowH = 17;
  uint8_t list[N_PTYPES];
  int nList = 0, at = -1;
  uint8_t here = grids[level][curZ][curY][curX];
  for (int p = 1; p < N_PTYPES; p++)
    if (L().allowed & PBIT(p)) {
      if (p == here) at = nList;
      list[nList++] = p;
    }
  if (at >= 0) {  // keep one more part in sight on each side of the chosen one
    if (at < listTop + 1) listTop = at - 1;
    if (at > listTop + ROWS - 2) listTop = at - ROWS + 2;
  }
  listTop = constrain(listTop, 0, max(0, nList - ROWS));
  for (int i = listTop; i < nList && i < listTop + ROWS; i++) {
    int p = list[i], py = GY0 + (i - listTop) * rowH;
    bool sel = here == p;
    cv.fillRoundRect(198, py, 116, rowH - 1, 4, sel ? C_YELLOW : C_PANEL);
    drawPart(p, 207, py + rowH / 2, 12, 0);
    text(PARTS[p].name, 218, py + 1, &fonts::Font2, sel ? C_BLACK : C_WHITE, textdatum_t::top_left);
    if (partOk[p]) snprintf(buf, sizeof(buf), "$%d", (int)PARTS[p].cost);
    else snprintf(buf, sizeof(buf), "BUILD");
    text(buf, 311, py + 5, &fonts::Font0, !partOk[p] ? C_RED : sel ? C_BLACK : C_YELLOW, textdatum_t::top_right);
  }
  if (nList > ROWS) {  // a scroll bar, and arrows where there is more
    int trackH = ROWS * rowH - 1, barH = trackH * ROWS / nList;
    cv.fillRect(316, GY0, 3, trackH, C_DARK);
    cv.fillRect(316, GY0 + (trackH - barH) * listTop / (nList - ROWS), 3, barH, C_YELLOW);
    bool blink = (frameNo / 8) % 2;
    if (listTop > 0) cv.fillTriangle(256, 23, 250, 27, 262, 27, blink ? C_YELLOW : C_WHITE);
    if (listTop + ROWS < nList) cv.fillTriangle(256, 170, 250, 166, 262, 166, blink ? C_YELLOW : C_WHITE);
  }

  // wind + hint + message
  if (L().theme == 3) {
    if (!loose) drawShipList(GX0, GY0 + GH * GC + 3);
  } else if (L().wind != 0) {
    snprintf(buf, sizeof(buf), "WIND %s", L().wind > 0 ? ">>>" : "<<<");
    text(buf, GX0, GY0 + GH * GC + 3, &fonts::Font0, C_WATERL, textdatum_t::top_left);
  }
  cv.fillRoundRect(6, 172, 308, 44, 6, C_PANEL);
  if (msgT > 0) {
    text(msg, 160, 186, &fonts::Font2, C_ORANGE);
  } else {
    text(L().hint1, 160, 176, &fonts::Font2, C_WHITE);
    text(L().hint2, 160, 194, &fonts::Font2, C_WHITE);
  }
  if (pad::present) drawHints("SELECT: SHOP", (frameNo / 50) % 2 ? "hold B: CLEAR" : "A / B: PART", "START: GO");
  else drawHints("> (hold:LEVELS)", "PART (hold: GO)", "v (hold: SHOP)");
}

// ---------- driving screen ----------
void drawWorld() {
  if (sim.space()) { drawSpace(); return; }
  bool moon = sim.lv->theme == 1, hot = sim.lv->theme == 2;
  uint16_t cDirt = moon ? rgb(120, 120, 130) : hot ? rgb(64, 48, 46) : C_DIRT;
  uint16_t cTop = moon ? rgb(190, 190, 200) : hot ? rgb(110, 84, 76) : C_GRASS;
  uint16_t cWater = hot ? rgb(255, 110, 20) : C_WATER, cWave1 = hot ? C_YELLOW : C_WATERL, cWave2 = hot ? rgb(255, 180, 40) : C_WHITE;
  cv.fillRect(0, 0, W, 220, moon ? rgb(8, 8, 24) : hot ? rgb(70, 22, 18) : C_SKY);
  if (hot) {  // a volcano far away, and sparks drifting up
    int vx = 200 - (int)(camX * 0.05f) % 400;
    cv.fillTriangle(vx - 70, 190, vx + 70, 190, vx, 90, rgb(40, 16, 14));
    cv.fillTriangle(vx - 9, 103, vx + 9, 103, vx, 90, rgb(255, 110, 20));
    for (int i = 0; i < 14; i++) {
      int sx = (int)(i * 67 - camX * 0.2f) % 340;
      if (sx < 0) sx += 340;
      cv.fillRect(sx - 10, 200 - (int)(stateT * (20 + i * 3) + i * 41) % 180, 2, 2, i & 1 ? C_ORANGE : C_YELLOW);
    }
  }
  if (moon) {
    for (int i = 0; i < 40; i++) {
      int sx = (int)(i * 53 - camX * 0.1f) % 340;
      if (sx < 0) sx += 340;
      cv.drawPixel(sx - 10, (i * 37) % 200 + 22, C_WHITE);
    }
    cv.fillCircle(250 - (int)(camX * 0.02f), 60, 18, rgb(60, 120, 230));  // the Earth
    cv.fillCircle(244 - (int)(camX * 0.02f), 56, 7, C_GRASS);
  }
  // clouds, drifting slower than the ground
  for (int i = 0; i < 5 && !moon && !hot; i++) {
    int wx = i * 190 + 60;
    int sx = (int)(wx - camX * 0.3f) % 760;
    if (sx < 0) sx += 760;
    sx -= 80;
    int sy = 40 + (i * 37) % 60 - (int)(camY * 0.15f);
    cv.fillEllipse(sx, sy, 26, 9, C_CLOUD);
    cv.fillEllipse(sx + 14, sy - 6, 16, 9, C_CLOUD);
  }
  // wind streaks
  if (sim.lv->wind != 0) {
    for (int i = 0; i < 6; i++) {
      float ph = fmodf(stateT * sim.lv->wind * 0.6f + i * 97, 380.0f);
      if (ph < 0) ph += 380;
      cv.drawFastHLine((int)ph - 30, 34 + i * 27, 22, C_WHITE);
    }
  }
  // ground and water, two pixels at a time
  int wy = (int)(WATER_Y - camY);
  for (int sx = 0; sx < W; sx += 2) {
    float wx = camX + sx;
    int gy = (int)(sim.groundY(wx) - camY);
    if (sim.inLake(wx) && gy > wy && wy < 220) {
      int top = wy < 0 ? 0 : wy;
      int bot = gy < 220 ? gy : 220;
      cv.fillRect(sx, top, 2, bot - top, cWater);
      if (wy >= 0) cv.fillRect(sx, wy, 2, 2, ((sx + frameNo) / 8) % 2 ? cWave1 : cWave2);
    }
    if (gy < 220) {
      int top = gy < 0 ? 0 : gy;
      cv.fillRect(sx, top, 2, 220 - top, cDirt);
      if (gy >= 0) {
        bool wet = sim.inLake(wx) && gy > wy;
        cv.fillRect(sx, gy, 2, 4, wet ? C_DIRTD : cTop);
      }
    }
  }
  if (sim.lv->ice1 > sim.lv->ice0) {  // the ice sheet on the lake
    int x0 = (int)(sim.lv->ice0 * SEG - camX), x1 = (int)(sim.lv->ice1 * SEG - camX);
    int y0 = (int)(ICE_TOP - camY), y1 = (int)(ICE_BOT - camY);
    if (x1 > 0 && x0 < W && y1 > 0 && y0 < 220) {
      x0 = max(x0, 0); x1 = min(x1, W); y1 = min(y1, 220);
      cv.fillRect(x0, y0, x1 - x0, y1 - y0, rgb(170, 220, 250));
      cv.fillRect(x0, y0, x1 - x0, 5, C_WHITE);
      for (int cx = (int)(sim.lv->ice0 * SEG) / 46 * 46; cx < sim.lv->ice1 * SEG; cx += 46) {  // cracks
        int sx = cx - (int)camX;
        if (sx > x0 + 4 && sx < x1 - 12) cv.drawLine(sx, y0 + 8, sx + 8, y0 + 22 + (cx / 46 % 3) * 8, C_WHITE);
      }
    }
  }
  // start line and finish flag
  float fxw = sim.lv->flag * SEG;
  int fx = (int)(fxw - camX), fy = (int)(sim.groundY(fxw) - camY);
  if (fx > -30 && fx < W + 10) {
    cv.fillRect(fx, fy - 46, 3, 46, C_WHITE);
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 3; j++)
        cv.fillRect(fx + 3 + i * 6, fy - 46 + j * 6, 6, 6, (i + j) % 2 ? C_BLACK : C_WHITE);
  }
}

void drawVehicle() {
  // wheels last so they sit on top of the frame; loose pieces first, the vehicle on top
  // (the flames of a ship have squares of their own, so it does not matter which part is drawn first)
  for (int bi = nBodies - 1; bi >= 0; bi--) {
    if (bodyGone[bi]) continue;
    const Sim& b = bodies[bi];
    partOf = &b;
    float c = cosf(b.ang), s = sinf(b.ang);
    bool burn = b.firing && b.fuel > 0;
    for (int pass = 0; pass < 2; pass++)
      for (int i = 0; i < b.n; i++) {
        bool wheel = isWheel(b.type[i]);
        if (wheel != (pass == 1)) continue;
        float px = b.x + b.lx[i] * c - b.ly[i] * s - camX;
        float py = b.y + b.lx[i] * s + b.ly[i] * c - camY;
        if (px < -30 || px > W + 30 || py < -30 || py > 250) continue;
        drawPart(b.type[i], px, py, CELL, b.ang, b.wheelRot, isThruster(b.type[i]) ? shipBurns(b, i) : b.type[i] == P_PUMP ? pumpRuns(b, i) : burn || b.type[i] == P_JET,
                 b.lv->wind, b.flooded);
      }
  }
  partOf = nullptr;
  if (sim.space()) { drawShots(); drawShipShield(); }
}

void drawDriveHud() {
  cv.fillRect(0, 0, W, 20, C_PANEL);
  char buf[32];
  text(L().name, 6, 2, &fonts::Font2, C_WHITE, textdatum_t::top_left);
  snprintf(buf, sizeof(buf), "%.1fs", sim.t);
  text(buf, 314, 2, &fonts::Font2, C_YELLOW, textdatum_t::top_right);
  // progress to the flag
  float f = (sim.x - START_X) / (L().flag * SEG - START_X);
  f = f < 0 ? 0 : (f > 1 ? 1 : f);
  cv.fillRect(120, 8, 120, 5, C_DARK);
  cv.fillRect(120, 8, (int)(120 * f), 5, C_GREEN);
  cv.fillRect(239, 4, 2, 13, C_WHITE);
  if (sim.space()) drawShipBars();
  if (sim.nRockets > 0 && !sim.space()) {
    float fu = rocketFuel > 0 ? sim.fuel / rocketFuel : 0;
    cv.fillRect(6, 26, 64, 8, C_BLACK);
    cv.fillRect(7, 27, (int)(62 * (fu < 0 ? 0 : fu)), 6, C_ORANGE);
    text("FUEL", 76, 26, &fonts::Font0, (sim.lv->theme != 0 || (mode3d && tod == 2)) ? C_WHITE : C_BLACK, textdatum_t::top_left);
  }
  if (msgT > 0) {
    int mx = sim.space() ? 214 : 160;  // (a ship has its bars on the left)
    cv.fillRoundRect(mx - 100, 40, 200, 20, 6, C_PANEL);
    text(msg, mx, 42, &fonts::Font2, C_ORANGE);
  }
}

// the world and the vehicle, in 2D or 3D
void drawScene() {
  if (mode3d) drawWorld3D();
  else { drawWorld(); drawVehicle(); }
  drawDriveHud();
  if (mode3d) drawHud3D();
}

void drawDrive() {
  drawScene();
  if (sim.space()) {
    bool fire = totalRockets > 0 && !rocketsFired;
    text(pad::present ? "START: garage" : "hold B: garage", 314, 26, &fonts::Font0, C_WHITE, textdatum_t::top_right);
    if (pad::present) drawHints("B: BRAKE", fire ? "A: ROCKET!" : "ARROWS: FLY", "SELECT: RETRY");
    else drawHints("< LEFT", fire ? "ROCKET!" : tipFly ? "TIP: UP / DOWN" : "hold: GARAGE", "RIGHT >");
    return;
  }
  bool eng = (sim.nEngines > 0 && !sim.flooded && sim.nWheels > 0) || sim.nProps > 0 || sim.nMotors > 0;
  bool canDive = sim.nSubs > 0;  // a Sub tank: the action button dives and comes back up
  const char* b = totalRockets > 0 && !rocketsFired ? "ROCKET!" : canDive ? (sim.diving ? "COME UP" : "DIVE!")
                : mode3d ? "VIEW(hold:BACK)" : "hold: GARAGE";
  if (pad::present) {
    text("START: garage", 314, 26, &fonts::Font0, (sim.lv->theme != 0 || (mode3d && tod == 2)) ? C_WHITE : C_BLACK, textdatum_t::top_right);
    drawHints(mode3d ? "B: VIEW" : "B: BRAKE", totalRockets > 0 && !rocketsFired ? "A: ROCKET!" : canDive ? (sim.diving ? "A: COME UP" : "A: DIVE!")
              : mode3d ? "ARROWS: DRIVE" : "UP/DOWN: LEAN",
              "SELECT: RETRY", totalRockets > 0 && !rocketsFired && (frameNo / 6) % 2 ? 1 : -1);
    return;
  }
  text("hold B: garage", 314, 26, &fonts::Font0, (sim.lv->theme != 0 || (mode3d && tod == 2)) ? C_WHITE : C_BLACK, textdatum_t::top_right);
  drawHints(eng ? "< REVERSE" : nullptr, b, eng ? "GAS >" : nullptr,
            totalRockets > 0 && !rocketsFired && (frameNo / 6) % 2 ? 1 : -1);
}

void drawOverlay(const char* title, uint16_t col, const char* l1, const char* l2, const char* bHint) {
  cv.fillRoundRect(50, 62, 220, 110, 10, C_PANEL);
  cv.drawRoundRect(50, 62, 220, 110, 10, col);
  text(title, 160, 72, &fonts::Font4, col);
  text(l1, 160, 110, &fonts::Font2, C_WHITE);
  text(l2, 160, 132, &fonts::Font2, C_YELLOW);
  drawHints(nullptr, bHint, nullptr, (frameNo / 8) % 2 ? 1 : -1);
}

// ---------- menus ----------
void drawTitle() {
  if (mode3d) {
    drawTitle3D(0.04f);
    cv.setTextSize(1.7f);
    text("JUNK JALOPY", 162, 28, &fonts::Font4, C_BLACK);
    text("JUNK JALOPY", 160, 26, &fonts::Font4, C_YELLOW);
    cv.setTextSize(1);
    cv.fillRoundRect(134, 1, 52, 25, 6, C_RED);
    text("3D", 160, 3, &fonts::Font4, C_WHITE);
    text(tiltSteers() ? "build it  -  tilt the M5 to steer it"
         : imuOk ? "build it  -  the arrows steer it" : "build it  -  turn the knob to steer it", 160, 202,
         &fonts::Font2, C_BLACK);
    drawHints(nullptr, "START", nullptr, (frameNo / 8) % 2 ? 1 : -1);
    return;
  }
  cv.fillRect(0, 0, W, H, C_SKY);
  cv.fillEllipse(60, 50, 30, 10, C_CLOUD);
  cv.fillEllipse(250, 80, 36, 11, C_CLOUD);
  cv.fillRect(0, 180, W, 40, C_DIRT);
  cv.fillRect(0, 180, W, 5, C_GRASS);
  // a silly demo vehicle bouncing along
  static const uint8_t demo[3][4] = {
    {P_BALLOON, P_SAIL, P_NONE, P_NONE},
    {P_ROCKET, P_BLOCK, P_ENGINE, P_WING},
    {P_WHEEL, P_NONE, P_WHEEL, P_NONE}};
  float bx = 110 + sinf(stateT * 0.8f) * 30, by = 118 + fabsf(sinf(stateT * 5)) * -3;
  for (int y = 0; y < 3; y++)
    for (int x = 0; x < 4; x++)
      if (demo[y][x]) drawPart(demo[y][x], bx + x * 28, by + y * 28, 28, 0, stateT * 6, true, 1);
  cv.setTextSize(2);
  text("JUNK JALOPY", 162, 10, &fonts::Font4, C_BLACK);
  text("JUNK JALOPY", 160, 8, &fonts::Font4, C_YELLOW);
  cv.setTextSize(1);
  text("build it  -  drive it  -  fix it", 160, 62, &fonts::Font2, C_BLACK);
  drawHints(nullptr, "START", nullptr, (frameNo / 8) % 2 ? 1 : -1);
}

void drawLevels() {
  cv.fillRect(0, 0, W, H, C_GARAGE);
  cv.fillRect(0, 0, W, 24, C_PANEL);
  text(inSpace ? "SPACE SHIPS" : "PICK A LEVEL", 160, 4, &fonts::Font2, C_YELLOW);
  if (!mode3d && pad::present) text(inSpace ? "SELECT: GROUND" : "SELECT: SPACE", 6, 8, &fonts::Font0, C_WATERL, textdatum_t::top_left);
  char buf[48];
  const int ROWS = 7, items = menuItems(), w0 = worldFirst();
  int first = menuSel - ROWS / 2;
  if (first > items - ROWS) first = items - ROWS;
  if (first < 0) first = 0;
  if (first > 0) cv.fillTriangle(304, 6, 298, 16, 310, 16, C_YELLOW);
  if (first + ROWS < items) cv.fillTriangle(304, 216, 298, 208, 310, 208, C_YELLOW);
  for (int row = first; row < items && row < first + ROWS; row++) {
    int y = 30 + (row - first) * 26;
    if (row == rowWorld()) {  // to the other world
      bool sel = row == menuSel;
      cv.fillRoundRect(10, y, 300, 23, 6, sel ? C_YELLOW : C_PANEL);
      cv.drawRoundRect(10, y, 300, 23, 6, C_WATERL);
      text(inSpace ? "BACK TO THE GROUND" : "BUILD SPACE SHIPS", 160, y + 4, &fonts::Font2, sel ? C_BLACK : C_WATERL);
      continue;
    }
    if (row == rowOff()) {  // the last row switches the M5Stack off
      bool sel = row == menuSel;
      cv.fillRoundRect(10, y, 300, 23, 6, sel ? C_RED : C_PANEL);
      cv.drawRoundRect(10, y, 300, 23, 6, C_RED);
      text("POWER OFF", 160, y + 4, &fonts::Font2, sel ? C_WHITE : C_RED);
      continue;
    }
    int i = w0 + row;
    bool sel = row == menuSel, open = unlocked(i), done = isDone(i);
    cv.fillRoundRect(10, y, 300, 23, 6, sel ? C_YELLOW : C_PANEL);
    uint16_t tc = sel ? C_BLACK : (open ? C_WHITE : C_GREY);
    snprintf(buf, sizeof(buf), "%s. %s", levelNo(i), open ? levelAt(i).name : "? ? ?");
    text(buf, 20, y + 4, &fonts::Font2, tc, textdatum_t::top_left);
    if (done && mode3d)
      for (int s = 0; s < 3; s++) star2D(206 + s * 15, y + 12, 6, 1, s < starBest[i] ? C_ORANGE : C_GREY);
    if (done) {
      snprintf(buf, sizeof(buf), "%.1fs", bestTime[i]);
      text(buf, 300, y + 4, &fonts::Font2, sel ? C_BLACK : C_GREEN, textdatum_t::top_right);
    } else if (!open) {
      text("locked", 300, y + 8, &fonts::Font0, tc, textdatum_t::top_right);
    }
  }
  drawHints("UP", menuSel == rowOff() ? "POWER OFF" : menuSel == rowWorld() ? "GO THERE" : "BUILD", "DOWN");
}

void render() {
  switch (state) {
    case TITLE: drawTitle(); break;
    case LEVELS_MENU: drawLevels(); break;
    case BUILD: drawBuild(); break;
    case WORKSHOP: drawWorkshop(); break;
    case DRIVE: drawDrive(); break;
    case WIN: {
      drawScene();
      char a[40], b[40];
      if (mode3d) snprintf(a, sizeof(a), "Time %.1fs   Stars %d of 3", winTime, starsGot);
      else snprintf(a, sizeof(a), "Time %.1fs   Cost $%d", winTime, spent());
      if (mode3d) snprintf(b, sizeof(b), "Coins +$%d    Bank $%d", coinsRun, bank);
      else if (newBest) snprintf(b, sizeof(b), "New best time!");
      else snprintf(b, sizeof(b), "Best %.1fs", bestTime[level]);
      drawOverlay("FINISH!", C_GREEN, a, b, level + 1 < worldFirst() + worldCount() ? "NEXT LEVEL" : "LEVELS");
      break;
    }
    case CRASH:
      drawScene();
      drawOverlay("CRASHED!", C_RED, crashWhy, "Back to the garage...", "GARAGE");
      break;
  }
  cv.pushSprite(0, 0);
}

// ---------- main ----------
void setup() {
  Serial.println(mode3d ? "JUNK JALOPY 3D boot" : "JUNK JALOPY boot");
  M5.BtnA.setHoldThresh(700);
  M5.BtnB.setHoldThresh(600);
  M5.BtnC.setHoldThresh(700);
  prefs.begin(mode3d ? "jalopy3d" : "jalopy", false);  // the 3D game keeps its own progress
  loadAll();
  loadDesigns();
  randomSeed(esp_random());
  if (mode3d) { setupSteer(); buildDemo3D(); }

}

// Saves everything, says goodbye and switches off. On USB power the M5Stack
// cannot cut its own power, so it sleeps instead; the red side button wakes it.
void powerOff() {
  saveGrids();
  saveProgress();
  cv.fillRect(0, 0, W, H, C_BLACK);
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

void updateDrive(float dt) {
  // gamepad, side view: right = go, left = back up, up / down = lean, B = brake.
  // gamepad, 3D: up = go, down = back up, left / right = steer, B = camera.
  // Both: A = rocket, SELECT = try again, START = back to the garage.
  bool fwd = M5.BtnC.isPressed() || (mode3d ? pad::Up.isPressed() : pad::Right.isPressed());
  bool back = M5.BtnA.isPressed() || (mode3d ? pad::Down.isPressed() : pad::Left.isPressed());
  if (!mode3d && !sim.space()) {
    // in the air you can tip the nose up or down, to land on your wheels
    float lean = (pad::Down.isPressed() ? 1.0f : 0.0f) - (pad::Up.isPressed() ? 1.0f : 0.0f);
    if (lean != 0 && !sim.grounded) sim.w += lean * 5.0f * dt;
    // the brake only bites while you are on the ground
    if (pad::B.isPressed() && sim.grounded) sim.vx *= 1 - min(1.0f, dt * 4);
  }
  float gas = (fwd ? 1.0f : 0.0f) - (back ? 1.0f : 0.0f), lift = 0;
  if (sim.space()) {
    readShip(gas, lift);
    if ((gas != 0 || lift != 0) && frameNo % 6 == 0 && msgT <= 0) M5.Speaker.tone(90 + random(40), 30);
  }
  if (gas != 0) pushSpin += dt * 22 * gas;
  jetOn = gas > 0;
  leds::level(rocketsFired && sim.fuel > 0 ? 1.0f : fabsf(gas) * 0.7f);
  if (M5.BtnB.wasHold() || pad::Start.wasPressed()) { enterBuild(level); M5.Speaker.tone(500, 60); return; }
  if (pad::Select.wasPressed()) { startDrive(); M5.Speaker.tone(660, 60); return; }  // the same vehicle, from the start
  bool act = M5.BtnB.wasClicked() || pad::A.wasPressed();
  bool view = mode3d && pad::B.wasPressed();  // the gamepad's B always changes the camera
  if (act && totalRockets > 0 && !rocketsFired) {
    rocketsFired = true;
    leds::flash(255, 120, 0);
    for (int b = 0; b < nBodies; b++) bodies[b].firing = true;  // loose rockets fly off on their own
    M5.Speaker.tone(240, 400);
  } else if (act && sim.nSubs > 0) {  // a submarine: down, or back up
    bool down = !sim.diving;
    for (int b = 0; b < nBodies; b++) bodies[b].diving = down;
    bool power = (sim.flooded ? sim.nSealed : sim.nEngines) > 0;  // the pump needs a running engine
    msg = !down ? "Coming up!" : power ? "DIVE! DIVE!" : sim.nEngines ? "Engine flooded: no pump!" : "The pump needs an engine!";
    msgT = power || !down ? 1.5f : 3.0f;
    M5.Speaker.tone(down && power ? 300 : down ? 150 : 800, 200);
  } else if (view || (mode3d && act)) {  // no rocket to fire: B changes the camera view
    static const char* const views[3] = {"View: behind", "View: high up", "View: from the side"};
    camMode = (camMode + 1) % 3;
    msg = views[camMode]; msgT = 1.2f;
    M5.Speaker.tone(700, 40);
  }
  const int SUB = 6;
  for (int b = 0; b < nBodies; b++) {
    if (bodyGone[b]) continue;
    Sim& body = bodies[b];
    body.lift = lift;
    for (int i = 0; i < SUB; i++) body.step(dt / SUB, gas);
    // loose pieces that fall off the world or fly away just disappear
    if (b > 0 && (body.melted || body.doom || body.y > FALL_Y || body.y < SPACE_Y || !isfinite(body.x) || !isfinite(body.y))) bodyGone[b] = true;
  }
  if (rocketsFired && sim.fuel > 0 && frameNo % 4 == 0) M5.Speaker.tone(180 + random(120), 40);
  if (sim.flooded && !floodShown) { floodShown = true; say("ENGINE FLOODED!"); }
  if (sim.space()) shipWarnings();

  if (mode3d) {
    update3D(dt);  // steering, rocks, stars and the 3D camera
  } else {
    // camera looks a little ahead of the vehicle
    float tx = sim.x - 110 + sim.vx * 0.25f, ty = sim.y - 120;
    camX += (tx - camX) * min(1.0f, dt * 5);
    camY += (ty - camY) * min(1.0f, dt * 4);
  }

  if (sim.x > L().flag * SEG) {
    winTime = sim.t;
    if (!noSave) profileXP(!isDone(level) ? 50 : 15);  // a level finished for the first time is worth more
    newBest = !isDone(level) || winTime < bestTime[level];
    if (newBest) bestTime[level] = winTime;
    doneBits[level >> 3] |= 1 << (level & 7);
    lg::add("jalopy%s win level=%d t=%.1f", mode3d ? "3d" : "", level + 1, winTime);
    if (mode3d && starsGot > starBest[level]) starBest[level] = starsGot;
    if (mode3d) win3D();
    saveProgress();
    state = WIN; stateT = 0;
    leds::flash(0, 255, 60);
    M5.Speaker.tone(1568, 400);
  } else if (sim.doom) {
    crashWhy = doomText(sim.doom);
    lg::add("jalopy space crash level=%d why=%d t=%.1f x=%.0f", level + 1, sim.doom, sim.t, sim.x);
    state = CRASH; stateT = 0;
    leds::flash(255, 60, 0);
    M5.Speaker.tone(120, 600);
  } else if (sim.melted) {
    crashWhy = "It melted in the lava!";
    state = CRASH; stateT = 0;
    leds::flash(255, 60, 0);
    M5.Speaker.tone(120, 600);
  } else if (sim.y > FALL_Y || sim.y < SPACE_Y || !isfinite(sim.x) || !isfinite(sim.y)) {
    crashWhy = sim.y < SPACE_Y ? "Lost in space!" : sim.inLake(sim.x) ? "It sank to the bottom." : "It fell off the world.";
    state = CRASH; stateT = 0;
    leds::flash(255, 0, 0);
    M5.Speaker.tone(150, 500);
  }
}

#ifdef ARCADE_DEBUG
// Test hook. "g30 PU/oo" over serial: go to level 30 with this vehicle in the middle lane
// (letters as in tools/jalopy_sim.py; rows from the top, the last row sits on the bottom of
// the grid). Every part is the ready-made one, and nothing is saved until the next restart.
void dbgGo(const char* s) {
  static const char letters[] = ".BoESFWQRPMTJDGUHK^v<>fprcastbu";
  arcadeAwake();  // a long test presses no key: no standby now
  if (*s == '=' || *s == '!') { dbgTape(s); return; }  // a space tape (space.h)
  int lv = *s == 's' ? N_LAND + atoi(s + 1) - 1 : atoi(s) - 1;  // "gs3 ..." = space level 3
  tape[0] = 0;
  if (lv < 0 || lv >= (mode3d ? N_LAND : N_LEVELS)) return;  // (no space in the 3D game)
  noSave = true;
  for (int pt = 1; pt < N_PTYPES; pt++) {
    for (int y = 0; y < BH; y++)
      for (int x = 0; x < BW; x++) {
        char c = RECIPES[pt].rows[y][x];
        designs[pt][y][x] = c >= '1' && c <= '6' ? c - '0' : 0;
      }
    calcDesign(pt);
  }
  if (const char* d = strchr(s, ' ')) {
    d++;
    int rows = 1;
    for (const char* q = d; *q; q++)
      if (*q == '/') rows++;
    memset(grids[lv], 0, sizeof(grids[lv]));
    int y = GH - rows, x = 0;
    for (; *d && y < GH; d++) {
      if (*d == '/') { y++; x = 0; continue; }
      const char* k = strchr(letters, *d);
      if (k && x < GW && y >= 0) grids[lv][1][y][x] = k - letters;
      x++;
    }
  }
  enterBuild(lv);
  Serial.printf("dbg: level %d %s\n", lv + 1, L().name);
}

void dbgReport() {
  static State was = TITLE;
  if (state == DRIVE && frameNo % 10 == 0)
    Serial.printf("drv t=%.1f x=%.0f y=%.0f ang=%.0f dive=%d\n", sim.t, sim.x, sim.y, sim.ang * 57.3f, (int)sim.diving);
  if (state != was) {
    was = state;
    Serial.printf("dbg: state %s %s\n", state == WIN ? "WIN" : state == CRASH ? "CRASH" : state == DRIVE ? "DRIVE"
                  : state == BUILD ? "BUILD" : "-", state == CRASH ? crashWhy : state == BUILD ? msg : "");
  }
}
#endif

// puts the bar of the level list on the newest open level of this world
void newestLevel() {
  menuSel = 0;
  for (int i = 0; i < worldCount(); i++)
    if (unlocked(worldFirst() + i)) menuSel = i;
    else break;
}

void otherWorld() {
  inSpace = !inSpace;
  newestLevel();
  M5.Speaker.tone(inSpace ? 1047 : 523, 120);
  lg::add("jalopy world %s", inSpace ? "space" : "ground");
}

void loop() {
  static uint32_t last = millis();
  uint32_t now = millis();
  float dt = min((now - last) / 1000.0f, 0.05f);
  last = now;
  frameNo++;

  arcadeUpdate();
#ifdef ARCADE_DEBUG
  if (dbgLineReady) { dbgLineReady = false; dbgGo(dbgLine); }
  dbgReport();
#endif
  if (state != DRIVE) leds::level(0);
  leds::tint(state == TITLE ? 0 : state == LEVELS_MENU ? worldFirst() + menuSel : level);  // every level has its own colour
  stateT += dt;
  if (msgT > 0) msgT -= dt;

  switch (state) {
    case TITLE:
      if (okPressed()) {
        newestLevel();
        state = LEVELS_MENU; stateT = 0;
        M5.Speaker.tone(880, 60);
      }
      break;
    case LEVELS_MENU:
      if (M5.BtnA.wasPressed() || pad::Up.wasPressed()) { menuSel = (menuSel + menuItems() - 1) % menuItems(); M5.Speaker.tone(600, 20); }
      if (M5.BtnC.wasPressed() || pad::Down.wasPressed()) { menuSel = (menuSel + 1) % menuItems(); M5.Speaker.tone(600, 20); }
      // there are a lot of levels: left / right jump ten at a time
      if (pad::Left.wasPressed()) { menuSel = max(menuSel - 10, 0); M5.Speaker.tone(500, 20); }
      if (pad::Right.wasPressed()) { menuSel = min(menuSel + 10, menuItems() - 1); M5.Speaker.tone(700, 20); }
      if (!mode3d && pad::Select.wasClicked()) { otherWorld(); break; }  // (on letting go: SELECT + START is the way out)
      if (stateT > 0.3f && okPressed()) {
        if (menuSel == rowOff()) powerOff();
        else if (menuSel == rowWorld()) {
          // not while leaving the game (SELECT + START, or A + B + C)
          if (!pad::Select.isPressed() && !(M5.BtnA.isPressed() && M5.BtnC.isPressed())) otherWorld();
        }
        else if (unlocked(worldFirst() + menuSel)) { enterBuild(worldFirst() + menuSel); M5.Speaker.tone(880, 60); }
        else M5.Speaker.tone(200, 120);
      }
      break;
    case BUILD:
    {
      // gamepad: arrows move the cursor, A = next part, B = the part before, hold A = take
      // the part away, SELECT = workshop, hold SELECT = level list, START = drive.
      // 3D: hold B and press up / down to change lane.
      static bool bUsed = false;  // B was held for a lane change, so letting go is not "part before"
      if (M5.BtnA.wasHold() || pad::Select.wasHold()) { saveGrids(); state = LEVELS_MENU; stateT = 0; menuSel = level - worldFirst(); break; }
      if (M5.BtnC.wasHold() || pad::Select.wasClicked()) { openWorkshop(); break; }
      if (mode3d && !laneByPad) readLane();  // tilting the M5 forward / back picks the lane
      bool up = pad::Up.wasPressed(), down = pad::Down.wasPressed();
      if (pad::B.wasPressed()) bUsed = false;
      if (mode3d && pad::B.isPressed() && (up || down)) {
        bUsed = laneByPad = true;
        curZ = constrain(curZ + (down ? 1 : -1), 0, GD - 1);
        M5.Speaker.tone(500 + curZ * 80, 15);
        up = down = false;
      }
      if (M5.BtnA.wasPressed() || pad::Right.wasPressed()) { curX = (curX + 1) % GW; M5.Speaker.tone(600, 15); }
      if (pad::Left.wasPressed()) { curX = (curX + GW - 1) % GW; M5.Speaker.tone(600, 15); }
      if (M5.BtnC.wasPressed() || down) { curY = (curY + 1) % GH; M5.Speaker.tone(560, 15); }
      if (up) { curY = (curY + GH - 1) % GH; M5.Speaker.tone(560, 15); }
      if (M5.BtnB.wasPressed()) bArmed = true;
      if ((bArmed && M5.BtnB.wasHold()) || pad::Start.wasPressed()) startDrive();
      else if (pad::A.wasHold()) { grids[level][curZ][curY][curX] = P_NONE; gridsDirty = true; M5.Speaker.tone(400, 60); }
      else if (pad::B.wasReleaseFor(700) && !bUsed) {
        // hold B: clear the whole vehicle of this level. It asks first, so it takes two long presses.
        if (partCount() == 0) say("Nothing to clear.");
        else if (clearAsk && millis() - clearAsk < 4000) {
          memset(grids[level], 0, sizeof(grids[level]));
          gridsDirty = true; clearAsk = 0;
          lg::add("jalopy clear level=%d", level + 1);
          say("Vehicle cleared!", 300);
        } else {
          clearAsk = millis();
          msg = "Hold B again to clear it all!"; msgT = 4.0f;
          M5.Speaker.tone(500, 80);
        }
      }
      else if ((bArmed && M5.BtnB.wasClicked()) || pad::A.wasPressed()) cyclePart();
      else if (pad::B.wasClicked() && !bUsed) cyclePart(-1);
    }
      break;
    case WORKSHOP:
      updateWorkshop();
      break;
    case DRIVE:
      updateDrive(dt);
      break;
    case WIN:
      if (mode3d) updatePuffs(dt);  // the confetti keeps falling
      if (stateT > 0.6f && okPressed()) {
        menuSel = min(level + 1 - worldFirst(), worldCount() - 1);
        state = LEVELS_MENU; stateT = 0;
      }
      break;
    case CRASH:
      if ((stateT > 0.5f && okPressed()) || stateT > 3.0f) enterBuild(level);
      break;
  }
  render();
}

void saveAll() {
  saveGrids(); saveProgress(); saveDesigns();
  int done = 0, up = 0;  // for Cat AI
  for (int i = 0; i < N_LAND; i++) if (isDone(i)) done++;
  for (int i = N_LAND; i < N_LEVELS; i++) if (isDone(i)) up++;
  char line[120];
  int n = snprintf(line, sizeof(line), "finished %d of %d levels, now on level %s (%s)", done, N_LAND, levelNo(level), L().name);
  if (!mode3d) n += snprintf(line + n, sizeof(line) - n, ", %d of %d space levels", up, N_SPACE);
  if (mode3d) snprintf(line + n, sizeof(line) - n, ", $%d in the bank", bank);
  profileStatus(mode3d ? 2 : 1, line);
}
void setup2D() { mode3d = false; setup(); }
void setup3D() { mode3d = true; setup(); }

}  // namespace jalopy

const Game GAME_JALOPY = {jalopy::setup2D, jalopy::loop, jalopy::saveAll};
const Game GAME_JALOPY3D = {jalopy::setup3D, jalopy::loop, jalopy::saveAll};
