// CAT DASH - the cat runs through the city at night. Jump the crates, duck under the bats,
// grab the fish. It gets faster the further you run, and one bump ends the run.
// B (gamepad A or up) = jump; hold it longer to jump higher.  C (gamepad down) = duck.

#include "mini.h"

namespace dash {
using namespace mini;

enum State { TITLE, PLAY, OVER };
State state = TITLE;

const int GROUND = 196;  // the street
const int CAT_X = 60;    // the cat stays here; the city moves

enum { CRATE, STACK, BAT, FISH };
struct Thing {
  float x;  // left edge
  uint8_t kind;
  bool live;
};
Thing things[6];

float catY = 0, vy = 0;   // how high the cat's feet are above the street
float speed = 150, dist = 0, gap = 0, stateT = 0;
int fish = 0, score = 0, bestScore = 0;
bool ducking = false, cut = false, isNew = false;

int points() { return (int)(dist / 10) + fish * 25; }

// every thing is a box: w wide, from lo to hi pixels above the street
void box(const Thing& t, int& w, int& lo, int& hi) {
  switch (t.kind) {
    case CRATE: w = 18; lo = 0; hi = 18; break;
    case STACK: w = 18; lo = 0; hi = 34; break;
    case BAT: w = 22; lo = 17; hi = 30; break;  // a ducking cat is 12 high and fits under it
    default: w = 16; lo = 40; hi = 52; break;
  }
}

void spawn(uint8_t kind, float x) {
  for (auto& t : things)
    if (!t.live) { t.x = x; t.kind = kind; t.live = true; return; }
}

void newGame() {
  for (auto& t : things) t.live = false;
  catY = vy = dist = 0;
  speed = 150;
  gap = 260;
  fish = 0;
  ducking = cut = false;
  state = PLAY; stateT = 0;
  M5.Speaker.tone(880, 60);
}

void gameOver() {
  score = points();
  isNew = newBest("dash", 4, score);
  bestScore = best("dash");
  state = OVER; stateT = 0;
  leds::flash(255, 0, 0);
  M5.Speaker.tone(140, 500);
  profileXP(min(2 + score / 50, 20));
}

void play(float dt) {
  bool jumpHeld = midHeld() || pad::Up.isPressed();
  bool down = M5.BtnC.isPressed() || pad::Down.isPressed();
  bool onGround = catY <= 0 && vy <= 0;
  ducking = down && onGround;
  if ((midHit() || pad::Up.wasPressed()) && onGround) {
    vy = 340; cut = false; ducking = false;
    M5.Speaker.tone(700, 30);
  }
  if (catY > 0 || vy > 0) {
    if (!jumpHeld && vy > 0 && !cut) { vy *= 0.45f; cut = true; }  // let go early = a short hop
    vy -= (down ? 1900 : 950) * dt;                                // duck in the air = drop fast
    catY += vy * dt;
    if (catY <= 0) { catY = 0; vy = 0; }
  }

  speed = min(150 + dist * 0.012f, 330.0f);
  dist += speed * dt;
  gap -= speed * dt;
  if (gap <= 0) {
    int r = random(100);
    uint8_t kind = r < 40 ? CRATE : r < 65 ? STACK : BAT;
    if (dist < 400) kind = CRATE;  // an easy start
    spawn(kind, W + 10);
    gap = speed * (0.85f + random(80) / 100.0f);
    if (random(100) < 45) spawn(FISH, W + 10 + gap / 2);
  }

  int catH = ducking ? 12 : 24;
  for (auto& t : things) {
    if (!t.live) continue;
    t.x -= (speed + (t.kind == BAT ? 40 : 0)) * dt;
    if (t.x < -30) { t.live = false; continue; }
    int w, lo, hi;
    box(t, w, lo, hi);
    if (t.x < CAT_X + 11 && t.x + w > CAT_X - 9 && lo < catY + catH && hi > catY) {
      if (t.kind == FISH) {
        t.live = false; fish++;
        leds::flash(0, 200, 255);
        M5.Speaker.tone(1320, 50);
      } else { gameOver(); return; }
    }
  }
}

void drawCat(int x, int yF, bool duck, bool air) {
  const uint16_t fur = C_ORANGE, dark = rgb(200, 90, 10);
  float run = dist * 0.12f;
  int wag = (int)(3 * sinf(frameNo * 0.3f));
  if (duck) {
    cv.fillRoundRect(x - 14, yF - 10, 26, 9, 3, fur);
    cv.drawLine(x - 14, yF - 7, x - 22, yF - 9 + wag / 2, dark);
    cv.fillCircle(x + 12, yF - 8, 6, fur);
    cv.fillTriangle(x + 7, yF - 12, x + 9, yF - 18, x + 12, yF - 13, fur);
    cv.fillTriangle(x + 12, yF - 13, x + 16, yF - 18, x + 17, yF - 12, fur);
    cv.fillRect(x + 14, yF - 10, 2, 2, C_BLACK);
    return;
  }
  cv.fillRoundRect(x - 13, yF - 19, 23, 13, 4, fur);
  cv.drawLine(x - 12, yF - 15, x - 19, yF - 24 + wag, dark);
  cv.drawLine(x - 13, yF - 15, x - 20, yF - 24 + wag, dark);
  for (int k = 0; k < 2; k++) {  // the legs
    int lx = x - 8 + k * 13;
    int off = air ? (k ? 5 : -5) : (int)(5 * sinf(run + k * 3.14f));
    cv.drawLine(lx, yF - 7, lx + off, yF - 1, dark);
    cv.drawLine(lx + 1, yF - 7, lx + 1 + off, yF - 1, dark);
  }
  cv.fillCircle(x + 10, yF - 21, 7, fur);
  cv.fillTriangle(x + 4, yF - 25, x + 6, yF - 33, x + 10, yF - 27, fur);
  cv.fillTriangle(x + 10, yF - 27, x + 15, yF - 33, x + 16, yF - 25, fur);
  cv.fillRect(x + 12, yF - 23, 2, 3, C_BLACK);
  cv.drawPixel(x + 17, yF - 20, C_PINK);
}

void drawThing(const Thing& t) {
  int x = (int)t.x;
  switch (t.kind) {
    case STACK:
      cv.fillRect(x + 1, GROUND - 34, 16, 16, rgb(170, 110, 50));
      cv.drawRect(x + 1, GROUND - 34, 16, 16, rgb(90, 55, 20));
      cv.drawLine(x + 1, GROUND - 34, x + 16, GROUND - 19, rgb(90, 55, 20));
      // and the crate below it
    case CRATE:
      cv.fillRect(x, GROUND - 18, 18, 18, rgb(190, 130, 60));
      cv.drawRect(x, GROUND - 18, 18, 18, rgb(90, 55, 20));
      cv.drawLine(x, GROUND - 18, x + 17, GROUND - 1, rgb(90, 55, 20));
      cv.drawLine(x + 17, GROUND - 18, x, GROUND - 1, rgb(90, 55, 20));
      break;
    case BAT: {
      int flap = (frameNo / 4) % 2 ? -6 : 4, y = GROUND - 24;
      cv.fillTriangle(x + 11, y, x, y + flap, x + 6, y + 4, rgb(170, 60, 230));
      cv.fillTriangle(x + 11, y, x + 22, y + flap, x + 16, y + 4, rgb(170, 60, 230));
      cv.fillCircle(x + 11, y + 1, 5, rgb(120, 40, 180));
      cv.drawPixel(x + 9, y, C_YELLOW);
      cv.drawPixel(x + 13, y, C_YELLOW);
      break;
    }
    default: {  // a fish
      int y = GROUND - 46 + (int)(2 * sinf(frameNo * 0.2f));
      cv.fillEllipse(x + 7, y, 7, 4, C_CYAN);
      cv.fillTriangle(x + 13, y, x + 18, y - 4, x + 18, y + 4, C_CYAN);
      cv.drawPixel(x + 3, y - 1, C_BLACK);
      break;
    }
  }
}

void draw() {
  cv.fillRect(0, 0, W, GROUND, rgb(12, 10, 44));
  for (int k = 0; k < 24; k++) cv.drawPixel((k * 67) % W, (k * 41) % 110, C_WHITE);
  cv.fillCircle(262, 34, 16, rgb(255, 240, 180));
  cv.fillCircle(256, 30, 13, rgb(12, 10, 44));
  // two rows of houses: the far ones drift slowly, the near ones go by faster
  for (int layer = 0; layer < 2; layer++) {
    int step = layer ? 46 : 34;
    int sc = (int)(dist * (layer ? 0.5f : 0.2f));
    int first = sc / step;
    for (int i = first; i <= first + W / step + 1; i++) {
      int h = layer ? 24 + (i * 53) % 40 : 54 + (i * 37) % 60;
      int x = i * step - sc;
      cv.fillRect(x, GROUND - h, step - 4, h, layer ? rgb(44, 32, 96) : rgb(26, 22, 70));
      for (int wy = GROUND - h + 6; wy < GROUND - 8; wy += 12)
        for (int wx = 0; wx < 2; wx++)
          if ((i * 7 + wy + wx * 5) % 3 == 0) cv.fillRect(x + 6 + wx * 14, wy, 5, 6, layer ? C_YELLOW : rgb(170, 140, 60));
    }
  }
  cv.fillRect(0, GROUND, W, H - GROUND, rgb(20, 20, 30));
  cv.drawFastHLine(0, GROUND, W, C_PINK);
  for (int x = -((int)dist % 40); x < W; x += 40) cv.fillRect(x, GROUND + 10, 18, 2, C_GREY);

  for (auto& t : things)
    if (t.live) drawThing(t);
  if (state != OVER || (frameNo / 3) % 2) drawCat(CAT_X, GROUND - (int)catY, ducking, catY > 0);

  cv.fillEllipse(14, 10, 7, 4, C_CYAN);
  cv.fillTriangle(20, 10, 25, 6, 25, 14, C_CYAN);
  number(fish, 30, 3, &fonts::Font2, C_WHITE, textdatum_t::top_left);
  number(state == OVER ? score : points(), 160, 3, &fonts::Font2, C_YELLOW);

  if (state == TITLE)
    title("CAT DASH", C_ORANGE, pad::present ? "A or UP: jump (hold = higher)" : "B: jump (hold = higher)",
          pad::present ? "DOWN: duck under the bats" : "C: duck under the bats", bestScore);
  if (state == OVER) over("OUCH!", score, bestScore, isNew);
  hints("", "JUMP", "DUCK");
}

void setup() {
  begin();
  bestScore = best("dash");
  for (auto& t : things) t.live = false;
  catY = vy = dist = 0;
  state = TITLE; stateT = 0;
}

void loop() {
  float dt = frame();
  stateT += dt;
  leds::level(state == PLAY ? (speed - 150) / 180 : 0.1f);
  if (state == PLAY) play(dt);
  else if (stateT > (state == OVER ? 0.8f : 0.3f) && okPressed()) newGame();
  draw();
  cv.pushSprite(0, 0);
}

void save() {
  if (state == PLAY) newBest("dash", 4, points());
}

}  // namespace dash

const Game GAME_DASH = {dash::setup, dash::loop, dash::save};
