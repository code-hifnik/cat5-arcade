// TROLL TOWN - a jump-and-run game that cheats. The floor may be fake, the fish may bite, the
// signs lie, blocks drop on your head, and the first door you find is not the door. Later
// the cat goes invisible, the screen turns upside down and a wall of spikes comes after you.
// Every trap is always in the same place, so each time it gets you, you know a bit more.
// You have as many tries as you like; the game only counts them, and laughs.
// A / C (gamepad left / right) = walk.  B (gamepad A, B or up) = jump; hold it to jump higher.
//
// The stages are in troll_levels.h, which is written by tools/troll_levels.py. That tool also
// checks that every stage can be finished, with tools/troll_sim.py, a Python copy of tick()
// below. If tick() changes, change troll_sim.py the same way.

#include "mini.h"
#include "troll_levels.h"

#ifdef ARCADE_DEBUG
extern char dbgLine[700];  // the test hook in faces.cpp
extern bool dbgLineReady;
#endif

namespace troll {
using namespace mini;

enum State { TITLE, PLAY, DEAD, FAKEWIN, CRASH, CLEAR, WON };
State state = TITLE;
float stateT = 0;

const int T = 16, ROWS = 14, MAXW = 208;  // squares are 16 pixels; a stage is 14 squares high
const int PW = 10, PH = 14;               // the cat
const float DT = 1 / 120.0f;              // the game always moves in steps this long
const float RUN = 95, ACC_G = 1400, ACC_A = 700, ACC_ICE = 110;
const float JUMP = -345, CUT = -130, GRAV = 1150, VMAX = 420, SPRING = -520;
const int COY = 10, BUF = 12, CRUMBLE = 30;
const float CHASE = 62;  // how fast the spike wall comes
const int VIEW_H = ROWS * T;  // below it is the status line

enum Event { NONE, DIED, WIN, FAKE_WIN, FAKE_CRASH };
enum Why { PIT, SPIKES, BLOCK, SLIME, BAD_FISH, BAD_FLAG, WRONG_DOOR, WALL };

char grid[ROWS][MAXW];
int mapW = 0;

struct Foe {
  char kind;  // 'e' walks, 'E' leaps at a jumping cat, 0 = gone
  float x, y, vy, base;
  int8_t dir;
  bool air;
};
Foe foes[8];
struct Block {  // a block on its way down (dir 1), or one from the floor on its way up (dir -1)
  int tx;
  float y, vy;
  int8_t dir;
  bool live;
};
Block blocks[6];
struct Crumb {  // a square that is about to crumble
  uint8_t tx, ty;
  int8_t t;
};
Crumb crumbs[10];

float px, py, vx, vy;
bool grounded, prevJ, canCut, faceLeft, dizzy;
int buf, coy;
bool chasing = false;  // the spike wall is awake
float chase = 0;       // and its front is here
int why = PIT;
bool quiet = false;  // no sounds: the test hook is playing

int stage = 0, startAt = 0, cleared = 0;
int deaths = 0, fish = 0, deathsEver = 0;
int cpX = -1, cpY = -1;  // the checkpoint you reached, or -1
float acc = 0, camX = 0;
const char* taunt = "";
const char* banner = "";  // a line the game shouts for a moment
float bannerT = 0;
bool backDoor = false;     // left by the door nobody looks at
bool noSave = false;

inline int fl(float v) { return (int)floorf(v / T); }
char tile(int tx, int ty) {
  if (tx < 0 || tx >= mapW) return '#';  // a wall at both ends
  if (ty < 0 || ty >= ROWS) return ' ';
  return grid[ty][tx];
}
void put(int tx, int ty, char c) {
  if (tx >= 0 && tx < mapW && ty >= 0 && ty < ROWS) grid[ty][tx] = c;
}
inline bool solid(char c) { return c == '#' || c == 'c' || c == 'C' || c == 'T' || c == 'i' || c == 'J' || c == 'U'; }
inline bool hit(float rx, float ry, float rw, float rh) {
  return px < rx + rw && px + PW > rx && py < ry + rh && py + PH > ry;
}
void beep(int f, int ms) {
  if (!quiet) M5.Speaker.tone(f, ms);
}

// Sets the stage up again, exactly as it was. Every trap is back; that is the deal.
void loadLevel() {
  const TrollLevel& lv = TROLL_LEVELS[stage];
  mapW = strlen(lv.rows[0]);
  for (auto& f : foes) f.kind = 0;
  for (auto& b : blocks) b.live = false;
  for (auto& c : crumbs) c.t = 0;
  int nf = 0, sx = 2, sy = 11;
  for (int ty = 0; ty < ROWS; ty++)
    for (int tx = 0; tx < mapW; tx++) {
      char c = lv.rows[ty][tx];
      if (c == 'P') { sx = tx; sy = ty; c = ' '; }
      if ((c == 'e' || c == 'E') && nf < 8) {
        foes[nf++] = {c, tx * T + 2.0f, ty * T + 6.0f, 0, ty * T + 6.0f, -1, false};
        c = ' ';
      }
      grid[ty][tx] = c;
    }
  if (cpX >= 0) { sx = cpX; sy = cpY; }
  px = sx * T + 3; py = sy * T + 2;
  vx = vy = 0;
  grounded = prevJ = canCut = faceLeft = dizzy = false;
  buf = coy = 0;
  acc = 0;
  chasing = false;
  bannerT = 0;
}

// One step of 1/120 second. The same thing as Sim.tick() in tools/troll_sim.py.
Event tick(bool L, bool R, bool J) {
  dizzy = tile(fl(px + PW / 2), fl(py + PH / 2)) == '~';
  if (dizzy) { bool t = L; L = R; R = t; }  // left is right and right is left
  float want = ((R ? 1 : 0) - (L ? 1 : 0)) * RUN;
  float a = !grounded ? ACC_A : tile(fl(px + PW / 2), fl(py + PH + 1)) == 'i' ? ACC_ICE : ACC_G;
  if (vx < want) vx = min(vx + a * DT, want);
  else if (vx > want) vx = max(vx - a * DT, want);
  if (want < 0) faceLeft = true;
  if (want > 0) faceLeft = false;

  // a jump still works a moment after leaving an edge, and a moment before landing
  if (J && !prevJ) buf = BUF;
  else if (buf > 0) buf--;
  prevJ = J;
  if (grounded) coy = COY;
  else if (coy > 0) coy--;
  if (buf > 0 && coy > 0) {
    vy = JUMP;
    buf = coy = 0;
    canCut = true;
    grounded = false;
    beep(700, 30);
  }
  if (!J && canCut && vy < CUT) { vy = CUT; canCut = false; }  // let go early = a short hop
  vy = min(vy + GRAV * DT, VMAX);

  // sideways
  float dx = vx * DT;
  px += dx;
  if (dx != 0)
    for (int ty = fl(py); ty <= fl(py + PH - 0.001f); ty++)
      for (int tx = fl(px); tx <= fl(px + PW - 0.001f); tx++)
        if (solid(tile(tx, ty))) {
          px = dx > 0 ? tx * T - PW : (tx + 1) * T;
          vx = 0;
        }
  // up and down
  float oldy = py;
  py += vy * DT;
  grounded = false;
  if (vy < 0) {
    for (int ty = fl(py); ty <= fl(py + PH - 0.001f); ty++)
      for (int tx = fl(px); tx <= fl(px + PW - 0.001f); tx++) {
        char t = tile(tx, ty);
        if (t == 'h' && oldy >= (ty + 1) * T - 0.01f) {  // a hidden block: only a head finds it
          put(tx, ty, '#');
          t = '#';
          beep(300, 60);
        }
        if (solid(t)) { py = (ty + 1) * T; vy = 0; }
      }
  } else {
    for (int ty = fl(py); ty <= fl(py + PH - 0.001f); ty++)
      for (int tx = fl(px); tx <= fl(px + PW - 0.001f); tx++)
        if (solid(tile(tx, ty))) { py = ty * T - PH; vy = 0; grounded = true; }
  }
  int tx0 = fl(px), tx1 = fl(px + PW - 0.001f);
  // what the cat stands on
  if (grounded) {
    int fy = fl(py + PH + 1);
    for (int tx = tx0; tx <= tx1; tx++) {
      char t = tile(tx, fy);
      if (t == 'J') {
        vy = SPRING;
        canCut = false;
        grounded = false;
        coy = 0;
        beep(1000, 80);
      } else if (t == 'c') {
        put(tx, fy, 'C');
        for (auto& c : crumbs)
          if (c.t <= 0) { c = {(uint8_t)tx, (uint8_t)fy, (int8_t)CRUMBLE}; break; }
      }
    }
  }
  for (auto& c : crumbs)
    if (c.t > 0 && --c.t == 0) { put(c.tx, c.ty, ' '); beep(180, 40); }

  // traps that wait for the cat
  float cx = px + PW / 2, cy = py + PH / 2;
  for (int tx = fl(px - 2); tx <= fl(px + PW + 2 - 0.001f); tx++)  // spikes hiding in the floor
    for (int ty = fl(py + PH - 1); ty < fl(py + PH - 1) + 4; ty++)
      if (tile(tx, ty) == 's') { put(tx, ty, '^'); beep(1500, 30); }
  for (int tx = fl(cx - 22); tx <= fl(cx + 22); tx++)  // a door that is not a door
    for (int ty = fl(cy - 40); ty <= fl(cy + 40); ty++)
      if (tile(tx, ty) == 'g' && fabsf(cx - (tx * T + 8)) < 22) {
        put(tx, ty, ' ');
        for (int yy = ty + 1; yy < ROWS; yy++) { put(tx - 1, yy, ' '); put(tx, yy, ' '); }
        beep(240, 300);
      }
  for (int tx = fl(px - 6); tx <= fl(px + PW + 6 - 0.001f); tx++)  // a block that drops
    for (int ty = fl(py) - 1; ty >= 0; ty--) {
      char t = tile(tx, ty);
      if (t == 'T') {
        put(tx, ty, ' ');
        for (auto& b : blocks)
          if (!b.live) { b = {tx, (float)(ty * T), 0, 1, true}; break; }
        break;
      }
      if (solid(t)) break;
    }
  for (int tx = fl(px - 14); tx <= fl(px + PW + 14 - 0.001f); tx++)  // a floor block that shoots up
    for (int ty = fl(py + PH - 0.001f) + 1; ty < ROWS; ty++) {
      char t = tile(tx, ty);
      if (t == 'U') {
        put(tx, ty, ' ');
        for (auto& b : blocks)
          if (!b.live) { b = {tx, (float)(ty * T), 0, -1, true}; break; }
        beep(900, 60);
        break;
      }
      if (solid(t)) break;
    }

  // what the cat touches
  Event res = NONE;
  for (int ty = fl(py); ty <= fl(py + PH - 0.001f); ty++)
    for (int tx = tx0; tx <= tx1; tx++) {
      char t = tile(tx, ty);
      float X = tx * T, Y = ty * T;
      switch (t) {
        case '=': put(tx, ty, ' '); beep(220, 40); break;
        case '^': if (hit(X + 3, Y + 7, 10, 9)) { res = DIED; why = SPIKES; } break;
        case 'v': if (hit(X + 3, Y, 10, 9)) { res = DIED; why = SPIKES; } break;
        case 'x': if (hit(X + 3, Y + 3, 10, 10)) { res = DIED; why = BAD_FISH; } break;
        case 'k': if (hit(X + 3, Y + 3, 10, 10)) { res = DIED; why = BAD_FLAG; } break;
        case 'b': if (hit(X + 3, Y + 3, 10, 10)) { res = DIED; why = WRONG_DOOR; } break;
        case 'W': put(tx, ty, ' '); chasing = true; chase = tx * T - 100.0f; beep(100, 500); break;
        case 'o': put(tx, ty, ' '); fish++; beep(1320, 50); break;
        case 'w': put(tx, ty, ' '); if (res == NONE) res = FAKE_WIN; break;
        case 'Z': put(tx, ty, ' '); if (res == NONE) res = FAKE_CRASH; break;
        case 'K':
          put(tx, ty, 'Q');
          if (cpX != tx) { beep(1040, 120); if (!quiet) leds::flash(0, 255, 0); }
          cpX = tx; cpY = ty;
          break;
        case 'G': if (res != DIED) res = WIN; break;
        case 'd': if (res != DIED) { res = WIN; backDoor = true; } break;  // it was there all the time
        case 'B':  // the button you were told not to press
          if (hit(X + 2, Y + 10, 12, 6)) {
            put(tx, ty, ' ');
            for (int xx = tx - 3; xx <= tx + 3; xx++)
              for (int yy = ty + 1; yy < ROWS; yy++) put(xx, yy, ' ');
            banner = "YOU PRESSED IT. OF COURSE YOU DID."; bannerT = 2.5f;
            beep(200, 400);
          }
          break;
        case 'M':  // "easy mode"
          if (hit(X + 2, Y + 10, 12, 6)) {
            put(tx, ty, ' ');
            chasing = true; chase = px - 150;
            banner = "EASY MODE: ON.   (IT IS NOT.)"; bannerT = 3;
            beep(100, 500);
          }
          break;
      }
    }

  for (auto& b : blocks) {
    if (!b.live) continue;
    if (b.dir < 0) {  // on its way up: it goes through everything and is gone
      b.vy = max(b.vy - 1200 * DT, -500.0f);
      b.y += b.vy * DT;
      if (hit(b.tx * T + 1, b.y, 14, 16)) { res = DIED; why = BLOCK; }
      if (b.y < -32) b.live = false;
      continue;
    }
    b.vy = min(b.vy + 2600 * DT, 600.0f);
    b.y += b.vy * DT;
    if (hit(b.tx * T + 1, b.y, 14, 16)) { res = DIED; why = BLOCK; }
    int r = fl(b.y + 16);
    if (r >= ROWS + 2) b.live = false;
    else if (solid(tile(b.tx, r))) { put(b.tx, r - 1, '#'); b.live = false; beep(120, 80); }
  }

  for (auto& f : foes) {
    if (!f.kind) continue;
    if (f.kind == 'e') {
      float nx = f.x + f.dir * 30 * DT;
      int ftx = fl(nx + (f.dir > 0 ? 12 : 0));
      if (solid(tile(ftx, fl(f.y + 5))) || !solid(tile(ftx, fl(f.y + 11)))) f.dir = -f.dir;
      else f.x = nx;
    } else if (!f.air) {
      if (fabsf(cx - (f.x + 6)) < 40 && !grounded && py + PH <= f.y) { f.vy = -300; f.air = true; }
    } else {
      f.vy += GRAV * DT;
      f.y += f.vy * DT;
      if (f.y >= f.base) { f.y = f.base; f.vy = 0; f.air = false; }
    }
    if (hit(f.x + 1, f.y + 1, 10, 9)) {
      if (vy > 0 && py + PH - f.y < 8) {  // landed on it
        f.kind = 0;
        vy = J ? JUMP : -220;
        canCut = false;
        beep(500, 50);
      } else { res = DIED; why = SLIME; }
    }
  }

  if (chasing) {  // the spike wall
    chase += CHASE * DT;
    if (px < chase + 8) { res = DIED; why = WALL; }
  }
  if (py > ROWS * T + 16) { res = DIED; why = PIT; }
  return res;
}

// ---------- what the game says when it got you ----------
const char* const TAUNTS[] = {
  "SKILL ISSUE.", "THAT WAS THE EASY BIT.", "HAVE YOU TRIED NOT DYING?", "THE CAT BELIEVED IN YOU.",
  "OOPS. AGAIN?", "NINE LIVES? THAT WAS LONG AGO.", "SO CLOSE. (NOT REALLY.)", "I SAW NOTHING.",
  "IT IS SUPPOSED TO BE FUN.", "A / C WALK, B JUMPS. JUST SAYING.", "TROLL TOWN 1, YOU 0.",
  "YOU CAN STOP ANY TIME.", "MAYBE TRY CAT DASH?", "LOL.", "THAT ONE WAS NEW, RIGHT?",
};
const char* const WHY_TAUNTS[] = {
  "THE FLOOR WAS A LIE.", "POINTY, THAT.", "IT WAS ONLY A BLOCK. A HEAVY ONE.",
  "BEATEN BY JELLY.", "NOT EVERY FISH IS A FRIEND.", "SAVED! ...NO.",
  "WRONG DOOR. BACK TO THE START!", "TOO SLOW. THE WALL SAYS HI.",
};

void saveProgress() {
  if (noSave) return;
  newBest("troll", 10, cleared);
  newBest("trolld", 10, deathsEver);  // the count only ever grows, so "best" keeps it
  char line[72];
  snprintf(line, sizeof(line), "beaten %d of %d stages, got tricked %d times in all", cleared, N_TROLL, deathsEver);
  profileStatus(10, line);
}

void die() {
  deaths++;
  deathsEver++;
  state = DEAD; stateT = 0;
  taunt = random(100) < 45 || why >= WRONG_DOOR ? WHY_TAUNTS[why] : TAUNTS[random(sizeof(TAUNTS) / sizeof(TAUNTS[0]))];
  if (why == WRONG_DOOR) cpX = cpY = -1;  // the wrong door takes the checkpoint away too
  if (deaths == 10) taunt = "10 TRIES. WARMING UP?";
  if (deaths == 25) taunt = "25. THE CAT IS JUDGING YOU.";
  if (deaths == 50) taunt = "50! STILL HERE? RESPECT.";
  if (deaths == 100) taunt = "100. PLEASE GO OUTSIDE.";
  leds::flash(255, 0, 0);
  beep(140, 400);
}

void startStage(int n) {
  stage = n;
  backDoor = false;
  cpX = cpY = -1;
  loadLevel();
  state = PLAY; stateT = 0;
  leds::tint(stage);
}

void event(Event e) {
  switch (e) {
    case DIED: die(); break;
    case WIN:
      state = CLEAR; stateT = 0;
      if (stage + 1 > cleared) cleared = stage + 1;
      saveProgress();
      leds::flash(255, 220, 0);
      beep(1320, 300);
      if (!noSave) profileXP(8 + stage * 3 + (stage + 1 == N_TROLL ? 30 : 0));
      break;
    case FAKE_WIN: state = FAKEWIN; stateT = 0; beep(1320, 500); leds::flash(255, 220, 0); break;
    case FAKE_CRASH: state = CRASH; stateT = 0; beep(90, 900); break;
    default: break;
  }
}

#ifdef ARCADE_DEBUG
// Test hook: "g3 RRr.." plays that tape on stage 3 at once ("g3k ..." from its checkpoint) and
// says how it ended. One letter is 12 steps: . nothing, L, R, J jump, l left + jump, r right + jump.
// "g3" alone just goes to stage 3. Nothing is saved after that.
void dbgGo(const char* s) {
  int n = constrain(atoi(s), 1, N_TROLL) - 1;
  while (*s >= '0' && *s <= '9') s++;
  noSave = true;
  startStage(n);
  if (*s == 'k') {
    s++;
    for (int ty = 0; ty < ROWS; ty++)
      for (int tx = 0; tx < mapW; tx++)
        if (grid[ty][tx] == 'K') { cpX = tx; cpY = ty; }
    loadLevel();
  }
  while (*s == ' ') s++;
  quiet = true;
  int t = 0;
  Event e = NONE;
  for (; *s && e != DIED && e != WIN; s++) {
    bool L = *s == 'L' || *s == 'l', R = *s == 'R' || *s == 'r', J = *s == 'J' || *s == 'l' || *s == 'r';
    for (int k = 0; k < 12 && e != DIED && e != WIN; k++, t++) e = tick(L, R, J);
  }
  quiet = false;
  Serial.printf("TROLL %s stage=%d x=%.1f y=%.1f t=%d why=%d\n", e == WIN ? "WIN" : e == DIED ? "DEAD" : "END",
                n + 1, px, py, t, why);
  if (e == DIED || e == WIN) event(e);
}
#endif

// ---------- drawing ----------
const uint16_t C_BRICK = rgb(176, 100, 50), C_BRICK_HI = rgb(230, 150, 90), C_BRICK_LO = rgb(100, 50, 24);

void drawBrick(int x, int y, char kind) {
  cv.fillRect(x, y, T, T, C_BRICK);
  cv.drawFastHLine(x, y, T, C_BRICK_HI);
  cv.drawFastVLine(x, y, T, C_BRICK_HI);
  cv.drawFastHLine(x, y + T - 1, T, C_BRICK_LO);
  cv.drawFastVLine(x + T - 1, y, T, C_BRICK_LO);
  cv.drawFastHLine(x + 1, y + 8, T - 2, C_BRICK_LO);
  cv.drawFastVLine(x + 5, y + 1, 7, C_BRICK_LO);
  cv.drawFastVLine(x + 11, y + 9, 6, C_BRICK_LO);
  // each kind of cheat has one tiny tell, for players with very good eyes
  if (kind == '=') cv.drawPixel(x, y, C_BRICK);
  if (kind == 'T') cv.drawPixel(x + 8, y + 4, C_BRICK_LO);
  if (kind == 'U') cv.drawPixel(x + 8, y + 12, C_BRICK_LO);
  if (kind == 'c' || kind == 'C') { cv.drawPixel(x + 8, y + 1, C_BRICK_LO); cv.drawPixel(x + 9, y + 2, C_BRICK_LO); }
}

void drawFish(int x, int y, bool bad) {
  y += (int)(2 * sinf(frameNo * 0.15f + x));
  cv.fillEllipse(x + 6, y + 8, 6, 4, C_CYAN);
  cv.fillTriangle(x + 11, y + 8, x + 15, y + 4, x + 15, y + 12, C_CYAN);
  cv.drawPixel(x + 3, y + 7, bad ? C_RED : C_BLACK);
}

void drawFlag(int x, int y, bool up) {
  cv.drawFastVLine(x + 4, y - 8, 24, C_WHITE);
  int fy = up ? y - 8 : y + 4;
  cv.fillTriangle(x + 5, fy, x + 5, fy + 8, x + 14, fy + 4, up ? C_GREEN : C_GREY);
}

void drawDoor(int x, int y) {
  cv.fillRoundRect(x + 1, y - 8, 14, 24, 4, rgb(120, 70, 30));
  cv.drawRoundRect(x + 1, y - 8, 14, 24, 4, C_YELLOW);
  cv.fillCircle(x + 11, y + 5, 1, C_YELLOW);
}

void drawSlime(int x, int y, bool leaper, bool air) {
  int squash = air ? 0 : (int)(1.5f + 1.5f * sinf(frameNo * 0.2f + x));
  cv.fillRoundRect(x, y + squash, 12, 10 - squash, 4, C_GREEN);
  cv.fillRect(x + 3, y + 3 + squash, 2, 2, C_BLACK);
  cv.fillRect(x + 7, y + 3 + squash, 2, 2, C_BLACK);
  if (leaper) cv.drawFastHLine(x + 3, y + 2 + squash, 6, rgb(0, 100, 30));  // the tell: a frown
}

void drawCat(int x, int y, bool left, bool air, bool deadCat) {
  const uint16_t fur = C_ORANGE, dark = rgb(200, 90, 10);
  int d = left ? -1 : 1, mx = x + 5;
  cv.fillRoundRect(x - 1, y + 6, 12, 6, 2, fur);
  cv.drawLine(mx - d * 6, y + 8, mx - d * 9, y + 3 + (int)(2 * sinf(frameNo * 0.3f)), dark);
  int step = air ? 2 : fabsf(vx) > 10 ? (int)(2 * sinf(frameNo * 0.6f)) : 0;
  cv.drawFastVLine(x + 1 + step, y + 11, 3, dark);
  cv.drawFastVLine(x + 8 - step, y + 11, 3, dark);
  int hx = mx + d * 3;
  cv.fillCircle(hx, y + 4, 4, fur);
  cv.fillTriangle(hx - 4, y + 2, hx - 3, y - 3, hx, y + 1, fur);
  cv.fillTriangle(hx + 4, y + 2, hx + 3, y - 3, hx, y + 1, fur);
  if (deadCat) {
    cv.drawLine(hx - 2, y + 2, hx, y + 4, C_BLACK);
    cv.drawLine(hx, y + 2, hx - 2, y + 4, C_BLACK);
    cv.drawLine(hx + 1, y + 2, hx + 3, y + 4, C_BLACK);
    cv.drawLine(hx + 3, y + 2, hx + 1, y + 4, C_BLACK);
  } else {
    cv.drawPixel(hx + d * 2, y + 3, C_BLACK);
    cv.drawPixel(hx - d, y + 3, C_BLACK);
  }
}

void panel(int y, int h, uint16_t c) {
  cv.fillRoundRect(28, y, 264, h, 10, C_BLACK);
  cv.drawRoundRect(28, y, 264, h, 10, c);
  cv.drawRoundRect(29, y + 1, 262, h - 2, 9, c);
}

void drawWorld() {
  const TrollLevel& lv = TROLL_LEVELS[stage];
  uint16_t sky = rgb(lv.sky[0], lv.sky[1], lv.sky[2]);
  cv.fillRect(0, 0, W, VIEW_H, sky);
  float want = constrain(px + PW / 2 - 140, 0.0f, (float)(mapW * T - W));
  camX = want;
  int cam = (int)camX;
  if (!lv.dark)
    for (int k = 0; k < 5; k++) {  // a few clouds, drifting more slowly than the ground
      int x = (k * 150 + 40 - cam / 3) % 700;
      if (x < 0) x += 700;
      x -= 60;
      cv.fillRoundRect(x, 20 + (k * 37) % 60, 44, 12, 6, C_WHITE);
      cv.fillRoundRect(x + 10, 13 + (k * 37) % 60, 22, 12, 6, C_WHITE);
    }
  const char* sign = nullptr;
  for (int ty = 0; ty < ROWS; ty++)
    for (int tx = cam / T; tx <= cam / T + W / T && tx < mapW; tx++) {
      char c = grid[ty][tx];
      if (c == ' ' || c == 'h' || c == 's' || c == 'Z') continue;
      int x = tx * T - cam, y = ty * T;
      switch (c) {
        case '#': case '=': case 'c': case 'T': case 'U': drawBrick(x, y, c); break;
        case 'C': drawBrick(x + ((frameNo & 1) ? 1 : -1), y, c); break;
        case 'i':
          cv.fillRect(x, y, T, T, rgb(150, 210, 255));
          cv.drawFastHLine(x, y, T, C_WHITE);
          cv.drawLine(x + 3, y + 9, x + 8, y + 4, C_WHITE);
          break;
        case 'J':
          drawBrick(x, y, '#');
          cv.fillRect(x + 2, y, 12, 3, C_RED);
          break;
        case '^': case 'f':  // f is only painted on. Looks just the same.
          cv.fillTriangle(x, y + 15, x + 4, y + 5, x + 7, y + 15, C_WHITE);
          cv.fillTriangle(x + 8, y + 15, x + 12, y + 5, x + 15, y + 15, C_WHITE);
          cv.drawLine(x + 4, y + 5, x + 7, y + 15, C_GREY);
          cv.drawLine(x + 12, y + 5, x + 15, y + 15, C_GREY);
          break;
        case 'v':
          cv.fillTriangle(x, y, x + 4, y + 10, x + 7, y, C_WHITE);
          cv.fillTriangle(x + 8, y, x + 12, y + 10, x + 15, y, C_WHITE);
          cv.drawLine(x + 4, y + 10, x + 7, y, C_GREY);
          cv.drawLine(x + 12, y + 10, x + 15, y, C_GREY);
          break;
        case 'o': drawFish(x, y, false); break;
        case 'x': drawFish(x, y, true); break;
        case 'K': case 'k': drawFlag(x, y, false); break;
        case 'Q': drawFlag(x, y, true); break;
        case 'G': case 'g': case 'w': case 'b': case 'd': drawDoor(x, y); break;
        case 'B': case 'M':  // a big red button
          cv.fillRect(x + 1, y + 13, 14, 3, C_GREY);
          cv.fillRoundRect(x + 3, y + 8, 10, 6, 2, C_RED);
          cv.drawFastHLine(x + 5, y + 9, 5, C_PINK);
          break;
        case '~':
          cv.drawPixel(x + (frameNo / 2 + tx * 7 + ty * 3) % T, y + (tx * 5 + ty * 11) % T, rgb(220, 90, 255));
          cv.drawPixel(x + (tx * 3 + ty * 7) % T, y + (frameNo / 3 + tx * 9) % T, rgb(160, 60, 220));
          break;
        default:
          if (c >= '1' && c <= '4') {  // a sign; it speaks when the cat stands next to it
            cv.drawFastVLine(x + 7, y + 8, 8, C_BROWN);
            cv.drawFastVLine(x + 8, y + 8, 8, C_BROWN);
            cv.fillRect(x + 1, y + 1, 14, 9, rgb(230, 200, 140));
            cv.drawRect(x + 1, y + 1, 14, 9, C_BROWN);
            cv.drawFastHLine(x + 4, y + 4, 8, C_BROWN);
            cv.drawFastHLine(x + 4, y + 6, 6, C_BROWN);
            if (fabsf(px + PW / 2 - (tx * T + 8)) < 30 && fabsf(py - y) < 40) sign = lv.signs[c - '1'];
          }
      }
    }
  for (auto& b : blocks)
    if (b.live) {
      int x = b.tx * T - cam;
      drawBrick(x, (int)b.y, '#');
      cv.fillRect(x + 3, (int)b.y + 5, 3, 3, C_RED);  // now it shows its face
      cv.fillRect(x + 10, (int)b.y + 5, 3, 3, C_RED);
      cv.drawFastHLine(x + 4, (int)b.y + 11, 8, C_BLACK);
    }
  for (auto& f : foes)
    if (f.kind) drawSlime((int)f.x - cam, (int)f.y, f.kind == 'E', f.air);
  if (chasing) {  // the spike wall, and nothing but red behind it
    int wx = (int)chase - cam;
    if (wx > 0) cv.fillRect(0, 0, min(wx, W), VIEW_H, rgb(120, 0, 0));
    for (int y = -(int)(frameNo % 16); y < VIEW_H; y += 16) {
      cv.fillTriangle(wx, y, wx, y + 15, wx + 8, y + 8, C_WHITE);
      cv.drawLine(wx, y + 15, wx + 8, y + 8, C_GREY);
    }
  }
  // fog (a ? in the top row of the stage): wisps drift by, and the cat cannot be seen in it
  for (int tx = cam / T; tx <= cam / T + W / T && tx < mapW; tx++)
    if (grid[0][tx] == '?')
      for (int k = 0; k < 5; k++) {
        int fx = tx * T - cam + (int)((frameNo / 2 + k * 5 + tx * 3) % T);
        cv.drawFastHLine(fx, 60 + (k * 31 + tx * 17) % 150, 7, C_WHITE);
      }
  bool hidden = tile(fl(px + PW / 2), 0) == '?';

  int sx = (int)px - cam, sy = (int)py;
  if (state == DEAD) {  // the cat hops up and drops off the screen
    sy += (int)(-170 * stateT + 420 * stateT * stateT);
    drawCat(sx, sy, faceLeft, true, true);
  } else if (!hidden) {
    drawCat(sx, sy, faceLeft, !grounded, false);
    if (dizzy)
      for (int k = 0; k < 3; k++) {
        float a = frameNo * 0.25f + k * 2.1f;
        cv.fillCircle(sx + 5 + (int)(9 * cosf(a)), sy - 6 + (int)(3 * sinf(a)), 1, C_YELLOW);
      }
  }

  if (lv.dark && state != DEAD) {  // only a little light round the cat
    const int R = 46;
    int cx = sx + 5, cy = sy + 7;
    for (int y = 0; y < VIEW_H; y++) {
      int dy = y - cy;
      if (dy <= -R || dy >= R) { cv.drawFastHLine(0, y, W, C_BLACK); continue; }
      int hw = (int)sqrtf((float)(R * R - dy * dy));
      if (cx - hw > 0) cv.drawFastHLine(0, y, cx - hw, C_BLACK);
      if (cx + hw < W) cv.drawFastHLine(cx + hw, y, W - cx - hw, C_BLACK);
    }
  }
  if (bannerT > 0 && state != TITLE) {
    cv.fillRoundRect(16, 4, 288, 22, 6, C_BLACK);
    cv.drawRoundRect(16, 4, 288, 22, 6, C_RED);
    text(banner, 160, 7, &fonts::Font2, C_RED);
  } else if (sign && state == PLAY) {
    cv.fillRoundRect(16, 4, 288, 22, 6, C_BLACK);
    cv.drawRoundRect(16, 4, 288, 22, 6, rgb(230, 200, 140));
    text(sign, 160, 7, &fonts::Font2, C_WHITE);
  }

  // the status line. The lives start at 3 like in a fair game; they just do not stop at 0.
  cv.fillRect(0, VIEW_H, W, H - VIEW_H, C_BLACK);
  char s[40];
  snprintf(s, sizeof(s), "STAGE %d/%d", stage + 1, N_TROLL);
  text(s, 4, VIEW_H + 5, &fonts::Font0, C_YELLOW, textdatum_t::top_left);
  text(lv.name, 160, VIEW_H + 5, &fonts::Font0, C_GREY);
  snprintf(s, sizeof(s), "LIVES %d", 3 - deaths);
  text(s, W - 4, VIEW_H + 5, &fonts::Font0, deaths > 3 ? C_RED : C_WHITE, textdatum_t::top_right);
}

void draw() {
  drawWorld();
  char s[48];
  switch (state) {
    case TITLE:
      title("TROLL TOWN", C_RED, pad::present ? "LEFT / RIGHT: walk    A: jump" : "A / C: walk    B: jump",
            "Trust nothing. Good luck :)", 0);
      snprintf(s, sizeof(s), "beaten %d/%d   tricked %d times", cleared, N_TROLL, deathsEver);
      text(s, 160, 130, &fonts::Font0, C_YELLOW);
      snprintf(s, sizeof(s), cleared > 0 ? "<  START AT STAGE %d  >" : "START AT STAGE %d", startAt + 1);
      text(s, 160, 148, &fonts::Font2, C_WHITE);
      break;
    case DEAD:
      if (stateT > 0.25f) {
        cv.fillRect(0, 96, W, 30, C_BLACK);
        text(taunt, 160, 103, &fonts::Font2, C_RED);
      }
      break;
    case FAKEWIN:
      panel(52, 120, arcadeHue(frameNo * 2000));
      if (stateT < 2.3f) {
        text("YOU WIN!", 160, 66, &fonts::Font4, C_YELLOW);
        text("That was the whole game.", 160, 104, &fonts::Font2, C_WHITE);
        text("Thank you for playing!", 160, 124, &fonts::Font2, C_WHITE);
      } else {
        text("...NOPE.", 160, 84, &fonts::Font4, C_RED);
        text("The door has moved. Keep going.", 160, 124, &fonts::Font2, C_WHITE);
      }
      break;
    case CRASH:
      if (stateT < 1.9f) {  // looks like the M5 has broken. It has not.
        for (int k = 0; k < 14; k++)
          cv.fillRect(0, random(H), W, 2 + random(5), arcadeHue(random(65536)));
        cv.fillRect(20, 70, 280, 80, C_BLACK);
        cv.drawRect(20, 70, 280, 80, C_RED);
        text("Guru Meditation Error", 160, 80, &fonts::Font2, C_RED);
        text("cat.exe has stopped working", 160, 102, &fonts::Font2, C_WHITE);
        text("Rebooting...", 160, 124, &fonts::Font2, C_GREY);
      } else {
        panel(84, 56, C_GREEN);
        text("JUST KIDDING :)", 160, 100, &fonts::Font4, C_GREEN);
      }
      break;
    case CLEAR:
      panel(52, 120, arcadeHue(frameNo * 400));
      text("STAGE CLEAR", 160, 64, &fonts::Font4, C_GREEN);
      text(backDoor ? "It was behind you all along." : stage == 0 ? "That was the easy one." : stage + 1 == N_TROLL ? "No, really. This time it is true."
                                                                        : "It gets worse.", 160, 100, &fonts::Font2, C_WHITE);
      snprintf(s, sizeof(s), "tricked %d times so far", deaths);
      text(s, 160, 122, &fonts::Font2, C_YELLOW);
      if ((frameNo / 12) % 2) text(pad::present ? "press A or START" : "press B", 160, 152, &fonts::Font0, C_GREY);
      break;
    case WON:
      panel(36, 156, arcadeHue(frameNo * 1500));
      text("YOU BEAT", 160, 46, &fonts::Font4, C_YELLOW);
      text("TROLL TOWN", 160, 74, &fonts::Font4, C_RED);
      snprintf(s, sizeof(s), "tricked %d times    fish %d", deaths, fish);
      text(s, 160, 108, &fonts::Font2, C_WHITE);
      text(deaths == 0 ? "Zero?! Are you the troll?" : deaths < 30 ? "That is very, very good."
                       : deaths < 100 ? "Most people give up. You did not." : "Stubborn. I like that.",
           160, 130, &fonts::Font2, C_GREEN);
      text("The fish were worth nothing, by the way.", 160, 156, &fonts::Font0, C_GREY);
      if ((frameNo / 12) % 2) text(pad::present ? "press A or START" : "press B", 160, 174, &fonts::Font0, C_GREY);
      break;
    default: break;
  }
}

void setup() {
  begin();
  cleared = constrain(best("troll"), 0, N_TROLL);
  deathsEver = best("trolld");
  startAt = min(cleared, N_TROLL - 1);
  stage = startAt;
  deaths = fish = 0;
  cpX = cpY = -1;
  loadLevel();
  state = TITLE; stateT = 0;
}

void loop() {
  float dt = frame();
  stateT += dt;
  if (bannerT > 0) bannerT -= dt;
  leds::level(min(deaths / 30.0f, 1.0f));  // the lights get wilder the more often it got you
#ifdef ARCADE_DEBUG
  if (dbgLineReady) { dbgLineReady = false; dbgGo(dbgLine); }
#endif
  switch (state) {
    case TITLE:
      if (cleared > 0 && leftHit()) { startAt = (startAt + N_TROLL - 1) % N_TROLL; if (startAt > cleared) startAt = min(cleared, N_TROLL - 1); }
      if (cleared > 0 && rightHit()) { startAt++; if (startAt > min(cleared, N_TROLL - 1)) startAt = 0; }
      if (stage != startAt) { stage = startAt; loadLevel(); }
      if (stateT > 0.3f && okPressed()) {
        deaths = fish = 0;
        startStage(startAt);
        beep(880, 60);
      }
      break;
    case PLAY: {
      bool L = leftHeld(), R = rightHeld();
      bool J = M5.BtnB.isPressed() || pad::A.isPressed() || pad::B.isPressed() || pad::Up.isPressed();
      acc += dt;
      while (acc >= DT && state == PLAY) {
        acc -= DT;
        Event e = tick(L, R, J);
        if (e != NONE) event(e);
      }
      break;
    }
    case DEAD:
      if (stateT > 1.2f) { loadLevel(); state = PLAY; stateT = 0; }
      break;
    case FAKEWIN:
      if (stateT > 2.3f && stateT - dt <= 2.3f) { beep(110, 700); leds::flash(255, 0, 0); }
      if (stateT > 4.0f) { state = PLAY; stateT = 0; acc = 0; }
      break;
    case CRASH:
      if (stateT > 1.9f && stateT - dt <= 1.9f) beep(880, 150);
      if (stateT > 3.0f) { state = PLAY; stateT = 0; acc = 0; }
      break;
    case CLEAR:
      if (stateT > 0.8f && okPressed()) {
        if (stage + 1 < N_TROLL) startStage(stage + 1);
        else { state = WON; stateT = 0; beep(1568, 600); }
      }
      break;
    case WON:
      if (stateT > 1.5f && okPressed()) { startAt = 0; stage = 0; cpX = cpY = -1; loadLevel(); state = TITLE; stateT = 0; }
      break;
  }
  draw();
  // a % in the top row of the stage: the whole screen is upside down while the cat is below it
  if (state == PLAY && tile(fl(px + PW / 2), 0) == '%') cv.pushRotateZoom(&M5.Display, W / 2, H / 2, 180, 1, 1);
  else cv.pushSprite(0, 0);
}

void save() { saveProgress(); }

}  // namespace troll

const Game GAME_TROLL = {troll::setup, troll::loop, troll::save};
