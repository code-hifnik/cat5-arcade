// GRAVITY CAT - a puzzle game. A little robot cat (a cube with ears) has to reach its charging
// station. The trick: down is wherever the M5 says it is. Turn the M5 a quarter turn and the
// wall becomes the floor; the cat, the crates and everything loose fall the new way.
//
// The arrow keys keep their place on the screen: the key that points away from the ground
// jumps, the other two drive. In the air the "up" key fires the engine underneath (it stops
// the fall: the cat hovers, to steer into a hole on the way past) and the "down" key the
// engine on top (a fast fall).
// Gravity only turns when the M5 is turned. SELECT = back to the checkpoint.
// The three M5 buttons: A / C drive, B jumps.
//
// The levels are in gravity_levels.h, written by tools/gravity_levels.py, which also checks
// that each one can be finished, with tools/gravity_sim.py: a Python copy of tick() below.
// tick() only uses whole numbers (1 pixel = 256 units), so both give exactly the same result.
// If tick() changes, change gravity_sim.py the same way.

#include "mini.h"
#include "gravity_levels.h"

#ifdef ARCADE_DEBUG
extern char dbgLine[700];  // the test hook in faces.cpp
extern bool dbgLineReady;
#endif

namespace gcat {
using namespace mini;

enum State { TITLE, READY, PLAY, DEAD, CLEAR };
State state = TITLE;
float stateT = 0;

// ---------- the rules (the same numbers as in tools/gravity_sim.py) ----------
const int PX = 256, TILE = 16 * PX;
const int HB = 10 * PX;               // half the size of the cat
const int BH = 8 * PX;                // half the size of a crate or magnet
const int RUN = 192, ACC_G = 24, ACC_A = 12;
const int JUMP = 619, GRAV = 16, VMAX = 768;
const int BRAKE = 48;                 // the engine underneath: it stops a fall
const int FASTG = 32, VFAST = 1216;   // the engine on top
const int PUSH = 96, COY = 8, BUF = 10;
const int GX[4] = {0, 1, 0, -1};      // gravity 0 = down the screen, 1 = to the right, 2 = up, 3 = left
const int GY[4] = {1, 0, -1, 0};
const int STEP = 12;                  // one letter of a test tape is this many steps
const float DT = 1 / 120.0f;

enum Event { NONE, DIED, WIN, CHECK };

const int MAXW = 64, MAXH = 48, MAXB = 12;
char grid[MAXH][MAXW];
int mapW = 0, mapH = 0;

struct Block {
  int p[2];  // the middle: x, y
  int v;     // speed towards the ground
  char kind;     // 'B' crate, 'M' magnet
};
Block blocks[MAXB];
int nBlocks = 0;

int pos[2], vx, vy;  // the cat: its middle, and its speed
int hs = HB, g = 0;
bool grounded, prevU, door;
int buf, coy;

struct Snap {  // what a checkpoint remembers
  int pos[2];
  int hs, g, nBlocks;
  Block blocks[MAXB];
} snap;

// only for the picture and the sounds
bool quiet = false, faceLeft = false, jumped = false, glide = false, boost = false, pushing = false;
int level = 0, cleared = 0, turns = 0, falls = 0;
float playT = 0, acc = 0;
bool noSave = false, frozen = false;

// ---------- which way is down ----------
// The motion sensor says which edge of the screen points at the ground. If the game falls the
// wrong way on a turn, flip the sign of the axis that is wrong.
const float TILT_X = -1, TILT_Y = 1;
bool imuOk = false;
float fx = 0, fy = 0;
int imuDir = 0, offset = 0;  // offset: quarter turns added by the test hook, which cannot turn the M5
uint tiltT = 0;

void readTilt() {
  if (!imuOk || millis() - tiltT < 40) return;
  tiltT = millis();
  float ax, ay, az;
  M5.Imu.update();
  M5.Imu.getAccel(&ax, &ay, &az);
  fx += (TILT_X * ax - fx) * 0.4f;
  fy += (TILT_Y * ay - fy) * 0.4f;
  float m = max(fabsf(fx), fabsf(fy)), n = min(fabsf(fx), fabsf(fy));
  if (m < 0.5f || m < 1.8f * n) return;  // lying flat or half way round: down stays where it was
  int d = fabsf(fx) > fabsf(fy) ? (fx > 0 ? 1 : 3) : (fy > 0 ? 0 : 2);
  if (d != imuDir) { imuDir = d; lg::add("grav tilt dir=%d x=%.2f y=%.2f", d, fx, fy); }
}

void beep(int f, int ms) {
  if (!quiet) M5.Speaker.tone(f, ms);
}

// ---------- the world ----------
inline char tile(int tx, int ty) {
  if (tx < 0 || tx >= mapW || ty < 0 || ty >= mapH) return '#';
  return grid[ty][tx];
}
inline bool solid(char c) { return c == '#' || c == 'x' || (c == 'D' && !door); }

bool isFree(int cx, int cy, int h) {
  for (int ty = (cy - h) >> 12; ty <= (cy + h - 1) >> 12; ty++)
    for (int tx = (cx - h) >> 12; tx <= (cx + h - 1) >> 12; tx++)
      if (solid(tile(tx, ty))) return false;
  for (int i = 0; i < nBlocks; i++)
    if (abs(cx - blocks[i].p[0]) < h + BH && abs(cy - blocks[i].p[1]) < h + BH) return false;
  return true;
}

// Moves a box d along one axis and stops it at whatever is in the way. Returns where it
// ends; hit says what stopped it: -1 nothing, -2 a wall, -3 the cat, 0.. a block.
int slide(int cx, int cy, int h, int axis, int d, int skip, bool cat, int& hit) {
  if (axis == 0) cx += d; else cy += d;
  int lim = axis == 0 ? cx : cy;
  hit = -1;
  for (int ty = (cy - h) >> 12; ty <= (cy + h - 1) >> 12; ty++)
    for (int tx = (cx - h) >> 12; tx <= (cx + h - 1) >> 12; tx++)
      if (solid(tile(tx, ty))) {
        int t = axis == 0 ? tx : ty;
        if (d > 0) {
          int e = (t << 12) - h;
          if (e < lim) { lim = e; hit = -2; }
        } else {
          int e = ((t + 1) << 12) + h;
          if (e > lim) { lim = e; hit = -2; }
        }
      }
  for (int i = 0; i < nBlocks; i++) {
    const Block& b = blocks[i];
    if (i == skip || abs(cx - b.p[0]) >= h + BH || abs(cy - b.p[1]) >= h + BH) continue;
    if (d > 0) {
      int e = b.p[axis] - BH - h;
      if (e < lim) { lim = e; hit = i; }
    } else {
      int e = b.p[axis] + BH + h;
      if (e > lim) { lim = e; hit = i; }
    }
  }
  if (cat && abs(cx - pos[0]) < h + hs && abs(cy - pos[1]) < h + hs) {
    if (d > 0) {
      int e = pos[axis] - hs - h;
      if (e < lim) { lim = e; hit = -3; }
    } else {
      int e = pos[axis] + hs + h;
      if (e > lim) { lim = e; hit = -3; }
    }
  }
  return lim;
}

bool onTile(int cx, int cy, int hx, int hy, char ch) {
  for (int ty = (cy - hy) >> 12; ty <= (cy + hy - 1) >> 12; ty++)
    for (int tx = (cx - hx) >> 12; tx <= (cx + hx - 1) >> 12; tx++)
      if (tx >= 0 && tx < mapW && ty >= 0 && ty < mapH && grid[ty][tx] == ch) return true;
  return false;
}
bool anyOn(char ch) {
  if (onTile(pos[0], pos[1], hs, hs, ch)) return true;
  for (int i = 0; i < nBlocks; i++)
    if (onTile(blocks[i].p[0], blocks[i].p[1], BH, BH, ch)) return true;
  return false;
}

void takeSnap() {
  snap.pos[0] = pos[0]; snap.pos[1] = pos[1];
  snap.hs = hs; snap.g = g; snap.nBlocks = nBlocks;
  memcpy(snap.blocks, blocks, sizeof(blocks));
}

void setGrav(int n) {
  n &= 3;
  if (n == g) return;
  g = n;
  grounded = false;
  coy = 0;
  for (int i = 0; i < nBlocks; i++) blocks[i].v = 0;
}

// One step of 1/120 second. L R U D are as the cat feels them: U is away from the ground.
// The same thing as Sim.tick() in tools/gravity_sim.py.
Event tick(bool L, bool R, bool U, bool D) {
  const int gx = GX[g], gy = GY[g], rx = gy, ry = -gx;
  int va = vx * gx + vy * gy;  // speed towards the ground
  int vc = vx * rx + vy * ry;  // speed along the ground

  int want = ((R ? 1 : 0) - (L ? 1 : 0)) * RUN;
  int a = grounded ? ACC_G : ACC_A;
  if (vc < want) vc = min(vc + a, want);
  else if (vc > want) vc = max(vc - a, want);
  if (want < 0) faceLeft = true;
  if (want > 0) faceLeft = false;

  // a jump still works a moment after leaving an edge, and a moment before landing
  if (U && !prevU) buf = BUF;
  else if (buf > 0) buf--;
  prevU = U;
  if (grounded) coy = COY;
  else if (coy > 0) coy--;
  if (buf > 0 && coy > 0) {
    va = -JUMP;
    buf = coy = 0;
    grounded = false;
    jumped = true;
  }

  glide = boost = false;
  if (U && !grounded && va >= 0) {  // the engine underneath: brakes, then hovers
    va = max(va - BRAKE, 0);
    glide = true;
  } else if (D && !grounded) {  // the engine on top
    va = min(va + FASTG, VFAST);
    boost = true;
  } else if (va > VMAX) va = max(va - BRAKE, VMAX);
  else va = min(va + GRAV, VMAX);

  // along the ground; a cat on its feet pushes blocks
  int hit;
  pushing = false;
  if (vc != 0) {
    int axis = rx ? 0 : 1;
    int dd = vc * (rx ? rx : ry);
    int n = slide(pos[0], pos[1], hs, axis, dd, -1, false, hit);
    if (hit >= 0 && grounded) {
      dd = max(-PUSH, min(PUSH, dd));
      Block& b = blocks[hit];
      int h2;
      b.p[axis] = slide(b.p[0], b.p[1], BH, axis, dd, hit, false, h2);
      n = slide(pos[0], pos[1], hs, axis, dd, -1, false, hit);
      vc = max(-PUSH, min(PUSH, vc));
      pushing = true;
    } else if (hit != -1) vc = 0;
    pos[axis] = n;
  }

  // towards the ground
  const int axis = gx ? 0 : 1, sg = gx ? gx : gy;
  grounded = false;
  if (va != 0) {
    pos[axis] = slide(pos[0], pos[1], hs, axis, va * sg, -1, false, hit);
    if (hit != -1) {
      if (va > 0) grounded = true;
      va = 0;
    }
  }
  vx = va * gx + vc * rx;
  vy = va * gy + vc * ry;

  // crates fall; magnets stay where they are
  for (int i = 0; i < nBlocks; i++) {
    Block& b = blocks[i];
    if (b.kind != 'B') continue;
    b.v = min(b.v + GRAV, VMAX);
    b.p[axis] = slide(b.p[0], b.p[1], BH, axis, b.v * sg, i, true, hit);
    if (hit != -1) b.v = 0;
  }

  // a button holds the doors open; a door also waits while something is in it
  if (anyOn('b')) door = true;
  else if (door) door = anyOn('D');

  if (onTile(pos[0], pos[1], hs + PX, hs, 'x') || onTile(pos[0], pos[1], hs, hs + PX, 'x')) return DIED;
  Event ev = NONE;
  if (grounded)
    for (int ty = (pos[1] - hs) >> 12; ty <= (pos[1] + hs - 1) >> 12; ty++)
      for (int tx = (pos[0] - hs) >> 12; tx <= (pos[0] + hs - 1) >> 12; tx++)
        if (tile(tx, ty) == 'K') {
          grid[ty][tx] = 'k';
          takeSnap();
          ev = CHECK;
        }
  if (onTile(pos[0], pos[1], hs, hs, 'G')) return WIN;
  return ev;
}

// ---------- starting, dying, winning ----------
void loadLevel() {
  const GravLevel& lv = GRAV_LEVELS[level];
  mapW = lv.w; mapH = lv.h;
  nBlocks = 0;
  int sx = 1, sy = 1;
  for (int ty = 0; ty < mapH; ty++)
    for (int tx = 0; tx < mapW; tx++) {
      char c = lv.rows[ty][tx];
      if (c == 'P') { sx = tx; sy = ty; c = ' '; }
      if ((c == 'B' || c == 'M') && nBlocks < MAXB) {
        blocks[nBlocks++] = {{tx * TILE + TILE / 2, ty * TILE + TILE / 2}, 0, c};
        c = ' ';
      }
      grid[ty][tx] = c;
    }
  pos[0] = sx * TILE + TILE / 2; pos[1] = (sy + 1) * TILE - HB;
  vx = vy = 0;
  hs = HB; g = 0;
  grounded = prevU = door = false;
  buf = coy = 0;
  acc = 0;
  takeSnap();
}

void backToSnap() {  // the checkpoint puts the cat and every block back where they were
  pos[0] = snap.pos[0]; pos[1] = snap.pos[1];
  hs = snap.hs; g = snap.g; nBlocks = snap.nBlocks;
  memcpy(blocks, snap.blocks, sizeof(blocks));
  vx = vy = 0;
  grounded = prevU = door = false;
  buf = coy = 0;
  acc = 0;
}

void saveProgress() {
  if (noSave) return;
  newBest("grav", 11, cleared);
  char line[64];
  snprintf(line, sizeof(line), "charged the cat in %d of %d levels", cleared, N_GRAV);
  profileStatus(11, line);
}

void startLevel(int n) {
  level = n;
  loadLevel();
  turns = falls = 0;
  playT = 0;
  state = READY; stateT = 0;
  leds::tint(level);
  lg::add("grav start level=%d", level + 1);
}

void event(Event e) {
  switch (e) {
    case DIED:
      falls++;
      state = DEAD; stateT = 0;
      leds::flash(255, 0, 0);
      beep(140, 400);
      lg::add("grav zapped x=%d y=%d", (int)(pos[0] >> 12), (int)(pos[1] >> 12));
      break;
    case CHECK:
      if (!quiet) leds::flash(0, 255, 0);
      beep(1040, 120);
      lg::add("grav checkpoint x=%d y=%d", (int)(pos[0] >> 12), (int)(pos[1] >> 12));
      break;
    case WIN:
      state = CLEAR; stateT = 0;
      if (level + 1 > cleared) cleared = level + 1;
      saveProgress();
      leds::flash(255, 220, 0);
      beep(1320, 300);
      lg::add("grav win level=%d time=%d turns=%d", level + 1, (int)playT, turns);
      if (!noSave) profileXP(15 + level * 5);
      break;
    default: break;
  }
}

#ifdef ARCADE_DEBUG
// Test hook. "g1 <tape>" starts level 1 and plays the tape; "g+<tape>" plays on from where it
// stopped; "gp" lets a person (or the key commands) play on. In a tape 0-3 turn gravity, every
// other letter is 12 steps: . nothing, L R U D, l = U+L, r = U+R, a = D+L, b = D+R.
// After a tape the game stands still, and nothing is saved until the M5 restarts.
void dbgGo(const char* s) {
  noSave = true;
  if (*s == 'p') { frozen = false; offset = (g - imuDir) & 3; Serial.println("GRAV PLAY"); return; }
  if (*s == '+') s++;
  else {
    startLevel(constrain(atoi(s), 1, N_GRAV) - 1);
    while (*s >= '0' && *s <= '9') s++;
  }
  while (*s == ' ') s++;
  frozen = true;
  state = PLAY;
  quiet = true;
  int t = 0;
  Event e = NONE;
  for (; *s && e != DIED && e != WIN; s++) {
    if (*s >= '0' && *s <= '3') { setGrav(*s - '0'); continue; }
    bool L = strchr("Lla", *s), R = strchr("Rrb", *s), U = strchr("Ulr", *s), D = strchr("Dab", *s);
    for (int k = 0; k < STEP && e != DIED && e != WIN; k++, t++) e = tick(L, R, U, D);
  }
  quiet = false;
  float ax = 0, ay = 0, az = 0;
  if (imuOk) { M5.Imu.update(); M5.Imu.getAccel(&ax, &ay, &az); }
  Serial.printf("GRAV %s level=%d x=%d y=%d g=%d t=%d door=%d acc=%.2f,%.2f,%.2f\n", e == WIN ? "WIN" : e == DIED ? "DEAD" : "END",
                level + 1, (int)pos[0], (int)pos[1], g, t, (int)door, ax, ay, az);
  if (e == DIED || e == WIN) event(e);
}
#endif

// ---------- drawing ----------
const uint16_t C_BACK = rgb(14, 18, 40), C_WALL = rgb(64, 80, 130), C_EDGE = rgb(120, 140, 200);
const uint16_t C_BODY = rgb(200, 210, 225), C_BODY_LO = rgb(110, 120, 150), C_FACE = rgb(16, 30, 40);
int camX = 0, camY = 0;

// a little arrow that points the way dir points (0 down, 1 right, 2 up, 3 left)
void arrow(int cx, int cy, int s, int dir, uint16_t c) {
  int gx = GX[dir], gy = GY[dir], rx = gy, ry = -gx, w = max(1, s / 3);
  cv.fillTriangle(cx + gx * s, cy + gy * s, cx + rx * s, cy + ry * s, cx - rx * s, cy - ry * s, c);
  if (gx) cv.fillRect(min(cx, cx - gx * s), cy - w, s + 1, 2 * w + 1, c);
  else cv.fillRect(cx - w, min(cy, cy - gy * s), 2 * w + 1, s + 1, c);
}

void drawBlock(const Block& b) {
  int x = (b.p[0] >> 8) - 8 - camX, y = (b.p[1] >> 8) - 8 - camY;
  if (x < -16 || x > W || y < -16 || y > H) return;
  if (b.kind == 'B') {  // a wooden crate
    cv.fillRect(x, y, 16, 16, rgb(190, 130, 60));
    cv.drawRect(x, y, 16, 16, rgb(90, 55, 20));
    cv.drawLine(x + 2, y + 2, x + 13, y + 13, rgb(90, 55, 20));
    cv.drawLine(x + 13, y + 2, x + 2, y + 13, rgb(90, 55, 20));
  } else {  // a magnet: red and blue, with a little shine going round
    cv.fillRect(x, y, 8, 16, C_RED);
    cv.fillRect(x + 8, y, 8, 16, C_BLUE);
    cv.fillRect(x + 5, y + 5, 6, 6, C_WHITE);
    cv.drawRect(x, y, 16, 16, C_WHITE);
    int k = (frameNo / 4) % 4;
    cv.drawPixel(x + (k == 0 || k == 3 ? -2 : 17), y + (k < 2 ? -2 : 17), C_YELLOW);
  }
}

// The cat: a cube with a screen for a face. Its ears point away from the ground.
void drawCat(int cx, int cy, int h, bool zapped) {
  const int gx = GX[g], gy = GY[g], rx = gy, ry = -gx;
  auto X = [&](int u, int v) { return cx + u * rx - v * gx; };  // u = to the cat's right, v = up
  auto Y = [&](int u, int v) { return cy + u * ry - v * gy; };
  uint16_t body = zapped ? ((frameNo & 1) ? C_WHITE : C_YELLOW) : C_BODY;
  int e = h * 6 / 10;
  cv.fillTriangle(X(-h, h - 1), Y(-h, h - 1), X(-h + e, h - 1), Y(-h + e, h - 1), X(-h + 1, h + e), Y(-h + 1, h + e), body);
  cv.fillTriangle(X(h - 1, h - 1), Y(h - 1, h - 1), X(h - 1 - e, h - 1), Y(h - 1 - e, h - 1), X(h - 2, h + e), Y(h - 2, h + e), body);
  if (glide)  // the engine underneath
    cv.fillTriangle(X(-3, -h), Y(-3, -h), X(3, -h), Y(3, -h), X(0, -h - 5 - (int)(frameNo % 3)), Y(0, -h - 5 - (int)(frameNo % 3)), C_ORANGE);
  if (boost)  // the engine on top
    cv.fillTriangle(X(-2, h), Y(-2, h), X(2, h), Y(2, h), X(0, h + 5 + (int)(frameNo % 3)), Y(0, h + 5 + (int)(frameNo % 3)), C_CYAN);
  cv.fillRoundRect(cx - h, cy - h, 2 * h, 2 * h, 2, body);
  cv.drawRoundRect(cx - h, cy - h, 2 * h, 2 * h, 2, C_BODY_LO);
  int f = h - 3;
  cv.fillRect(cx - f, cy - f, 2 * f, 2 * f, C_FACE);
  int look = faceLeft ? -1 : 1, ex = h * 4 / 10, es = h >= 10 ? 2 : 1;
  uint16_t eye = zapped ? C_RED : C_GREEN;
  for (int k = -1; k <= 1; k += 2) {
    int px = X(k * ex + look, f / 3), py = Y(k * ex + look, f / 3);
    if (zapped) cv.drawPixel(px, py, eye);
    else cv.fillRect(px - es / 2, py - es / 2, es + (es > 1 ? 1 : 0), es + (es > 1 ? 1 : 0), eye);
  }
  cv.drawPixel(X(look, -f / 3), Y(look, -f / 3), C_PINK);  // the nose
  if (h >= 10) {
    cv.drawPixel(X(look - 1, -f / 3 - 1), Y(look - 1, -f / 3 - 1), C_PINK);
    cv.drawPixel(X(look + 1, -f / 3 - 1), Y(look + 1, -f / 3 - 1), C_PINK);
  }
}

void drawWorld() {
  cv.fillRect(0, 0, W, H, C_BACK);
  int cx = (int)(pos[0] >> 8), cy = (int)(pos[1] >> 8);
  camX = mapW * 16 <= W ? (mapW * 16 - W) / 2 : constrain(cx - W / 2, 0, mapW * 16 - W);
  camY = mapH * 16 <= H ? (mapH * 16 - H) / 2 : constrain(cy - H / 2, 0, mapH * 16 - H);
  int tx0 = max(camX / 16, 0), ty0 = max(camY / 16, 0);
  for (int ty = ty0; ty <= ty0 + H / 16 && ty < mapH; ty++)
    for (int tx = tx0; tx <= tx0 + W / 16 && tx < mapW; tx++) {
      char c = grid[ty][tx];
      int x = tx * 16 - camX, y = ty * 16 - camY;
      switch (c) {
        case ' ':
          if (((tx ^ ty) & 3) == 0) cv.drawPixel(x + 8, y + 8, rgb(40, 50, 90));  // a few far lamps
          break;
        case '#':
          cv.fillRect(x, y, 16, 16, C_WALL);
          // a bright edge wherever the wall meets a room
          if (!solid(tile(tx, ty - 1)) && tile(tx, ty - 1) != 'D') cv.drawFastHLine(x, y, 16, C_EDGE);
          if (!solid(tile(tx, ty + 1)) && tile(tx, ty + 1) != 'D') cv.drawFastHLine(x, y + 15, 16, C_EDGE);
          if (!solid(tile(tx - 1, ty)) && tile(tx - 1, ty) != 'D') cv.drawFastVLine(x, y, 16, C_EDGE);
          if (!solid(tile(tx + 1, ty)) && tile(tx + 1, ty) != 'D') cv.drawFastVLine(x + 15, y, 16, C_EDGE);
          break;
        case 'x': {  // a zapper: red, with sparks
          cv.fillRect(x, y, 16, 16, rgb(120, 10, 20));
          cv.drawRect(x, y, 16, 16, C_RED);
          int k = (frameNo / 3 + tx * 3 + ty * 5) % 4;
          cv.drawLine(x + 2, y + 3 + k * 3, x + 6, y + 8, C_YELLOW);
          cv.drawLine(x + 6, y + 8, x + 10, y + 4 + k * 2, C_YELLOW);
          cv.drawLine(x + 10, y + 4 + k * 2, x + 13, y + 12 - k * 2, C_YELLOW);
          break;
        }
        case 'D':
          if (door) {  // open: only the frame is left
            cv.drawRect(x, y, 16, 16, rgb(60, 70, 40));
          } else {
            cv.fillRect(x, y, 16, 16, C_YELLOW);
            for (int k = -16; k < 16; k += 8) cv.drawLine(x + max(k, 0), y + max(-k, 0), x + min(k + 15, 15), y + min(15 - k, 15), C_BLACK);
            cv.drawRect(x, y, 16, 16, C_BLACK);
          }
          break;
        case 'b': {  // a button: it wants something lying on it
          uint16_t col = door ? C_GREEN : ((frameNo / 10) % 2 ? C_YELLOW : C_ORANGE);
          cv.drawRect(x + 1, y + 1, 14, 14, col);
          cv.drawRect(x + 4, y + 4, 8, 8, col);
          break;
        }
        case 'K': case 'k': {  // a checkpoint: a small charger, empty until the cat has been there
          uint16_t col = c == 'k' ? C_GREEN : C_CYAN;
          cv.drawRoundRect(x + 4, y + 3, 8, 11, 1, col);
          cv.fillRect(x + 6, y + 1, 4, 2, col);
          if (c == 'k') cv.fillRect(x + 6, y + 5, 4, 7, col);
          else if ((frameNo / 10) % 2) cv.fillRect(x + 6, y + 10, 4, 2, col);
          break;
        }
        case 'G': {  // the charging station: a battery with a flash on it
          int p = (frameNo / 4) % 8;
          cv.drawCircle(x + 8, y + 8, 9 + p, arcadeHue(21000, 1.0f - p / 8.0f));
          cv.fillRoundRect(x + 2, y + 1, 12, 14, 2, C_GREEN);
          cv.fillRect(x + 6, y - 1, 4, 2, C_GREEN);
          cv.fillTriangle(x + 9, y + 3, x + 5, y + 9, x + 8, y + 9, C_BLACK);
          cv.fillTriangle(x + 7, y + 13, x + 11, y + 7, x + 8, y + 7, C_BLACK);
          break;
        }
      }
    }
  for (int i = 0; i < nBlocks; i++) drawBlock(blocks[i]);
  if (state == DEAD) {
    if (stateT < 0.5f) drawCat(cx - camX, cy - camY, hs >> 8, true);
    for (int k = 0; k < 6; k++) {  // sparks fly off
      float a = k * 1.05f + 0.4f;
      int r = (int)(stateT * 70);
      cv.fillRect(cx - camX + (int)(r * cosf(a)), cy - camY + (int)(r * sinf(a)), 2, 2, C_YELLOW);
    }
  } else drawCat(cx - camX, cy - camY, hs >> 8, false);
  arrow(12, 12, 6, g, C_GREY);  // which way is down
}

void panel(int y, int h, uint16_t c) {
  cv.fillRoundRect(28, y, 264, h, 10, C_BLACK);
  cv.drawRoundRect(28, y, 264, h, 10, c);
  cv.drawRoundRect(29, y + 1, 262, h - 2, 9, c);
}

void draw() {
  drawWorld();
  char s[48];
  switch (state) {
    case TITLE:
      title("GRAVITY CAT", C_CYAN, "Turn the M5: down turns with it.", !imuOk ? "No motion sensor found: cannot play." : pad::present ? "Arrows: drive, jump, hover." : "A / C: drive   B: jump", 0);
      snprintf(s, sizeof(s), cleared > 0 ? "<  LEVEL %d: %s  >" : "LEVEL %d: %s", level + 1, GRAV_LEVELS[level].name);
      text(s, 160, 132, &fonts::Font2, C_YELLOW);
      snprintf(s, sizeof(s), "charged %d of %d.  Find the big charger.", cleared, N_GRAV);
      text(s, 160, 154, &fonts::Font0, C_GREEN);
      if (imuOk && !arcadeTiltWanted())  // GYROSCOPE is off in the menu: it does not count in this game
        text("GYROSCOPE is off, but not in this game", 160, 181, &fonts::Font0, C_GREY);
      break;
    case READY: {  // waits until the M5 is held the way the level (or the checkpoint) wants it
      int want = snap.g;
      if (((imuDir + offset) & 3) != want && (frameNo / 6) % 2) arrow(160, 120, 30, want, C_YELLOW);
      break;
    }
    case CLEAR:
      panel(52, 124, arcadeHue(frameNo * 400));
      text("CHARGED!", 160, 62, &fonts::Font4, C_GREEN);
      snprintf(s, sizeof(s), "%d seconds   %d turns   %d zaps", (int)playT, turns, falls);
      text(s, 160, 100, &fonts::Font2, C_WHITE);
      text(level + 1 < N_GRAV ? "The next room is waiting." : "That was the last room, for now.", 160, 122, &fonts::Font2, C_YELLOW);
      if ((frameNo / 12) % 2) text(pad::present ? "press A or START" : "press B", 160, 152, &fonts::Font0, C_GREY);
      break;
    default: break;
  }
}

void setup() {
  begin();
  imuOk = M5.Imu.isEnabled();
  cleared = constrain(best("grav"), 0, N_GRAV);
  level = min(cleared, N_GRAV - 1);
  loadLevel();
  offset = 0;
  state = TITLE; stateT = 0;
}

void loop() {
  float dt = frame();
  stateT += dt;
#ifdef ARCADE_DEBUG
  if (dbgLineReady) { dbgLineReady = false; dbgGo(dbgLine); }
#endif
  if (!frozen) {
    readTilt();
  }
  int down = (imuDir + offset) & 3;
  switch (state) {
    case TITLE:
      if (cleared > 0 && (leftHit() || rightHit())) {  // every level you have reached can be picked
        int top = min(cleared, N_GRAV - 1) + 1;
        level = (level + (rightHit() ? 1 : top - 1)) % top;
        loadLevel();
      }
      if (stateT > 0.3f && okPressed()) { startLevel(level); beep(880, 60); }
      break;
    case READY:
      if (!frozen && down == snap.g) { g = down; state = PLAY; stateT = 0; acc = 0; }
      break;
    case PLAY: {
      if (frozen) break;
      if (down != g) {
        setGrav(down);
        turns++;
        beep(300 + 120 * g, 60);
        lg::add("grav turn g=%d", g);
      }
      if (pad::Select.wasPressed()) {  // stuck: back to the checkpoint
        lg::add("grav back to checkpoint");
        backToSnap();
        state = READY; stateT = 0;
        break;
      }
      // every arrow key keeps its place on the screen, so the key that points at the ground is "down"
      const bool key[4] = {pad::Down.isPressed(), pad::Right.isPressed(), pad::Up.isPressed(), pad::Left.isPressed()};
      bool D = key[g], R = key[(g + 1) & 3] || M5.BtnC.isPressed();
      bool U = key[(g + 2) & 3] || M5.BtnB.isPressed(), L = key[(g + 3) & 3] || M5.BtnA.isPressed();
      playT += dt;
      acc += dt;
      while (acc >= DT && state == PLAY) {
        acc -= DT;
        Event e = tick(L, R, U, D);
        if (e != NONE) event(e);
      }
      if (jumped) { jumped = false; beep(700, 30); }
      leds::level(min((abs(vx) + abs(vy)) / 1200.0f, 1.0f));
      break;
    }
    case DEAD:
      if (stateT > 1.0f) { backToSnap(); state = READY; stateT = 0; }
      break;
    case CLEAR:
      if (stateT > 0.8f && okPressed()) {
        if (level + 1 < N_GRAV) startLevel(level + 1);
        else { level = 0; loadLevel(); state = TITLE; stateT = 0; }
      }
      break;
  }
  draw();
  cv.pushSprite(0, 0);
}

void save() { saveProgress(); }

}  // namespace gcat

const Game GAME_GRAVITY = {gcat::setup, gcat::loop, gcat::save};
