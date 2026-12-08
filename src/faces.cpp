// M5 Faces: the GameBoy keypad, the ten RGB lights in the base, and standby mode.
//
// Keypad: a little chip at I2C address 0x08 sends one byte, one bit per key,
//         and a bit is 0 while its key is held down.
// Lights: ten SK6812 "NeoPixel" LEDs on pin 15, five on each side of the base.
// Standby: after a minute with no button pressed and the M5 lying still, the game
//         freezes, the picture switches off like an old TV, and a light show runs
//         until any button is pressed.

#include "common.h"
#include <Adafruit_NeoPixel.h>
#include <Preferences.h>

namespace pad {
m5::Button_Class Up, Down, Left, Right, A, B, Select, Start;
bool present = false;
}

#ifdef ARCADE_DEBUG
char dbgLine[700];           // test hook: a line for the game itself, sent as "g..." (see jalopy.cpp)
bool dbgLineReady = false;
#endif

namespace {

// Switches for hunting the speaker buzz: build with -DBUZZ_NO_LEDS, -DBUZZ_NO_PAD or
// -DBUZZ_NO_TILT to leave that piece of hardware alone. (BUZZ_NO_TILT only stops the standby's
// look at the motion sensor: the games that tilt still read it themselves.)
#ifdef BUZZ_NO_LEDS
const bool USE_LEDS = false;
#else
const bool USE_LEDS = true;
#endif
#ifdef BUZZ_NO_PAD
const bool USE_PAD = false;
#else
const bool USE_PAD = true;
#endif
#ifdef BUZZ_NO_TILT
const bool USE_TILT = false;
#else
const bool USE_TILT = true;
#endif

const uint8_t PAD_ADDR = 0x08;
const int LED_PIN = 15, N_LED = 10;
const uint32_t STANDBY_MS = 60000;   // this long with nothing happening = standby
const uint32_t DIM_MS = 300000;      // this long in standby = the screen dims
const int W = 320, H = 240;

Adafruit_NeoPixel strip(N_LED, LED_PIN, NEO_GRB + NEO_KHZ800);

m5::Button_Class* const PAD_BTN[8] = {&pad::Up, &pad::Down, &pad::Left, &pad::Right,
                                      &pad::A, &pad::B, &pad::Select, &pad::Start};
const int PAD_INT = 5;    // the keypad pulls this pin low when a key goes down or up
uint32_t padChangeT = 0;   // when the keypad's answer last changed
uint8_t padBits = 0;      // 1 = held, same order as PAD_BTN
uint8_t padHeld = 0;      // what the games see: the real keys plus the test hook's
uint8_t fakeBits = 0;     // test hook: a key pressed from the PC
int8_t fakeFrames = 0;
uint8_t fakeHold = 0;     // test hook: keys held down from the PC
uint32_t probeT = 0;
uint8_t padFails = 0;

uint32_t lastActive = 0;
float restX = 0, restY = 0, restZ = 0;  // how the M5 was lying the last time it moved
bool tiltWanted = true;   // the menu's GYROSCOPE setting: tilting the M5 steers

// ---------- speaker ----------
// Between sounds the speaker pin is left hanging loose, and the amplifier then turns
// whatever it picks up from the screen, the lights and the keypad into a buzz. So a
// moment after the last sound the speaker is switched off properly, which ties its pin
// to ground. The next sound switches it on again by itself.
void restSpeaker() {
  static uint32_t soundAt = 0;
  uint32_t now = millis();
  if (M5.Speaker.isPlaying()) { soundAt = now; return; }
  if (M5.Speaker.isRunning() && now - soundAt > 1500) M5.Speaker.end();
}

// ---------- keypad ----------
// Writes to the log which keys the games are about to see go down (+) or up (-):
// the keypad keys (with the test hook's) and the three buttons under the screen.
void logKeys(uint8_t bits, bool fromTest) {
  static const char* const NAME[11] = {"Up", "Down", "Left", "Right", "A", "B", "Select", "Start", "BtnA", "BtnB", "BtnC"};
  static uint16_t was = 0;
  uint16_t all = bits | (M5.BtnA.isPressed() << 8) | (M5.BtnB.isPressed() << 9) | (M5.BtnC.isPressed() << 10);
  if (all == was) return;
  char s[96];
  int n = 0;
  for (int i = 0; i < 11 && n < (int)sizeof(s) - 10; i++)
    if ((all ^ was) & (1 << i)) n += snprintf(s + n, sizeof(s) - n, " %s%c", NAME[i], (all >> i) & 1 ? '+' : '-');
  was = all;
  lg::add("key%s%s", s, fromTest ? " (test)" : "");
}

void readPad() {
  restSpeaker();  // here because every loop that waits or plays comes through readPad
  uint32_t now = millis();
  if (USE_PAD && !pad::present && now - probeT > 2000) {  // not there (yet): look for it now and then
    probeT = now;
    pad::present = M5.In_I2C.scanID(PAD_ADDR);
    padFails = 0;
  }
  // The keypad is asked for its keys on every frame. It used to be asked only when its
  // "something changed" wire (pin 5) went low, with a slow check every 0.4 s. But the wire
  // does not announce every change, so a key could look held for up to 0.4 s after it was
  // let go, and a second quick press of it was lost. The wire is only written to the log now.
  static bool wasPresent = false;
  if (pad::present != wasPresent) { wasPresent = pad::present; lg::add("pad %s", wasPresent ? "found" : "lost"); }
  if (pad::present) {
    bool wire = digitalRead(PAD_INT) == LOW;
    uint8_t b = 0xFF;
    bool ok = M5.In_I2C.start(PAD_ADDR, true, 100000) && M5.In_I2C.read(&b, 1, true);
    M5.In_I2C.stop();
    if (ok && b != 0x00) {
      uint8_t bits = (uint8_t)~b;
      if (padFails) lg::add("pad answers again after %d bad reads", padFails);
      // the raw answer, before anything acts on it; wire=1: the keypad announced it; gap: ms since the change before
      if (bits != padBits) lg::add("pad raw %02X>%02X wire=%d gap=%lu", padBits, bits, (int)wire, (unsigned long)(now - padChangeT));
      if (bits != padBits) padChangeT = now;
      padBits = bits;
      padFails = 0;
    } else {
      if (padFails == 0) lg::add("pad bad read ok=%d byte=%02X", (int)ok, b);
      if (++padFails > 20) { pad::present = false; padBits = 0; probeT = now; }  // unplugged
    }
  }
  uint8_t bits = padBits;
  if (fakeFrames > 0) {  // held for two frames, then let go for two
    if (fakeFrames > 2) bits |= fakeBits;
    fakeFrames--;
  }
  bits |= fakeHold;
  logKeys(bits, (fakeBits && fakeFrames > 0) || fakeHold);
  padHeld = bits;
  for (int i = 0; i < 8; i++) PAD_BTN[i]->setRawState(now, bits & (1 << i));
  lg::tick(!bits && !M5.BtnA.isPressed() && !M5.BtnB.isPressed() && !M5.BtnC.isPressed());
}

bool anyButton() {
  return padHeld || M5.BtnA.isPressed() || M5.BtnB.isPressed() || M5.BtnC.isPressed();
}

// true when the M5 has been tilted or shaken since the last look
bool moved() {
  if (!USE_TILT || !M5.Imu.isEnabled()) return false;
  static uint32_t lookT = 0;  // three looks a second are plenty, and keep the wires quiet
  if (millis() - lookT < 300) return false;
  lookT = millis();
  float x, y, z;
  M5.Imu.update();
  M5.Imu.getAccel(&x, &y, &z);
  if (fabsf(x - restX) + fabsf(y - restY) + fabsf(z - restZ) < 0.15f) return false;
  restX = x; restY = y; restZ = z;
  return true;
}

// ---------- lights ----------
leds::Theme curTheme = leds::T_STANDBY;
float lvlWant = 0, lvl = 0;
int tintN = 0;
float tintM[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};  // turns the colours round the rainbow, see leds::tint
float phase = 0;
uint8_t flR = 0, flG = 0, flB = 0;
uint32_t flashT = 0, ledT = 0, soundT = 0;
int ledMode = 0;         // 0 = animated, 1 = still (one picture per game, never changing), 2 = off
bool ledsDark = false;
uint8_t ledSent[N_LED * 3];  // the colours the lights are showing now
const uint32_t FLASH_MS = 350;
float spark[N_LED];

uint8_t u8(float v) { return (uint8_t)constrain((int)v, 0, 255); }

// The strip runs down one side of the base and back up the other,
// so both sides count 0..4 from the same end.
int along(int i) { return i < 5 ? i : 9 - i; }

// Lights that a game paints itself, see leds::own()
bool ownOn = false;
uint8_t ownCol[2][5][3];  // [left, right][top .. bottom]
int ownWiring = 0;

// Which light of the strip is on this side (0 = left, 1 = right), k from the top?
// As wired (0): the strip starts at the top right, runs down, and comes back up on the left.
// +1 = left and right the other way round, +2 = upside down, +4 = the left side does not come back up but starts at its top.
int ledAt(int side, int k) {
  if (ownWiring & 2) k = 4 - k;
  if (ownWiring & 1) side = 1 - side;
  return side ? k : (ownWiring & 4) ? 5 + k : 9 - k;
}

void showLeds() {
  if (!USE_LEDS) return;
  uint32_t now = millis();
  if (now - ledT < 50) return;  // 20 times a second is plenty
  float dt = (now - ledT) / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;
  ledT = now;
  if (ownOn && curTheme == leds::T_PAWS) {  // the game shows something secret here: no effects, no waiting
    ledsDark = false;
    for (int s = 0; s < 2; s++)
      for (int k = 0; k < 5; k++) strip.setPixelColor(ledAt(s, k), ownCol[s][k][0], ownCol[s][k][1], ownCol[s][k][2]);
    if (M5.Speaker.isPlaying() || memcmp(ledSent, strip.getPixels(), sizeof(ledSent)) == 0) return;
    memcpy(ledSent, strip.getPixels(), sizeof(ledSent));
    strip.show();
    return;
  }
  if (ledMode == 2) {  // off: switch them dark once, then leave the wire alone
    if (!ledsDark) { strip.clear(); strip.show(); ledsDark = true; }
    return;
  }
  ledsDark = false;
  const bool still = ledMode == 1;
  if (still) dt = 0;  // nothing moves, so the colours are sent once and never again
  lvl += (lvlWant - lvl) * 0.2f;
  if (still) lvl = 0.5f;

  float fl = 0;  // how much of the flash colour is left
  if (!still && flashT && now - flashT < FLASH_MS) fl = 1.0f - (now - flashT) / (float)FLASH_MS;

  for (int i = 0; i < N_LED; i++) {
    int k = along(i);
    float r = 0, g = 0, b = 0;
    spark[i] *= 0.88f;
    if (still) spark[i] = 0.5f;
    switch (curTheme) {
      case leds::T_COURIER: {  // deep space, twinkling stars, engine glow racing backwards
        if (!still && random(100) < 3) spark[i] = 1;
        float v = 0.5f + 0.5f * sinf(k * 1.3f - phase);
        r = spark[i] * 150;
        g = spark[i] * 150 + v * 150 * lvl;
        b = 30 + v * (60 + 165 * lvl) + spark[i] * 120;
        break;
      }
      case leds::T_JALOPY:    // amber warning lights, like a building site
      case leds::T_JALOPY3D: {  // green and yellow, like a race flag in the grass
        bool on = ((k + (int)phase) & 1) == 0;
        float v = on ? 0.45f + 0.55f * lvl : 0.06f;
        if (curTheme == leds::T_JALOPY) { r = 255 * v; g = 110 * v; }
        else if ((k + (int)(phase / 2)) % 3 == 0) { r = 255 * v; g = 200 * v; }
        else { r = 30 * v; g = 255 * v; }
        break;
      }
      case leds::T_PANIC: {  // a gas flame: red when low, yellow-white when roaring
        if (!still && random(100) < 35) spark[i] = random(40, 100) / 100.0f;
        float v = (0.25f + 0.75f * lvl) * (0.45f + 0.55f * spark[i]);
        r = 255 * v;
        g = (40 + 150 * lvl) * v * spark[i];
        b = lvl > 0.8f ? (lvl - 0.8f) * 400 * v * spark[i] : 0;
        break;
      }
      case leds::T_AI: {  // purple and cyan thoughts drifting along; they race while it thinks
        float v = 0.5f + 0.5f * sinf(k * 1.1f - phase);
        float w = 0.3f + 0.7f * lvl;
        r = 150 * (1 - v) * w + 20;
        g = 170 * v * w;
        b = (120 + 135 * v) * w + 30;
        break;
      }
      case leds::T_DASH: case leds::T_BRICKS: case leds::T_LANDER:
      case leds::T_FISHING: case leds::T_WORM: case leds::T_COPYCAT: case leds::T_TROLL: case leds::T_GRAVITY: case leds::T_BREAD:
      case leds::T_CATLANE: case leds::T_PAWS: {
        // the small games (and Catlane, sky blue, and Sneaky Paws): a light in the game's own colour runs along the base, faster when it gets busy
        static const uint8_t COL[11][3] = {{255, 120, 0}, {255, 40, 160}, {150, 170, 255},
                                           {0, 140, 255}, {60, 255, 40}, {190, 60, 255}, {255, 20, 10}, {0, 255, 190}, {255, 170, 60},
                                           {90, 200, 255}, {255, 60, 110}};
        const uint8_t* c = COL[curTheme - leds::T_DASH];
        float d = fmodf(phase - k + 500, 5.0f);
        float v = 0.12f + (d < 3 ? 1 - d / 3 : 0) * (0.4f + 0.6f * lvl);
        r = c[0] * v; g = c[1] * v; b = c[2] * v;
        break;
      }
      case leds::T_OFF: {  // slow red breathing
        r = 20 + 100 * (0.5f + 0.5f * sinf(phase));
        break;
      }
      default: {  // standby: a rainbow flowing round the base
        uint32_t c = strip.gamma32(strip.ColorHSV((uint16_t)(phase * 6000 + i * 6553)));
        float v = 0.55f + 0.45f * sinf(phase * 1.7f - i * 0.63f);
        if (perkCometLights()) {  // unlocked at level 5: a bright comet with a fading tail goes round
          float d = fmodf(phase * 2.2f - i + 1000, (float)N_LED);
          v = d < 5 ? 1 - d / 5 : 0.04f;
        }
        r = ((c >> 16) & 255) * v; g = ((c >> 8) & 255) * v; b = (c & 255) * v;
        break;
      }
    }
    if (tintN && curTheme != leds::T_STANDBY && curTheme != leds::T_OFF) {
      float r2 = r * tintM[0] + g * tintM[1] + b * tintM[2];
      float g2 = r * tintM[3] + g * tintM[4] + b * tintM[5];
      float b2 = r * tintM[6] + g * tintM[7] + b * tintM[8];
      r = r2; g = g2; b = b2;
    }
    r += (flR - r) * fl; g += (flG - g) * fl; b += (flB - b) * fl;
    strip.setPixelColor(i, u8(r), u8(g), u8(b));
  }
  switch (curTheme) {
    case leds::T_COURIER: phase += dt * (1.5f + 14 * lvl); break;
    case leds::T_JALOPY:
    case leds::T_JALOPY3D: phase += dt * (1.6f + 9 * lvl); break;
    case leds::T_AI: phase += dt * (1.2f + 12 * lvl); break;
    case leds::T_OFF: phase += dt * 2.2f; break;
    case leds::T_DASH: case leds::T_BRICKS: case leds::T_LANDER:
    case leds::T_FISHING: case leds::T_WORM: case leds::T_COPYCAT: case leds::T_TROLL: case leds::T_GRAVITY: case leds::T_BREAD:
    case leds::T_CATLANE: case leds::T_PAWS: phase += dt * (2 + 9 * lvl); break;
    default: phase += dt * 3; break;
  }
  if (phase > 60000) phase = 0;
  // Sending new colours to the lights makes the speaker crackle, so the lights
  // hold still while a sound is playing (and a moment longer, until it has faded).
  if (M5.Speaker.isPlaying()) soundT = now | 1;
  if (soundT && now - soundT < 80) return;
  // The speaker also picks up a buzz from the lights themselves: every time new colours
  // are sent, and the brighter they are. So only send when something really changed.
  if (memcmp(ledSent, strip.getPixels(), sizeof(ledSent)) == 0) return;
  memcpy(ledSent, strip.getPixels(), sizeof(ledSent));
  strip.show();
}

// ---------- the standby show ----------
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// a rainbow colour; hue goes round once from 0 to 65535, v is the brightness 0..1
uint16_t hue(uint32_t h, float v = 1) {
  uint32_t c = strip.ColorHSV((uint16_t)h);
  return rgb(u8(((c >> 16) & 255) * v), u8(((c >> 8) & 255) * v), u8((c & 255) * v));
}

struct WarpStar { float x, y, z; };
const int N_WARP = 80;
WarpStar warp[N_WARP];

void newWarp(WarpStar& s, bool anywhere) {
  s.x = random(-1000, 1001) / 1000.0f;
  s.y = random(-1000, 1001) / 1000.0f;
  s.z = anywhere ? random(100, 1000) / 1000.0f : 1.0f;
}

float logoX = 40, logoY = 30, logoVX = 52, logoVY = 37;
uint32_t logoHue = 0;

void fatLine(int x0, int y0, int x1, int y1, uint16_t c) {
  cv.drawLine(x0, y0, x1, y1, c);
  cv.drawLine(x0 + 1, y0, x1 + 1, y1, c);
  cv.drawLine(x0, y0 + 1, x1, y1 + 1, c);
}

// a spinning wire cube, s pixels from the middle to a corner
void drawCube(float t, float s, float spin, uint32_t hue0) {
  float a = t * 0.9f * spin, b = t * 0.63f * spin, c = t * 0.41f * spin;
  float ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b), cc = cosf(c), sc = sinf(c);
  int px[8], py[8];
  for (int i = 0; i < 8; i++) {
    float x = (i & 1) ? 1 : -1, y = (i & 2) ? 1 : -1, z = (i & 4) ? 1 : -1;
    float x1 = x * ca - z * sa, z1 = x * sa + z * ca;      // round the upright axis
    float y1 = y * cb - z1 * sb, z2 = y * sb + z1 * cb;    // tip it over
    float x2 = x1 * cc - y1 * sc, y2 = x1 * sc + y1 * cc;  // and roll it
    float p = 3.2f / (3.2f + z2);
    px[i] = W / 2 + (int)(x2 * s * p);
    py[i] = H / 2 + (int)(y2 * s * p);
  }
  int e = 0;
  for (int i = 0; i < 8; i++)
    for (int bit = 1; bit < 8; bit <<= 1)
      if (!(i & bit)) fatLine(px[i], py[i], px[i | bit], py[i | bit], hue(hue0 + (e++) * 5461));
}

void drawStandby(float t, float dt) {
  cv.clearClipRect();
  cv.fillRect(0, 0, W, H, 0);

  arcadeStars(t, dt);  // flying through rainbow stars

  // two cubes, one inside the other, turning opposite ways
  uint32_t h = (uint32_t)(t * 12000);
  drawCube(t, 46 + 6 * sinf(t * 2.1f), 1, h);
  drawCube(t, 20, -1.6f, h + 32768);
  if (perkPartyCats())  // unlocked at level 10: three little cats fly round it
    for (int i = 0; i < 3; i++) {
      float a = t * 0.9f + i * 2.094f;
      drawNeonCat(W / 2 + (int)(112 * cosf(a)), H / 2 + (int)(78 * sinf(a)), 9, t + i);
    }

  // the name bounces around and changes colour at every wall
  cv.setFont(&fonts::Font4);
  cv.setTextDatum(textdatum_t::top_left);
  int tw = cv.textWidth("CAT5 ARCADE"), th = 22;
  logoX += logoVX * dt; logoY += logoVY * dt;
  bool hit = false;
  if (logoX < 2) { logoX = 2; logoVX = -logoVX; hit = true; }
  if (logoX > W - tw - 2) { logoX = W - tw - 2; logoVX = -logoVX; hit = true; }
  if (logoY < 2) { logoY = 2; logoVY = -logoVY; hit = true; }
  if (logoY > H - th - 18) { logoY = H - th - 18; logoVY = -logoVY; hit = true; }
  if (hit) {
    logoHue += 9000 + random(12000);
    uint32_t c = strip.ColorHSV((uint16_t)logoHue);
    leds::flash((c >> 16) & 255, (c >> 8) & 255, c & 255);  // the lights blink in the new colour
  }
  cv.setTextColor(rgb(0, 0, 0));
  cv.drawString("CAT5 ARCADE", (int)logoX + 2, (int)logoY + 2);
  cv.setTextColor(hue(logoHue));
  cv.drawString("CAT5 ARCADE", (int)logoX, (int)logoY);

  if (fmodf(t, 1.6f) < 1.0f) {
    cv.setFont(&fonts::Font2);
    cv.setTextDatum(textdatum_t::top_center);
    cv.setTextColor(rgb(150, 150, 160));
    cv.drawString("press any button", W / 2, H - 18);
  }
  cv.pushSprite(0, 0);
}

#ifdef ARCADE_DEBUG
// test hook: 's' sends the screen buffer to the PC, 'z' starts standby,
// U D L R A B E(select) T(start) press a gamepad key, 'h' + one of those holds it down,
// 'u' + one of those lets it go again, 'g' + a line of text is handed to the game
bool debugKey() {
  if (fakeFrames > 0 || !Serial.available()) return false;
  int ch = Serial.read();
  if (lg::command(ch)) return false;
  const char* keys = "UDLRABET";
  if (ch == 'h' || ch == 'u') {
    uint32_t t0 = millis();
    while (!Serial.available() && millis() - t0 < 200) delay(1);
    int c2 = Serial.read();
    if (const char* k = c2 > 0 ? strchr(keys, c2) : nullptr) {
      if (ch == 'h') fakeHold |= 1 << (k - keys);
      else fakeHold &= ~(1 << (k - keys));
    } else if (ch == 'u') fakeHold = 0;  // "u" and anything else: let go of everything
    return false;
  }
  if (ch == 'g') {
    size_t n = Serial.readBytesUntil('\n', dbgLine, sizeof(dbgLine) - 1);
    dbgLine[n] = 0;
    dbgLineReady = true;
    return false;
  }
  if (const char* k = ch ? strchr(keys, ch) : nullptr) { fakeBits = 1 << (k - keys); fakeFrames = 4; return false; }
  if (ch == 's') {
    Serial.print("\nSHOT\n");
    Serial.write((const uint8_t*)cv.getBuffer(), W * H);
    Serial.flush();
    return false;
  }
  return ch == 'z';
}
#endif

// Like an old TV being switched off: the picture squashes into a bright line,
// the line shrinks to a dot, and the dot fades away.
void tvOff() {
  const bool lights = USE_LEDS && ledMode == 0;  // STILL and OFF lights stay as they are
  const uint16_t WHITE = rgb(255, 255, 255);
  for (int i = 0; i < N_LED; i++) strip.setPixelColor(i, 255, 255, 255);
  if (lights) strip.show();
  cv.clearClipRect();
  uint32_t t0 = millis();
  for (;;) {  // squash
    float p = (millis() - t0) / 420.0f;
    if (p >= 1) break;
    float zy = max(0.015f, 1 - p * (2 - p));
    int hh = (int)(H * zy) + 1, top = (H - hh) / 2;
    cv.pushRotateZoom(&M5.Display, W / 2, H / 2, 0, 1.0f, zy);
    M5.Display.fillRect(0, 0, W, top, 0);
    M5.Display.fillRect(0, top + hh, W, H - top - hh, 0);
    M5.Speaker.tone(1500 - 1150 * p, 40);
  }
  M5.Display.fillScreen(0);
  t0 = millis();
  for (;;) {  // the line pulls in from both ends
    float p = (millis() - t0) / 280.0f;
    if (p >= 1) break;
    int w = (int)(W * (1 - p) * (1 - p)) + 6;
    M5.Display.fillRect(0, H / 2 - 1, (W - w) / 2, 3, 0);
    M5.Display.fillRect((W + w) / 2, H / 2 - 1, (W - w) / 2 + 1, 3, 0);
    M5.Display.fillRect((W - w) / 2, H / 2 - 1, w, 3, WHITE);
    int lit = (int)(5 * (1 - p)) + 1;  // the lights go out one by one, from the ends
    for (int i = 0; i < N_LED; i++) {
      uint8_t v = along(i) < lit ? 255 : 0;
      strip.setPixelColor(i, v, v, v);
    }
    if (lights) strip.show();
    delay(15);
  }
  t0 = millis();
  for (;;) {  // the dot glows and dies
    float p = (millis() - t0) / 450.0f;
    if (p >= 1) break;
    uint8_t v = (uint8_t)(255 * (1 - p));
    M5.Display.fillRect(W / 2 - 8, H / 2 - 8, 17, 17, 0);
    M5.Display.fillCircle(W / 2, H / 2, (int)(6 * (1 - p)) + 1, rgb(v, v, v));
    for (int i = 0; i < N_LED; i++) strip.setPixelColor(i, along(i) == 0 ? v / 2 : 0, 0, along(i) == 0 ? v : 0);
    if (lights) strip.show();
    delay(15);
  }
  M5.Display.fillScreen(0);
  strip.clear();
  if (lights) strip.show();
  delay(250);
}

void releaseAll() {  // wait until every button is let go, so the game does not see the press
  do {
    delay(10); M5.update(); readPad(); showLeds();
#ifdef ARCADE_DEBUG
    debugKey();  // a test that holds a key ("h") must still be able to let it go ("u"): without this
                 // the M5 waited here for ever, deaf to the PC
#endif
  } while (anyButton());
  M5.update();
  readPad();
}

}  // namespace

// ---------- for the menu and the games ----------
namespace leds {
Theme theme(Theme t) {
  Theme was = curTheme;
  if (t == curTheme) return was;
  curTheme = t;
  for (auto& s : spark) s = 0;
  return was;
}
void level(float v) { lvlWant = constrain(v, 0.0f, 1.0f); }
void tint(int n) {
  if (n < 0) n = 0;
  if (n == tintN) return;
  tintN = n;
  // 25 degrees round the colour wheel for every level: after 14 levels it has gone all the way round
  float a = n * 25 * 0.0174533f, c = cosf(a), s = sinf(a) * 0.57735f, k = (1 - c) / 3;
  float m[9] = {c + k, k - s, k + s, k + s, c + k, k - s, k - s, k + s, c + k};
  memcpy(tintM, m, sizeof(m));
}
void flash(uint8_t r, uint8_t g, uint8_t b) { flR = r; flG = g; flB = b; flashT = millis() | 1; }
void off() { if (USE_LEDS) { strip.clear(); strip.show(); } }
void mode(int m) {
  ledMode = m;
  memset(ledSent, 0xEE, sizeof(ledSent));  // whatever comes next gets sent, even if it looks the same
}
void own(bool on) { ownOn = on; memset(ownCol, 0, sizeof(ownCol)); }
void paint(int side, int k, uint8_t r, uint8_t g, uint8_t b) {
  uint8_t* c = ownCol[side & 1][constrain(k, 0, 4)];
  c[0] = r; c[1] = g; c[2] = b;
}
void wiring(int w) { ownWiring = w & 7; }
#ifdef ARCADE_DEBUG
void print() {
  Serial.print("LEDS painted, top to bottom:");
  for (int s = 0; s < 2; s++) {
    Serial.print(s ? "  right" : " left");
    for (int k = 0; k < 5; k++) Serial.printf(" %02X%02X%02X", ownCol[s][k][0], ownCol[s][k][1], ownCol[s][k][2]);
  }
  Serial.print("\nLEDS sent, GRB, 0 to 9:");
  for (int i = 0; i < N_LED; i++) Serial.printf(" %02X%02X%02X", ledSent[i * 3], ledSent[i * 3 + 1], ledSent[i * 3 + 2]);
  Serial.println();
}
#endif
}

// ---------- the GYROSCOPE setting ----------
// Kept in the menu's own save space ("arcade"), in a key of its own. No key yet = on.
// Standby does not look at it: moving the M5 still counts as "somebody is here".
void arcadeTiltBegin() {
  Preferences p;
  p.begin("arcade", false);
  tiltWanted = p.getUChar("tilt", 1) != 0;
  p.end();
  lg::add("tilt steering=%d (saved)", (int)tiltWanted);
}

void arcadeTiltSet(bool on) {
  if (on == tiltWanted) return;
  tiltWanted = on;
  Preferences p;
  p.begin("arcade", false);
  bool kept = p.putUChar("tilt", on ? 1 : 0) > 0;
  p.end();
  lg::add("tilt steering=%d%s", (int)on, kept ? "" : " (NOT saved)");
}

bool arcadeTiltWanted() { return tiltWanted; }

bool arcadeTilt() { return tiltWanted || !pad::present; }

bool arcadePoll() {
  M5.update();
  readPad();
  showLeds();
  return anyButton();
}

void arcadeWaitRelease() { releaseAll(); }

uint16_t arcadeHue(uint32_t h, float v) { return hue(h, v); }

void arcadeStars(float t, float dt) {
  for (int i = 0; i < N_WARP; i++) {
    WarpStar& s = warp[i];
    s.z -= dt * 0.55f;
    float zOld = s.z + 0.05f + 0.1f * s.z;  // the tail of the streak
    if (s.z < 0.06f) { newWarp(s, false); continue; }
    int x0 = W / 2 + (int)(s.x / zOld * 170), y0 = H / 2 + (int)(s.y / zOld * 130);
    int x1 = W / 2 + (int)(s.x / s.z * 170), y1 = H / 2 + (int)(s.y / s.z * 130);
    if (x1 < 0 || x1 >= W || y1 < 0 || y1 >= H) { newWarp(s, false); continue; }
    cv.drawLine(x0, y0, x1, y1, hue(i * 2111 + (uint32_t)(t * 9000), min(1.0f, 1.5f - s.z)));
  }
}

void drawNeonCat(int cx, int cy, float s, float t) {
  // the outline: cheek, ear tip, ear, across the head, other ear, down round the chin
  static const float P[11][2] = {{-0.9f, -0.25f}, {-0.95f, -1.0f}, {-0.38f, -0.62f}, {0.38f, -0.62f},
                                 {0.95f, -1.0f},  {0.9f, -0.25f},  {1.0f, 0.3f},     {0.62f, 0.82f},
                                 {0, 1.0f},       {-0.62f, 0.82f}, {-1.0f, 0.3f}};
  uint32_t h0 = (uint32_t)(t * 12000);
  bool fat = s >= 16;
  for (int i = 0; i < 11; i++) {
    int j = (i + 1) % 11;
    int x0 = cx + (int)(P[i][0] * s), y0 = cy + (int)(P[i][1] * s), x1 = cx + (int)(P[j][0] * s), y1 = cy + (int)(P[j][1] * s);
    uint16_t c = hue(h0 + i * 5957);
    if (fat) fatLine(x0, y0, x1, y1, c); else cv.drawLine(x0, y0, x1, y1, c);
  }
  // glowing eyes with slit pupils; they blink now and then
  int ex = (int)(s * 0.42f), ey = cy - (int)(s * 0.02f);
  int rx = max(1, (int)(s * 0.2f)), ry = max(1, (int)(s * 0.17f));
  bool blink = fmodf(t, 4.0f) < 0.15f;
  for (int k = -1; k <= 1; k += 2) {
    if (blink) { cv.drawFastHLine(cx + k * ex - rx, ey, rx * 2 + 1, hue(h0 + 30000)); continue; }
    cv.fillEllipse(cx + k * ex, ey, rx, ry, hue(h0 + 30000));
    int pw = max(1, (int)(s * 0.06f));
    cv.fillRect(cx + k * ex - pw / 2, ey - ry + 1, pw, ry * 2 - 1, 0);
  }
  // nose and mouth
  int ny = cy + (int)(s * 0.36f), nw = max(1, (int)(s * 0.1f));
  cv.fillTriangle(cx - nw, ny, cx + nw, ny, cx, ny + nw, rgb(255, 120, 180));
  if (s >= 14) {
    cv.drawLine(cx, ny + nw, cx - (int)(s * 0.2f), ny + (int)(s * 0.24f), hue(h0 + 20000));
    cv.drawLine(cx, ny + nw, cx + (int)(s * 0.2f), ny + (int)(s * 0.24f), hue(h0 + 20000));
  }
  // whiskers stick out past the cheeks
  if (s >= 9)
    for (int k = -1; k <= 1; k += 2) {
      int wx = cx + k * (int)(s * 0.55f), wy = cy + (int)(s * 0.45f);
      cv.drawLine(wx, wy, cx + k * (int)(s * 1.4f), wy - (int)(s * 0.14f), hue(h0 + 45000));
      cv.drawLine(wx, wy, cx + k * (int)(s * 1.4f), wy + (int)(s * 0.16f), hue(h0 + 50000));
    }
}

void arcadeBegin() {
  if (USE_LEDS) {
    strip.begin();
    strip.setBrightness(22);  // kept low on purpose: bright lights make the speaker buzz
    strip.clear();
    strip.show();
  }
  for (auto b : PAD_BTN) b->setHoldThresh(600);
  if (USE_PAD) pinMode(PAD_INT, INPUT_PULLUP);
  pad::present = USE_PAD && M5.In_I2C.scanID(PAD_ADDR);
  probeT = lastActive = millis();
  for (auto& s : warp) newWarp(s, true);
  Serial.printf("faces: gamepad=%d\n", (int)pad::present);
  lg::add("faces gamepad=%d wire=%d", (int)pad::present, USE_PAD ? (int)(digitalRead(PAD_INT) == LOW) : -1);
}

void arcadeStandby() {
  leds::Theme wasTheme = curTheme;
  float wasLevel = lvlWant;
  uint8_t wasBright = M5.Display.getBrightness();
  releaseAll();
  lg::add("standby on");
  tvOff();
  leds::theme(leds::T_STANDBY);
  uint32_t t0 = millis(), last = t0;
  bool dimmed = false;
  for (;;) {
    uint32_t now = millis();
    float dt = min((now - last) / 1000.0f, 0.05f);
    last = now;
    M5.update();
    readPad();
    if (anyButton()) break;
#ifdef ARCADE_DEBUG
    if (debugKey()) break;
#endif
    if (!dimmed && now - t0 > DIM_MS) { dimmed = true; M5.Display.setBrightness(40); }
    drawStandby((now - t0) / 1000.0f, dt);
    showLeds();
  }
  M5.Display.setBrightness(wasBright);
  lg::add("standby off");
  M5.Speaker.tone(880, 40);
  flashT = 0;
  leds::theme(wasTheme);
  leds::level(wasLevel);
  releaseAll();
  moved();
  lastActive = millis();
}

// A plane in the air, or a robot showing a flight: nobody presses a key, and still it is not standby time.
// (It does not count as playing time: that still needs a key or a move.)
uint32_t awakeT = 0;
void arcadeAwake() { awakeT = millis(); }

void arcadeUpdate() {
  M5.update();
  readPad();
  uint32_t now = millis();
  profileTick(now - lastActive < 15000);  // only time spent really playing counts
  if (anyButton() || moved()) lastActive = now;
  else if (now - lastActive > STANDBY_MS && now - awakeT > STANDBY_MS) arcadeStandby();
#ifdef ARCADE_DEBUG
  if (debugKey()) arcadeStandby();
#endif
  showLeds();
}
