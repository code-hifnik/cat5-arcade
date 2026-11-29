// MOON MAIL - bring the mail rocket down on the yellow landing pad, gently and upright.
// A / C (gamepad left / right) tilt the rocket, B (gamepad A or up) fires the engine.
// To land: on the pad, slow (the two speed numbers green) and standing nearly straight.
// Every level has rougher ground, a smaller pad and more gravity; from level 4 there is wind.

#include "mini.h"

namespace lander {
using namespace mini;

enum State { TITLE, FLY, LANDED, CRASH, OVER };
State state = TITLE;

const int NP = 41;  // ground points, 8 pixels apart
uint8_t gy[NP];
int padI = 10, padN = 6;  // the pad starts at point padI and is padN pieces long

float x = 30, y = 24, vx = 0, vy = 0, ang = 0;  // ang 0 = nose up, positive = leaning right
float fuel = 100, wind = 0, stateT = 0;
int level = 1, ships = 3, score = 0, gained = 0, bestScore = 0;
bool burning = false, isNew = false;

const float SAFE_VX = 14, SAFE_VY = 26, SAFE_ANG = 0.26f;

void buildLevel() {
  padN = max(3, 7 - (level - 1) / 2);
  padI = random(3, NP - 3 - padN);
  int rough = min(6 + level * 2, 18);
  float h = random(140, 190);
  for (int i = 0; i < NP; i++) {
    h += random(-rough, rough + 1);
    h = constrain(h, 112.0f, 208.0f);
    gy[i] = (uint8_t)h;
  }
  uint8_t ph = constrain((int)gy[padI], 130, 200);
  for (int i = padI; i <= padI + padN; i++) gy[i] = ph;
  bool padLeft = padI + padN / 2 < NP / 2;  // start on the other side from the pad
  x = padLeft ? 290 : 30;
  y = 24;
  vx = padLeft ? -14 : 14;
  vy = 0; ang = 0; fuel = 100;
  wind = level >= 4 ? (random(2) ? 1 : -1) * min(2 + level, 9) : 0;
  leds::tint(level - 1);
  state = FLY; stateT = 0;
}

float groundAt(float fx) {
  fx = constrain(fx, 0.0f, 319.9f);
  int i = (int)(fx / 8);
  float t = fx / 8 - i;
  return gy[i] + (gy[i + 1] - gy[i]) * t;
}

void newGame() {
  level = 1; ships = 3; score = 0;
  buildLevel();
  M5.Speaker.tone(880, 60);
}

void fly(float dt) {
  if (leftHeld()) ang -= 2.6f * dt;
  if (rightHeld()) ang += 2.6f * dt;
  ang = constrain(ang, -1.6f, 1.6f);
  burning = (midHeld() || pad::Up.isPressed()) && fuel > 0;
  vy += min(20 + level * 1.5f, 36.0f) * dt;
  vx += wind * dt;
  if (burning) {
    vx += sinf(ang) * 75 * dt;
    vy -= cosf(ang) * 75 * dt;
    fuel -= 9 * dt;
    if (frameNo % 6 == 0) M5.Speaker.tone(90, 40);
  }
  x += vx * dt;
  y += vy * dt;
  if (x < 6) { x = 6; vx = 0; }
  if (x > W - 6) { x = W - 6; vx = 0; }

  float gnd = min(groundAt(x - 6), groundAt(x + 6));
  if (y + 9 < gnd) return;
  y = gnd - 9;
  bool onPad = x - 6 >= padI * 8 - 1 && x + 6 <= (padI + padN) * 8 + 1;
  bool soft = fabsf(vx) < SAFE_VX && vy < SAFE_VY && fabsf(ang) < SAFE_ANG;
  stateT = 0;
  burning = false;
  if (onPad && soft) {
    gained = 50 * level + (int)max(fuel, 0.0f) * 2;
    score += gained;
    ang = 0;
    state = LANDED;
    leds::flash(0, 255, 60);
    M5.Speaker.tone(1320, 300);
    profileXP(min(5 + level, 15));
  } else {
    ships--;
    state = CRASH;
    leds::flash(255, 80, 0);
    M5.Speaker.tone(110, 500);
  }
}

// a point of the rocket, turned by ang
void turned(float lx, float ly, int& px, int& py) {
  float c = cosf(ang), s = sinf(ang);
  px = (int)(x + lx * c - ly * s);
  py = (int)(y + lx * s + ly * c);
}

void drawRocket() {
  int ax, ay, bx, by, cx, cy;
  if (burning) {
    turned(-3, 6, ax, ay); turned(3, 6, bx, by); turned(0, 13 + random(6), cx, cy);
    cv.fillTriangle(ax, ay, bx, by, cx, cy, C_ORANGE);
  }
  turned(-6, 5, ax, ay); turned(-9, 9, bx, by);
  cv.drawLine(ax, ay, bx, by, C_GREY);
  turned(6, 5, ax, ay); turned(9, 9, bx, by);
  cv.drawLine(ax, ay, bx, by, C_GREY);
  turned(0, -10, ax, ay); turned(-6, 5, bx, by); turned(6, 5, cx, cy);
  cv.fillTriangle(ax, ay, bx, by, cx, cy, C_WHITE);
  turned(0, -10, ax, ay); turned(-3, -3, bx, by); turned(3, -3, cx, cy);
  cv.fillTriangle(ax, ay, bx, by, cx, cy, C_RED);
  turned(0, 1, ax, ay);
  cv.fillCircle(ax, ay, 2, C_CYAN);
}

void draw() {
  cv.fillRect(0, 0, W, H, C_BLACK);
  for (int k = 0; k < 30; k++) cv.drawPixel((k * 67 + level * 31) % W, (k * 41) % 120, k % 4 ? C_GREY : C_WHITE);
  cv.fillCircle(276, 44, 15, C_BLUE);  // home, far away
  cv.fillCircle(271, 40, 5, C_GREEN);
  cv.fillCircle(281, 49, 4, C_GREEN);

  for (int px = 0; px < W; px++) {
    int g = (int)groundAt(px);
    cv.drawFastVLine(px, g, 220 - g, rgb(96, 96, 108));
    cv.drawPixel(px, g, rgb(190, 190, 200));
    if ((px * 7) % 23 == 0) cv.drawFastHLine(px, g + 6 + (px * 5) % 20, 3, rgb(64, 64, 74));
  }
  int py = gy[padI];
  cv.fillRect(padI * 8, py - 2, padN * 8, 4, C_YELLOW);
  uint16_t blink = (frameNo / 8) % 2 ? C_RED : C_DARK;
  cv.fillCircle(padI * 8, py - 4, 2, blink);
  cv.fillCircle((padI + padN) * 8, py - 4, 2, blink);

  if (state == CRASH) {
    int r = (int)(stateT * 40);
    cv.fillCircle((int)x, (int)y, min(r, 22), C_ORANGE);
    cv.fillCircle((int)x, (int)y, min(r / 2, 12), C_YELLOW);
    for (int k = 0; k < 8; k++)
      cv.fillRect((int)(x + cosf(k * 0.8f) * r * 1.3f), (int)(y + sinf(k * 0.8f) * r * 1.3f - stateT * 10), 2, 2, C_WHITE);
  } else if (state != TITLE) {
    drawRocket();
    if (y < -8) cv.fillTriangle((int)x, 18, (int)x - 5, 26, (int)x + 5, 26, C_YELLOW);  // it is up there
  }

  // the instruments
  cv.fillRect(0, 0, W, 15, C_BLACK);
  text("FUEL", 3, 4, &fonts::Font0, C_GREY, textdatum_t::top_left);
  cv.drawRect(30, 3, 62, 9, C_GREY);
  int f = (int)constrain(fuel * 0.6f, 0.0f, 60.0f);
  cv.fillRect(31, 4, f, 7, fuel > 25 ? C_GREEN : C_RED);
  char s[32];
  snprintf(s, sizeof(s), "SIDE %d", (int)fabsf(vx));
  text(s, 100, 4, &fonts::Font0, fabsf(vx) < SAFE_VX ? C_GREEN : C_RED, textdatum_t::top_left);
  snprintf(s, sizeof(s), "DOWN %d", (int)vy);
  text(s, 152, 4, &fonts::Font0, vy < SAFE_VY ? C_GREEN : C_RED, textdatum_t::top_left);
  text("TILT", 206, 4, &fonts::Font0, fabsf(ang) < SAFE_ANG ? C_GREEN : C_RED, textdatum_t::top_left);
  snprintf(s, sizeof(s), "L%d  $%d", level, score);
  text(s, 316, 4, &fonts::Font0, C_YELLOW, textdatum_t::top_right);
  for (int i = 0; i < ships; i++) cv.fillTriangle(8 + i * 10, 18, 4 + i * 10, 27, 12 + i * 10, 27, C_WHITE);
  if (wind != 0) {
    text(wind > 0 ? "WIND >>" : "<< WIND", 160, 20, &fonts::Font0, C_CYAN);
  }

  if (state == LANDED) {
    snprintf(s, sizeof(s), "DELIVERED!  +$%d", gained);
    text(s, 160, 70, &fonts::Font4, C_GREEN);
  }
  if (state == CRASH && stateT > 0.4f) text(ships > 0 ? "CRASH!" : "LAST ROCKET LOST", 160, 70, &fonts::Font4, C_RED);
  if (state == TITLE)
    title("MOON MAIL", C_CYAN, pad::present ? "LEFT / RIGHT: tilt   A: engine" : "A / C: tilt   B: engine",
          "Land softly on the yellow pad", bestScore);
  if (state == OVER) over("GAME OVER", score, bestScore, isNew);
  hints("TILT LEFT", "ENGINE", "TILT RIGHT");
}

void setup() {
  begin();
  bestScore = best("lander");
  level = 1; ships = 3; score = 0;
  buildLevel();
  state = TITLE; stateT = 0;
}

void loop() {
  float dt = frame();
  stateT += dt;
  leds::level(state == FLY && burning ? 1.0f : 0.15f);
  switch (state) {
    case FLY: fly(dt); break;
    case LANDED:
      if (stateT > 2.5f || (stateT > 0.6f && okPressed())) { level++; buildLevel(); }
      break;
    case CRASH:
      if (stateT > 1.6f) {
        if (ships > 0) buildLevel();
        else {
          isNew = newBest("lander", 6, score);
          bestScore = best("lander");
          state = OVER; stateT = 0;
          profileXP(2);
        }
      }
      break;
    default:
      if (stateT > (state == OVER ? 0.8f : 0.3f) && okPressed()) newGame();
      break;
  }
  draw();
  cv.pushSprite(0, 0);
}

void save() {
  if (state != TITLE && state != OVER) newBest("lander", 6, score);
}

}  // namespace lander

const Game GAME_LANDER = {lander::setup, lander::loop, lander::save};
