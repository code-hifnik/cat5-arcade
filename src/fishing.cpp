// CAT CATCH - the cat goes fishing. Each day lasts 60 seconds and has a goal in dollars;
// reach it and the next day starts, miss it and the trip is over.
// A / C (gamepad left / right) row the boat, B (gamepad A) drops the hook, B again reels it in.
// Small fish $5, striped fish $10, gold fish $25 (deep and fast). A boot is worth nothing,
// and a jellyfish stings: 5 seconds lost.

#include "mini.h"

namespace fishing {
using namespace mini;

enum State { TITLE, PLAY, DAYEND, OVER };
State state = TITLE;

enum { SMALL, STRIPED, GOLD, BOOT, JELLY, NOTHING };
const uint8_t VALUE[] = {5, 10, 25, 0, 0};
struct Swimmer {
  float x, y, vx, ph;
  uint8_t kind;
  bool live;
};
Swimmer sw[9];

const int SURF = 62, BOTTOM = 210, HOOK_UP = 48;
enum { UP, DROP, REEL };
float boat = 160, hookY = HOOK_UP, timeLeft = 60, spawnT = 0, stateT = 0, popT = 0;
int hook = UP, caught = NOTHING, popV = 0;
int day = 1, dayPts = 0, goal = 50, score = 0, bestScore = 0;
bool isNew = false;

void startDay() {
  for (auto& s : sw) s.live = false;
  goal = 35 + 15 * day;
  dayPts = 0;
  timeLeft = 60;
  hook = UP; hookY = HOOK_UP; caught = NOTHING;
  spawnT = 0; popT = 0;
  leds::tint(day - 1);
  state = PLAY; stateT = 0;
}

void newGame() {
  day = 1; score = 0; boat = 160;
  startDay();
  M5.Speaker.tone(880, 60);
}

void spawn() {
  for (auto& s : sw) {
    if (s.live) continue;
    int jelly = min(4 + 3 * day, 36);  // more jellyfish every day
    int r = random(80 + jelly);
    s.kind = r < 34 ? SMALL : r < 58 ? STRIPED : r < 68 ? GOLD : r < 80 ? BOOT : JELLY;
    float v = 0;
    switch (s.kind) {
      case SMALL: s.y = random(82, 120); v = random(30, 50); break;
      case STRIPED: s.y = random(115, 165); v = random(45, 70); break;
      case GOLD: s.y = random(170, 202); v = random(85, 115); break;
      case BOOT: s.y = random(90, 200); v = 14; break;
      default: s.y = random(100, 190); v = 18; break;
    }
    bool fromLeft = random(2);
    s.x = fromLeft ? -20 : W + 20;
    s.vx = fromLeft ? v : -v;
    s.ph = random(628) / 100.0f;
    s.live = true;
    return;
  }
}

void play(float dt) {
  float row = hook == UP ? 120 : 50;  // rowing is slow with the line out
  if (leftHeld()) boat -= row * dt;
  if (rightHeld()) boat += row * dt;
  boat = constrain(boat, 26.0f, 272.0f);
  float hx = boat + 24;

  if (hook == UP) {
    if (midHit()) { hook = DROP; M5.Speaker.tone(500, 30); }
  } else if (hook == DROP) {
    hookY += 95 * dt;
    if (hookY >= BOTTOM - 4 || midHit()) hook = REEL;
  } else {
    hookY -= (caught == NOTHING ? 180 : 125) * dt;
    if (hookY <= HOOK_UP) {
      hookY = HOOK_UP; hook = UP;
      if (caught != NOTHING) {
        popV = VALUE[caught]; popT = 1.0f;
        dayPts += popV; score += popV;
        if (popV) { M5.Speaker.tone(990 + popV * 20, 80); leds::flash(0, 255, 60); }
        else M5.Speaker.tone(180, 150);
        caught = NOTHING;
      }
    }
  }

  spawnT -= dt;
  if (spawnT <= 0) { spawn(); spawnT = 0.7f + random(60) / 100.0f; }
  for (auto& s : sw) {
    if (!s.live) continue;
    s.x += s.vx * dt;
    s.ph += 3 * dt;
    if (s.kind == JELLY) s.y += sinf(s.ph) * 14 * dt;
    if (s.x < -30 || s.x > W + 30) { s.live = false; continue; }
    if (hook == UP || caught != NOTHING) continue;
    if (fabsf(s.x - hx) < 12 && fabsf(s.y - hookY) < 9) {
      hook = REEL;
      if (s.kind == JELLY) {
        timeLeft -= 5;
        leds::flash(255, 0, 0);
        M5.Speaker.tone(150, 250);
        popV = -5; popT = 1.0f;
      } else {
        caught = s.kind;
        s.live = false;
        M5.Speaker.tone(760, 40);
      }
    }
  }

  if (popT > 0) popT -= dt;
  timeLeft -= dt;
  if (timeLeft <= 0) {
    timeLeft = 0;
    stateT = 0;
    if (dayPts >= goal) {
      state = DAYEND;
      leds::flash(0, 255, 60);
      M5.Speaker.tone(1320, 300);
      profileXP(8);
    } else {
      isNew = newBest("fishing", 7, score);
      bestScore = best("fishing");
      state = OVER;
      M5.Speaker.tone(140, 500);
      profileXP(min(2 + score / 40, 12));
    }
  }
}

void drawSwimmer(int kind, int x, int y, bool right, float ph) {
  int d = right ? 1 : -1;
  switch (kind) {
    case SMALL:
      cv.fillEllipse(x, y, 7, 4, rgb(255, 150, 60));
      cv.fillTriangle(x - d * 6, y, x - d * 12, y - 4, x - d * 12, y + 4, rgb(255, 150, 60));
      cv.drawPixel(x + d * 4, y - 1, C_BLACK);
      break;
    case STRIPED:
      cv.fillEllipse(x, y, 10, 6, rgb(240, 240, 250));
      for (int k = -1; k <= 1; k++) cv.drawFastVLine(x + k * 4, y - 5, 10, C_BLUE);
      cv.fillTriangle(x - d * 9, y, x - d * 16, y - 6, x - d * 16, y + 6, C_BLUE);
      cv.fillRect(x + d * 6, y - 2, 2, 2, C_BLACK);
      break;
    case GOLD:
      cv.fillEllipse(x, y, 12, 7, C_YELLOW);
      cv.fillTriangle(x - d * 10, y, x - d * 19, y - 7, x - d * 19, y + 7, C_ORANGE);
      cv.fillTriangle(x - 3, y - 6, x + 3, y - 6, x, y - 11, C_ORANGE);
      cv.fillRect(x + d * 7, y - 3, 2, 2, C_BLACK);
      if ((frameNo / 5) % 2) cv.drawPixel(x - d * 2, y - 3, C_WHITE);
      break;
    case BOOT:
      cv.fillRect(x - 4, y - 9, 7, 12, C_BROWN);
      cv.fillRoundRect(x - 4, y, 13, 6, 2, C_BROWN);
      cv.drawFastHLine(x - 4, y - 9, 7, C_BLACK);
      break;
    default: {  // a jellyfish
      cv.fillCircle(x, y - 2, 8, C_PINK);
      cv.fillRect(x - 9, y - 1, 19, 9, rgb(15, 70, 150));
      cv.drawFastHLine(x - 8, y - 2, 17, C_WHITE);
      for (int k = -2; k <= 2; k++) {
        int wob = (int)(2 * sinf(ph + k));
        cv.drawLine(x + k * 3, y - 1, x + k * 3 + wob, y + 8, C_PINK);
      }
      break;
    }
  }
}

void draw() {
  // the sky, the sun, and the sea getting darker further down
  cv.fillRect(0, 0, W, SURF, rgb(140, 210, 255));
  cv.fillCircle(286, 38, 13, C_YELLOW);
  cv.fillRoundRect(40, 30, 44, 10, 5, C_WHITE);
  cv.fillRoundRect(52, 24, 22, 10, 5, C_WHITE);
  cv.fillRect(0, SURF, W, 50, rgb(40, 130, 220));
  cv.fillRect(0, SURF + 50, W, 54, rgb(25, 95, 185));
  cv.fillRect(0, SURF + 104, W, 220 - SURF - 104, rgb(15, 60, 140));
  cv.fillRect(0, BOTTOM, W, 10, rgb(214, 190, 120));
  for (int k = 0; k < 9; k++) {  // seaweed
    int wx = 12 + k * 37, sway = (int)(3 * sinf(frameNo * 0.06f + k));
    cv.drawLine(wx, BOTTOM, wx + sway, BOTTOM - 14, C_GREEN);
    cv.drawLine(wx + 1, BOTTOM, wx + 1 + sway, BOTTOM - 14, C_GREEN);
  }
  int shift = (frameNo / 4) % 16;
  for (int wx = -16 + shift; wx < W; wx += 16) cv.drawFastHLine(wx, SURF, 7, C_WHITE);

  for (auto& s : sw)
    if (s.live) drawSwimmer(s.kind, (int)s.x, (int)s.y, s.vx > 0, s.ph);

  // the boat, the cat and the rod
  int b = (int)boat, bob = (int)(1.5f * sinf(frameNo * 0.1f));
  int by = SURF + bob;
  cv.fillRect(b - 18, by - 9, 36, 10, C_BROWN);
  cv.fillTriangle(b - 18, by - 9, b - 26, by - 9, b - 18, by, C_BROWN);
  cv.fillTriangle(b + 18, by - 9, b + 26, by - 9, b + 18, by, C_BROWN);
  cv.drawFastHLine(b - 26, by - 9, 53, rgb(90, 55, 20));
  cv.fillRoundRect(b - 11, by - 22, 12, 14, 4, C_ORANGE);
  cv.fillCircle(b - 5, by - 27, 7, C_ORANGE);
  cv.fillTriangle(b - 11, by - 31, b - 9, by - 38, b - 5, by - 33, C_ORANGE);
  cv.fillTriangle(b - 5, by - 33, b - 1, by - 38, b + 1, by - 31, C_ORANGE);
  cv.fillRect(b - 3, by - 29, 2, 2, C_BLACK);
  cv.fillRect(b - 8, by - 29, 2, 2, C_BLACK);
  int hx = b + 24;
  cv.drawLine(b, by - 16, hx, 34, rgb(90, 55, 20));
  cv.drawFastVLine(hx, 34, (int)hookY - 34, C_WHITE);
  int hy = (int)hookY;
  if (caught != NOTHING) drawSwimmer(caught, hx, hy + 6, true, 0);
  else {
    cv.drawFastVLine(hx, hy, 5, C_GREY);
    cv.drawFastHLine(hx - 3, hy + 5, 4, C_GREY);
    cv.drawFastVLine(hx - 3, hy + 2, 3, C_GREY);
  }
  if (popT > 0) {
    char p[16];
    if (popV > 0) snprintf(p, sizeof(p), "+$%d", popV);
    else if (popV < 0) snprintf(p, sizeof(p), "-5 sec");
    else snprintf(p, sizeof(p), "yuck!");
    text(p, hx, 30 - (int)((1 - popT) * 14), &fonts::Font2, popV > 0 ? rgb(0, 110, 30) : C_RED);
  }

  // day, clock and money
  char s[40];
  cv.fillRect(0, 0, W, 15, C_BLACK);
  snprintf(s, sizeof(s), "DAY %d", day);
  text(s, 4, 4, &fonts::Font0, C_CYAN, textdatum_t::top_left);
  cv.drawRect(50, 3, 122, 9, C_GREY);
  cv.fillRect(51, 4, (int)(timeLeft * 2), 7, timeLeft > 10 ? C_GREEN : C_RED);
  snprintf(s, sizeof(s), "$%d of $%d", dayPts, goal);
  text(s, 182, 4, &fonts::Font0, dayPts >= goal ? C_GREEN : C_WHITE, textdatum_t::top_left);
  snprintf(s, sizeof(s), "ALL $%d", score);
  text(s, 316, 4, &fonts::Font0, C_YELLOW, textdatum_t::top_right);

  if (state == DAYEND) {
    cv.fillRoundRect(50, 84, 220, 64, 10, C_BLACK);
    snprintf(s, sizeof(s), "DAY %d DONE!", day);
    text(s, 160, 92, &fonts::Font4, C_GREEN);
    snprintf(s, sizeof(s), "next goal: $%d", 35 + 15 * (day + 1));
    text(s, 160, 124, &fonts::Font2, C_WHITE);
  }
  if (state == TITLE)
    title("CAT CATCH", C_CYAN, pad::present ? "LEFT / RIGHT: row   A: hook" : "A / C: row the boat   B: hook",
          "Catch fish, not boots or jellies", bestScore);
  if (state == OVER) over("TIME IS UP", score, bestScore, isNew);
  hints("LEFT", hook == UP ? "DROP HOOK" : hook == DROP ? "REEL IN" : "", "RIGHT");
}

void setup() {
  begin();
  bestScore = best("fishing");
  day = 1; score = 0;
  startDay();
  state = TITLE; stateT = 0;
}

void loop() {
  float dt = frame();
  stateT += dt;
  leds::level(state == PLAY ? (hook == UP ? 0.2f : 0.8f) : 0.1f);
  switch (state) {
    case PLAY: play(dt); break;
    case DAYEND:
      if (stateT > 4.0f || (stateT > 0.8f && okPressed())) { day++; startDay(); }
      break;
    default:
      if (stateT > (state == OVER ? 0.8f : 0.3f) && okPressed()) newGame();
      break;
  }
  draw();
  cv.pushSprite(0, 0);
}

void save() {
  if (state == PLAY || state == DAYEND) newBest("fishing", 7, score);
}

}  // namespace fishing

const Game GAME_FISHING = {fishing::setup, fishing::loop, fishing::save};
