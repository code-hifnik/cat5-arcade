// CATLANE - flying: the keys and the tilt, the camera, what is drawn in the world, the instruments,
// the pause list, and what happens when a flight ends.
// This file is included inside namespace catlane, from catlane.cpp.

// ---------- the map ----------
// North (the way the home runway points) is up. scale = metres for one pixel.
const float MAP_X1 = 3800, MAP_Z0 = -3500, MAP_LEN = 7200, MAP_WID = 5900;
int mapX0 = 0, mapY0 = 0;
float mapScale = 100;
inline int mapX(float z) { return mapX0 + (int)((z - MAP_Z0) / mapScale); }
inline int mapY(float x) { return mapY0 + (int)((MAP_X1 - x) / mapScale); }

void drawMap(int x0, int y0, float scale) {
  mapX0 = x0; mapY0 = y0; mapScale = scale;
  int w = (int)(MAP_WID / scale), h = (int)(MAP_LEN / scale);
  cv.fillRect(x0 - 1, y0 - 1, w + 2, h + 2, C_BLACK);
  cv.fillRect(x0, y0, w, h, C_SEA);
  cv.setClipRect(x0, y0, w, h);
  for (int i = 0; i < N_ISLANDS; i++) {
    const Island& s = ISLANDS[i];
    cv.fillEllipse(mapX(s.cz), mapY(s.cx), (int)(s.rz / scale), (int)(s.rx / scale), C_SAND);
    cv.fillEllipse(mapX(s.cz), mapY(s.cx), (int)(s.rz * 0.88f / scale), (int)(s.rx * 0.88f / scale), C_GRASS);
  }
  for (int i = 0; i < N_HILLS; i++) {
    const Hill& s = HILLS[i];
    int r = max(1, (int)(s.r / scale));
    cv.fillCircle(mapX(s.cz), mapY(s.cx), r, PAL_GREEN[0]);
    if (s.top > 0) cv.fillCircle(mapX(s.cz), mapY(s.cx), max(1, (int)(s.top / scale)), C_TOP);
    else cv.fillCircle(mapX(s.cz), mapY(s.cx), max(1, r / 3), s.h >= 250 ? C_WHITE : PAL_ROCK[2]);
  }
  for (int i = 0; i < N_RUNWAYS; i++) {
    const Runway& r = RUNWAYS[i];
    float c = cosf(r.hdg) * r.len / 2, s = sinf(r.hdg) * r.len / 2;
    cv.drawLine(mapX(r.cz - s), mapY(r.cx - c), mapX(r.cz + s), mapY(r.cx + c), C_WHITE);
  }
  cv.clearClipRect();
}

// ---------- one flight ----------
float gas = 0;  // where a person has set the gas
bool flapsOn = false, hasFlaps = false, hasRockets = false, keysArmed = false;
bool imuOk = false;
bool tiltWas = false;            // tilt steered on the frame before
float tiltRef = 0, tiltR = 0, tiltP = 0;
float simAcc = 0;                // time the physics still has to catch up
float camD[3] = {1, 0, 0};       // the way the camera looks, a little behind the plane
int lostParts = 0;               // parts that broke off in this flight
bool usedCk = false;             // started again from a landing
bool hasFlown = false, wasDownF = true, fuelWarned = false, sightHave = false, sightGood = false;
float airT = 0, resultT = 0, stallT = 0, vyWas = 0;
float sight[3] = {0, 0, 0}, sightTf = 0;  // where a catomb would land now
struct Checkpoint { bool on; int goal; float t, hdg, a, b; uint8_t type; };
Checkpoint ck = {false, 0, 0, 0, 0, 0, 0};
bool demo = false;               // the robot shows how a mission is flown
int speedX = 1;                  // how fast the robot's clock runs
int traceEvery = 0, robotFrames = 0, traceSec = -1;
bool skipDraw = false;
bool targetHit[N_TARGETS];
uint8_t flyDesign[CELLS];
uint16_t flyPaint = 0;
const char* flyMsg = "";
float flyMsgT = 0;
uint16_t flyMsgCol = 0;
int gain = 0, gotStars = 0;      // what the last flight earned
bool newBestT = false;
int rsSel = 0, pmSel = 0;
bool gearOut = true;             // the lever of the folding wheels
float gearT = 0;                 // the time to the next warning beep about them
int cameFrom = 0;                // 0 = from the missions, 1 = a test flight from the hangar

// the places where float planes land: every "land on the water" goal of the missions
struct Zone { float x, z, r; };
Zone zones[4];
int nZones = 0, homeZone = 0;

void findZones() {
  nZones = 0;
  for (size_t i = 0; i < sizeof(GOALS) / sizeof(GOALS[0]); i++) {
    const Goal& g = GOALS[i];
    if (g.type != G_WATER) continue;
    bool have = false;
    for (int k = 0; k < nZones; k++)
      if (zones[k].x == g.a && zones[k].z == g.b) have = true;
    if (!have && nZones < 4) zones[nZones++] = {g.a, g.b, g.c};
  }
  homeZone = 0;
  for (int k = 1; k < nZones; k++)
    if (hyp(zones[k].x, zones[k].z) < hyp(zones[homeZone].x, zones[homeZone].z)) homeZone = k;
}

bool inZone(float x, float z) {
  for (int k = 0; k < nZones; k++)
    if (hyp(x - zones[k].x, z - zones[k].z) < zones[k].r) return true;
  return false;
}

float rnd(float a, float b) { return a + (b - a) * (random(0, 1001) * 0.001f); }

void flySay(const char* m, uint16_t col = C_YELLOW) {
  flyMsg = m;
  flyMsgT = 2.2f;
  flyMsgCol = col;
}

// the place a goal is at. false: it has no place (a height or a speed)
bool goalPlace(const Goal& g, float& x, float& y, float& z) {
  switch (g.type) {
    case G_RING: x = g.a; y = g.b; z = g.c; return true;
    case G_LAND: {
      const Runway& r = RUNWAYS[(int)g.a];
      x = r.cx; z = r.cz; y = groundAt(x, z);
      return true;
    }
    case G_WATER: x = g.a; z = g.b; y = 0; return true;
    case G_BOMB:
      targetPos(TARGETS[(int)g.a], flightT, x, z);
      y = groundAt(x, z);
      return true;
    default: return false;
  }
}

// ---------- what the rules tell us (see catlane_pilot.h) ----------
void onGoal(const Goal& g) {
  bool more = gi < mis->nGoals;
  if (g.type == G_BOMB) {
    targetHit[(int)g.a] = true;
    flySay("HIT!", C_GREEN);
    leds::flash(0, 255, 60);
  } else if (g.type == G_LAND || g.type == G_WATER) {
    if (more) ck = {true, gi, flightT, pl.heading(), g.a, g.b, g.type};
    fuelWarned = false;  // the tank is full again
    flySay(more ? "LANDED! Fuel and catombs: full" : "LANDED!", C_GREEN);
    beep(1047, 150);
  } else if (g.type == G_RING) {
    flySay("RING!", C_YELLOW);
    beep(1319, 80);
    leds::flash(255, 220, 0);
  } else {
    flySay(g.type == G_ALT ? "HIGH ENOUGH!" : "FAST ENOUGH!", C_GREEN);
    beep(1319, 150);
  }
  lg::add("catlane goal m=%d %d/%d t=%d", misN, gi, (int)mis->nGoals, (int)flightT);
}

void onBombDown(const float p[3], bool hit) {
  bool water = groundAt(p[0], p[2]) <= 0;
  for (int k = 0; k < 8; k++) {
    float a = k * 0.785f;
    if (water) spawnPuff(PF_SPLASH, p[0], 0.5f, p[2], cosf(a) * 6, 14.0f + (k & 1) * 4, sinf(a) * 6, 1.6f, 1.2f);
    else spawnPuff((k & 1) ? PF_FIRE : PF_DUST, p[0], p[1] + 1, p[2], cosf(a) * 5, 5.0f + (k & 3), sinf(a) * 5, 1.4f, 2.5f);
  }
  beep(90, 250);
  if (!hit && gi < mis->nGoals && goalAt(gi).type == G_BOMB) flySay("MISSED!", C_ORANGE);
  lg::add("catlane catomb down hit=%d", (int)hit);
}

// ---------- start ----------
void camReset() {
  float h = pl.heading();
  camD[0] = cosf(h); camD[1] = 0; camD[2] = sinf(h);
}

// the way you hold the M5 now is "stick in the middle"
void tiltCentre() {
  imuOk = M5.Imu.isEnabled();
  tiltR = tiltP = 0;
  tiltWas = imuOk && arcadeTilt();
  if (!tiltWas) return;  // no sensor, or tilt is switched off
  float ax, ay, az;
  M5.Imu.update();
  M5.Imu.getAccel(&ax, &ay, &az);
  tiltRef = atan2f(ay, az) * 57.2958f;
}

void flightReset() {
  apBegin();
  gas = 0;
  flapsOn = false;
  keysArmed = false;
  hasFlaps = hasRockets = false;
  for (int i = 0; i < pl.n; i++) {
    if (!pl.alive[i]) continue;
    if (PARTS[pl.typ[i]].ctrl == 2) hasFlaps = true;
    if (kindOf(pl.typ[i]) == K_ROCKET) hasRockets = true;
  }
  gearOut = pl.gear > 0.5f;
  ctl.gear = gearOut;
  gearT = 0;
  simAcc = 0;
  lostParts = 0;
  hasFlown = false; wasDownF = true; fuelWarned = false; sightHave = false;
  airT = resultT = stallT = vyWas = 0;
  flyMsgT = 0;
  gain = gotStars = 0;
  newBestT = false;
  camReset();
  tiltCentre();
  screen = S_FLY;
  screenT = 0;
}

// col: the colour of the plane
void startFlight(int m, const uint8_t* design, bool robot, uint16_t col) {
  if (design != flyDesign) memcpy(flyDesign, design, CELLS);
  flyPaint = col;
  flightBegin(m, flyDesign);
  robotOn = robot;
  if (m == 0 && !robot) {  // free flight: a glider starts high up, a float plane on the lagoon
    if (pl.nEngines == 0) pl.place(-900, 700, 150, 0, 30);
    else if (pl.nWheels == 0 && pl.nFloats > 0 && nZones > 0) pl.placeOnGround(zones[homeZone].x, zones[homeZone].z, 0);
  }
  usedCk = false;
  ck.on = false;
  robotFrames = 0;
  traceSec = -1;
  memset(targetHit, 0, sizeof(targetHit));
  for (Puff& p : puffs) p.life = 0;
  flightReset();
  lg::add("catlane fly m=%d %s robot=%d", m, mis->name, (int)robot);
}

// a new plane at the place of the last landing, with the clock where it was then
void fromCheckpoint() {
  pl.build(flyDesign);
  if (ck.type == G_LAND) {
    const Runway& r = RUNWAYS[(int)ck.a];
    pl.placeOnGround(r.cx - cosf(r.hdg) * (r.len / 2 - 15), r.cz - sinf(r.hdg) * (r.len / 2 - 15), r.hdg);
  } else pl.placeOnGround(ck.a, ck.b, ck.hdg);
  ctl = Controls();
  gi = ck.goal;
  flightT = ck.t;
  result = RES_NONE;
  for (Bomb& b : bombs) b.on = false;
  usedCk = true;
  flightReset();
  lg::add("catlane from landing m=%d goal=%d", misN, gi);
}

void leaveFlight() {
  lg::add("catlane leave m=%d to=%s", misN, cameFrom == 1 ? "hangar" : "missions");
  robotOn = demo = false;
  speedX = 1;
  traceEvery = 0;
  skipDraw = false;
  windX = windZ = windGust = 0;
  if (cameFrom == 1) openHangar();
  else openMissions();
}

// ---------- a person flies ----------
// The stick: the gamepad's arrows, or the M5 itself held like a stick (tip it away = nose down,
// lean it = roll). The arrows win. rx: -1 left .. 1 right, ry: -1 nose down .. 1 nose up.
// Tilt can be switched off (GYROSCOPE in the main menu, TILT TO STEER in the pause list).
void readStick(float& rx, float& ry) {
  rx = ry = 0;
  bool tilt = imuOk && arcadeTilt();
  if (tilt && !tiltWas) tiltCentre();  // tilt has just come on (the gamepad went away): this is the middle now
  tiltWas = tilt;
  if (tilt) {
    float ax, ay, az;
    M5.Imu.update();
    M5.Imu.getAccel(&ax, &ay, &az);
    float g = sqrtf(ax * ax + ay * ay + az * az);
    if (g > 0.3f) {
      float lean = -asinf(clampf(ax / g, -1, 1)) * 57.2958f;  // + = to the right (as in Junk Jalopy 3D)
      float away = tiltRef - atan2f(ay, az) * 57.2958f;       // + = tipped away from you (as in Star Courier)
      if (away > 180) away -= 360;
      if (away < -180) away += 360;
      float tr = fabsf(lean) < 3 ? 0.0f : (lean > 0 ? lean - 3 : lean + 3) / 20;
      float tp = fabsf(away) < 4 ? 0.0f : (away > 0 ? away - 4 : away + 4) / 22;
      tiltR += (clampf(tr, -1, 1) - tiltR) * 0.3f;
      tiltP += (clampf(-tp, -1, 1) - tiltP) * 0.3f;
      rx = tiltR;
      ry = tiltP;
    }
  }
  if (pad::Left.isPressed()) rx = -1;
  if (pad::Right.isPressed()) rx = 1;
  if (pad::Up.isPressed()) ry = 1;
  if (pad::Down.isPressed()) ry = -1;
}

void toggleFlaps() {
  if (!hasFlaps) { flySay("This plane has no flaps", C_GREY); return; }
  flapsOn = !flapsOn;
  flySay(flapsOn ? "FLAPS DOWN" : "FLAPS UP", C_CYAN);
  beep(flapsOn ? 500 : 700, 50);
  lg::add("catlane flaps=%d", (int)flapsOn);
}

// Folding wheels and wheel floats: the pilot moves them. Only an AUTO COCKPIT does it by itself.
bool gearByHand() { return pl.nFold > 0 && !pl.autoGear; }

void toggleGear() {
  if (pl.nFold == 0) { flySay("These wheels do not fold", C_GREY); return; }
  if (pl.autoGear) { flySay("The autopilot works the wheels", C_GREY); return; }
  if (pl.onGround && (gearOut || !pl.canJack())) { flySay("Not on the ground!", C_GREY); return; }  // (standing still they may come out)
  gearOut = !gearOut;
  flySay(gearOut ? "WHEELS OUT" : "WHEELS IN", C_CYAN);
  beep(gearOut ? 400 : 600, 120);
  lg::add("catlane wheels out=%d h=%d", (int)gearOut, (int)pl.p[1]);
}

// what is wrong with the wheels for what is under the plane now; nullptr: nothing
const char* gearWarning() {
  if (!gearByHand() || pl.onGround || pl.onWater || pl.v[1] > -0.5f) return nullptr;
  float gnd = groundAt(pl.p[0], pl.p[2]), h = pl.p[1] - max(gnd, 0.0f);
  if (gnd > 0 && h < 45 && !gearOut) return "WHEELS ARE IN!";
  if (gnd <= 0 && h < 20 && gearOut && pl.nFloats > 0) return "WHEELS ARE OUT!";
  return nullptr;
}

void tryDrop() {
  if (pl.nBays == 0) { flySay("No catomb bay on this plane", C_GREY); return; }
  if (pl.onGround || pl.onWater) { flySay("Not on the ground!", C_GREY); return; }
  if (pl.bombs == 0) { flySay("No catombs left: land to get more", C_ORANGE); return; }
  if (!dropCatomb()) return;
  flySay("CATOMB AWAY!", C_WHITE);
  beep(1200, 200);
  lg::add("catlane drop x=%d z=%d h=%d", (int)pl.p[0], (int)pl.p[2], (int)pl.p[1]);
}

// what both a person's and the robot's flight show and sound: dt seconds went by
void flightExtras(float dt) {
  bool down = pl.onGround || pl.onWater;
  float sp = sqrtf(pl.v[0] * pl.v[0] + pl.v[1] * pl.v[1] + pl.v[2] * pl.v[2]);
  if (pl.nLost > 0) {  // parts that broke off fly away
    for (int k = 0; k < pl.nLost && k < 14; k++) {
      int i = pl.lost[k];
      float r[3] = {pl.px[i] - pl.com[0], pl.py[i] - pl.com[1], pl.pz[i] - pl.com[2]}, w[3];
      for (int a = 0; a < 3; a++) w[a] = pl.p[a] + pl.R[a][0] * r[0] + pl.R[a][1] * r[1] + pl.R[a][2] * r[2];
      spawnPuff(PF_BIT, w[0], w[1], w[2], pl.v[0] * 0.6f + rnd(-5, 5), pl.v[1] * 0.6f + rnd(2, 7), pl.v[2] * 0.6f + rnd(-5, 5), 2.5f, 0.35f);
      if (k % 2 == 0) spawnPuff(PF_SMOKE, w[0], w[1], w[2], pl.v[0] * 0.3f, 2, pl.v[2] * 0.3f, 1.5f, 1.0f);
    }
    lostParts += pl.nLost;
    lg::add("catlane parts lost=%d", lostParts);
    pl.nLost = 0;
    if (!pl.crashed) {
      flySay("A PART BROKE OFF!", C_RED);
      beep(140, 150);
      leds::flash(255, 80, 0);
    }
  }
  if (frameNo % 2 == 0 && sp > 5) {  // dust on the grass, spray on the water, smoke behind the rockets
    float bx = pl.p[0] - pl.R[0][0] * 2, bz = pl.p[2] - pl.R[2][0] * 2;
    if (pl.onGround && !onRunwayAt(pl.p[0], pl.p[2])) spawnPuff(PF_DUST, bx, groundAt(bx, bz) + 0.4f, bz, rnd(-1, 1), 1.5f, rnd(-1, 1), 0.8f, 0.9f);
    if (pl.onWater) spawnPuff(PF_SPLASH, bx + rnd(-1, 1), 0.3f, bz + rnd(-1, 1), pl.v[0] * 0.3f + rnd(-2, 2), 3 + sp * 0.15f, pl.v[2] * 0.3f + rnd(-2, 2), 0.7f, 0.5f);
  }
  if (pl.rocketOn && frameNo % 2 == 0) {
    bool burning = false;
    for (int i = 0; i < pl.n; i++)
      if (pl.alive[i] && kindOf(pl.typ[i]) == K_ROCKET && pl.rocketT[i] > 0) burning = true;
    if (burning) spawnPuff(PF_SMOKE, pl.p[0] - pl.R[0][0] * 5, pl.p[1] - pl.R[1][0] * 5, pl.p[2] - pl.R[2][0] * 5, 0, 1, 0, 1.4f, 1.2f);
  }
  if (pl.nSmoke > 0 && frameNo % 2 == 0 && !down && max(pl.pw, pl.spool) > 0.5f && pl.fuel > 0) {  // a smoke pot draws a line
    int want = (frameNo / 2) % pl.nSmoke;  // several pots take turns
    for (int i = 0; i < pl.n; i++) {
      if (!pl.alive[i] || kindOf(pl.typ[i]) != K_SMOKE || want-- > 0) continue;
      float r[3] = {pl.px[i] - pl.com[0] - 3, pl.py[i] - pl.com[1], pl.pz[i] - pl.com[2]}, w[3];
      for (int a = 0; a < 3; a++) w[a] = pl.p[a] + pl.R[a][0] * r[0] + pl.R[a][1] * r[1] + pl.R[a][2] * r[2];
      spawnPuff(PF_TRAIL, w[0], w[1], w[2], 0, 0, 0, 6.0f, 1.0f);
      break;
    }
  }
  if (down && !wasDownF && airT > 1.5f) {
    beep(180, 60);
    lg::add("catlane touchdown kmh=%d sink=%.1f", (int)(sp * 3.6f), -vyWas);
  }
  if (down) airT = 0;
  else {
    airT += dt;
    if (airT > 3) hasFlown = true;
  }
  wasDownF = down;
  vyWas = pl.v[1];
  propSpin += dt * (pl.pw > 0.02f ? 12 + 30 * pl.pw : 0.0f);
  if (propSpin > 628) propSpin -= 628;
  if (robotOn) return;

  // a person who stops on a runway (or, with floats, between the buoys) gets fuel and catombs
  if (down && sp < 1.0f && pl.R[1][1] > 0.7f && hasFlown) {
    bool ok = pl.onGround ? onRunwayAt(pl.p[0], pl.p[2]) : inZone(pl.p[0], pl.p[2]);
    if (ok) {
      hasFlown = false;
      if (pl.fuel < pl.fuelMax - 0.5f || pl.bombs < pl.nBays * BAY_BOMBS) {
        pl.fuel = pl.fuelMax;
        pl.bombs = pl.nBays * BAY_BOMBS;
        pl.massProps();
        fuelWarned = false;
        flySay("Fuel and catombs: full", C_GREEN);
        beep(880, 100);
        lg::add("catlane service");
      }
    }
  }
  if (pl.fuel <= 0 && pl.nEngines > 0 && !fuelWarned) {
    fuelWarned = true;
    flySay("OUT OF FUEL!", C_RED);
    beep(200, 400);
    lg::add("catlane out of fuel");
  }
  if (!down && result == RES_NONE && (pl.stall > 0.3f || pl.airspeed < 1.06f * ap.vs)) {  // the stall horn
    stallT -= dt;
    if (stallT <= 0) {
      beep(880, 50);
      stallT = 0.35f;
    }
  } else stallT = 0;
  if (result == RES_NONE && gearWarning()) {  // the wheel horn
    gearT -= dt;
    if (gearT <= 0) {
      beep(520, 120);
      gearT = 0.6f;
    }
  } else gearT = 0;
}

void flyHuman(float dt) {
  bool ka = pad::A.isPressed() || M5.BtnC.isPressed();
  bool kb = pad::B.isPressed() || M5.BtnA.isPressed();
  // The key that picked FLY (or FLY ON in the pause list) is still down when the flight goes on: every
  // key must be let go once before it is the gas, a catomb or the flaps.
  bool armed = keysArmed;
  if (!ka && !kb && !M5.BtnB.isPressed() && !pad::Start.isPressed() && !pad::Select.isPressed()) keysArmed = true;
  if (!keysArmed) ka = kb = false;
  if (ka && kb) {  // both: the rockets
    if (hasRockets && !pl.rocketOn) {
      flySay("ROCKETS!", C_ORANGE);
      beep(300, 300);
      lg::add("catlane rockets");
    }
    ctl.rocket = hasRockets;
  } else {
    ctl.rocket = false;
    if (ka) gas = min(1.0f, gas + 0.8f * dt);
    if (kb) gas = max(0.0f, gas - 1.0f * dt);
  }
  ctl.thr = gas;
  ctl.brake = kb && !ka && gas <= 0;
  bool three = armed && M5.BtnB.wasClicked();  // without the gamepad, B does what is most useful now
  bool hand = gearByHand();
  if ((armed && pad::Select.wasClicked()) || (three && pl.bombs == 0 && !hand)) toggleFlaps();
  bool start = armed && !pad::Select.isPressed();
  // START drops a catomb. With folding wheels it moves the wheels; a plane with both: press = catomb, hold = wheels
  bool drop = start && (hand && pl.nBays > 0 ? pad::Start.wasClicked() : pad::Start.wasPressed() && !hand);
  bool lever = start && hand && (pl.nBays > 0 ? pad::Start.wasHold() : pad::Start.wasPressed());
  if (drop || (three && pl.bombs > 0)) tryDrop();
  if (lever || (three && pl.bombs == 0 && hand)) toggleGear();
  ctl.flaps = flapsOn;
  ctl.gear = gearOut;

  float rx, ry;
  readStick(rx, ry);
  simAcc += dt;
  int n = (int)(simAcc / SIM_DT);
  if (n > 24) { n = 24; simAcc = 0; }  // the M5 cannot keep up: the game slows down a little
  else simAcc -= n * SIM_DT;
  int left = n;
  while (left > 0 && !pl.crashed) {  // the pilot looks 25 times a second, like the robot does
    int k = min(left, FRAME_STEPS);
    if (easy) coPilot(rx, ry, k * SIM_DT);
    else {  // no co-pilot: the stick goes straight to the plane. On the ground left and right steer.
      apSpeeds();
      ctl.roll = rx * 0.8f;
      ctl.pitch = ry * 0.7f;
      float gsp = hyp(pl.v[0], pl.v[2]);
      ctl.yaw = (pl.onGround || pl.onWater) ? rx * min(1.0f, 8.0f / max(gsp, 1.0f)) : 0.0f;
    }
    flightSteps(k);
    left -= k;
  }
  flightRules(n * SIM_DT);
  flightExtras(n * SIM_DT);
  if (traceEvery) {  // a test wants to read the flight: every traceEvery pilot frames, as with the robot
    int k = (int)(flightT * 25 / traceEvery);
    if (k != traceSec) {
      traceSec = k;
      apTrace();
    }
  }
}

// the robot flies: exactly the same order as tools/catlane_pilot.py, so both come out the same
void flyRobot(float dt) {
  uint32_t t0 = millis();
  simAcc += dt * speedX;
  float done = 0;
  while (simAcc >= FRAME_DT && result == RES_NONE) {
    apUpdate(FRAME_DT);
    flightSteps(FRAME_STEPS);
    flightRules(FRAME_DT);
    simAcc -= FRAME_DT;
    done += FRAME_DT;
    robotFrames++;
    if (traceEvery && robotFrames % traceEvery == 0) apTrace();
    if (millis() - t0 > 60) { simAcc = 0; break; }  // never keep the screen waiting long
  }
  flightExtras(done);
}

// ---------- the camera ----------
void flightCam(float dt) {
  float sp = sqrtf(pl.v[0] * pl.v[0] + pl.v[1] * pl.v[1] + pl.v[2] * pl.v[2]);
  float d[3] = {pl.R[0][0], pl.R[1][0], pl.R[2][0]};  // the way the nose points
  if (sp > 12 && result == RES_NONE)                  // in the air: mostly the way it flies
    for (int k = 0; k < 3; k++) d[k] = 0.3f * d[k] + 0.7f * pl.v[k] / sp;
  d[1] = clampf(d[1], -0.5f, 0.5f);
  float l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
  if (l < 0.01f) return;
  float k = min(1.0f, 3.5f * dt);
  for (int i = 0; i < 3; i++) camD[i] += (d[i] / l - camD[i]) * k;
  l = sqrtf(camD[0] * camD[0] + camD[1] * camD[1] + camD[2] * camD[2]);
  if (l > 0.01f)
    for (int i = 0; i < 3; i++) camD[i] /= l;
}

// false: we look out of the cockpit, and the plane itself is not drawn
bool setFlightCam() {
  if (camMode == 1 && result == RES_NONE && pl.cock >= 0) {
    int i = pl.cock;
    float r[3] = {pl.px[i] - pl.com[0] + 0.3f, pl.py[i] - pl.com[1] + 0.8f, pl.pz[i] - pl.com[2]}, e[3];
    for (int k = 0; k < 3; k++) e[k] = pl.p[k] + pl.R[k][0] * r[0] + pl.R[k][1] * r[1] + pl.R[k][2] * r[2];
    lookFrom(e, pl.R);
    return false;
  }
  float dist = 14 + 0.6f * pl.span;
  float cx = pl.p[0] - camD[0] * dist, cy = pl.p[1] - camD[1] * dist + 4.5f, cz = pl.p[2] - camD[2] * dist;
  float floorY = max(groundAt(cx, cz), 0.0f) + 1.5f;
  if (cy < floorY) cy = floorY;
  lookAt(cx, cy, cz, pl.p[0] + camD[0] * 25, pl.p[1] + camD[1] * 25 + 1.0f, pl.p[2] + camD[2] * 25);
  return true;
}

// ---------- the world with everything in it ----------
// call after drawTerrain(). flying: the rings of the mission are shown
void addWorldItems(bool withPlane, bool flying) {
  nItems = 0;
  addScenery();
  if (flying)
    for (int k = 0; k < 2; k++)
      if (gi + k < mis->nGoals && goalAt(gi + k).type == G_RING) {
        const Goal& g = goalAt(gi + k);
        addItem(IT_RING, k, g.a, g.b, g.c, false);
      }
  for (int zi = 0; zi < nZones; zi++) {
    if (fabsf(zones[zi].x - camP.x) + fabsf(zones[zi].z - camP.z) > 4000) continue;
    for (int k = 0; k < 8; k++) {
      float a = k * 0.7854f;
      addItem(IT_BUOY, zi * 8 + k, zones[zi].x + zones[zi].r * cosf(a), 0.8f, zones[zi].z + zones[zi].r * sinf(a), true);
    }
  }
  for (int t = 0; t < N_TARGETS; t++) {
    if (TARGETS[t].kind == 1) addItem(IT_RAFT, t, TARGETS[t].cx, 1, TARGETS[t].cz, true);
    else if (TARGETS[t].kind == 2) {
      float x, z;
      targetPos(TARGETS[t], flightT, x, z);
      addItem(IT_SHIP, t, x, 5, z, true);
    }
  }
  for (int i = 0; i < MAX_BOMBS; i++)
    if (bombs[i].on) addItem(IT_BOMB, i, bombs[i].p[0], bombs[i].p[1], bombs[i].p[2], false);
  for (int i = 0; i < MAX_PUFFS; i++)
    if (puffs[i].life > 0) addItem(IT_PUFF, i, puffs[i].x, puffs[i].y, puffs[i].z, false);
  if (withPlane) addItem(IT_PLANE, 0, pl.p[0], pl.p[1], pl.p[2], false);
}

void drawItems() {
  paint = flyPaint;
  for (int k = 0; k < nItems; k++) {
    const Item& it = items[k];
    switch (it.kind) {
      case IT_PLANE: drawPlane(pl); break;
      case IT_RING: {
        const Goal& g = goalAt(gi + it.a);
        drawRingAt(g.a, g.b, g.c, g.d, it.a, frameNo);
        break;
      }
      case IT_BUOY: {
        const Zone& z = zones[it.a >> 3];
        float a = (it.a & 7) * 0.7854f;
        drawBuoyAt(z.x + z.r * cosf(a), z.z + z.r * sinf(a), frameNo + it.a * 3);
        break;
      }
      case IT_RAFT: drawRaftAt(TARGETS[it.a].cx, TARGETS[it.a].cz, targetHit[it.a]); break;
      case IT_SHIP: {
        float x, z, x2, z2;
        targetPos(TARGETS[it.a], flightT, x, z);
        targetPos(TARGETS[it.a], flightT + 1, x2, z2);
        drawShipAt(x, z, atan2f(z2 - z, x2 - x), targetHit[it.a]);
        break;
      }
      case IT_BOMB: drawBombAt(bombs[it.a].p); break;
      case IT_PUFF: drawPuff(puffs[it.a]); break;
      default: drawSceneryItem(it); break;
    }
  }
}

// ---------- the instruments ----------
void hudBar(int x, int y, int w, float v, uint16_t col) {
  cv.fillRect(x - 1, y - 1, w + 2, 9, C_BLACK);
  cv.fillRect(x, y, (int)(w * clampf(v, 0, 1)), 7, col);
}

void fmtDist(char* s, size_t n, float d) {
  if (d < 1000) snprintf(s, n, "%d m", (int)d);
  else snprintf(s, n, "%.1f km", d / 1000);
}

// a mark on a place in the world: a diamond on it, or an arrow at the edge of the screen that
// shows the way to turn
void goalMark(float x, float y, float z, uint16_t col) {
  V3 c = toCam(x, y, z);
  float sx = 0, sy = 0;
  bool on = false;
  if (c.z > 1) {
    sx = vcX + c.x * FOC / c.z;
    sy = vcY - c.y * FOC / c.z;
    on = sx > 12 && sx < W - 12 && sy > 26 && sy < H - 36;
  }
  if (on) {
    int ix = (int)sx, iy = (int)sy;
    cv.drawLine(ix - 6, iy, ix, iy - 6, col);
    cv.drawLine(ix, iy - 6, ix + 6, iy, col);
    cv.drawLine(ix + 6, iy, ix, iy + 6, col);
    cv.drawLine(ix, iy + 6, ix - 6, iy, col);
    return;
  }
  float ax = c.x, ay = -c.y;
  if (c.z < 1 && fabsf(ax) < 1) ax = 1;  // straight behind us: turn right
  float l = sqrtf(ax * ax + ay * ay);
  if (l < 0.001f) return;
  ax /= l; ay /= l;
  float t = min(fabsf(ax) > 0.001f ? 140 / fabsf(ax) : 1e6f, fabsf(ay) > 0.001f ? 80 / fabsf(ay) : 1e6f);
  int px = 160 + (int)(ax * t), py = 114 + (int)(ay * t);
  cv.fillTriangle(px + (int)(ax * 9), py + (int)(ay * 9), px - (int)(ay * 6), py + (int)(ax * 6), px + (int)(ay * 6), py - (int)(ax * 6), col);
  cv.drawTriangle(px + (int)(ax * 9), py + (int)(ay * 9), px - (int)(ay * 6), py + (int)(ax * 6), px + (int)(ay * 6), py - (int)(ax * 6), C_BLACK);
}

// where a catomb would come down if it were let go now
void updateSight() {
  if (pl.bombs <= 0 || pl.onGround || pl.onWater) { sightHave = false; return; }
  if (sightHave && frameNo % 3) return;
  float p0[3] = {pl.p[0], pl.p[1] - 1, pl.p[2]};
  bombFall(p0, pl.v, sight[0], sight[2], sightTf);
  sight[1] = groundAt(sight[0], sight[2]);
  sightHave = true;
}

// The catomb sight: a round glass, seen from above, with the way you fly pointing up. The cross in
// the middle is where a catomb would land; the red dot is the target. Bring the dot into the middle.
void drawBombSight(const Target& tg) {
  const int cx = 228, cy = 188, R = 27;  // between the plane and the little map
  const float scale = 3.0f;  // metres for one pixel
  float tx, tz;
  targetPos(tg, flightT + sightTf, tx, tz);
  float gsp = hyp(pl.v[0], pl.v[2]);
  float fx = gsp > 3 ? pl.v[0] / gsp : pl.R[0][0], fz = gsp > 3 ? pl.v[2] / gsp : pl.R[2][0];
  float dx = tx - sight[0], dz = tz - sight[2];
  float ahead = dx * fx + dz * fz, right = -dx * fz + dz * fx;
  float dist = hyp(ahead, right);
  sightGood = dist < 0.6f * tg.r;
  cv.fillCircle(cx, cy, R, C_BLACK);
  cv.drawCircle(cx, cy, R, sightGood && (frameNo / 2) % 2 ? C_YELLOW : C_GREEN);
  cv.drawFastHLine(cx - 5, cy, 11, C_GREEN);
  cv.drawFastVLine(cx, cy - 5, 11, C_GREEN);
  float px = right / scale, py = -ahead / scale, l = hyp(px, py);
  if (l > R - 4) { px *= (R - 4) / l; py *= (R - 4) / l; }
  int r = l > R - 4 ? 2 : max(2, (int)(tg.r / scale));
  cv.drawCircle(cx + (int)px, cy + (int)py, r, C_RED);
  cv.fillCircle(cx + (int)px, cy + (int)py, 2, C_RED);
  if (sightGood && !robotOn) label(pad::present ? "START: DROP!" : "B: DROP!", cx, cy - R - 12, &fonts::Font0, C_YELLOW, textdatum_t::top_center);
}

void drawHud() {
  char s[64], d[16];
  bool down = pl.onGround || pl.onWater;
  float gnd = groundAt(pl.p[0], pl.p[2]);
  // speed, height, up or down
  bool slow = !down && pl.airspeed < 1.12f * ap.vs;
  snprintf(s, sizeof(s), "%d", (int)(pl.airspeed * 3.6f + 0.5f));
  label(s, 58, 3, &fonts::Font4, slow && (frameNo / 3) % 2 ? C_RED : C_WHITE, textdatum_t::top_right);
  label("km/h", 62, 15, &fonts::Font0, C_WHITE);
  snprintf(s, sizeof(s), "%d m", (int)pl.p[1]);
  label(s, 58, 30, &fonts::Font2, C_WHITE, textdatum_t::top_right);
  if (pl.v[1] > 0.7f) cv.fillTriangle(63, 43, 73, 43, 68, 33, C_GREEN);
  else if (pl.v[1] < -0.7f) cv.fillTriangle(63, 34, 73, 34, 68, 44, C_ORANGE);
  if (fabsf(pl.v[1]) > 0.7f) {
    snprintf(s, sizeof(s), "%d", (int)fabsf(pl.v[1]));
    label(s, 77, 35, &fonts::Font0, C_WHITE);
  }
  if (gnd > 0.5f && !down && pl.p[1] - gnd < 250) {  // over land: how high over the ground
    snprintf(s, sizeof(s), "ground %d m", (int)(pl.p[1] - gnd));
    label(s, 6, 48, &fonts::Font0, pl.p[1] - gnd < 30 ? C_ORANGE : C_WHITE);
  }

  // the goal
  float gx = 0, gy = 0, gz = 0;
  bool place = false;
  if (mis->nGoals == 0) label("FREE FLIGHT", 314, 4, &fonts::Font2, C_WHITE, textdatum_t::top_right);
  else if (gi < mis->nGoals) {
    const Goal& g = goalAt(gi);
    place = goalPlace(g, gx, gy, gz);
    switch (g.type) {
      case G_RING: snprintf(s, sizeof(s), "FLY THROUGH THE RING"); break;
      case G_LAND: snprintf(s, sizeof(s), "LAND: %s", RUNWAYS[(int)g.a].name); break;
      case G_WATER: snprintf(s, sizeof(s), "LAND BETWEEN THE BUOYS"); break;
      case G_BOMB: {
        uint8_t k = TARGETS[(int)g.a].kind;
        snprintf(s, sizeof(s), "CATOMB THE %s", k == 0 ? "RINGS" : k == 1 ? "RAFT" : "SHIP");
        break;
      }
      case G_ALT: snprintf(s, sizeof(s), "CLIMB TO %d m", (int)g.a); break;
      default: snprintf(s, sizeof(s), "FLY %d km/h", (int)(g.a * 3.6f + 0.5f)); break;
    }
    label(s, 314, 4, &fonts::Font2, C_YELLOW, textdatum_t::top_right);
    d[0] = 0;
    if (place) fmtDist(d, sizeof(d), hyp(gx - pl.p[0], gz - pl.p[2]));
    snprintf(s, sizeof(s), "%d of %d   %s", gi + 1, (int)mis->nGoals, d);
    label(s, 314, 22, &fonts::Font0, C_WHITE, textdatum_t::top_right);
  }
  if (mis->limit) {  // a race: the time that is left
    int leftS = max(0, (int)(mis->limit - flightT));
    fmtTime(d, sizeof(d), leftS);
    snprintf(s, sizeof(s), "%s left", d);
    label(s, 314, 34, &fonts::Font2, leftS < 20 && (frameNo / 3) % 2 ? C_RED : C_WHITE, textdatum_t::top_right);
  } else if (mis->nGoals) {
    fmtTime(d, sizeof(d), (int)flightT);
    label(d, 314, 34, &fonts::Font0, C_WHITE, textdatum_t::top_right);
  }
  if (place) {
    const Goal& g = goalAt(gi);
    bool big = false;  // a ring that is near shows itself
    if (g.type == G_RING) {
      V3 c = toCam(gx, gy, gz);
      big = c.z > 1 && FOC * g.d / c.z > 14;
    }
    if (!big) goalMark(gx, gy + (g.type == G_RING ? 0.0f : 6.0f), gz, (frameNo / 4) % 2 ? C_YELLOW : C_ORANGE);
  }

  // what the pilot must know right now
  if (!down && (pl.stall > 0.3f || pl.airspeed < 1.06f * ap.vs)) {
    if ((frameNo / 2) % 2) label("STALL! NOSE DOWN", 160, 84, &fonts::Font2, C_RED, textdatum_t::top_center);
  }
  const char* gw = robotOn ? nullptr : gearWarning();
  if (gw && (frameNo / 2) % 2) {
    label(gw, 160, 102, &fonts::Font2, C_RED, textdatum_t::top_center);
    label(!pad::present ? (pl.bombs ? "hold B, then WHEELS" : "press B") : pl.nBays ? "hold START" : "press START", 160, 118, &fonts::Font0,
          C_WHITE, textdatum_t::top_center);
  }
  if (flyMsgT > 0)
    label(flyMsg, 160, 58, strlen(flyMsg) <= 12 ? &fonts::Font4 : &fonts::Font2, flyMsgCol, textdatum_t::top_center);

  // gas and fuel
  label("GAS", 6, 214, &fonts::Font0, C_WHITE);
  hudBar(34, 214, 60, ctl.thr, C_GREEN);
  label("FUEL", 6, 226, &fonts::Font0, C_WHITE);
  float fl = pl.fuelMax > 0 ? pl.fuel / pl.fuelMax : 0.0f;
  hudBar(34, 226, 60, fl, fl < 0.15f ? C_RED : C_YELLOW);
  int x = 102;
  if (pl.nBays > 0) {
    snprintf(s, sizeof(s), "CATOMBS %d", pl.bombs);
    label(s, x, 214, &fonts::Font0, pl.bombs ? C_WHITE : C_GREY);
  }
  if (pl.nFold > 0 && !demo) {
    bool moving = pl.gear > 0.02f && pl.gear < 0.98f;
    snprintf(s, sizeof(s), "%sWHEELS %s", pl.autoGear ? "AUTO " : "", moving ? "..." : pl.gear > 0.5f ? "OUT" : "IN");
    label(s, x, 202, &fonts::Font0, moving ? C_YELLOW : pl.gear > 0.5f ? C_GREEN : C_WHITE);
  }
  if (ctl.flaps && hasFlaps) label("FLAPS", x, 226, &fonts::Font0, C_CYAN);
  if (ctl.brake) label("BRAKE", x + 38, 226, &fonts::Font0, C_RED);
  if (robotOn) label(demo ? "A ROBOT CAT FLIES. ANY KEY: STOP" : "ROBOT", 6, 200, &fonts::Font0, C_WHITE);  // (left of the sight)
  else if (!easy) label("NO CO-PILOT", 6, 202, &fonts::Font0, C_ORANGE);

  // the catomb sight
  if (sightHave) {
    int sx, sy;
    if (toScreen(sight[0], sight[1] + 0.3f, sight[2], sx, sy) && sx > 4 && sx < W - 4 && sy > 20 && sy < H - 4) {
      cv.drawLine(sx - 7, sy, sx + 7, sy, C_RED);
      cv.drawLine(sx, sy - 5, sx, sy + 5, C_RED);
      cv.drawCircle(sx, sy, 4, C_WHITE);
    }
    if (gi < mis->nGoals && goalAt(gi).type == G_BOMB) drawBombSight(TARGETS[(int)goalAt(gi).a]);
  }

  // the little map
  const int mx0 = 268, my0 = 176;
  drawMap(mx0, my0, 120);
  if (place && (frameNo / 4) % 2) cv.fillRect(mapX(gz) - 1, mapY(gx) - 1, 3, 3, C_YELLOW);
  int px = constrain(mapX(pl.p[2]), mx0 + 1, mx0 + 47), py = constrain(mapY(pl.p[0]), my0 + 1, my0 + 58);
  float h = pl.heading();
  cv.drawLine(px, py, px + (int)(sinf(h) * 6), py - (int)(cosf(h) * 6), C_WHITE);
  cv.fillRect(px - 1, py - 1, 3, 3, C_RED);
  if (fabsf(windX) + fabsf(windZ) > 0.5f) {  // the wind: a line that points the way it blows
    float wl = hyp(windX, windZ);
    snprintf(s, sizeof(s), "WIND %d", (int)(wl * 3.6f + 0.5f));
    label(s, mx0 - 4, 228, &fonts::Font0, C_CYAN, textdatum_t::top_right);
    int wx = mx0 - 20, wy = 214;
    cv.drawLine(wx - (int)(windZ / wl * 7), wy + (int)(windX / wl * 7), wx + (int)(windZ / wl * 7), wy - (int)(windX / wl * 7), C_CYAN);
    cv.fillCircle(wx + (int)(windZ / wl * 7), wy - (int)(windX / wl * 7), 2, C_CYAN);
  }
  if (camMode == 1) {  // from the cockpit: a mark for the nose
    cv.drawFastHLine(148, 120, 8, C_WHITE);
    cv.drawFastHLine(165, 120, 8, C_WHITE);
    cv.fillRect(159, 119, 3, 3, C_WHITE);
  }
}

void drawFlight() {
  bool showPlane = setFlightCam();
  drawTerrain();
  drawShadow(pl);
  addWorldItems(showPlane, true);
  drawItems();
  if (result == RES_NONE) drawHud();
}

// ---------- the end of a flight ----------
// three stars: nothing broke, and no slower than this (seconds)
int starTime(int m) {
  int t = ((int)(MISSIONS[m].par * 1.3f) + 4) / 5 * 5;
  if (MISSIONS[m].limit && t > MISSIONS[m].limit) t = MISSIONS[m].limit;  // a race ends at its limit
  return t;
}

void endFlight() {
  static const char* const why[] = {"", "WIN", "CRASH", "SPLASH", "FLIPPED", "TIME", "NO CATOMBS"};
  resultT = 0;
  rsSel = 0;
#ifdef ARCADE_DEBUG
  Serial.printf("CATLANE %s%s t=%.1f lost=%d top=%.0f high=%.0f\n", result == RES_WIN ? "" : "FAIL ", why[result], flightT, lostParts,
                topSpeed * 3.6f, topAlt);
#endif
  lg::add("catlane end m=%d %s t=%d robot=%d", misN, why[result], (int)flightT, (int)robotOn);
  gain = gotStars = 0;
  newBestT = false;
  if (result == RES_WIN) {
    beep(1568, 300);
    leds::flash(0, 255, 60);
    if (robotOn) return;
    gotStars = 1;
    int t = (int)(flightT + 0.5f);  // the time the screen shows
    if (lostParts == 0 && !usedCk) gotStars = t <= starTime(misN) ? 3 : 2;
    bool first = stars[misN] == 0;
    gain = missionPay(misN);
    money += gain;
    if (gotStars > stars[misN]) stars[misN] = gotStars;
    if (!usedCk && (bestT[misN] == 0 || t < bestT[misN])) {
      bestT[misN] = t;
      newBestT = true;
    }
    saveProgress();
    if (!noSave) profileXP(first ? 40 : 10);
    return;
  }
  beep(110, 500);
  leds::flash(255, 0, 0);
  for (int k = 0; k < 10; k++) {
    if (result == RES_CRASH)
      spawnPuff(PF_FIRE, pl.p[0] + rnd(-2, 2), pl.p[1] + rnd(0, 2), pl.p[2] + rnd(-2, 2), rnd(-4, 4), rnd(2, 8), rnd(-4, 4), 1.8f, 2.2f);
    else if (result == RES_SPLASH)
      spawnPuff(PF_SPLASH, pl.p[0] + rnd(-2, 2), 0.5f, pl.p[2] + rnd(-2, 2), rnd(-5, 5), rnd(8, 16), rnd(-5, 5), 1.6f, 1.0f);
  }
}

void flyLoop(float dt) {
  skipDraw = false;
  if (result == RES_NONE) {
    if (robotOn) {
      flyRobot(dt);
      arcadeAwake();  // nobody presses a key while the robot flies
      if (demo && result == RES_NONE && screenT > 0.5f &&
          (okPressed() || kBack() || M5.BtnA.wasPressed() || M5.BtnC.wasPressed() || pad::Select.wasPressed() ||
           pad::Up.wasPressed() || pad::Down.wasPressed() || pad::Left.wasPressed() || pad::Right.wasPressed())) {  // enough seen
        lg::add("catlane watch stop m=%d t=%d", misN, (int)flightT);
        demo = robotOn = false;
        windX = windZ = windGust = 0;
        openBrief(misN);
        return;
      }
    } else {
      flyHuman(dt);
      if (!(pl.onGround || pl.onWater) || pl.airspeed > 3) arcadeAwake();  // on a long straight leg no key is pressed
    }
    if (result != RES_NONE) endFlight();
    else if (!robotOn && keysArmed && (pad::Select.wasHold() || M5.BtnB.wasHold())) {  // (not the hold that picked FLY)
      screen = S_PAUSE;
      screenT = 0;
      pmSel = 0;
      beep(500, 40);
      lg::add("catlane pause");
    }
  } else {
    resultT += dt;
    if (resultT > 1.6f) {
      screen = S_RESULT;
      screenT = 0;
    }
  }
  if (flyMsgT > 0) flyMsgT -= dt;
  updatePuffs(dt);
  flightCam(dt);
  updateSight();
  // a robot in a hurry (a test) only shows every fourth picture
  if (robotOn && speedX > 4 && frameNo % 4 && result == RES_NONE) { skipDraw = true; return; }
  drawFlight();
}

void pauseLoop() {
  static char l1[24], l2[24], l3[24], l4[24], l5[24];
  snprintf(l1, sizeof(l1), "CO-PILOT: %s", easy ? "ON" : "OFF");
  snprintf(l2, sizeof(l2), "TILT TO STEER: %s", arcadeTiltWanted() ? "ON" : "OFF");
  snprintf(l3, sizeof(l3), "VIEW: %s", camMode ? "COCKPIT" : "FROM BEHIND");
  snprintf(l4, sizeof(l4), "WHEELS: %s", gearOut ? "OUT" : "IN");
  snprintf(l5, sizeof(l5), "FLAPS: %s", flapsOn ? "DOWN" : "UP");
  const char* lines[10];
  int ids[10], n = 0;
  auto add = [&](const char* s, int id) { lines[n] = s; ids[n] = id; n++; };
  add("FLY ON", 0);
  if (gearByHand()) add(l4, 7);
  if (gearByHand() && hasFlaps && !pad::present) add(l5, 8);  // without the gamepad B moves the wheels then
  add("START AGAIN", 1);
  if (ck.on) add("FROM THE LAST LANDING", 2);
  add(l1, 3);
  if (pad::present) add(l2, 4);  // without the gamepad tilt is the only stick: nothing to choose
  add(l3, 5);
  add(misN == 0 ? "LAND HERE: STOP" : "GIVE UP", 6);
  if (pmSel >= n) pmSel = n - 1;
  bool sure = surePick();  // the three switches are saved: SELECT + START must not flip one on the way out
  int pick = listKeys(pmSel, n);
  int id = pick == -2 ? 0 : pick >= 0 ? ids[pick] : -1;
  if (id >= 3 && id <= 5 && !sure) id = -1;
  if (id == 0) {
    keysArmed = false;  // or the key that picked this would give gas or drop a catomb
    screen = S_FLY;
    tiltCentre();
    lg::add("catlane fly on");
  } else if (id == 1) {
    startFlight(misN, flyDesign, false, flyPaint);
    return;
  } else if (id == 2) {
    fromCheckpoint();
    return;
  } else if (id == 3) {
    easy = !easy;
    ap.bank = clampf(pl.bank(), -0.75f, 0.75f);
    ap.gam = ap.pint = 0;
    lg::add("catlane copilot=%d", (int)easy);
  } else if (id == 4) {
    arcadeTiltSet(!arcadeTiltWanted());  // the same switch as GYROSCOPE in the main menu: saved and logged there
  } else if (id == 5) {
    camMode ^= 1;
    lg::add("catlane view=%d", (int)camMode);
  } else if (id == 7) toggleGear();
  else if (id == 8) toggleFlaps();
  else if (id == 6) {
    lg::add("catlane give up m=%d", misN);
    saveProgress();
    leaveFlight();
    return;
  }
  drawFlight();
  panel(56, 28, 208, n * 20 + 14);
  drawList(lines, n, pmSel, 64, 35, 192, 20);
}

void resultLoop(float dt) {
  updatePuffs(dt);
  drawFlight();
  char s[64], d[16];
  const char* lines[4];
  int ids[4], n = 0;
  auto add = [&](const char* t, int id) { lines[n] = t; ids[n] = id; n++; };
  bool win = result == RES_WIN;
  if (robotOn) add("BACK", 0);
  else if (win) {
    add("GO ON", 0);
    add("FLY IT AGAIN", 1);
  } else {
    add(misN == 0 ? "FLY AGAIN" : "TRY AGAIN", 1);
    if (ck.on) add("FROM THE LAST LANDING", 2);
    add("TO THE HANGAR", 3);
    add(misN == 0 ? "BACK" : "GIVE UP", 0);
  }
  if (rsSel >= n) rsSel = n - 1;
  int pick = screenT > 0.4f ? listKeys(rsSel, n) : -1;
  int id = pick == -2 ? 0 : pick >= 0 ? ids[pick] : -1;
  if (id == 0) {
    if (demo) {
      demo = robotOn = false;
      windX = windZ = windGust = 0;
      openBrief(misN);
    } else leaveFlight();
    return;
  } else if (id == 1) {
    startFlight(misN, flyDesign, false, flyPaint);
    return;
  } else if (id == 2) {
    fromCheckpoint();
    return;
  } else if (id == 3) {
    cameFrom = 1;
    leaveFlight();
    return;
  }

  panel(36, 18, 248, 200, win ? C_GREEN : C_RED);
  static const char* const head[] = {"", "MISSION DONE!", "CRASHED!", "SPLASH!", "UPSIDE DOWN!", "TOO SLOW!", "NO CATOMBS LEFT"};
  static const char* const tip[] = {"", "", "Come down slowly, and land on the wheels.", "The cat got wet. Only floats land on water (wheels in!).",
                                    "It lies on its back. Land with the wings level.", "The time ran out. Fly a tighter line.",
                                    "The catombs are gone and the target is not."};
  text(head[result], 160, 26, &fonts::Font4, win ? C_GREEN : C_RED);
  int y = 58;
  if (win && !robotOn) {
    for (int i = 0; i < 3; i++) drawStar(128 + i * 32, y + 10, 11, i < gotStars ? C_YELLOW : C_DARK);
    fmtTime(d, sizeof(d), (int)(flightT + 0.5f));
    snprintf(s, sizeof(s), "TIME %s%s", d, newBestT ? "  NEW BEST!" : "");
    text(s, 160, y + 26, &fonts::Font2, C_WHITE);
    snprintf(s, sizeof(s), "+ $%d", gain);
    text(s, 160, y + 44, &fonts::Font2, C_YELLOW);
    if (gotStars == 3) snprintf(s, sizeof(s), "Purrfect flying!");
    else if (usedCk) snprintf(s, sizeof(s), "More stars: fly it in one go.");
    else if (lostParts) snprintf(s, sizeof(s), "More stars: do not break anything.");
    else {
      fmtTime(d, sizeof(d), starTime(misN));
      snprintf(s, sizeof(s), "Three stars: be done in %s.", d);
    }
    text(s, 160, y + 64, &fonts::Font0, C_GREY);
    y += 80;
  } else if (win) {
    fmtTime(d, sizeof(d), (int)(flightT + 0.5f));
    snprintf(s, sizeof(s), "The robot cat took %s.", d);
    text(s, 160, y + 6, &fonts::Font2, C_WHITE);
    y += 40;
  } else {
    wrapText(tip[result], 160, y + 2, 34, 11, &fonts::Font0, C_WHITE, textdatum_t::top_center);
    y += 34;
  }
  drawList(lines, n, rsSel, 64, y, 192, 20);
  snprintf(s, sizeof(s), "top speed %d km/h   highest %d m", (int)(topSpeed * 3.6f + 0.5f), (int)topAlt);
  text(s, 160, 204, &fonts::Font0, C_GREY);
}
