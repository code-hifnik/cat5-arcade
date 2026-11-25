// M5 ARCADE - pick a game: Star Courier, Junk Jalopy, Junk Jalopy 3D or Pan Panic.
// Menu: A = up, C = down, B = play. The last entry switches the M5 off.
// In any game: hold A + B + C for one second to come back to this menu.

#include "common.h"
#include <Preferences.h>

M5Canvas cv(&M5.Display);

namespace {

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

const uint16_t C_BLACK = rgb(0, 0, 0), C_WHITE = rgb(255, 255, 255), C_GREY = rgb(140, 140, 150);
const uint16_t C_DARK = rgb(44, 46, 58), C_PANEL = rgb(24, 26, 34), C_BACK = rgb(36, 40, 72);
const uint16_t C_YELLOW = rgb(255, 220, 40), C_RED = rgb(235, 50, 40), C_CYAN = rgb(60, 220, 255);

const int W = 320, H = 240;

struct Entry {
  const char* name;
  const char* blurb;
  const Game* game;
};
const Entry GAMES[] = {
  {"STAR COURIER", "Fly packages through the asteroids", &GAME_COURIER},
  {"JUNK JALOPY", "Build a vehicle, drive it to the flag", &GAME_JALOPY},
  {"JUNK JALOPY 3D", "Build it, then steer it in 3D", &GAME_JALOPY3D},
  {"PAN PANIC", "Cook the orders before they walk out", &GAME_PANIC},
  {"POWER OFF", "Switch the M5 off", nullptr},
};
const int N_GAMES = sizeof(GAMES) / sizeof(GAMES[0]);

Preferences menuPrefs;
const Game* running = nullptr;
int sel = 0;
bool armed = false;   // the menu waits until every button has been let go
uint32_t comboT = 0;  // when A + B + C were first held together
uint32_t frameNo = 0;

void text(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col, textdatum_t d = textdatum_t::top_center) {
  cv.setFont(f);
  cv.setTextDatum(d);
  cv.setTextColor(col);
  cv.drawString(s, x, y);
}

// a little picture of each game, 52 x 32 pixels
void drawIcon(int i, int x, int y) {
  cv.setClipRect(x, y, 52, 32);
  switch (i) {
    case 0:  // space, a station and an asteroid
      cv.fillRect(x, y, 52, 32, C_BLACK);
      for (int k = 0; k < 9; k++) cv.drawPixel(x + (k * 23) % 50 + 1, y + (k * 13) % 30 + 1, C_WHITE);
      cv.drawCircle(x + 34, y + 13, 9, C_WHITE);
      cv.drawCircle(x + 34, y + 13, 8, C_GREY);
      cv.fillCircle(x + 34, y + 13, 3, rgb(60, 230, 90));
      cv.fillCircle(x + 11, y + 22, 7, rgb(125, 105, 90));
      cv.fillCircle(x + 9, y + 20, 2, rgb(70, 58, 50));
      break;
    case 1:  // a cart seen from the side
      cv.fillRect(x, y, 52, 32, rgb(130, 200, 250));
      cv.fillRect(x, y + 26, 52, 6, rgb(80, 180, 60));
      cv.fillRect(x + 11, y + 9, 30, 11, rgb(214, 160, 90));
      cv.drawRect(x + 11, y + 9, 30, 11, rgb(140, 96, 50));
      cv.fillRect(x + 27, y + 3, 9, 6, rgb(200, 50, 50));
      cv.fillCircle(x + 16, y + 22, 5, rgb(34, 34, 40));
      cv.fillCircle(x + 36, y + 22, 5, rgb(34, 34, 40));
      cv.fillCircle(x + 16, y + 22, 2, rgb(176, 182, 196));
      cv.fillCircle(x + 36, y + 22, 2, rgb(176, 182, 196));
      break;
    case 2:  // a road going into the distance
      cv.fillRect(x, y, 52, 12, rgb(130, 200, 250));
      cv.fillRect(x, y + 12, 52, 20, rgb(72, 180, 40));
      cv.fillTriangle(x + 26, y + 10, x + 2, y + 32, x + 50, y + 32, rgb(216, 182, 110));
      cv.fillTriangle(x + 26, y + 14, x + 24, y + 32, x + 28, y + 32, C_WHITE);
      cv.fillRect(x + 17, y + 14, 18, 10, rgb(214, 160, 90));
      cv.fillRect(x + 17, y + 14, 18, 3, rgb(240, 200, 130));
      cv.fillRect(x + 13, y + 20, 5, 8, rgb(34, 34, 40));
      cv.fillRect(x + 34, y + 20, 5, 8, rgb(34, 34, 40));
      break;
    case 3:  // a pan with a fried egg
      cv.fillRect(x, y, 52, 32, rgb(52, 54, 62));
      cv.fillRoundRect(x + 34, y + 13, 18, 6, 3, rgb(30, 30, 36));
      cv.fillCircle(x + 22, y + 16, 15, rgb(96, 96, 106));
      cv.fillCircle(x + 22, y + 16, 13, rgb(44, 44, 50));
      cv.fillEllipse(x + 21, y + 17, 9, 7, C_WHITE);
      cv.fillEllipse(x + 26, y + 13, 6, 5, C_WHITE);
      cv.fillCircle(x + 22, y + 16, 4, rgb(255, 200, 30));
      break;
    default:  // the power sign
      cv.fillRect(x, y, 52, 32, C_BLACK);
      cv.fillCircle(x + 26, y + 17, 11, C_RED);
      cv.fillCircle(x + 26, y + 17, 8, C_BLACK);
      cv.fillRect(x + 22, y + 3, 9, 12, C_BLACK);
      cv.fillRect(x + 24, y + 3, 5, 13, C_RED);
      break;
  }
  cv.clearClipRect();
  cv.drawRect(x - 1, y - 1, 54, 34, C_BLACK);
}

void drawMenu() {
  cv.fillRect(0, 0, W, H, C_BACK);
  cv.fillRect(0, 0, W, 34, C_PANEL);
  text("PICK A GAME", 160, 3, &fonts::Font4, C_YELLOW);
  text("in a game: hold A + B + C to come back here", 160, 25, &fonts::Font0, C_GREY);
  for (int i = 0; i < N_GAMES; i++) {
    int y = 37 + i * 36;
    bool on = i == sel, off = !GAMES[i].game;
    cv.fillRoundRect(6, y, 308, 34, 6, on ? (off ? C_RED : C_YELLOW) : C_PANEL);
    if (on && (frameNo / 8) % 2) cv.drawRoundRect(6, y, 308, 34, 6, C_WHITE);
    drawIcon(i, 11, y + 1);
    uint16_t tc = on ? (off ? C_WHITE : C_BLACK) : (off ? C_RED : C_WHITE);
    text(GAMES[i].name, 74, y + 2, &fonts::Font2, tc, textdatum_t::top_left);
    text(GAMES[i].blurb, 74, y + 21, &fonts::Font0, on ? (off ? C_WHITE : C_DARK) : C_GREY, textdatum_t::top_left);
    if (on) cv.fillTriangle(296, y + 9, 296, y + 25, 306, y + 17, off ? C_WHITE : C_BLACK);
  }
  cv.fillRect(0, 220, W, 20, C_PANEL);
  const char* hint[3] = {"UP", GAMES[sel].game ? "PLAY" : "POWER OFF", "DOWN"};
  for (int i = 0; i < 3; i++) {
    bool on = i == 1 && (frameNo / 8) % 2;
    cv.fillRoundRect(64 + i * 96 - 40, 222, 80, 16, 5, on ? C_YELLOW : C_DARK);
    text(hint[i], 64 + i * 96, 226, &fonts::Font0, on ? C_BLACK : C_WHITE);
  }
  cv.pushSprite(0, 0);
}

// Says goodbye and switches off. On USB power the M5Stack cannot cut its own power,
// so it sleeps instead; the red side button wakes it.
void powerOff() {
  cv.fillRect(0, 0, W, H, C_BLACK);
  text("Bye!", 160, 90, &fonts::Font4, C_YELLOW);
  text("Press the red button to turn on.", 160, 130, &fonts::Font2, C_GREY);
  cv.pushSprite(0, 0);
  M5.Speaker.tone(660, 120);
  delay(180);
  M5.Speaker.tone(440, 200);
  delay(1200);
  M5.Display.sleep();
  M5.Power.powerOff();
  esp_deep_sleep_start();  // only reached if the board could not power itself off
}

void startGame(int i) {
  if (!GAMES[i].game) { powerOff(); return; }
  menuPrefs.putUChar("sel", i);
  M5.Speaker.tone(880, 80);
  cv.fillRect(0, 0, W, H, C_BLACK);
  text(GAMES[i].name, 160, 104, &fonts::Font4, C_YELLOW);
  cv.pushSprite(0, 0);
  delay(350);
  GAMES[i].game->setup();
  running = GAMES[i].game;
}

// Going back to the menu restarts the M5, so every game starts fresh the next time.
void backToMenu() {
  if (running->save) running->save();
  M5.Speaker.tone(500, 100);
  cv.clearClipRect();
  cv.fillRect(0, 0, W, H, C_BLACK);
  text("Back to the menu...", 160, 108, &fonts::Font4, C_CYAN);
  cv.pushSprite(0, 0);
  delay(500);
  ESP.restart();
}

}  // namespace

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  Serial.printf("M5 ARCADE boot: board=%d imu=%d\n", (int)M5.getBoard(), (int)M5.Imu.isEnabled());
  M5.Speaker.setVolume(70);

  cv.setColorDepth(8);
  if (!cv.createSprite(W, H)) {
    M5.Display.setTextSize(2);
    M5.Display.print("Out of memory");
    while (true) delay(1000);
  }
  menuPrefs.begin("arcade", false);
  sel = menuPrefs.getUChar("sel", 0) % (N_GAMES - 1);  // start on the game played last
}

void loop() {
  if (running) {
    running->loop();  // the game reads the buttons itself
    bool all = M5.BtnA.isPressed() && M5.BtnB.isPressed() && M5.BtnC.isPressed();
    if (!all) comboT = 0;
    else if (comboT == 0) comboT = millis();
    else if (millis() - comboT > 1000) backToMenu();
    return;
  }

  frameNo++;
  M5.update();
  if (!armed) {
    armed = !M5.BtnA.isPressed() && !M5.BtnB.isPressed() && !M5.BtnC.isPressed();
  } else {
    if (M5.BtnA.wasPressed()) { sel = (sel + N_GAMES - 1) % N_GAMES; M5.Speaker.tone(600, 20); }
    if (M5.BtnC.wasPressed()) { sel = (sel + 1) % N_GAMES; M5.Speaker.tone(600, 20); }
    if (M5.BtnB.wasPressed()) { startGame(sel); return; }
  }
  drawMenu();
}
