// SNEAKY PAWS - Arkanoid for two cats. One player sits on the left of the M5, one on the right.
// Your paw is the bat, and it is NOT on the screen: only the five lights on your side of the base show
// where it is. So you know where your paw is, and the other player does not.
//
// Gamepad: the left cat has UP / DOWN, the right cat has A (up) / B (down). START = pause.
// Without it: hold A (left cat) or C (right cat) and the paw goes up, let go and it comes down. B = pause.
//
// A paw has nine places: on a light (one light is on), or between two (both are on).
// Every cat has nine lives. A ball of yarn that gets past your paw costs one. Ten fish are one life back.
// Some bricks throw a gift to the cat that broke them: catch it with your paw.

#include "mini.h"

#ifdef ARCADE_DEBUG
extern char dbgLine[700];  // the test hook in faces.cpp
extern bool dbgLineReady;
#endif

namespace paws {
using namespace mini;

enum State { TITLE, PLAY, PAUSE, OVER };
State state = TITLE;
float stateT = 0;

const int TOP = 28, BOT = 218;                       // the field
const int COLS = 7, ROWS = 11, BW = 14, BH = 16;     // the wall of bricks in the middle
const int WX = (W - COLS * BW) / 2, WY = TOP + (BOT - TOP - ROWS * BH) / 2;
const int STOPS = 9;                                 // the places of a paw
const float STEP = (BOT - TOP) / 10.0f;              // from one place to the next: half a light
const float R = 5, PAW_X = 16;                       // the ball's radius; how far from the edge the paws are
const float PAW = 25, BIG_PAW = 42;                  // half as high as a paw
const int LIVES = 9, N_BALLS = 4, N_GIFTS = 4;
const float MOVE_S = 0.075f;                         // a held key moves the paw one place in this time

const uint16_t CAT_COL[2] = {rgb(255, 150, 40), rgb(90, 160, 255)}, CAT_DARK[2] = {rgb(180, 80, 0), rgb(30, 70, 180)};
const uint8_t CAT_RGB[2][3] = {{255, 90, 0}, {0, 90, 255}};
const char* const CAT_NAME[2] = {"ORANGE CAT", "BLUE CAT"};

enum { FISH = 1, TIN, OPEN_TIN, MILK };  // what a brick is: a tin needs two hits, milk has a gift in it
uint8_t grid[ROWS][COLS];
// the walls, the same on both sides so that it is fair: x fish, T tin, M milk
const char* const WALLS[][ROWS] = {
  {"x.....x", "xx...xx", "xxxxxxx", "xxxxxxx", "xTxxxTx", "xxxxxxx", "xxxMxxx", "xTxxxTx", "xxTTTxx", ".xxxxx.", "..xxx.."},  // a cat
  {"..x.x..", ".xx.xx.", "xxx.xxx", "xx...xx", "x.xxx.x", ".xxMxx.", "xxxxxxx", "xxTxTxx", "xxxxxxx", ".xxxxx.", "..x.x.."},  // a paw
  {"x.xMx.x", ".x.x.x.", "x.T.T.x", ".x.x.x.", "x.x.x.x", ".T.M.T.", "x.x.x.x", ".x.x.x.", "x.T.T.x", ".x.x.x.", "x.xMx.x"},  // a chess board
  {"...x...", "..xxx..", ".xxxxx.", "xxTMTxx", "xxxxxxx", "xTxxxTx", "xxxxxxx", "xxTMTxx", ".xxxxx.", "..xxx..", "...x..."},  // a diamond
  {"x.TxT.x", "x.xxx.x", "x.xMx.x", "x.xxx.x", "x.TxT.x", "x.xxx.x", "x.TxT.x", "x.xxx.x", "x.xMx.x", "x.xxx.x", "x.TxT.x"},  // scratching posts
};
const int N_WALLS = sizeof(WALLS) / sizeof(WALLS[0]);

struct Cat {
  int lives, fish;  // fish: 0..9, ten are a life
  int stop;         // where the paw is: 0 = top .. 8 = bottom
  float moveT;      // when a held key moves it on
  float bigT, darkT;  // gifts: a big paw; a nap (your lights are out)
  float showT, showY; // the paw can be seen for a moment where it hit something
  float sadT;
};
Cat cat[2];  // 0 = left, 1 = right
struct Ball { float x, y, vx, vy, waitT; int8_t by; bool live; float tx[8], ty[8]; };
Ball balls[N_BALLS];
enum { G_BIG, G_NAP, G_YARN, G_LIFE };
struct Gift { float x, y; int8_t to; uint8_t kind; bool live; };
Gift gifts[N_GIFTS];
int wall = 0, left = 0, winner = 0, wins[2] = {0, 0};
float speed = 110, trailT = 0, sayT = 0;
const char* sayS = "";
int sayCat = 0;
int wiring = 0;      // how the ten lights are wired: the title screen can turn them round
bool autoPlay = false, noSave = false;  // only for tests
float frameS = 0.03f;  // how long a frame takes

uint8_t u8(float v) { return (uint8_t)constrain((int)v, 0, 255); }
float pawY(const Cat& c) { return TOP + STEP * (c.stop + 1); }
float pawH(const Cat& c) { return c.bigT > 0 ? BIG_PAW : PAW; }

void tell(int who, const char* s) { sayCat = who; sayS = s; sayT = 1.6f; }

// ---------- the lights: the secret ----------
void showPaws() {
  for (int s = 0; s < 2; s++) {
    const Cat& c = cat[s];
    for (int k = 0; k < 5; k++) {  // light k is as high as place 2 * k
      int d = abs(c.stop - 2 * k);
      float v = d <= 1 ? 1.0f : c.bigT > 0 && d <= 3 ? 0.3f : 0.0f;
      if (c.darkT > 0) v = 0;
      leds::paint(s, k, u8(CAT_RGB[s][0] * v), u8(CAT_RGB[s][1] * v), u8(CAT_RGB[s][2] * v));
    }
  }
}

// title: only the top light on the left and the bottom light on the right are on, to check the wiring
void showTest() {
  for (int s = 0; s < 2; s++)
    for (int k = 0; k < 5; k++) {
      bool on = k == (s ? 4 : 0);
      leds::paint(s, k, on ? CAT_RGB[s][0] : 0, on ? CAT_RGB[s][1] : 0, on ? CAT_RGB[s][2] : 0);
    }
}

// ---------- playing ----------
void buildWall() {
  left = 0;
  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < COLS; c++) {
      char ch = WALLS[wall % N_WALLS][r][c];
      grid[r][c] = ch == 'x' ? FISH : ch == 'T' ? TIN : ch == 'M' ? MILK : 0;
      if (grid[r][c]) left++;
    }
  speed = min(105 + wall * 10, 160);
}

// a new ball for this cat: it waits a moment in front of the wall, then flies off towards the bricks
void serve(Ball& b, int who, float wait) {
  b.live = true;
  b.by = who;
  b.waitT = wait;
  b.x = who ? W - 62 : 62;
  b.y = (TOP + BOT) / 2 + random(-50, 51);
  float a = random(-35, 36) * 0.01745f;
  b.vx = cosf(a) * speed * (who ? -1 : 1);
  b.vy = sinf(a) * speed;
  for (int i = 0; i < 8; i++) { b.tx[i] = b.x; b.ty[i] = b.y; }
}

void newGame() {
  for (auto& c : cat) c = Cat{LIVES, 0, 4, 0, 0, 0, 0, 0, 0};
  for (auto& b : balls) b.live = false;
  for (auto& g : gifts) g.live = false;
  wall = 0;
  buildWall();
  serve(balls[0], 0, 2.5f);  // one ball for each cat, so nobody has to wait
  serve(balls[1], 1, 2.5f);
  state = PLAY; stateT = 0; sayT = 0;
  M5.Speaker.tone(880, 60);
  lg::add("paws start");
}

void gameOver(int win) {
  winner = win;
  state = OVER; stateT = 0;
  M5.Speaker.tone(1320, 300);
  lg::add("paws over winner=%d lives=%d wall=%d", win, cat[win].lives, wall + 1);
  if (noSave) return;
  wins[win]++;
  keep(win ? "pawR" : "pawL", wins[win]);
  char line[80];  // for Cat AI
  snprintf(line, sizeof(line), "two players: the orange cat won %d times, the blue cat %d times", wins[0], wins[1]);
  profileStatus(14, line);
  profileXP(10);
}

void loseLife(int who) {
  Cat& c = cat[who];
  c.lives--;
  c.sadT = 1.0f;
  M5.Speaker.tone(180, 90);
  lg::add("paws miss cat=%d lives=%d stop=%d", who, c.lives, c.stop);
  if (c.lives <= 0) gameOver(1 - who);
}

void addFish(int who) {
  Cat& c = cat[who];
  if (++c.fish < 10) return;
  c.fish = 0;
  if (c.lives < LIVES) { c.lives++; tell(who, "10 fish = 1 life!"); }
}

// is there a brick at this spot? If so it takes a hit from that cat.
bool hitBrick(float x, float y, int who) {
  if (x < WX || y < WY) return false;
  int r = ((int)y - WY) / BH, c = ((int)x - WX) / BW;
  if (r >= ROWS || c >= COLS || !grid[r][c]) return false;
  uint8_t was = grid[r][c];
  if (was == TIN) { grid[r][c] = OPEN_TIN; M5.Speaker.tone(320, 15); return true; }
  grid[r][c] = 0;
  left--;
  M5.Speaker.tone(700 + r * 40, 15);
  addFish(who);
  if (was == MILK)
    for (auto& g : gifts)
      if (!g.live) {
        int k = random(100);
        g = Gift{WX + c * BW + BW / 2.0f, WY + r * BH + BH / 2.0f, (int8_t)who, (uint8_t)(k < 35 ? G_BIG : k < 65 ? G_NAP : k < 85 ? G_YARN : G_LIFE), true};
        break;
      }
  return true;
}

void takeGift(int who, uint8_t kind) {
  lg::add("paws gift cat=%d kind=%d", who, kind);
  M5.Speaker.tone(1320, 25);
  switch (kind) {
    case G_BIG: cat[who].bigT = 10; tell(who, "BIG PAW!"); break;
    case G_NAP: cat[1 - who].darkT = 3.5f; tell(1 - who, "Lights out! Zzz..."); break;
    case G_LIFE: if (cat[who].lives < LIVES) cat[who].lives++; tell(who, "One more life!"); break;
    case G_YARN:
      for (auto& b : balls)
        if (!b.live) { serve(b, who, 0.8f); break; }
      tell(who, "More yarn!");
      break;
  }
}

// the ball reached a cat's side: is the paw there?
bool pawHit(Ball& b, int who) {
  Cat& c = cat[who];
  float d = b.y - pawY(c), h = pawH(c);
  if (fabsf(d) > h + R) return false;
  // where it lands on the paw decides which way it flies off
  float v = min(sqrtf(b.vx * b.vx + b.vy * b.vy) * 1.03f, 215.0f), a = constrain(d / h, -1.0f, 1.0f) * 0.9f;
  b.vx = cosf(a) * v * (who ? -1 : 1);
  b.vy = sinf(a) * v;
  b.by = who;
  c.showT = 0.25f; c.showY = pawY(c);
  M5.Speaker.tone(who ? 520 : 440, 15);
  return true;
}

void moveBall(Ball& b, float h) {
  b.x += b.vx * h;
  if (hitBrick(b.x + (b.vx > 0 ? R : -R), b.y, b.by)) { b.x -= b.vx * h; b.vx = -b.vx; }
  b.y += b.vy * h;
  if (b.y < TOP + R) { b.y = TOP + R; b.vy = fabsf(b.vy); }
  else if (b.y > BOT - R) { b.y = BOT - R; b.vy = -fabsf(b.vy); }
  else if (hitBrick(b.x, b.y + (b.vy > 0 ? R : -R), b.by)) { b.y -= b.vy * h; b.vy = -b.vy; }
  int who = b.vx < 0 ? 0 : 1;
  float edge = who ? W - b.x : b.x;  // how far it is from that cat's side
  if (edge < PAW_X + R && edge > PAW_X - 6 && pawHit(b, who)) return;
  if (edge < -R - 4) {
    b.live = false;
    loseLife(who);
    if (state != PLAY) return;
    int more = 0;
    for (auto& o : balls) if (o.live) more++;
    if (more < 2) serve(b, who, 1.2f);  // two balls are always in play
  }
}

void movePaw(int who, bool up, bool down, float dt) {
  Cat& c = cat[who];
  if (up == down) { c.moveT = 0; return; }
  c.moveT -= dt;
  if (c.moveT > 0) return;
  c.moveT = MOVE_S;
  c.stop = constrain(c.stop + (down ? 1 : -1), 0, STOPS - 1);
}

// tests: a paw that follows the ball that comes next
void autoPaw(int who, float dt) {
  float best = 1e9f, want = pawY(cat[who]);
  for (auto& b : balls) {
    if (!b.live || b.waitT > 0 || (b.vx < 0) != (who == 0)) continue;
    float edge = who ? W - b.x : b.x;
    if (edge < best) { best = edge; want = b.y; }
  }
  float d = want - pawY(cat[who]);
  movePaw(who, d < -STEP * 0.7f, d > STEP * 0.7f, dt);
}

void play(float dt) {
  arcadeAwake();
  if (autoPlay) {
    autoPaw(0, dt); autoPaw(1, dt);
  } else if (pad::present) {
    movePaw(0, pad::Up.isPressed(), pad::Down.isPressed(), dt);
    movePaw(1, pad::A.isPressed(), pad::B.isPressed(), dt);
  } else {
    movePaw(0, M5.BtnA.isPressed(), !M5.BtnA.isPressed(), dt);
    movePaw(1, M5.BtnC.isPressed(), !M5.BtnC.isPressed(), dt);
  }
  for (auto& c : cat)
    for (float* t : {&c.bigT, &c.darkT, &c.showT, &c.sadT}) *t = max(0.0f, *t - dt);

  trailT += dt;
  bool trail = trailT > 0.03f;
  if (trail) trailT = 0;
  for (auto& b : balls) {
    if (!b.live) continue;
    if (b.waitT > 0) { b.waitT -= dt; continue; }
    if (trail) {
      for (int i = 7; i > 0; i--) { b.tx[i] = b.tx[i - 1]; b.ty[i] = b.ty[i - 1]; }
      b.tx[0] = b.x; b.ty[0] = b.y;
    }
    int n = (int)(215 * dt / 3) + 1;  // small steps, so the ball never jumps through a brick
    for (int i = 0; i < n && b.live && b.waitT <= 0; i++) moveBall(b, dt / n);
    if (state != PLAY) return;
  }
  for (auto& g : gifts) {
    if (!g.live) continue;
    g.x += (g.to ? 70 : -70) * dt;
    float edge = g.to ? W - g.x : g.x;
    Cat& c = cat[g.to];
    if (edge < PAW_X + 6 && fabsf(g.y - pawY(c)) < pawH(c) + 7) {
      g.live = false;
      c.showT = 0.25f; c.showY = pawY(c);
      takeGift(g.to, g.kind);
    } else if (edge < -10) g.live = false;
  }
  if (left <= 0) {  // a new wall, a little faster. A ball that is in the middle starts again from its cat.
    wall++;
    buildWall();
    for (auto& b : balls)
      if (b.live && b.x > WX - 12 && b.x < WX + COLS * BW + 12) serve(b, b.by, 1.0f);
    M5.Speaker.tone(1320, 60);
    lg::add("paws wall=%d", wall + 1);
  }
}

// ---------- the picture ----------
void catHead(int x, int y, int r, int who, bool sad, float lookX, float lookY) {
  uint16_t c = CAT_COL[who], d = CAT_DARK[who];
  cv.fillTriangle(x - r, y - r / 4, x - r * 4 / 5, y - r * 3 / 2, x - r / 6, y - r * 3 / 4, c);
  cv.fillTriangle(x + r, y - r / 4, x + r * 4 / 5, y - r * 3 / 2, x + r / 6, y - r * 3 / 4, c);
  cv.fillCircle(x, y, r, c);
  for (int k = -1; k <= 1; k++) cv.drawFastVLine(x + k * r / 4, y - r + 1, r / 3, d);  // stripes
  int ex = r * 2 / 5, er = max(1, r / 4);
  for (int k = -1; k <= 1; k += 2) {
    int px = x + k * ex, py = y - r / 8;
    if (sad) {
      cv.drawLine(px - er, py - er, px + er, py + er, C_BLACK);
      cv.drawLine(px + er, py - er, px - er, py + er, C_BLACK);
    } else {
      cv.fillCircle(px, py, er, C_WHITE);
      cv.fillCircle(px + (int)lroundf(lookX * er * 0.5f), py + (int)lroundf(lookY * er * 0.5f), max(1, er / 2), C_BLACK);
    }
  }
  cv.fillTriangle(x - r / 6 - 1, y + r / 4, x + r / 6 + 1, y + r / 4, x, y + r / 2, C_PINK);
  for (int k = -1; k <= 1; k += 2) {
    cv.drawLine(x + k * r / 2, y + r / 3, x + k * r * 5 / 4, y + r / 5, C_WHITE);
    cv.drawLine(x + k * r / 2, y + r / 2, x + k * r * 5 / 4, y + r * 3 / 5, C_WHITE);
  }
}

// a paw print, r = the size of its pad
void print(int x, int y, int r, uint16_t c) {
  cv.fillCircle(x, y + r / 2, r, c);
  int t = max(1, r / 2);
  cv.fillCircle(x - r, y - r / 2, t, c);
  cv.fillCircle(x, y - r, t, c);
  cv.fillCircle(x + r, y - r / 2, t, c);
}

void heart(int x, int y, uint16_t c) {
  cv.fillRect(x - 3, y - 2, 3, 3, c);
  cv.fillRect(x + 1, y - 2, 3, 3, c);
  cv.fillTriangle(x - 3, y, x + 3, y, x, y + 4, c);
}

void yarn(int x, int y, int r, uint16_t c, uint16_t d) {
  cv.fillCircle(x, y, r, c);
  cv.drawLine(x - r + 1, y - 1, x + 1, y + r - 1, d);
  cv.drawLine(x - 1, y - r + 1, x + r - 1, y + 1, d);
  cv.drawLine(x - r + 2, y + 2, x + r - 2, y - 2, d);
}

void drawBrick(int x, int y, uint8_t kind, int row) {
  const int w = BW - 1, h = BH - 1;
  if (kind == MILK) {  // a bottle of milk
    cv.fillRoundRect(x, y, w, h, 2, C_BLUE);
    cv.fillRect(x + 5, y + 1, 3, 4, C_WHITE);
    cv.fillRoundRect(x + 3, y + 4, 7, 10, 2, C_WHITE);
    cv.fillRect(x + 3, y + 8, 7, 2, C_PINK);
    return;
  }
  bool tin = kind == TIN, open = kind == OPEN_TIN;
  uint16_t back = tin || open ? rgb(150, 158, 176) : arcadeHue(row * 5400 + wall * 9000, 0.75f);
  cv.fillRoundRect(x, y, w, h, 2, back);
  cv.drawFastHLine(x + 1, y, w - 2, C_WHITE);
  if (tin) {  // a tin with a label: it opens first
    cv.drawFastHLine(x, y + 3, w, C_DARK);
    cv.drawFastHLine(x, y + h - 3, w, C_DARK);
    cv.fillRect(x, y + 5, w, 6, C_RED);
    cv.fillEllipse(x + 6, y + 7, 3, 1, C_WHITE);
    return;
  }
  if (open) cv.fillRect(x + 1, y + 2, w - 2, h - 4, C_DARK);
  uint16_t f = open ? C_ORANGE : C_WHITE;  // a fish
  cv.fillEllipse(x + 5, y + 8, 4, 3, f);
  cv.fillTriangle(x + 8, y + 8, x + 11, y + 5, x + 11, y + 11, f);
  cv.drawPixel(x + 3, y + 7, C_BLACK);
}

void drawGift(const Gift& g) {
  int x = (int)g.x, y = (int)g.y;
  cv.fillCircle(x, y, 9, C_BLACK);
  cv.drawCircle(x, y, 9, CAT_COL[g.to]);
  switch (g.kind) {
    case G_BIG: print(x, y, 4, C_GREEN); break;
    case G_NAP: text("Zz", x + 1, y - 3, &fonts::Font0, C_YELLOW); break;
    case G_YARN: yarn(x, y, 5, C_PINK, C_WHITE); break;
    case G_LIFE: heart(x, y, C_RED); break;
  }
}

void drawHud() {
  cv.fillRect(0, 0, W, TOP, C_BLACK);
  for (int s = 0; s < 2; s++) {
    const Cat& c = cat[s];
    auto X = [&](int x) { return s ? W - 1 - x : x; };  // the right side is the left side in a mirror
    float lx = s ? -1 : 1, ly = 0;                       // the cats watch the nearest ball
    float near = 1e9f;
    for (auto& b : balls)
      if (b.live && fabsf(b.x - X(14)) < near) {
        near = fabsf(b.x - X(14));
        float dx = b.x - X(14), dy = b.y - 15, d = max(1.0f, sqrtf(dx * dx + dy * dy));
        lx = dx / d; ly = dy / d;
      }
    catHead(X(15), 17, 10, s, c.sadT > 0, lx, ly);
    for (int i = 0; i < LIVES; i++) heart(X(36 + i * 9), 8, i < c.lives ? C_RED : C_DARK);
    for (int i = 0; i < 10; i++) {  // ten fish are one life
      int x = X(34 + i * 8);
      cv.fillEllipse(x, 20, 2, 1, i < c.fish ? C_CYAN : C_DARK);
      cv.drawFastVLine(x + 3, 19, 3, i < c.fish ? C_CYAN : C_DARK);
    }
  }
  text("WALL", 160, 3, &fonts::Font0, C_GREY);
  number(wall + 1, 160, 11, &fonts::Font2, C_YELLOW);
}

void drawField() {
  cv.fillRect(0, TOP, W, H - TOP, rgb(28, 16, 48));
  for (int i = 0; i < 12; i++)  // a carpet with paw prints
    print(34 + (i % 6) * 50, TOP + 40 + (i / 6) * 96 + (i % 2) * 30, 5, rgb(44, 28, 72));
  cv.drawFastHLine(0, TOP, W, C_PINK);
  cv.drawFastHLine(0, BOT, W, C_PINK);
  for (int s = 0; s < 2; s++)
    for (int k = 0; k < 5; k++) {  // a mark as high as each light, so you can see what your lights mean
      int y = TOP + (int)(STEP * (2 * k + 1));
      cv.fillRect(s ? W - 5 : 0, y - 14, 5, 29, CAT_DARK[s]);
      cv.fillRect(s ? W - 5 : 0, y - 2, 5, 5, CAT_COL[s]);
    }
  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < COLS; c++)
      if (grid[r][c]) drawBrick(WX + c * BW, WY + r * BH, grid[r][c], r);
}

void drawPaw(int who) {  // only for a moment, when it has hit something
  const Cat& c = cat[who];
  if (c.showT <= 0) return;
  int h = (int)pawH(c), y = (int)c.showY, x = who ? W - 1 : 0, dir = who ? -1 : 1;
  cv.fillRoundRect(who ? W - 13 : -6, y - h, 19, h * 2, 8, CAT_COL[who]);
  for (int k = -1; k <= 1; k++) {  // three toes with claws
    int ty = y + k * h * 2 / 3;
    cv.fillCircle(x + dir * 11, ty, 6, CAT_COL[who]);
    cv.fillCircle(x + dir * 10, ty, 3, C_PINK);
    cv.fillTriangle(x + dir * 16, ty - 2, x + dir * 16, ty + 2, x + dir * 21, ty, C_WHITE);
  }
}

void drawBalls() {
  for (auto& b : balls) {
    if (!b.live) continue;
    uint16_t c = CAT_COL[b.by], d = CAT_DARK[b.by];
    if (b.waitT > 0) {  // it blinks, and an arrow shows where it will go
      if ((int)(b.waitT * 8) % 2) continue;
      cv.drawLine((int)b.x, (int)b.y, (int)(b.x + b.vx * 0.2f), (int)(b.y + b.vy * 0.2f), C_WHITE);
    } else {
      int x = (int)b.x, y = (int)b.y;  // the thread behind it
      for (int i = 1; i < 8; i++) {
        int nx = (int)b.tx[i], ny = (int)b.ty[i] + (i % 2 ? 2 : -2);
        cv.drawLine(x, y, nx, ny, c);
        x = nx; y = ny;
      }
    }
    yarn((int)b.x, (int)b.y, (int)R, c, d);
  }
}

void panel(int y, int h, uint16_t c) {
  cv.fillRoundRect(16, y, 288, h, 10, C_BLACK);
  cv.drawRoundRect(16, y, 288, h, 10, c);
  cv.drawRoundRect(17, y + 1, 286, h - 2, 9, c);
}

void drawTitle() {
  panel(32, 184, arcadeHue(frameNo * 400));
  text("SNEAKY PAWS", 160, 38, &fonts::Font4, C_PINK);
  text("2 cats. Your paw is NOT on the screen:", 160, 62, &fonts::Font2, C_WHITE);
  text("the lights on your side show where it is!", 160, 78, &fonts::Font2, C_WHITE);
  float t = frameNo * 0.05f;
  catHead(50, 122, 16, 0, false, cosf(t), sinf(t));
  catHead(270, 122, 16, 1, false, cosf(t), sinf(t));
  text(pad::present ? "UP / DOWN" : "hold A", 50, 144, &fonts::Font0, CAT_COL[0]);
  text(pad::present ? "A up / B down" : "hold C", 257, 144, &fonts::Font0, CAT_COL[1]);
  // the M5 with the two lights that should be on now
  cv.fillRoundRect(134, 98, 52, 52, 5, C_DARK);
  cv.fillRect(141, 103, 38, 28, rgb(28, 16, 48));
  yarn(152, 112, 3, CAT_COL[0], CAT_DARK[0]);
  yarn(168, 120, 3, CAT_COL[1], CAT_DARK[1]);
  for (int s = 0; s < 2; s++)
    for (int k = 0; k < 5; k++) {
      bool on = k == (s ? 4 : 0);
      int x = s ? 191 : 129, y = 104 + k * 10;
      cv.fillCircle(x, y, on ? 4 : 2, on ? CAT_COL[s] : C_GREY);
    }
  text("Are your lights on like in the picture?", 160, 158, &fonts::Font0, C_GREY);
  text(pad::present ? "If not, press SELECT until they are." : "If not, press A until they are.", 160, 168, &fonts::Font0, C_GREY);
  char s[48];
  snprintf(s, sizeof(s), "WINS   %d : %d", wins[0], wins[1]);
  if (wins[0] + wins[1]) text(s, 160, 180, &fonts::Font2, C_YELLOW);
  if ((frameNo / 12) % 2) text(pad::present ? "press START to play" : "press B to play", 160, 200, &fonts::Font0, C_WHITE);
}

void drawOver() {
  panel(50, 130, CAT_COL[winner]);
  char s[40];
  snprintf(s, sizeof(s), "%s WINS!", CAT_NAME[winner]);
  text(s, 160, 60, &fonts::Font4, CAT_COL[winner]);
  catHead(110, 118, 18, winner, false, 1, 0);
  catHead(210, 118, 18, 1 - winner, true, 0, 0);
  snprintf(s, sizeof(s), "WINS   %d : %d", wins[0], wins[1]);
  text(s, 160, 142, &fonts::Font2, C_YELLOW);
  if ((frameNo / 12) % 2) text(pad::present ? "press START to play again" : "press B to play again", 160, 164, &fonts::Font0, C_GREY);
}

void draw() {
  drawField();
  for (int s = 0; s < 2; s++) drawPaw(s);
  for (auto& g : gifts) if (g.live) drawGift(g);
  if (state != TITLE) drawBalls();
  drawHud();
  if (sayT > 0) text(sayS, sayCat ? 262 : 58, TOP + 6, &fonts::Font0, CAT_COL[sayCat]);
  if (state == PLAY && stateT < 2.5f && wall == 0) {
    panel(96, 48, C_YELLOW);
    text("Look at YOUR lights, not at the screen!", 160, 102, &fonts::Font2, C_WHITE);
    text("They show your paw. Move it now!", 160, 120, &fonts::Font2, C_YELLOW);
  }
  if (state == TITLE) drawTitle();
  if (state == OVER) drawOver();
  if (state == PAUSE) { panel(90, 50, C_CYAN); text("PAUSE", 160, 104, &fonts::Font4, C_CYAN); }
  if (pad::present) hints("UP / DOWN", state == PLAY ? "START: PAUSE" : "START", "A / B");
  else hints("hold: UP", state == PLAY ? "PAUSE" : "PLAY", "hold: UP");
}

#ifdef ARCADE_DEBUG
// Test lines (m5test.py g:...): a1 / a0 = both paws play by themselves, n = a new game, w = the next wall,
// l3 = both cats have 3 lives, k2 = a gift of that kind for both cats, t = say how it stands,
// z = forget the saved wins (after a test that was played without these lines, with keys only).
// After any of them nothing is saved until the M5 restarts.
void dbgGo(const char* s) {
  noSave = true;
  int v = atoi(s + 1);
  if (*s == 'a') autoPlay = v;
  if (*s == 'n') newGame();
  if (*s == 'w') { memset(grid, 0, sizeof(grid)); left = 0; }
  if (*s == 'l') cat[0].lives = cat[1].lives = v;
  if (*s == 'k') { takeGift(0, v); takeGift(1, v); }
  if (*s == 'z') { keep("pawL", 0); keep("pawR", 0); profileStatus(14, ""); wins[0] = wins[1] = 0; }
  int live = 0;
  for (auto& b : balls) if (b.live) live++;
  Serial.printf("PAWS state=%d lives=%d:%d fish=%d:%d stop=%d:%d wall=%d left=%d balls=%d wiring=%d fps=%d\n", state, cat[0].lives, cat[1].lives,
                cat[0].fish, cat[1].fish, cat[0].stop, cat[1].stop, wall + 1, left, live, wiring, (int)(1 / frameS));
  leds::print();
}
#endif

void setup() {
  begin();
  wins[0] = best("pawL"); wins[1] = best("pawR");
  wiring = best("pawW") & 7;
  leds::wiring(wiring);
  leds::own(true);  // from now on the game paints the lights, also when the menu says STILL or OFF
  for (auto& c : cat) c = Cat{LIVES, 0, 4, 0, 0, 0, 0, 0, 0};
  wall = 0;
  buildWall();
  state = TITLE; stateT = 0;
}

void loop() {
  float dt = frame();
  frameS += (dt - frameS) * 0.05f;
#ifdef ARCADE_DEBUG
  if (dbgLineReady) { dbgLineReady = false; dbgGo(dbgLine); }
#endif
  stateT += dt;
  if (sayT > 0) sayT -= dt;
  bool start = pad::Start.wasPressed() || M5.BtnB.wasPressed();
  switch (state) {
    case TITLE:
      showTest();
      // the lights of another base may be wired the other way round: eight ways to try
      if (pad::Select.wasClicked() || (!pad::present && M5.BtnA.wasPressed())) {
        wiring = (wiring + 1) & 7;
        leds::wiring(wiring);
        if (!noSave) keep("pawW", wiring);
        M5.Speaker.tone(700, 20);
        lg::add("paws wiring=%d", wiring);
      }
      if (stateT > 0.3f && start) newGame();
      break;
    case PLAY:
      if (start && stateT > 0.3f) { state = PAUSE; stateT = 0; M5.Speaker.tone(500, 30); break; }
      play(dt);
      showPaws();
      break;
    case PAUSE:
      if (start) { state = PLAY; stateT = 3; M5.Speaker.tone(700, 30); }
      break;
    case OVER:  // (not A: the blue cat is still pressing it)
      for (int s = 0; s < 2; s++)
        for (int k = 0; k < 5; k++) {
          float v = 0.5f + 0.5f * sinf(stateT * 8 - k);
          leds::paint(s, k, u8(CAT_RGB[winner][0] * v), u8(CAT_RGB[winner][1] * v), u8(CAT_RGB[winner][2] * v));
        }
      if (stateT > 0.8f && start) newGame();
      break;
  }
  draw();
  cv.pushSprite(0, 0);
}

void save() {}  // everything is saved when it happens

}  // namespace paws

const Game GAME_PAWS = {paws::setup, paws::loop, paws::save};
