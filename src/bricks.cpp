// BRICK BOPPER - bounce the ball off your bat and knock out every brick.
// A / C (gamepad left / right) move the bat, B (gamepad A) lets the ball go.
// Some bricks drop a gift: W = wide bat, 3 = three balls, a heart = one more life.

#include "mini.h"

namespace bricks {
using namespace mini;

enum State { TITLE, PLAY, OVER };
State state = TITLE;

const int COLS = 10, ROWS = 6, BW = 32, BH = 12, TOP = 30;  // a brick is 30 x 10 with a gap round it
const int BAT_Y = 206, R = 3;                              // R = the ball's radius

uint8_t grid[ROWS][COLS];  // 0 = gone, 1 = one hit left, 2 = a hard brick, two hits left
struct Ball { float x, y, vx, vy; bool live; };
Ball balls[3];
enum { WIDE, THREE, HEART };
struct Gift { float x, y; uint8_t kind; bool live; };
Gift gifts[3];

float bx = 160, wideT = 0, sp = 160, stateT = 0;
bool stuck = true;  // the ball sits on the bat until you let it go
int lives = 3, level = 1, score = 0, left = 0, bestScore = 0;
bool isNew = false;

float half() { return wideT > 0 ? 36 : 23; }

void buildLevel() {
  left = 0;
  int p = (level - 1) % 6;
  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < COLS; c++) {
      bool on = true;
      switch (p) {
        case 0: on = r >= 1 && r <= 4; break;                            // a block
        case 1: on = (r + c) % 2 == 0; break;                            // a chess board
        case 2: on = c >= r && c < COLS - r; break;                      // a pyramid upside down
        case 3: on = c % 2 == 0 || r == 0; break;                        // a comb
        case 4: on = abs(2 * c - 9) + 2 * abs(2 * r - 5) <= 11; break;   // a diamond
        default: break;                                                  // everything
      }
      bool hard = (level >= 3 && r == 0) || (level >= 6 && r == 2) || (level >= 9 && r == 4);
      grid[r][c] = on ? (hard ? 2 : 1) : 0;
      if (on) left++;
    }
  sp = min(150 + level * 12, 260);
  for (auto& g : gifts) g.live = false;
  for (auto& b : balls) b.live = false;
  stuck = true;
  wideT = 0;
  leds::tint(level - 1);
}

void newGame() {
  lives = 3; level = 1; score = 0; bx = 160;
  buildLevel();
  state = PLAY; stateT = 0;
  M5.Speaker.tone(880, 60);
}

void gameOver() {
  isNew = newBest("bricks", 5, score);
  bestScore = best("bricks");
  state = OVER; stateT = 0;
  M5.Speaker.tone(140, 500);
  profileXP(min(2 + score / 100, 20));
}

// is there a brick at this spot? If so it takes a hit.
bool hitBrick(float x, float y) {
  if (y < TOP || x < 0) return false;
  int r = ((int)y - TOP) / BH, c = (int)x / BW;
  if (r >= ROWS || c >= COLS || !grid[r][c]) return false;
  grid[r][c]--;
  score += 10;
  if (grid[r][c]) { M5.Speaker.tone(300, 20); return true; }
  left--;
  M5.Speaker.tone(600 + (ROWS - r) * 70, 25);
  if (random(100) < 13)
    for (auto& g : gifts)
      if (!g.live) {
        int k = random(100);
        g.x = c * BW + BW / 2; g.y = TOP + r * BH;
        g.kind = k < 45 ? WIDE : k < 85 ? THREE : HEART;
        g.live = true;
        break;
      }
  return true;
}

void moveBall(Ball& b, float h) {
  b.x += b.vx * h;
  if (b.x < R) { b.x = R; b.vx = fabsf(b.vx); }
  else if (b.x > W - R) { b.x = W - R; b.vx = -fabsf(b.vx); }
  else if (hitBrick(b.x + (b.vx > 0 ? R : -R), b.y)) { b.x -= b.vx * h; b.vx = -b.vx; }
  b.y += b.vy * h;
  if (b.y < 16 + R) { b.y = 16 + R; b.vy = fabsf(b.vy); }
  else if (hitBrick(b.x, b.y + (b.vy > 0 ? R : -R))) { b.y -= b.vy * h; b.vy = -b.vy; }
  // the bat: where the ball lands on it decides which way it flies off
  if (b.vy > 0 && b.y + R >= BAT_Y && b.y + R <= BAT_Y + 9 && fabsf(b.x - bx) <= half() + R) {
    float a = constrain((b.x - bx) / half(), -1.0f, 1.0f) * 1.05f;
    b.vx = sp * sinf(a);
    b.vy = -sp * cosf(a);
    M5.Speaker.tone(440, 20);
  }
  if (b.y > 226) b.live = false;
}

void takeGift(uint8_t kind) {
  M5.Speaker.tone(1320, 80);
  leds::flash(255, 255, 255);
  if (kind == WIDE) wideT = 12;
  else if (kind == HEART) { if (lives < 5) lives++; }
  else {
    Ball* src = nullptr;
    for (auto& b : balls)
      if (b.live) { src = &b; break; }
    if (!src || stuck) return;
    float turn = 0.5f;
    for (auto& b : balls) {
      if (b.live) continue;
      b = *src;  // the same ball again, flying off a bit to one side
      b.vx = src->vx * cosf(turn) - src->vy * sinf(turn);
      b.vy = src->vx * sinf(turn) + src->vy * cosf(turn);
      if (fabsf(b.vy) < sp * 0.3f) b.vy = -sp * 0.5f;
      turn = -turn;
    }
  }
}

void play(float dt) {
  if (leftHeld()) bx -= 250 * dt;
  if (rightHeld()) bx += 250 * dt;
  bx = constrain(bx, half(), W - half());
  if (wideT > 0) wideT -= dt;

  if (stuck) {
    balls[0].x = bx; balls[0].y = BAT_Y - R - 1; balls[0].live = true;
    if (midHit()) {
      float a = random(-30, 31) * 0.0174f;
      balls[0].vx = sp * sinf(a); balls[0].vy = -sp * cosf(a);
      stuck = false;
      M5.Speaker.tone(520, 30);
    }
  } else {
    int n = (int)(sp * dt / 3) + 1;  // small steps, so the ball never jumps through a brick
    int alive = 0;
    for (auto& b : balls) {
      if (!b.live) continue;
      for (int i = 0; i < n && b.live; i++) moveBall(b, dt / n);
      if (b.live) alive++;
    }
    if (!alive) {
      if (--lives <= 0) { gameOver(); return; }
      leds::flash(255, 0, 0);
      M5.Speaker.tone(200, 250);
      stuck = true; wideT = 0;
    }
  }

  for (auto& g : gifts) {
    if (!g.live) continue;
    g.y += 75 * dt;
    if (g.y > 224) g.live = false;
    else if (g.y >= BAT_Y - 4 && g.y <= BAT_Y + 10 && fabsf(g.x - bx) <= half() + 8) { g.live = false; takeGift(g.kind); }
  }

  if (left <= 0) {
    score += 100;
    level++;
    buildLevel();
    leds::flash(0, 255, 60);
    M5.Speaker.tone(1320, 300);
    profileXP(10);
  }
}

void draw() {
  cv.fillRect(0, 0, W, H, rgb(8, 8, 24));
  cv.fillRect(0, 0, W, 15, C_BLACK);
  cv.drawFastHLine(0, 15, W, C_DARK);
  char s[24];
  snprintf(s, sizeof(s), "LEVEL %d", level);
  text(s, 4, 4, &fonts::Font0, C_CYAN, textdatum_t::top_left);
  number(score, 160, 0, &fonts::Font2, C_YELLOW);
  for (int i = 0; i < lives; i++) {  // hearts
    int x = 310 - i * 13;
    cv.fillCircle(x - 2, 6, 3, C_RED);
    cv.fillCircle(x + 3, 6, 3, C_RED);
    cv.fillTriangle(x - 5, 7, x + 6, 7, x, 13, C_RED);
  }

  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < COLS; c++) {
      if (!grid[r][c]) continue;
      int x = c * BW + 1, y = TOP + r * BH;
      bool hard = grid[r][c] == 2;
      cv.fillRect(x, y, BW - 2, BH - 2, hard ? rgb(190, 196, 210) : arcadeHue(r * 9500 + level * 6000));
      cv.drawFastHLine(x, y, BW - 2, C_WHITE);
      cv.drawFastHLine(x, y + BH - 3, BW - 2, hard ? C_GREY : C_BLACK);
    }

  for (auto& g : gifts) {
    if (!g.live) continue;
    int x = (int)g.x, y = (int)g.y;
    if (g.kind == HEART) {
      cv.fillCircle(x - 3, y, 4, C_RED);
      cv.fillCircle(x + 3, y, 4, C_RED);
      cv.fillTriangle(x - 7, y + 1, x + 7, y + 1, x, y + 9, C_RED);
    } else {
      cv.fillRoundRect(x - 9, y - 5, 18, 11, 4, g.kind == WIDE ? C_CYAN : C_YELLOW);
      text(g.kind == WIDE ? "W" : "3", x, y - 3, &fonts::Font0, C_BLACK);
    }
  }

  int hw = (int)half();
  cv.fillRoundRect((int)bx - hw, BAT_Y, hw * 2, 7, 3, wideT > 0 ? C_CYAN : C_WHITE);
  cv.fillRect((int)bx - hw + 4, BAT_Y + 2, hw * 2 - 8, 3, C_PINK);
  for (auto& b : balls)
    if (b.live) cv.fillCircle((int)b.x, (int)b.y, R, C_YELLOW);

  if (state == TITLE)
    title("BRICK BOPPER", C_PINK, pad::present ? "LEFT / RIGHT: move the bat" : "A / C: move the bat",
          pad::present ? "A: let the ball go" : "B: let the ball go", bestScore);
  if (state == OVER) over("GAME OVER", score, bestScore, isNew);
  hints("LEFT", stuck ? "GO!" : "", "RIGHT");
}

void setup() {
  begin();
  bestScore = best("bricks");
  level = 1; lives = 3; score = 0;
  buildLevel();
  state = TITLE; stateT = 0;
}

void loop() {
  float dt = frame();
  stateT += dt;
  leds::level(state == PLAY ? 1.0f - left / 60.0f : 0.1f);
  if (state == PLAY) play(dt);
  else if (stateT > (state == OVER ? 0.8f : 0.3f) && okPressed()) newGame();
  draw();
  cv.pushSprite(0, 0);
}

void save() {
  if (state == PLAY) newBest("bricks", 5, score);
}

}  // namespace bricks

const Game GAME_BRICKS = {bricks::setup, bricks::loop, bricks::save};
