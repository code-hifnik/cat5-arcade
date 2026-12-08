// The parts the small games share. See mini.h.

#include "mini.h"
#include <Preferences.h>

namespace mini {

namespace {
Preferences prefs;
bool opened = false;
uint32_t last = 0;

void panel() {
  uint16_t c = arcadeHue(frameNo * 400);
  cv.fillRoundRect(28, 36, 264, 156, 10, C_BLACK);
  cv.drawRoundRect(28, 36, 264, 156, 10, c);
  cv.drawRoundRect(29, 37, 262, 154, 9, c);
}

void pressToPlay(const char* what) {
  if ((frameNo / 12) % 2 == 0) return;
  char s[48];
  snprintf(s, sizeof(s), "press %s to %s", pad::present ? "A or START" : "B", what);
  text(s, 160, 170, &fonts::Font0, C_GREY);
}
}  // namespace

uint32_t frameNo = 0;

void begin() {
  if (!opened) { prefs.begin("mini", false); opened = true; }
  randomSeed(esp_random());
  last = millis();
  frameNo = 0;
}

float frame() {
  uint32_t now = millis();
  float dt = (now - last) / 1000.0f;
  if (dt > 0.05f) dt = 0.05f;  // after a pause the game does not jump ahead
  last = now;
  frameNo++;
  arcadeUpdate();
  return dt;
}

int best(const char* key) { return prefs.getInt(key, 0); }
void keep(const char* key, int v) { if (best(key) != v) prefs.putInt(key, v); }

bool newBest(const char* key, int slot, int score) {
  int old = best(key);
  bool isNew = score > old;
  if (isNew) prefs.putInt(key, score);
  char line[64];  // for Cat AI
  snprintf(line, sizeof(line), "best score %d, last score %d", isNew ? score : old, score);
  profileStatus(slot, line);
  return isNew;
}

void text(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col, textdatum_t d) {
  cv.setFont(f);
  cv.setTextDatum(d);
  cv.setTextColor(col);
  cv.drawString(s, x, y);
}

void number(int v, int x, int y, const lgfx::IFont* f, uint16_t col, textdatum_t d) {
  char s[16];
  snprintf(s, sizeof(s), "%d", v);
  text(s, x, y, f, col, d);
}

void hints(const char* a, const char* b, const char* c) {
  cv.fillRect(0, 220, W, 20, C_BLACK);
  const char* h[3] = {a, b, c};
  for (int i = 0; i < 3; i++) {
    if (!h[i][0]) continue;
    cv.fillRoundRect(64 + i * 96 - 44, 222, 88, 16, 5, C_DARK);
    text(h[i], 64 + i * 96, 226, &fonts::Font0, C_WHITE);
  }
}

void title(const char* name, uint16_t col, const char* how1, const char* how2, int bestScore) {
  panel();
  text(name, 160, 48, &fonts::Font4, col);
  text(how1, 160, 86, &fonts::Font2, C_WHITE);
  text(how2, 160, 106, &fonts::Font2, C_WHITE);
  if (bestScore > 0) {
    char s[32];
    snprintf(s, sizeof(s), "BEST  %d", bestScore);
    text(s, 160, 136, &fonts::Font2, C_YELLOW);
  }
  pressToPlay("play");
}

void over(const char* head, int score, int bestScore, bool isNew) {
  panel();
  text(head, 160, 48, &fonts::Font4, C_RED);
  char s[32];
  snprintf(s, sizeof(s), "SCORE  %d", score);
  text(s, 160, 90, &fonts::Font4, C_WHITE);
  if (isNew) text("NEW BEST!", 160, 130, &fonts::Font2, arcadeHue(frameNo * 3000));
  else {
    snprintf(s, sizeof(s), "BEST  %d", bestScore);
    text(s, 160, 130, &fonts::Font2, C_YELLOW);
  }
  pressToPlay("play again");
}

}  // namespace mini
