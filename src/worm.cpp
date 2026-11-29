// WIGGLE WORM - the worm eats apples and grows. Do not run into the wall, a rock or yourself.
// A = turn left, C = turn right (as the worm sees it). With the gamepad the arrows steer directly.
// Every apple makes the worm a little faster, every 5th apple drops a rock on the lawn,
// and now and then a golden apple shows up for a few seconds: 50 points.

#include "mini.h"

namespace worm {
using namespace mini;

enum State { TITLE, PLAY, OVER };
State state = TITLE;

const int GW = 20, GH = 13, CS = 16, Y0 = 12;  // the lawn: 20 x 13 squares of 16 pixels
const int MAXLEN = GW * GH;
const int DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};  // up, right, down, left

uint8_t bx[MAXLEN], by[MAXLEN];  // the worm, head first
bool rock[GH][GW];
int len = 4, dir = 1, q[2], qn = 0;  // q = turns waiting for the next steps
int ax = -1, ay = -1, gx = -1, gy = -1;  // the apple and the golden apple
int apples = 0, score = 0, bestScore = 0;
float wait = 0.22f, stepT = 0, goldT = 0, stateT = 0;
bool isNew = false;

bool onWorm(int x, int y, int n) {
  for (int i = 0; i < n; i++)
    if (bx[i] == x && by[i] == y) return true;
  return false;
}

// picks an empty square, not right in front of the worm's nose
void place(int& x, int& y) {
  int px, py;
  do {
    px = random(GW); py = random(GH);
  } while (rock[py][px] || onWorm(px, py, len) || (px == ax && py == ay) || (px == gx && py == gy) ||
           abs(px - bx[0]) + abs(py - by[0]) < 4);
  x = px; y = py;
}

void newGame() {
  memset(rock, 0, sizeof(rock));
  len = 4; dir = 1; qn = 0;
  for (int i = 0; i < len; i++) { bx[i] = 6 - i; by[i] = 6; }
  ax = ay = gx = gy = -1;
  place(ax, ay);
  apples = score = 0;
  wait = 0.22f; stepT = 0; goldT = 0;
  state = PLAY; stateT = 0;
  M5.Speaker.tone(880, 60);
}

void gameOver() {
  isNew = newBest("worm", 8, score);
  bestScore = best("worm");
  state = OVER; stateT = 0;
  leds::flash(255, 0, 0);
  M5.Speaker.tone(140, 500);
  profileXP(min(2 + apples / 2, 20));
}

void turn(int nd) {
  int base = qn ? q[qn - 1] : dir;
  if (qn >= 2 || nd == base || nd == (base + 2) % 4) return;  // no turning back into yourself
  q[qn++] = nd;
}

void step() {
  if (qn) { dir = q[0]; q[0] = q[1]; qn--; }
  int nx = bx[0] + DX[dir], ny = by[0] + DY[dir];
  // the tail end moves away in this same step, so it does not count
  if (nx < 0 || ny < 0 || nx >= GW || ny >= GH || rock[ny][nx] || onWorm(nx, ny, len - 1)) { gameOver(); return; }
  bool ate = nx == ax && ny == ay;
  if (ate && len < MAXLEN) len++;
  memmove(bx + 1, bx, len - 1);
  memmove(by + 1, by, len - 1);
  bx[0] = nx; by[0] = ny;
  if (ate) {
    apples++;
    score += 10;
    wait = max(0.09f, wait - 0.004f);
    M5.Speaker.tone(990, 40);
    leds::flash(0, 255, 60);
    ax = ay = -1;
    place(ax, ay);
    if (apples % 5 == 0) {
      int rx, ry;
      place(rx, ry);
      rock[ry][rx] = true;
    }
    if (apples % 7 == 0) { place(gx, gy); goldT = 7; }
  }
  if (nx == gx && ny == gy) {
    score += 50;
    gx = gy = -1; goldT = 0;
    M5.Speaker.tone(1480, 120);
    leds::flash(255, 220, 0);
  }
}

void play(float dt) {
  int base = qn ? q[qn - 1] : dir;
  if (M5.BtnA.wasPressed()) turn((base + 3) % 4);
  if (M5.BtnC.wasPressed()) turn((base + 1) % 4);
  if (pad::Up.wasPressed()) turn(0);
  if (pad::Right.wasPressed()) turn(1);
  if (pad::Down.wasPressed()) turn(2);
  if (pad::Left.wasPressed()) turn(3);
  if (goldT > 0) {
    goldT -= dt;
    if (goldT <= 0) gx = gy = -1;
  }
  stepT += dt;
  if (stepT >= wait) { stepT = 0; step(); }
}

void draw() {
  cv.fillRect(0, 0, W, Y0, C_BLACK);
  cv.fillRect(0, Y0, W, GH * CS, rgb(30, 110, 40));
  for (int y = 0; y < GH; y++)
    for (int x = y % 2; x < GW; x += 2) cv.fillRect(x * CS, Y0 + y * CS, CS, CS, rgb(38, 126, 48));
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++)
      if (rock[y][x]) {
        cv.fillRoundRect(x * CS + 1, Y0 + y * CS + 2, 14, 13, 5, C_GREY);
        cv.fillRoundRect(x * CS + 3, Y0 + y * CS + 3, 6, 4, 2, rgb(190, 190, 200));
      }
  if (ax >= 0) {
    int cx = ax * CS + 8, cy = Y0 + ay * CS + 9;
    cv.fillCircle(cx, cy, 6, C_RED);
    cv.fillCircle(cx - 2, cy - 2, 1, C_WHITE);
    cv.drawLine(cx, cy - 6, cx + 3, cy - 9, C_GREEN);
  }
  if (gx >= 0 && (goldT > 2 || (frameNo / 4) % 2)) {
    int cx = gx * CS + 8, cy = Y0 + gy * CS + 9;
    cv.fillCircle(cx, cy, 6, C_YELLOW);
    cv.fillCircle(cx - 2, cy - 2, 1, C_WHITE);
    cv.drawLine(cx, cy - 6, cx + 3, cy - 9, C_GREEN);
  }
  for (int i = len - 1; i >= 0; i--) {
    int x = bx[i] * CS, y = Y0 + by[i] * CS;
    if (state == OVER && (frameNo / 4) % 2) continue;
    cv.fillRoundRect(x + 1, y + 1, 14, 14, 5, i == 0 ? C_PINK : i % 2 ? rgb(255, 150, 190) : rgb(235, 110, 160));
    if (i == 0) {  // two eyes looking where it is going
      int ex = x + 8 + DX[dir] * 3, ey = y + 8 + DY[dir] * 3;
      int sx = DY[dir] * 3, sy = DX[dir] * 3;
      cv.fillCircle(ex + sx, ey + sy, 2, C_WHITE);
      cv.fillCircle(ex - sx, ey - sy, 2, C_WHITE);
      cv.drawPixel(ex + sx + DX[dir], ey + sy + DY[dir], C_BLACK);
      cv.drawPixel(ex - sx + DX[dir], ey - sy + DY[dir], C_BLACK);
    }
  }
  char s[32];
  snprintf(s, sizeof(s), "SCORE %d", score);
  text(s, 4, 2, &fonts::Font0, C_YELLOW, textdatum_t::top_left);
  snprintf(s, sizeof(s), "APPLES %d", apples);
  text(s, 160, 2, &fonts::Font0, C_WHITE);
  snprintf(s, sizeof(s), "BEST %d", bestScore);
  text(s, 316, 2, &fonts::Font0, C_GREY, textdatum_t::top_right);

  if (state == TITLE)
    title("WIGGLE WORM", C_PINK, pad::present ? "The arrows steer the worm" : "A: turn left   C: turn right",
          "Eat apples, miss the rocks", bestScore);
  if (state == OVER) over("BONK!", score, bestScore, isNew);
  hints("TURN LEFT", "", "TURN RIGHT");
}

void setup() {
  begin();
  bestScore = best("worm");
  memset(rock, 0, sizeof(rock));
  len = 4; dir = 1; qn = 0;
  for (int i = 0; i < len; i++) { bx[i] = 6 - i; by[i] = 6; }
  ax = 13; ay = 6; gx = gy = -1;
  apples = score = 0;
  state = TITLE; stateT = 0;
}

void loop() {
  float dt = frame();
  stateT += dt;
  leds::level(state == PLAY ? (0.22f - wait) / 0.13f : 0.1f);
  if (state == PLAY) play(dt);
  else if (stateT > (state == OVER ? 0.8f : 0.3f) && okPressed()) newGame();
  draw();
  cv.pushSprite(0, 0);
}

void save() {
  if (state == PLAY) newBest("worm", 8, score);
}

}  // namespace worm

const Game GAME_WORM = {worm::setup, worm::loop, worm::save};
