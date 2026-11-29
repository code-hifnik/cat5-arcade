// COPY CAT - three cats sing a tune, and you sing it back. Each round the tune is one note
// longer and a little quicker. One wrong note, or waiting too long, ends the game.
// A = the left cat, B = the middle cat, C = the right cat (gamepad: left, A or up or down, right).
// The lights in the base flash in the colour of the cat that sings.

#include "mini.h"

namespace copycat {
using namespace mini;

enum State { TITLE, SHOW, ANSWER, GOOD, OVER };
State state = TITLE;

const int MAXLEN = 100;
uint8_t seq[MAXLEN];
int len = 0, pos = 0, lit = -1, shown = -1;
float stateT = 0, litT = 0;
int score = 0, bestScore = 0;
bool isNew = false;

const uint8_t COL[3][3] = {{255, 90, 180}, {90, 230, 90}, {70, 170, 255}};
const int TONE[3] = {392, 494, 587};

void sing(int i, int ms) {
  lit = i;
  litT = ms / 1000.0f;
  M5.Speaker.tone(TONE[i], ms);
  leds::flash(COL[i][0], COL[i][1], COL[i][2]);
}

void startShow() {
  state = SHOW; stateT = 0;
  shown = -1; lit = -1;
}

void newGame() {
  len = 1; score = 0;
  seq[0] = random(3);
  startShow();
}

void gameOver() {
  score = len - 1;
  isNew = newBest("copycat", 9, score);
  bestScore = best("copycat");
  state = OVER; stateT = 0;
  lit = -1;
  M5.Speaker.tone(140, 600);
  profileXP(min(1 + score, 20));
}

int pressed() {
  if (leftHit()) return 0;
  if (midHit() || pad::Up.wasPressed() || pad::Down.wasPressed()) return 1;
  if (rightHit()) return 2;
  return -1;
}

void update(float dt) {
  if (litT > 0) {
    litT -= dt;
    if (litT <= 0) lit = -1;
  }
  switch (state) {
    case SHOW: {
      float per = max(0.28f, 0.6f - len * 0.02f);  // seconds for each note
      int i = stateT < 0.6f ? -1 : (int)((stateT - 0.6f) / per);
      if (i >= len) { state = ANSWER; stateT = 0; pos = 0; break; }
      if (i != shown && i >= 0) { shown = i; sing(seq[i], (int)(per * 700)); }
      break;
    }
    case ANSWER: {
      int k = pressed();
      if (k < 0) {
        if (stateT > 6) gameOver();
        break;
      }
      stateT = 0;
      if (k != seq[pos]) { gameOver(); break; }
      sing(k, 180);
      if (++pos >= len) { state = GOOD; stateT = 0; }
      break;
    }
    case GOOD:
      if (stateT > 0.8f) {
        if (len < MAXLEN) seq[len++] = random(3);
        startShow();
      }
      break;
    default:
      if (stateT > (state == OVER ? 0.8f : 0.3f) && okPressed()) newGame();
      break;
  }
}

void drawCat(int i) {
  int cx = 60 + i * 100, cy = 118;
  bool on = lit == i;
  int div = on ? 1 : 3;  // a cat that is not singing is dim
  uint16_t c = rgb(COL[i][0] / div, COL[i][1] / div, COL[i][2] / div);
  uint16_t in = rgb(COL[i][0] / div / 2, COL[i][1] / div / 2, COL[i][2] / div / 2);
  if (on) cv.fillCircle(cx, cy, 46, rgb(COL[i][0] / 5, COL[i][1] / 5, COL[i][2] / 5));  // a glow
  cv.fillTriangle(cx - 34, cy - 12, cx - 28, cy - 46, cx - 6, cy - 30, c);
  cv.fillTriangle(cx + 34, cy - 12, cx + 28, cy - 46, cx + 6, cy - 30, c);
  cv.fillTriangle(cx - 28, cy - 20, cx - 25, cy - 38, cx - 14, cy - 29, in);
  cv.fillTriangle(cx + 28, cy - 20, cx + 25, cy - 38, cx + 14, cy - 29, in);
  cv.fillCircle(cx, cy, 36, c);
  if (on) {  // eyes shut, mouth wide open
    for (int k = -1; k <= 1; k += 2) {
      cv.drawLine(cx + k * 14 - 6, cy - 6, cx + k * 14, cy - 12, C_BLACK);
      cv.drawLine(cx + k * 14, cy - 12, cx + k * 14 + 6, cy - 6, C_BLACK);
      cv.drawLine(cx + k * 14 - 6, cy - 5, cx + k * 14, cy - 11, C_BLACK);
      cv.drawLine(cx + k * 14, cy - 11, cx + k * 14 + 6, cy - 5, C_BLACK);
    }
    cv.fillEllipse(cx, cy + 16, 9, 11, C_BLACK);
    cv.fillEllipse(cx, cy + 21, 5, 5, C_RED);
    // a note flies up
    int ny = cy - 58 - (int)((0.3f - min(litT, 0.3f)) * 30);
    cv.fillCircle(cx + 30, ny + 10, 4, C_WHITE);
    cv.fillRect(cx + 33, ny - 4, 2, 14, C_WHITE);
    cv.fillRect(cx + 33, ny - 4, 8, 3, C_WHITE);
  } else {
    cv.fillCircle(cx - 14, cy - 8, 5, C_BLACK);
    cv.fillCircle(cx + 14, cy - 8, 5, C_BLACK);
    cv.fillCircle(cx - 13, cy - 9, 1, C_WHITE);
    cv.fillCircle(cx + 15, cy - 9, 1, C_WHITE);
    cv.drawLine(cx - 6, cy + 14, cx, cy + 18, C_BLACK);
    cv.drawLine(cx, cy + 18, cx + 6, cy + 14, C_BLACK);
  }
  cv.fillTriangle(cx - 4, cy + 4, cx + 4, cy + 4, cx, cy + 9, C_BLACK);
  for (int k = -1; k <= 1; k += 2) {  // whiskers
    cv.drawLine(cx + k * 12, cy + 8, cx + k * 32, cy + 4, C_BLACK);
    cv.drawLine(cx + k * 12, cy + 11, cx + k * 32, cy + 14, C_BLACK);
  }
}

void draw() {
  cv.fillRect(0, 0, W, H, rgb(18, 8, 36));
  cv.fillRect(0, 168, W, 52, rgb(60, 36, 28));  // the fence the cats sit behind
  for (int x = 0; x < W; x += 20) cv.drawFastVLine(x, 168, 52, rgb(36, 20, 16));
  cv.drawFastHLine(0, 168, W, rgb(110, 70, 50));
  for (int k = 0; k < 16; k++) cv.drawPixel((k * 67) % W, 18 + (k * 41) % 40, C_WHITE);
  for (int i = 0; i < 3; i++) drawCat(i);

  char s[40];
  snprintf(s, sizeof(s), "TUNE %d", max(len, 1));
  text(s, 4, 4, &fonts::Font0, C_CYAN, textdatum_t::top_left);
  snprintf(s, sizeof(s), "BEST %d", bestScore);
  text(s, 316, 4, &fonts::Font0, C_GREY, textdatum_t::top_right);
  if (state == SHOW) text("LISTEN...", 160, 22, &fonts::Font4, C_YELLOW);
  if (state == ANSWER) {
    text("YOUR TURN", 160, 22, &fonts::Font4, C_GREEN);
    for (int i = 0; i < len; i++)  // one dot for every note, filled once you have sung it
      if (i < pos) cv.fillCircle(160 - len * 5 + i * 10 + 5, 190, 3, C_GREEN);
      else cv.drawCircle(160 - len * 5 + i * 10 + 5, 190, 3, C_WHITE);
  }
  if (state == GOOD) text("PURRFECT!", 160, 22, &fonts::Font4, arcadeHue(frameNo * 3000));

  if (state == TITLE)
    title("COPY CAT", C_GREEN, "The cats sing a tune.", "Sing it back with A, B and C!", bestScore);
  if (state == OVER) over("WRONG NOTE!", score, bestScore, isNew);
  if (pad::present) hints("LEFT", "A", "RIGHT");
  else hints("PINK CAT", "GREEN CAT", "BLUE CAT");
}

void setup() {
  begin();
  bestScore = best("copycat");
  len = 0; lit = -1;
  state = TITLE; stateT = 0;
}

void loop() {
  float dt = frame();
  stateT += dt;
  leds::level(state == SHOW || state == ANSWER ? 0.5f : 0.1f);
  update(dt);
  draw();
  cv.pushSprite(0, 0);
}

void save() {
  if (state == SHOW || state == ANSWER || state == GOOD) newBest("copycat", 9, len - 1);
}

}  // namespace copycat

const Game GAME_COPYCAT = {copycat::setup, copycat::loop, copycat::save};
