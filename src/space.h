// JUNK JALOPY - space ships: flying in zero gravity, and what space looks like. Only in the 2D game.
// This file is included inside namespace jalopy. The physics is in sim.h (theme 3), the levels are in
// space_levels.h (written by tools/jalopy_space.py).
//
// Every direction needs its own engine: GO UP, GO DOWN, GO LEFT, GO RIGHT. Nothing slows a ship down
// up there, so you brake with the engine that pushes the other way.
// The engines need a FUEL TANK, a PUMP that touches it, a REACTOR for the pump and a COOLER for the reactor. ARMOR stops
// the stones of a storm, a SHIELD holds off a laser. The first levels do without some of these: a level only asks for
// the parts it has in its list (Sim::buildShip() in sim.h).
// A TURRET shoots asteroids by itself, a FIX BOT mends the hull, a SOLAR panel helps the reactor: from S11 on.
// Gamepad: the arrows fire the engines, B brakes with the engines you have.
// Without it: C = right, A = left, and tipping the M5 towards you / away from you = up / down.

float tipRef = 0;       // how the M5 was held at the start (only without the gamepad)
bool tipFly = false;    // tipping flies up and down
uint8_t noEngine = 0;   // directions we already said "no engine" about
int shipGas = 0, shipLift = 0;  // what the engines do now, for the flames

// the engine that pushes that way (a part number, P_GOUP ...): 0 = none, 1 = its flame is blocked, 2 = it works
int shipHas(uint8_t p) {
  int best = 0;
  for (int i = 0; i < sim.n; i++)
    if (sim.type[i] == p) best = max(best, sim.special[i] ? 2 : 1);
  return best;
}

// Looks at the ship in the garage: what is missing so that its engines burn at all? nullptr = nothing.
// (It builds the ship in `sim`, which nobody else uses in the garage.)
const char* shipMissing() {
  labelParts();
  sim.build(grids[level], partLabel, mainLabel, &L(), 0, 0);
  int engines = 0, pumps = 0;
  for (int i = 0; i < sim.n; i++) {
    if (isThruster(sim.type[i])) engines++;
    if (sim.type[i] == P_PUMP) pumps++;
  }
  if (!engines) return nullptr;
  if (sim.needTank && sim.tankMax <= 0) return "Engines need a FUEL TANK!";
  if (sim.needPump && !pumps) return "It needs a PUMP for the fuel!";
  if (sim.needPump && sim.flow <= 0) return "The PUMP must touch a TANK!";
  if (sim.needReactor && sim.power <= 0) return "The PUMP needs a REACTOR!";
  return nullptr;
}

// the line under the ship in the garage: what it needs, green = there, red = not there or not working
void drawShipList(int x, int y) {
  shipMissing();
  const uint32_t has = L().allowed;  // not sim.need...: those are only set once there is a ship
  const bool ship = sim.n > 0;
  const uint16_t no = (frameNo / 10) % 2 ? C_RED : rgb(255, 130, 120);
  auto item = [&](const char* s, bool ok, uint16_t bad) {
    text(s, x, y, &fonts::Font0, ok ? C_GREEN : bad, textdatum_t::top_left);
    x += (strlen(s) + 1) * 6;
  };
  if (has & PBIT(P_TANK)) item("TANK", ship && sim.tankMax > 0, no);
  if (has & PBIT(P_PUMP)) item("PUMP", ship && sim.flow > 0, no);
  if (has & PBIT(P_REACTOR)) {
    bool there = false;
    for (int i = 0; i < sim.n; i++) there |= sim.type[i] == P_REACTOR;
    item("REACTOR", there, no);
  }
  if (has & PBIT(P_COOLER)) item("COOL", ship && sim.cool > 0, C_ORANGE);  // it flies without, but not for long
}

uint8_t warned = 0;  // what was already said in this flight
float heardShot = -9;  // the last shot that made its sound

void startSpace() {
  shipGas = shipLift = 0;
  noEngine = 0;
  warned = 0;
  heardShot = -9;
  tipFly = !pad::present && M5.Imu.isEnabled();
  if (tipFly) tipRef = pitchDeg();
  for (int i = 0; i < sim.n; i++)
    if (isThruster(sim.type[i]) && !sim.special[i]) { msg = "An engine's flame is blocked!"; msgT = 3.5f; return; }
  for (int i = 0; i < sim.n; i++) {
    if (sim.type[i] == P_TURRET && !sim.special[i]) { msg = "A TURRET's barrel is blocked!"; msgT = 3.5f; return; }
    if (sim.type[i] == P_SOLAR && !sim.special[i]) { msg = "A SOLAR panel is in the dark!"; msgT = 3.5f; return; }
  }
  // can the pumps feed every engine that may burn at the same time?
  float most[4] = {0, 0, 0, 0};
  bool loosePump = false, looseCooler = false;
  for (int i = 0; i < sim.n; i++) {
    if (isThruster(sim.type[i])) most[sim.type[i] - P_GOUP] += pMul[sim.type[i]];
    if (sim.type[i] == P_PUMP && !sim.special[i]) loosePump = true;
    if (sim.type[i] == P_COOLER && !sim.special[i]) looseCooler = true;
  }
  const char* why = loosePump ? "A PUMP must touch a TANK!" : looseCooler ? "COOLERS must touch a REACTOR!"
                  : sim.power < 1 ? "Too much for one REACTOR!"
                  : sim.needPump && max(most[0], most[1]) + max(most[2], most[3]) > sim.flow * sim.power + 0.01f ? "Weak: it needs more PUMPS!" : nullptr;
  if (why) { msg = why; msgT = 3.5f; }
}

// says it once when something goes wrong on the way, and makes the sound of the turrets
void shipWarnings() {
  if (sim.lastShot != heardShot && sim.shotAt >= 0) {
    heardShot = sim.lastShot;
    bool broke = sim.rockGone(sim.shotAt);
    M5.Speaker.tone(broke ? 160 : 1500, broke ? 120 : 25);
    if (broke) {
      leds::flash(255, 150, 40);
      lg::add("jalopy space turret broke rock %d at x=%d", sim.shotAt, L().things[sim.shotAt].x);
    }
  }
  auto warn = [&](int bit, bool now, const char* s) {
    if (!now || (warned & bit)) return;
    warned |= bit;
    say(s, 300);
    leds::flash(255, 80, 0);
    lg::add("jalopy space warn: %s", s);
  };
  if (!sim.hot) warned &= ~4;  // this one can happen again
  if (sim.needTank) {
    warn(1, sim.tank < sim.tankMax * 0.25f && sim.tank > 0, "Only a little fuel left!");
    warn(2, sim.tank <= 0, "OUT OF FUEL!");
  }
  warn(4, sim.hot, "REACTOR TOO HOT! Wait...");
  warn(8, sim.hull < 0.97f, "Stones! Where is the ARMOR?");
}

// reads the keys: gas = left / right, lift = up / down
void readShip(float& gas, float& lift) {
  bool r = M5.BtnC.isPressed() || pad::Right.isPressed(), l = M5.BtnA.isPressed() || pad::Left.isPressed();
  bool u = pad::Up.isPressed(), d = pad::Down.isPressed();
  if (tipFly && !pad::present) {
    float tip = pitchDeg() - tipRef;  // + = tipped towards you
    if (tip > 180) tip -= 360;
    if (tip < -180) tip += 360;
    if (tip > 9) u = true;
    if (tip < -9) d = true;
  }
  gas = (r ? 1.0f : 0.0f) - (l ? 1.0f : 0.0f);
  lift = (u ? 1.0f : 0.0f) - (d ? 1.0f : 0.0f);
  // an arrow without an engine: say it once for every direction
  static const char* const why[4] = {"No engine goes UP!", "No engine goes DOWN!", "No engine goes LEFT!", "No engine goes RIGHT!"};
  static const char* const shut[4] = {"GO UP is blocked!", "GO DOWN is blocked!", "GO LEFT is blocked!", "GO RIGHT is blocked!"};
  const bool want[4] = {lift > 0, lift < 0, gas < 0, gas > 0};
  for (int k = 0; k < 4; k++)
    if (want[k] && !(noEngine & (1 << k)) && shipHas(P_GOUP + k) < 2) {
      noEngine |= 1 << k;
      say(shipHas(P_GOUP + k) ? shut[k] : why[k]);
      lg::add("jalopy space no engine dir=%d", k);
    }
  if (pad::B.isPressed()) {  // brake: whatever engine pushes against the way it drifts
    if (gas == 0) gas = sim.vx > 5 ? -1.0f : sim.vx < -5 ? 1.0f : 0.0f;
    if (lift == 0) lift = sim.vy < -5 ? -1.0f : sim.vy > 5 ? 1.0f : 0.0f;
  }
  shipGas = (int)gas;
  shipLift = (int)lift;
}

bool shipBurns(const Sim& b, int i) {
  if (!b.special[i] || (b.needTank && b.tank <= 0) || (b.needPump && (b.hot || b.flow * b.power <= 0))) return false;
  switch (b.type[i]) {
    case P_GOUP: return shipLift > 0;
    case P_GODOWN: return shipLift < 0;
    case P_GOLEFT: return shipGas < 0;
    case P_GORIGHT: return shipGas > 0;
  }
  return false;
}

bool pumpRuns(const Sim& b, int i) {
  return b.special[i] && (shipGas || shipLift) && !b.hot && b.tank > 0 && b.power > 0;
}

const char* doomText(uint8_t d) {
  return d == D_DRY ? "Out of fuel! Take more tanks." : d == D_STORM ? "The stones broke the hull!"
         : d == D_LASER ? "Zapped by a laser!" : d == D_HOLE ? "Eaten by a black hole!" : "Bumped too hard! The hull broke.";
}

// ---------- the picture ----------
static const uint16_t S_SKY = rgb(8, 4, 28), S_ROCK = rgb(78, 60, 110), S_EDGE = rgb(160, 130, 210);
static const uint16_t S_STEEL = rgb(120, 130, 150), S_STEELD = rgb(60, 66, 84);

// a steel box, cut off at the edges of the picture
void steelBox(int x0, int y0, int x1, int y1) {
  int a = max(x0, 0), b = min(x1, W), c = max(y0, 20), d = min(y1, 220);
  if (b <= a || d <= c) return;
  cv.fillRect(a, c, b - a, d - c, S_STEELD);
  a = max(x0 + 2, 0); b = min(x1 - 2, W); c = max(y0 + 2, 20); d = min(y1 - 2, 220);
  if (b > a && d > c) cv.fillRect(a, c, b - a, d - c, S_STEEL);
}

void drawThing(const Thing& g) {
  float reach = g.kind == T_SLAB || g.kind == T_STORM ? g.a : g.kind == T_GATE ? g.b : g.kind == T_LASER ? 10 : g.a;
  int x = (int)floorf(g.x - camX), y = (int)floorf(g.y + sim.thingOff(g) - camY);
  if (x + reach < -5 || x - reach > W + 5) return;
  switch (g.kind) {
    case T_GATE: {
      int x0 = x - g.b / 2, up = y - g.a, dn = y + g.a;
      steelBox(x0, -10, x0 + g.b, up);
      steelBox(x0, dn, x0 + g.b, 240);
      for (int k = 0; k < g.b; k += 4) {  // black and yellow at the edges of the gap
        uint16_t col = (k / 4) % 2 ? C_BLACK : C_YELLOW;
        int w = min(4, g.b - k);
        cv.fillRect(x0 + k, up - 6, w, 6, col);
        cv.fillRect(x0 + k, dn, w, 6, col);
      }
      break;
    }
    case T_ROCK:
      if (y + g.a < 15 || y - g.a > 225) return;
      cv.fillCircle(x, y, g.a, rgb(90, 74, 66));
      cv.fillCircle(x - g.a / 10, y - g.a / 10, g.a * 9 / 10, rgb(140, 116, 100));
      cv.fillCircle(x - g.a / 3, y - g.a / 4, max(1, g.a / 5), rgb(90, 74, 66));
      cv.fillCircle(x + g.a / 3, y + g.a / 5, max(1, g.a / 4), rgb(90, 74, 66));
      cv.fillCircle(x - g.a / 5, y + g.a / 2, max(1, g.a / 7), rgb(90, 74, 66));
      if (int k = &g - sim.lv->things; k < MAX_SHOT)  // a glowing crack for every hit
        for (int q = 0; q < rockHits[k]; q++) {
          float a = q * 2.4f + k, c = cosf(a) * g.a, s = sinf(a) * g.a;
          cv.drawLine(x + c * 0.15f, y + s * 0.15f, x + c * 0.5f - s * 0.15f, y + s * 0.5f + c * 0.15f, C_YELLOW);
          cv.drawLine(x + c * 0.5f - s * 0.15f, y + s * 0.5f + c * 0.15f, x + c * 0.92f, y + s * 0.92f, C_ORANGE);
        }
      break;
    case T_SLAB:
      steelBox(x, y, x + g.a, y + g.b);
      for (int k = 10; k < g.a - 4; k += 24)  // rivets
        if (x + k > 0 && x + k < W) { cv.fillRect(x + k, y + 4, 2, 2, S_STEELD); cv.fillRect(x + k, y + g.b - 6, 2, 2, S_STEELD); }
      break;
    case T_LASER: {
      float at = sim.laserAt(g);
      int y1 = y + g.a;
      if (g.b) {  // never off: a wide purple curtain
        cv.fillRect(x - 5, y, 11, g.a, rgb(110, 0, 150));
        cv.fillRect(x - 3, y, 7, g.a, rgb(220, 40, 255));
        for (int k = (frameNo * 3) % 16 - 16; k < g.a; k += 16)
          if (k >= 0) cv.fillRect(x - 1, y + k, 3, min(8, g.a - k), C_WHITE);
      } else if (at < 0.5f) {
        cv.fillRect(x - 3, y, 7, g.a, rgb(160, 0, 30));
        cv.fillRect(x - 1, y, 3, g.a, frameNo & 1 ? C_WHITE : rgb(255, 150, 150));
      } else if (at > 0.8f && (frameNo / 2) % 2) {  // it comes back in a moment
        for (int k = 0; k < g.a; k += 8) cv.fillRect(x, y + k, 1, 4, C_RED);
      }
      uint16_t lamp = at < 0.5f ? C_RED : at > 0.8f ? C_YELLOW : C_GREEN;
      for (int e = 0; e < 2; e++) {
        int ey = e ? y1 - 4 : y - 4;
        cv.fillRect(x - 7, ey, 15, 9, S_STEELD);
        cv.fillRect(x - 3, ey + 2, 7, 5, lamp);
      }
      break;
    }
    case T_STORM: {  // stones with tails, flying to the left
      int n = min(120, g.a / 5);
      for (int k = 0; k < n; k++) {
        int way = g.a + 40, fast = 150 + (k * 37) % 90;
        int px = x + g.a - (int)fmodf(stateT * fast + k * 131.0f, (float)way), py = y + (k * 71) % g.b;
        if (px < x || px > W || px < -20 || py < 20 || py > 218) continue;
        int big = 2 + k % 4;
        cv.drawFastHLine(px + big, py + big / 2, 8 + k % 7, rgb(120, 90, 70));
        cv.fillRect(px, py, big, big, k % 2 ? rgb(200, 170, 140) : rgb(160, 130, 110));
      }
      break;
    }
    case T_HOLE: {
      for (int k = 0; k < 3; k++) {  // rings that shrink: that is the way everything goes
        float f = 1 - fmodf(stateT * 0.5f + k / 3.0f, 1.0f);
        cv.drawCircle(x, y, (int)(HOLE_CORE + (g.a - HOLE_CORE) * f), f > 0.6f ? rgb(60, 30, 110) : rgb(120, 60, 200));
      }
      cv.fillCircle(x, y, (int)HOLE_CORE + 4, rgb(255, 150, 40));
      cv.fillCircle(x, y, (int)HOLE_CORE + 1, rgb(255, 230, 120));
      cv.fillCircle(x, y, (int)HOLE_CORE - 1, C_BLACK);
      break;
    }
  }
}

void drawSpace() {
  cv.fillRect(0, 0, W, 220, S_SKY);
  for (int i = 0; i < 60; i++) {  // stars, the near ones move faster
    float k = i % 3 == 0 ? 0.25f : 0.1f;
    int sx = (int)(i * 53 - camX * k) % 330, sy = (int)(i * 37 - camY * k) % 210;
    if (sx < 0) sx += 330;
    if (sy < 0) sy += 210;
    if (i % 3 == 0) cv.fillRect(sx, sy + 15, 2, 2, C_WHITE);
    else cv.drawPixel(sx, sy + 15, C_GREY);
  }
  int px = 230 - (int)(camX * 0.03f), py = 80 - (int)(camY * 0.03f);  // a planet with a ring
  cv.fillCircle(px, py, 20, rgb(200, 110, 60));
  cv.fillCircle(px - 4, py - 5, 13, rgb(230, 150, 90));
  cv.drawEllipse(px, py, 34, 7, rgb(220, 200, 150));
  if (sim.lv->wind != 0)  // the solar wind
    for (int i = 0; i < 7; i++) {
      float ph = fmodf(stateT * sim.lv->wind * 0.8f + i * 97, 380.0f);
      if (ph < 0) ph += 380;
      cv.drawFastHLine((int)ph - 30, 34 + i * 26, 26, C_YELLOW);
    }
  // the finish: a curtain of light
  int fx = (int)(sim.lv->flag * SEG - camX);
  if (fx > -20 && fx < W + 10)
    for (int y = 20; y < 220; y += 8)
      for (int k = 0; k < 2; k++)
        cv.fillRect(fx + k * 8, y, 8, 8, ((y / 8) + k + frameNo / 4) % 2 ? C_GREEN : C_WHITE);
  for (int k = 0; k < sim.lv->nThings; k++)
    if (sim.lv->things[k].kind != T_LASER && !sim.rockGone(k)) drawThing(sim.lv->things[k]);
  for (int k = 0; k < sim.lv->nThings; k++)
    if (sim.lv->things[k].kind == T_LASER) drawThing(sim.lv->things[k]);
  // the rock above and below, two pixels at a time
  for (int sx = 0; sx < W; sx += 2) {
    float wx = camX + sx;
    int gy = (int)(sim.groundY(wx) - camY), ty = (int)(sim.topY(wx) - camY);
    if (gy < 220) {
      int a = max(gy, 0);
      cv.fillRect(sx, a, 2, 220 - a, S_ROCK);
      if (gy >= 0) cv.fillRect(sx, gy, 2, 4, S_EDGE);
    }
    if (ty > 0) {
      int b = min(ty, 220);
      cv.fillRect(sx, 0, 2, b, S_ROCK);
      if (ty <= 220) cv.fillRect(sx, max(ty - 4, 0), 2, min(ty, 4), S_EDGE);
    }
  }
}

// The bars at the top left: how fast it is (in the red a bump breaks the ship; blocks and armor take more), and the
// fuel, the heat of the reactor, the shield and the hull when they matter.
void drawShipBars() {
  int y = 26;
  auto bar = [&](const char* name, float f, uint16_t col) {
    cv.fillRect(6, y, 64, 8, C_BLACK);
    cv.fillRect(7, y + 1, (int)(62 * constrain(f, 0.0f, 1.0f)), 6, col);
    text(name, 74, y, &fonts::Font0, C_WHITE, textdatum_t::top_left);
    y += 11;
  };
  float v = sqrtf(sim.vx * sim.vx + sim.vy * sim.vy);
  bar("SPEED", v / 190.0f, v < HULL_PART * 0.7f ? C_GREEN : v < HULL_PART ? C_YELLOW : C_RED);
  cv.drawFastVLine(7 + (int)(62 * HULL_PART / 190), 25, 10, C_WHITE);
  bool blink = (frameNo / 4) % 2;
  if (sim.needTank) {
    float f = sim.tankMax > 0 ? sim.tank / sim.tankMax : 0;
    bar("FUEL", f, f > 0.25f ? C_ORANGE : blink ? C_RED : C_YELLOW);
  }
  if (sim.needReactor) bar("HEAT", sim.heat, sim.hot ? (blink ? C_RED : C_WHITE) : sim.heat > 0.7f ? C_RED : C_YELLOW);
  if (sim.shieldMax > 0) bar("SHIELD", sim.shield, rgb(60, 220, 255));
  if (sim.hull < 1) bar("HULL", sim.hull, sim.hull < 0.4f && blink ? C_WHITE : C_RED);
}

// the last shot of the turrets: a bright line to the asteroid, and the pieces when it breaks
void drawShots() {
  float ago = sim.t - sim.lastShot;
  if (sim.shotAt < 0 || ago > 0.35f) return;
  const Thing& g = L().things[sim.shotAt];
  int gx = (int)(g.x - camX), gy = (int)(g.y + sim.thingOff(g) - camY);
  if (ago < 0.1f)
    for (int i = 0; i < sim.n; i++) {
      if (sim.type[i] != P_TURRET || !sim.special[i]) continue;
      int x = (int)(sim.x + sim.lx[i] - camX) + 8, y = (int)(sim.y + sim.ly[i] - camY);
      float dx = gx - x, dy = gy - y, d = sqrtf(dx * dx + dy * dy), f = d > g.a ? (d - g.a) / d : 0;
      int ex = x + (int)(dx * f), ey = y + (int)(dy * f);  // where it hits the stone
      cv.drawLine(x, y, ex, ey, C_YELLOW);
      cv.drawLine(x, y + 1, ex, ey + 1, C_WHITE);
      cv.fillCircle(x, y, 3, C_WHITE);
      cv.fillCircle(ex, ey, 5, C_ORANGE);
      cv.fillCircle(ex, ey, 2, C_WHITE);
    }
  if (!sim.rockGone(sim.shotAt)) return;
  float r = g.a * (0.4f + ago * 4);
  for (int k = 0; k < 10; k++) {
    int px = gx + (int)(cosf(k * 0.63f) * r), py = gy + (int)(sinf(k * 0.63f) * r), big = 8 - (int)(ago * 18) + k % 3;
    if (big > 0 && py > 22 && py < 216) cv.fillRect(px - big / 2, py - big / 2, big, big, k % 3 ? rgb(140, 116, 100) : C_ORANGE);
  }
}

// the shield lights up round the ship while it holds off a laser
void drawShipShield() {
  if (!sim.inBeam) return;
  float a = 0, b = 0;
  for (int i = 0; i < sim.n; i++) { a = max(a, fabsf(sim.lx[i])); b = max(b, fabsf(sim.ly[i])); }
  int x = (int)(sim.x - camX), y = (int)(sim.y - camY);
  for (int k = 0; k < 3; k++)
    cv.drawEllipse(x, y, (int)(a * 1.2f) + 14 + k * 2, (int)(b * 1.2f) + 14 + k * 2, k == (int)(frameNo % 3) ? C_WHITE : rgb(60, 220, 255));
}

#ifdef ARCADE_DEBUG
// Test hook for tools/jalopy_space_test.py: "g=..." adds to a tape (letter + how many decisions), "g!" flies it.
char tape[1200];
void dbgTape(const char* s) {
  if (*s == '=') {
    strlcat(tape, s + 1, sizeof(tape));
    Serial.printf("SPACE tape %d\n", (int)strlen(tape));
    return;
  }
  startDrive();
  if (state != DRIVE) { Serial.printf("SPACE FAIL no start: %s\n", msg); tape[0] = 0; return; }
  const char* q = tape;
  const char* end = "";
  float gas = 0;
  bool more = true;
  while (!*end && sim.t < 120) {
    int cnt = 10;
    if (*q >= 'a' && *q <= 'i') {
      int k = *q++ - 'a';
      gas = k / 3 - 1;
      sim.lift = k % 3 - 1;
      cnt = atoi(q);
      while (isdigit((unsigned char)*q)) q++;
    } else if (more) more = false;  // the tape is over: one second more, with the same engines
    else end = "tape over";
    for (int f = 0; f < cnt * 3 && !*end; f++) {
      for (int i = 0; i < 6; i++) sim.step(1 / 180.0f, gas);
      if (sim.doom) end = doomText(sim.doom);
      else if (sim.x > L().flag * SEG) end = "WIN";
    }
    yield();
  }
  bool win = !strcmp(end, "WIN");
  Serial.printf("SPACE %s%s t=%.2f x=%.1f y=%.1f\n", win ? "" : "FAIL ", *end ? end : "too long", sim.t, sim.x, sim.y);
  tape[0] = 0;
  enterBuild(level);
}
#endif
