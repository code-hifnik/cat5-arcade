// BREAD CAT SIMULATOR - you are a cat with a slice of bread round your face, and you bake.
// Every loaf has two steps:
//   KNEAD: press left and right in turn, like a cat's paws (A and C, or left / right on the
//          gamepad). The same side twice does not count. Be done before the dough dries out.
//   BAKE:  the loaf goes from pale to golden to burnt. Take it out with B (gamepad A) while
//          the needle is in the green zone. Each loaf bakes faster and has a smaller zone.
// A raw, burnt or dried-out loaf costs one of three hearts. Score = points for every loaf.

#include "mini.h"

namespace bread {
using namespace mini;

enum State { TITLE, KNEAD, BAKE, RESULT, OVER };
State state = TITLE;
float stateT = 0;

int score = 0, bestScore = 0, loaves = 0, hearts = 3;
bool isNew = false;

// kneading
int need = 12, kneaded = 0, lastPaw = -1;  // lastPaw: 0 = left, 1 = right, -1 = none yet
float kneadMax = 9, squish = 0;

// baking: bakeT runs from 0 (pale) to 1 (burnt); the green zone is zoneW wide round zoneC
float bakeT = 0, bakeSpeed = 0.3f, zoneC = 0.6f, zoneW = 0.16f;

// the result of the last loaf
int stars = 0, gained = 0;
const char* verdict = "";
bool lostHeart = false;

const uint16_t C_CRUST = rgb(170, 105, 40), C_CRUMB = rgb(250, 228, 170), C_CAT = rgb(255, 165, 60);
const uint16_t C_CATD = rgb(215, 120, 30), C_TABLE = rgb(150, 100, 50), C_WALL = rgb(255, 236, 200);

uint16_t mix(uint16_t a, uint16_t b, float t) {
  t = t < 0 ? 0 : (t > 1 ? 1 : t);
  int r = ((a >> 11) & 31) + (int)((((b >> 11) & 31) - ((a >> 11) & 31)) * t);
  int g = ((a >> 5) & 63) + (int)((((b >> 5) & 63) - ((a >> 5) & 63)) * t);
  int bl = (a & 31) + (int)(((b & 31) - (a & 31)) * t);
  return (uint16_t)((r << 11) | (g << 5) | bl);
}

// the colour of a loaf that has baked for t (0..1)
uint16_t loafColour(float t) {
  const uint16_t pale = rgb(244, 228, 186), gold = rgb(226, 160, 62), burnt = rgb(40, 24, 16);
  return t < zoneC ? mix(pale, gold, t / zoneC) : mix(gold, burnt, (t - zoneC) / (1 - zoneC));
}

// The bread cat: a head in a slice of bread. s = size (1 = 80 pixels wide), mood: 0 calm, 1 happy, 2 sad.
void drawCat(int cx, int cy, float s, int mood, uint16_t crust = C_CRUST) {
  auto P = [&](float v) { return (int)lroundf(v * s); };
  // ear tips look out over the top of the slice
  cv.fillTriangle(cx - P(30), cy - P(34), cx - P(22), cy - P(60), cx - P(8), cy - P(40), C_CATD);
  cv.fillTriangle(cx + P(30), cy - P(34), cx + P(22), cy - P(60), cx + P(8), cy - P(40), C_CATD);
  // the slice: two round bumps on top, like a loaf
  cv.fillCircle(cx - P(18), cy - P(26), P(23), crust);
  cv.fillCircle(cx + P(18), cy - P(26), P(23), crust);
  cv.fillRoundRect(cx - P(38), cy - P(26), P(76), P(66), P(10), crust);
  cv.fillCircle(cx - P(18), cy - P(26), P(18), C_CRUMB);
  cv.fillCircle(cx + P(18), cy - P(26), P(18), C_CRUMB);
  cv.fillRoundRect(cx - P(33), cy - P(26), P(66), P(61), P(8), C_CRUMB);
  // the face in the hole
  int fy = cy + P(2);
  cv.fillCircle(cx, fy, P(25), C_CAT);
  cv.fillTriangle(cx - P(6), fy - P(24), cx, fy - P(12), cx + P(6), fy - P(24), C_CATD);  // a stripe
  for (int k = -1; k <= 1; k += 2) {
    int ex = cx + k * P(10), ey = fy - P(5);
    if (mood == 1) {  // happy: eyes shut
      cv.drawLine(ex - P(5), ey + P(2), ex, ey - P(3), C_BLACK);
      cv.drawLine(ex, ey - P(3), ex + P(5), ey + P(2), C_BLACK);
      cv.drawLine(ex - P(5), ey + P(3), ex, ey - P(2), C_BLACK);
      cv.drawLine(ex, ey - P(2), ex + P(5), ey + P(3), C_BLACK);
    } else {
      cv.fillCircle(ex, ey, max(2, P(4)), C_BLACK);
      cv.fillCircle(ex + 1, ey - 1, 1, C_WHITE);
      if (mood == 2) cv.drawLine(ex - k * P(6), ey - P(9), ex + k * P(4), ey - P(6), C_BLACK);  // worried brows
    }
    cv.drawLine(cx + k * P(8), fy + P(7), cx + k * P(24), fy + P(4), C_BLACK);  // whiskers
    cv.drawLine(cx + k * P(8), fy + P(9), cx + k * P(24), fy + P(11), C_BLACK);
  }
  cv.fillTriangle(cx - P(3), fy + P(3), cx + P(3), fy + P(3), cx, fy + P(7), rgb(230, 90, 110));
  if (mood == 2) {
    cv.drawLine(cx - P(5), fy + P(15), cx, fy + P(11), C_BLACK);
    cv.drawLine(cx, fy + P(11), cx + P(5), fy + P(15), C_BLACK);
  } else {
    cv.drawLine(cx - P(5), fy + P(10), cx, fy + P(14), C_BLACK);
    cv.drawLine(cx, fy + P(14), cx + P(5), fy + P(10), C_BLACK);
  }
}

void heart(int x, int y, uint16_t c) {
  cv.fillCircle(x - 3, y, 3, c);
  cv.fillCircle(x + 3, y, 3, c);
  cv.fillTriangle(x - 6, y + 1, x + 6, y + 1, x, y + 8, c);
}

void star(int x, int y, int r, uint16_t c) {
  for (int k = 0; k < 5; k++) {
    float a = -1.5708f + k * 1.2566f, b = a + 0.6283f, d = a - 0.6283f;
    cv.fillTriangle(x + (int)(cosf(a) * r), y + (int)(sinf(a) * r), x + (int)(cosf(b) * r * 0.45f), y + (int)(sinf(b) * r * 0.45f),
                    x + (int)(cosf(d) * r * 0.45f), y + (int)(sinf(d) * r * 0.45f), c);
  }
  cv.fillCircle(x, y, (int)(r * 0.45f), c);
}

// ---------- the game ----------
void startKnead() {
  state = KNEAD; stateT = 0;
  need = min(12 + loaves, 24);
  kneadMax = max(6.0f, 9.0f - loaves * 0.25f);
  kneaded = 0; lastPaw = -1; squish = 0;
}

void startBake() {
  state = BAKE; stateT = 0;
  bakeT = 0;
  bakeSpeed = min(0.26f + loaves * 0.03f, 0.8f);
  zoneC = 0.5f + random(0, 26) / 100.0f;
  zoneW = max(0.07f, 0.17f - loaves * 0.008f);
  M5.Speaker.tone(520, 80);
}

void newGame() {
  score = 0; loaves = 0; hearts = 3;
  lg::add("bread start");
  startKnead();
}

void finishLoaf(int st, int pts, const char* what, bool bad) {
  stars = st; gained = pts; verdict = what; lostHeart = bad;
  score += pts;
  if (bad) hearts--;
  else loaves++;
  lg::add("bread loaf=%d stars=%d score=%d hearts=%d %s", loaves, st, score, hearts, what);
  state = RESULT; stateT = 0;
  if (bad) { leds::flash(255, 30, 0); M5.Speaker.tone(150, 400); }
  else { leds::flash(255, 200, 60); M5.Speaker.tone(st == 3 ? 1568 : 1047, st == 3 ? 300 : 150); }
}

void takeOut() {
  float off = fabsf(bakeT - zoneC);
  int speedy = 0;
  if (off <= zoneW / 2) finishLoaf(3, 30 + loaves * 2, "PURRFECT!", false);
  else if (off <= zoneW * 1.1f) finishLoaf(2, 20 + loaves, "A GOOD LOAF", false);
  else if (off <= zoneW * 2.0f) finishLoaf(1, 10, bakeT < zoneC ? "A BIT PALE" : "A BIT DARK", false);
  else finishLoaf(0, 0, bakeT < zoneC ? "RAW DOUGH!" : "BURNT!", true);
  (void)speedy;
}

void gameOver() {
  isNew = newBest("bread", 12, score);
  bestScore = best("bread");
  profileXP(min(1 + loaves * 2, 20));
  lg::add("bread over score=%d loaves=%d", score, loaves);
  state = OVER; stateT = 0;
  M5.Speaker.tone(140, 600);
}

void update(float dt) {
  switch (state) {
    case KNEAD: {
      if (squish > 0) squish -= dt * 5;
      int paw = leftHit() ? 0 : rightHit() ? 1 : -1;
      if (paw >= 0) {
        if (paw != lastPaw) {
          lastPaw = paw;
          kneaded++;
          squish = 1;
          M5.Speaker.tone(paw ? 392 : 330, 25);
          if (kneaded >= need) { startBake(); break; }
        } else {
          M5.Speaker.tone(120, 30);  // the same paw twice: that is not kneading
        }
      }
      if (stateT > kneadMax) finishLoaf(0, 0, "DOUGH DRIED OUT", true);
      break;
    }
    case BAKE: {
      // from the fourth loaf on the oven is moody: the heat comes in waves
      float wave = loaves >= 3 ? 1 + 0.55f * sinf(stateT * 5.0f) : 1;
      bakeT += bakeSpeed * wave * dt;
      if (stateT > 0.25f && (midHit() || pad::Start.wasPressed())) takeOut();
      else if (bakeT >= 1) { bakeT = 1; finishLoaf(0, 0, "BURNT!", true); }
      break;
    }
    case RESULT:
      if (stateT > 1.6f || (stateT > 0.6f && okPressed())) {
        if (hearts <= 0) gameOver();
        else startKnead();
      }
      break;
    default:
      if (stateT > (state == OVER ? 0.8f : 0.3f) && okPressed()) newGame();
      break;
  }
}

// ---------- drawing ----------
void drawKitchen() {
  cv.fillRect(0, 0, W, 150, C_WALL);
  for (int x = 0; x < W; x += 40)  // tiles
    cv.drawFastVLine(x, 16, 134, rgb(236, 212, 170));
  for (int y = 36; y < 150; y += 38) cv.drawFastHLine(0, y, W, rgb(236, 212, 170));
  cv.fillRect(0, 150, W, 70, C_TABLE);
  cv.fillRect(0, 150, W, 5, rgb(190, 136, 76));
}

void drawHud() {
  cv.fillRect(0, 0, W, 16, C_BLACK);
  char s[40];
  snprintf(s, sizeof(s), "SCORE %d", score);
  text(s, 4, 4, &fonts::Font0, C_YELLOW, textdatum_t::top_left);
  snprintf(s, sizeof(s), "LOAF %d", loaves + 1);
  text(s, 160, 4, &fonts::Font0, C_WHITE);
  for (int i = 0; i < 3; i++) heart(288 + i * 12 - 12, 5, i < hearts ? C_RED : C_DARK);
}

void drawKnead() {
  drawKitchen();
  drawCat(160, 78, 0.8f, 0);
  // the dough, and two paws that press it in turn
  float sq = squish > 0 ? squish : 0;
  int rx = 52 + (int)(sq * 8) + kneaded, ry = 24 - (int)(sq * 6);
  cv.fillEllipse(160, 158, rx, ry, rgb(214, 196, 150));
  cv.fillEllipse(160, 155, rx - 3, ry - 3, rgb(244, 228, 186));
  for (int k = 0; k < 2; k++) {
    bool down = lastPaw == k && sq > 0.2f;
    int px = k ? 186 : 134, py = down ? 146 : 128;
    cv.fillRoundRect(px - 8, py - 26, 16, 30, 7, C_CAT);
    cv.fillEllipse(px, py, 11, 8, C_CAT);
    cv.fillCircle(px - 5, py + 2, 2, rgb(255, 200, 200));
    cv.fillCircle(px, py + 3, 2, rgb(255, 200, 200));
    cv.fillCircle(px + 5, py + 2, 2, rgb(255, 200, 200));
  }
  // which paw is next
  if ((frameNo / 5) % 2) {
    int next = lastPaw == 0 ? 1 : 0;
    int ax = next ? 262 : 58;
    cv.fillTriangle(ax + (next ? 14 : -14), 150, ax, 138, ax, 162, C_GREEN);
  }
  text("KNEAD THE DOUGH!", 160, 20, &fonts::Font2, rgb(120, 60, 20));
  // how much is done, and how much time is left
  cv.fillRoundRect(60, 190, 200, 10, 4, C_DARK);
  cv.fillRoundRect(60, 190, 200 * kneaded / need, 10, 4, C_GREEN);
  float left = 1 - stateT / kneadMax;
  cv.fillRect(60, 204, 200, 4, C_DARK);
  cv.fillRect(60, 204, (int)(200 * (left < 0 ? 0 : left)), 4, left < 0.3f ? C_RED : C_ORANGE);
}

void drawBake() {
  drawKitchen();
  // the oven
  cv.fillRoundRect(70, 22, 180, 136, 8, rgb(120, 126, 140));
  cv.fillRoundRect(74, 26, 172, 128, 6, rgb(176, 182, 196));
  for (int k = 0; k < 4; k++) cv.fillCircle(100 + k * 40, 38, 5, rgb(60, 62, 72));
  cv.fillRoundRect(88, 50, 144, 96, 6, C_BLACK);
  float glow = 0.5f + 0.5f * sinf(stateT * 6);
  cv.fillRoundRect(92, 54, 136, 88, 4, mix(rgb(90, 30, 10), rgb(170, 70, 10), glow));
  cv.fillRect(92, 130, 136, 3, rgb(60, 62, 72));  // the shelf
  // the loaf rises while it bakes
  uint16_t c = loafColour(bakeT);
  int rise = (int)(min(bakeT / zoneC, 1.0f) * 16);
  cv.fillRoundRect(118, 110 - rise, 84, 20 + rise, 10, c);
  cv.fillCircle(138, 112 - rise, 13, c);
  cv.fillCircle(160, 110 - rise, 14, c);
  cv.fillCircle(182, 112 - rise, 13, c);
  if (bakeT > zoneC + zoneW) {  // smoke
    for (int k = 0; k < 3; k++) {
      int sy = 96 - rise - (int)(fmodf(stateT * 30 + k * 13, 34));
      cv.fillCircle(140 + k * 20 + (int)(4 * sinf(stateT * 4 + k)), sy, 4, C_GREY);
    }
  }
  drawCat(286, 120, 0.4f, bakeT > zoneC + zoneW ? 2 : 0);
  // the bar: pale to burnt, the zone to hit, and the needle
  const int bx = 40, bw = 240, by = 178;
  for (int i = 0; i < 48; i++) cv.fillRect(bx + i * 5, by, 5, 14, loafColour((i + 0.5f) / 48));
  int z0 = bx + (int)((zoneC - zoneW * 1.1f) * bw), z1 = bx + (int)((zoneC + zoneW * 1.1f) * bw);
  cv.drawRect(z0, by - 2, z1 - z0, 18, C_WHITE);
  z0 = bx + (int)((zoneC - zoneW / 2) * bw); z1 = bx + (int)((zoneC + zoneW / 2) * bw);
  cv.drawRect(z0, by - 3, z1 - z0, 20, C_GREEN);
  cv.drawRect(z0 + 1, by - 2, z1 - z0 - 2, 18, C_GREEN);
  int nx = bx + (int)(bakeT * bw);
  cv.fillTriangle(nx - 6, by - 12, nx + 6, by - 12, nx, by - 2, C_RED);
  cv.fillRect(nx - 1, by - 2, 3, 18, C_RED);
  text("RAW", bx, by + 20, &fonts::Font0, C_WHITE, textdatum_t::top_left);
  text("BURNT", bx + bw, by + 20, &fonts::Font0, C_WHITE, textdatum_t::top_right);
  text(pad::present ? "A: TAKE IT OUT IN THE GREEN!" : "B: TAKE IT OUT IN THE GREEN!", 160, by + 20, &fonts::Font0, C_YELLOW);
}

void drawResult() {
  drawKitchen();
  // the cat wears the new loaf: its crust has the colour the loaf came out with
  uint16_t crust = lostHeart && kneaded < need ? rgb(214, 196, 150) : mix(loafColour(bakeT), C_CRUST, 0.25f);
  float pop = min(stateT * 5, 1.0f);
  drawCat(160, 104, 0.6f + 0.5f * pop, lostHeart ? 2 : stars >= 2 ? 1 : 0, crust);
  text(verdict, 160, 22, &fonts::Font4, lostHeart ? C_RED : stars == 3 ? rgb(20, 140, 50) : rgb(120, 60, 20));
  if (lostHeart) {
    heart(160, 176, (frameNo / 4) % 2 ? C_RED : C_DARK);
    text("-1", 178, 173, &fonts::Font2, C_WHITE, textdatum_t::top_left);
  } else {
    for (int i = 0; i < 3; i++) star(130 + i * 30, 180, 11, i < stars ? C_YELLOW : rgb(110, 80, 50));
    char s[16];
    snprintf(s, sizeof(s), "+%d", gained);
    text(s, 160, 196, &fonts::Font2, C_WHITE);
  }
}

void draw() {
  switch (state) {
    case KNEAD: drawKnead(); break;
    case BAKE: drawBake(); break;
    case RESULT: drawResult(); break;
    default:
      drawKitchen();
      drawCat(60, 110, 0.5f, 1);
      drawCat(260, 110, 0.5f, state == OVER ? 2 : 1);
      break;
  }
  if (state != TITLE) drawHud();
  if (state == TITLE) {
    title("BREAD CAT", C_ORANGE, "Knead with left and right,", "bake it golden, wear it!", bestScore);
    text("S I M U L A T O R", 160, 73, &fonts::Font0, C_YELLOW);
  }
  if (state == OVER) over("BAKERY SHUT!", score, bestScore, isNew);
  if (state == KNEAD) hints(pad::present ? "LEFT PAW" : "LEFT PAW", "", "RIGHT PAW");
  else if (state == BAKE) hints("", pad::present ? "A: OUT!" : "TAKE OUT!", "");
  else hints("", pad::present ? "A: GO" : "GO", "");
}

void setup() {
  begin();
  bestScore = best("bread");
  state = TITLE; stateT = 0;
}

void loop() {
  float dt = frame();
  stateT += dt;
  leds::level(state == BAKE ? bakeT : state == KNEAD ? 0.4f : 0.1f);
  update(dt);
  draw();
  cv.pushSprite(0, 0);
}

void save() {
  if (state == KNEAD || state == BAKE || state == RESULT) newBest("bread", 12, score);
}

}  // namespace bread

const Game GAME_BREAD = {bread::setup, bread::loop, bread::save};
