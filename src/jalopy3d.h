// JUNK JALOPY 3D - the driving view. This file is included inside namespace jalopy.
// The physics is the same side-on simulation as the 2D game. On top of that the
// vehicle gets a sideways position (steering), there are rocks to dodge and stars
// to grab, and everything is drawn in 3D from a camera behind the vehicle.
//
// World axes: x = towards the flag, y = down (like the 2D game), z = to the right.
//
// Extras: boost pads, coins that go into a bank (more money for parts), three camera
// views (tap B), dust / splashes / confetti, a shadow, trees, day - sunset - night,
// rocks that slide about on later levels, air time and flip bonuses, a speedometer.

struct V3 { float x, y, z; };

const float ROAD_W = 96;     // half width of the road
const float SIDE_MAX = 72;   // how far the vehicle can move away from the centre line
const float BODY_W = 8;      // half width of one lane of the vehicle
const float FAR_Z = 1400;    // the land goes this far to both sides
const int VIEW_Y0 = 20, VIEW_Y1 = 220;
const float VCX = 160, VCY = 112, FOC = 230, NEARZ = 14;
float vcX = VCX, vcY = VCY;  // centre of the picture; the garage moves it into its own window
const float STEER_SIGN = -1;  // flip to +1 if left/right feel reversed

static const uint16_t G_GRASS1 = rgb(72, 180, 40), G_GRASS2 = rgb(108, 216, 50);
static const uint16_t G_ROAD1 = rgb(216, 182, 110), G_ROAD2 = rgb(180, 150, 100);
static const uint16_t G_CLIFF = rgb(140, 96, 56), G_ABYSS = rgb(36, 36, 40), G_FAR = rgb(110, 170, 90);
static const uint16_t M_GROUND1 = rgb(160, 160, 170), M_GROUND2 = rgb(130, 130, 140);
static const uint16_t M_ROAD1 = rgb(100, 100, 130), M_ROAD2 = rgb(70, 70, 100);
static const uint16_t M_CLIFF = rgb(90, 90, 96), M_FAR = rgb(110, 110, 130);
static const uint16_t G_WATER1 = rgb(40, 110, 220), G_WATER2 = rgb(70, 150, 255);
// the volcano levels: dark rock and lava
static const uint16_t V_GROUND1 = rgb(84, 62, 58), V_GROUND2 = rgb(70, 50, 48), V_ROAD1 = rgb(130, 118, 116);
static const uint16_t V_ROAD2 = rgb(108, 98, 96), V_CLIFF = rgb(52, 38, 36), V_FAR = rgb(58, 36, 32);
static const uint16_t V_LAVA1 = rgb(255, 110, 20), V_LAVA2 = rgb(255, 170, 40);
static const uint16_t G_ICE1 = rgb(214, 238, 255), G_ICE2 = rgb(190, 224, 250), G_ICEWALL = rgb(140, 190, 235);

// ---------- steering: tilt the M5, or turn the knob if there is no motion sensor ----------
// Tilt can be switched off in the menu (GYROSCOPE). Then the gamepad does it all: left / right
// steer, and hold B + up / down picks the lane in the garage.
bool imuOk = false;
bool tiltSteers() { return imuOk && arcadeTilt(); }
float laneRef = 0, laneTilt = 0;  // garage: how the M5 was held when you came in, and how far it is tipped now
int kPin[4], kMin[4], kMax[4], nK = 0, kAct = 0;
float steer = 0;  // -1 = full left .. +1 = full right

void addKnobPin(int8_t p) {
  if (p < 0 || nK >= 4) return;
  if (digitalPinToAnalogChannel(p) < 0) return;
  for (int i = 0; i < nK; i++)
    if (kPin[i] == p) return;
  kPin[nK] = p; kMin[nK] = 4095; kMax[nK] = 0;
  nK++;
}

void setupSteer() {
  imuOk = M5.Imu.isEnabled();
  if (imuOk) return;
  addKnobPin(M5.getPin(m5::pin_name_t::port_c_pin1));
  addKnobPin(M5.getPin(m5::pin_name_t::port_b_pin1));
  analogReadResolution(12);
}

void readSteer() {
  float t = 0;
  if (tiltSteers()) {
    float ax, ay, az;
    M5.Imu.update();
    M5.Imu.getAccel(&ax, &ay, &az);
    float g = sqrtf(ax * ax + ay * ay + az * az);
    if (g > 0.3f) {
      // how far the M5 leans to one side; works flat on the hand or held upright
      float roll = asinf(constrain(ax / g, -1.0f, 1.0f)) * 57.2958f * STEER_SIGN;
      if (roll > 3) t = min((roll - 3) / 20.0f, 1.0f);
      else if (roll < -3) t = max((roll + 3) / 20.0f, -1.0f);
    }
  } else if (nK > 0) {
    // follow the pin that really moves, like the other games do
    for (int i = 0; i < nK; i++) {
      int v = analogRead(kPin[i]);
      if (v < kMin[i]) kMin[i] = v;
      if (v > kMax[i]) kMax[i] = v;
    }
    for (int i = 0; i < nK; i++)
      if (kMax[i] - kMin[i] > kMax[kAct] - kMin[kAct] + 600) kAct = i;
    if (kMax[kAct] - kMin[kAct] > 500) {  // only once the knob has been turned
      float k = constrain((analogRead(kPin[kAct]) - 120) / 3500.0f, 0.0f, 1.0f);
      t = (k - 0.5f) * 2.4f;
      if (fabsf(t) < 0.12f) t = 0;
      t = constrain(t, -1.0f, 1.0f);
    }
  }
  // the gamepad's left and right beat the tilt
  if (pad::Left.isPressed()) t = -1;
  if (pad::Right.isPressed()) t = 1;
  steer += (t - steer) * 0.35f;
}

// The garage: tip the M5 away from you for the far lane, towards you for the near lane.
float pitchDeg() {
  float ax, ay, az;
  M5.Imu.update();
  M5.Imu.getAccel(&ax, &ay, &az);
  return atan2f(ay, az) * 57.2958f;
}

bool laneTiltOn = false;  // tilt picked the lane on the frame before

void calibrateLane() {
  laneTilt = 0;
  laneTiltOn = tiltSteers();
  if (imuOk && !laneTiltOn) return;  // tilt is switched off: the lane stays where the gamepad put it
  curZ = 1;
  laneByPad = false;
  if (imuOk) laneRef = pitchDeg();
}

void readLane() {
  int was = curZ;
  bool on = tiltSteers();
  if (on && !laneTiltOn) { laneRef = pitchDeg(); laneTilt = 0; }  // tilt has just come on (the gamepad went away): this is "level" now
  laneTiltOn = on;
  if (on) {
    float d = laneRef - pitchDeg();  // + = tipped away from you
    if (d > 180) d -= 360;
    if (d < -180) d += 360;
    laneTilt += (d - laneTilt) * 0.3f;
    if (laneTilt > 13) curZ = 0;
    else if (laneTilt < -13) curZ = 2;
    else if (fabsf(laneTilt) < 7) curZ = 1;
  } else if (nK > 0) {  // no motion sensor: the knob picks the lane
    for (int i = 0; i < nK; i++) {
      int v = analogRead(kPin[i]);
      if (v < kMin[i]) kMin[i] = v;
      if (v > kMax[i]) kMax[i] = v;
    }
    for (int i = 0; i < nK; i++)
      if (kMax[i] - kMin[i] > kMax[kAct] - kMin[kAct] + 600) kAct = i;
    if (kMax[kAct] - kMin[kAct] > 500) curZ = constrain((analogRead(kPin[kAct]) - 120) * 3 / 3500, 0, 2);
  }
  if (curZ != was) M5.Speaker.tone(500 + curZ * 80, 15);
}

// ---------- things on the road ----------
struct Rock3 { float x, y, z, t, vx, vy, vz, z0, amp; };  // t < 0: still standing, else seconds since it was hit; amp = how far it slides
const int MAX_ROCKS = 10;
Rock3 rocks[MAX_ROCKS];
int nRocks = 0;
struct Star3 { float x, y, z; bool got; };
Star3 stars3[3];
int starsGot = 0;

float latZ = 0, latV = 0, yawVis = 0;  // sideways position, speed, and how far the nose is turned
float extLo = 0, extHi = 0, extDown = 0;  // size of the vehicle: back, front, bottom
float shake3 = 0;
float camFx = 0, camFz = 0, camPy = 0, camTy = 0;

struct Pad3 { float x, z, cool; };  // boost pads on the road
const int MAX_PADS = 3;
Pad3 pads[MAX_PADS];
int nPads = 0;
struct Coin3 { float x, y, z; bool got; };
const int MAX_COINS = 10;
Coin3 coins[MAX_COINS];
int coinsRun = 0;  // collected on this run; they go to the bank when you reach the flag
struct Puff3 { float x, y, z, vx, vy, vz, life, max; uint8_t kind; };  // 0 dust, 1 splash, 2 bits of rock, 3 confetti
const int MAX_PUFFS = 36;
Puff3 puffs[MAX_PUFFS];
int camMode = 0;                // 0 = behind, 1 = high up, 2 = from the side
float airT = 0, flipAcc = 0;    // time in the air, and how far the vehicle has turned over up there
char trickMsg[40];
int tod = 0, landK = 256;       // time of day (0 day, 1 sunset, 2 night) and how bright the land is

void spawnPuff(uint8_t kind, float x, float y, float z, float vx, float vy, float vz, float life) {
  for (auto& p : puffs) {
    if (p.life > 0) continue;
    p = {x, y, z, vx, vy, vz, life, life, kind};
    return;
  }
}

void updatePuffs(float dt) {
  for (auto& p : puffs) {
    if (p.life <= 0) continue;
    p.life -= dt;
    if (p.kind) p.vy += 320 * dt;
    p.x += p.vx * dt; p.y += p.vy * dt; p.z += p.vz * dt;
  }
}

// height at which things float above the road: over water and canyons too
float hoverY(float x) {
  float g = sim.groundY(x);
  if (sim.inLake(x) && g > WATER_Y) g = WATER_Y;
  const Level& lv = *sim.lv;
  if (lv.ice1 > lv.ice0 && x > lv.ice0 * SEG && x < lv.ice1 * SEG) {
    // on a frozen lake you drive over the ice; under an ice sheet you dive
    return lv.h[lv.ice0] <= ICE_TOP + 1 ? ICE_TOP : WATER_Y + SUB_DEPTH + 6;
  }
  if (g > 600) {  // over a canyon: where a jump would pass
    int i = (int)(x / SEG);
    while (i > 1 && sim.lv->h[i] > 600) i--;
    g = sim.lv->h[i] - 30;
  }
  return g;
}

void trick(const char* what, int bonus) {
  coinsRun += bonus;
  snprintf(trickMsg, sizeof(trickMsg), "%s  +$%d", what, bonus);
  msg = trickMsg; msgT = 2.0f;
  M5.Speaker.tone(1320, 120);
}

// reaching the flag: the coins are yours, and there is confetti
void win3D() {
  bank = min(BANK_MAX, bank + coinsRun);
  static const float side[2] = {-ROAD_W, ROAD_W};
  float x = sim.lv->flag * SEG, g = sim.groundY(x);
  for (int i = 0; i < 30; i++)
    spawnPuff(3, x + random(-10, 40), g - 50, side[i & 1] * (random(100) / 100.0f), random(-40, 80), -random(120, 260),
              random(-60, 61), 2.5f);
}

uint32_t rng3 = 1;
uint32_t rnd3() { rng3 = rng3 * 1664525u + 1013904223u; return rng3 >> 10; }
float lane3(uint32_t n) { return ((int)(n % 3) - 1) * 54.0f; }

// Every level always gets the same stars and rocks.
void layout3D() {
  const Level& lv = L();
  rng3 = 4321u + (uint32_t)level * 7919u;
  float x0 = START_X + 160, x1 = lv.flag * SEG - 60;
  for (int k = 0; k < 3; k++) {
    float x = x0 + (x1 - x0) * (0.2f + 0.3f * k);
    stars3[k] = {x, hoverY(x) - 26, lane3(rnd3()), false};
  }
  starsGot = 0;

  nRocks = 0;
  int want = min(MAX_ROCKS, 3 + level / 2);
  for (int tries = 0; tries < 80 && nRocks < want; tries++) {
    int i = 6 + (int)(rnd3() % (uint32_t)max(1, lv.flag - 8));
    if (i < 2 || i >= lv.flag - 2 || i + 2 >= lv.n) continue;
    bool flat = true;  // only on flat, dry ground, and not right at the edge of a canyon
    for (int j = i - 1; j <= i + 2; j++)
      if (lv.h[j] > 600) flat = false;
    if (!flat || abs(lv.h[i + 1] - lv.h[i]) > 16) continue;
    float x = (i + 0.5f) * SEG;
    if (sim.inLake(x) && sim.groundY(x) > WATER_Y - 8) continue;
    bool close = false;
    for (int r = 0; r < nRocks; r++)
      if (fabsf(rocks[r].x - x) < 110) close = true;
    if (close) continue;
    float z = lane3(rnd3());
    for (auto& s : stars3)
      if (fabsf(s.x - x) < 90 && s.z == z) z = lane3((uint32_t)(z / 54.0f + 2));  // never hide a star behind a rock
    // from level 6 on, every second rock slides from side to side
    float amp = (level >= 5 && (nRocks & 1)) ? 38.0f : 0.0f;
    rocks[nRocks++] = {x, sim.groundY(x), z, -1, 0, 0, 0, z, amp};
  }

  // boost pads: on flat ground, away from the rocks
  nPads = 0;
  int wantPads = 1 + level % 3;
  for (int tries = 0; tries < 60 && nPads < wantPads; tries++) {
    int i = 5 + (int)(rnd3() % (uint32_t)max(1, lv.flag - 7));
    if (i < 2 || i >= lv.flag - 1 || i + 2 >= lv.n) continue;
    if (lv.h[i] > 600 || lv.h[i + 1] > 600 || abs(lv.h[i + 1] - lv.h[i]) > 16) continue;
    float x = (i + 0.5f) * SEG;
    if (sim.inLake(x) && sim.groundY(x) > WATER_Y - 8) continue;
    bool close = false;
    for (int r = 0; r < nRocks; r++)
      if (fabsf(rocks[r].x - x) < 100) close = true;
    for (int q = 0; q < nPads; q++)
      if (fabsf(pads[q].x - x) < 200) close = true;
    if (close) continue;
    pads[nPads++] = {x, lane3(rnd3()), 0};
  }

  // a wavy line of coins from the start to the flag
  for (int k = 0; k < MAX_COINS; k++) {
    float x = START_X + 110 + (lv.flag * SEG - 40 - START_X - 110) * (k + 0.5f) / MAX_COINS;
    float z = lane3((uint32_t)(k / 2 + level));
    for (int r = 0; r < nRocks; r++)
      if (fabsf(rocks[r].x - x) < 60 && rocks[r].amp == 0 && rocks[r].z == z) z = lane3((uint32_t)(z / 54.0f + 2));
    coins[k] = {x, hoverY(x) - 16, z, false};
  }
  coinsRun = 0;
}

void start3D() {
  latZ = latV = yawVis = steer = 0;
  shake3 = 0;
  extLo = extHi = extDown = 0;
  for (int i = 0; i < sim.n; i++) {
    extLo = min(extLo, sim.lx[i]);
    extHi = max(extHi, sim.lx[i]);
    extDown = max(extDown, sim.ly[i]);
  }
  layout3D();
  for (auto& p : puffs) p.life = 0;
  airT = flipAcc = 0;
  tod = sim.lv->theme != 0 ? 0 : level % 3;  // day, sunset, night, day, ...
  landK = tod == 2 ? 150 : tod == 1 ? 220 : 256;
  camFx = sim.x; camFz = 0;
  camPy = sim.y - 85; camTy = sim.y - 18;
  msg = tiltSteers() ? "Tilt the M5 to steer!" : imuOk ? "LEFT and RIGHT steer!" : "Turn the knob to steer!";
  msgT = 3.0f;
}

// ground height as the camera sees it: no start wall, and canyons do not count
float camGround(float x) {
  if (x < SEG) return sim.lv->h[1];
  float g = sim.groundY(x);
  return g > 600 ? 1e9f : g;
}

// called once per frame after the physics
void update3D(float dt) {
  readSteer();
  float sp = fabsf(sim.vx);
  float grip = constrain(sp / 50.0f, 0.2f, 1.0f);  // a standing vehicle hardly turns
  latV += (steer * 120 * grip - latV) * min(1.0f, dt * 6);
  latZ += latV * dt;
  if (fabsf(latZ) > SIDE_MAX) {  // scraping along the edge of the road costs speed
    latZ = latZ > 0 ? SIDE_MAX : -SIDE_MAX;
    latV = 0;
    if (fabsf(steer) > 0.3f) sim.vx *= 1 - min(1.0f, dt * 0.8f);
  }
  yawVis += (atan2f(latV, max(sp, 70.0f)) * 0.9f - yawVis) * min(1.0f, dt * 8);
  if (shake3 > 0) shake3 -= dt;

  for (int r = 0; r < nRocks; r++) {
    Rock3& k = rocks[r];
    if (k.t >= 0) {  // knocked away: it tumbles off
      k.t += dt;
      k.vy += 500 * dt;
      k.x += k.vx * dt; k.y += k.vy * dt; k.z += k.vz * dt;
      continue;
    }
    if (k.amp > 0) k.z = constrain(k.z0 + sinf(stateT * 1.4f + r) * k.amp, -SIDE_MAX, SIDE_MAX);
    if (k.x < sim.x + extLo - 16 || k.x > sim.x + extHi + 16) continue;
    if (fabsf(k.z - latZ) > 30 || sim.y + extDown + 10 < k.y - 22) continue;
    k.t = 0;
    k.vx = sim.vx * 0.5f + 50; k.vy = -190; k.vz = k.z >= latZ ? 110 : -110;
    sim.vx *= 0.35f;
    sim.vy -= 30;
    shake3 = 0.35f;
    say("OUCH! Steer round the rocks", 140);
    for (int i = 0; i < 8; i++)
      spawnPuff(2, k.x, k.y - 12, k.z, random(-60, 120), -random(80, 220), random(-90, 91), 0.9f);
  }
  for (auto& s : stars3) {
    if (s.got) continue;
    if (s.x < sim.x + extLo - 20 || s.x > sim.x + extHi + 20) continue;
    if (fabsf(s.z - latZ) > 36 || fabsf(s.y - sim.y) > 110) continue;
    s.got = true;
    starsGot++;
    M5.Speaker.tone(1760, 90);
  }
  for (auto& c : coins) {
    if (c.got) continue;
    if (c.x < sim.x + extLo - 18 || c.x > sim.x + extHi + 18) continue;
    if (fabsf(c.z - latZ) > 32 || fabsf(c.y - sim.y) > 90) continue;
    c.got = true;
    coinsRun++;
    M5.Speaker.tone(2100, 30);
  }
  bool low = sim.y + extDown + 12 > sim.groundY(sim.x);  // the wheels are near the road
  for (int q = 0; q < nPads; q++) {
    Pad3& pd = pads[q];
    if (pd.cool > 0) { pd.cool -= dt; continue; }
    if (!low || pd.x < sim.x + extLo - 10 || pd.x > sim.x + extHi + 10 || fabsf(pd.z - latZ) > 32) continue;
    pd.cool = 1.5f;
    sim.vx = min(sim.vx + 150, 420.0f);
    msg = "BOOST!"; msgT = 1.0f;
    M5.Speaker.tone(990, 200);
  }

  // tricks: a long time in the air, or a full turn over, earn coins
  bool wet = sim.inLake(sim.x) && sim.y + extDown + 9 > WATER_Y;
  if (!sim.grounded && !wet) {
    airT += dt;
    flipAcc += sim.w * dt;
    if (fabsf(flipAcc) > 5.8f) { flipAcc = 0; trick("FLIP!", 10); }
  } else {
    if (airT > 1.2f) {
      char what[24];
      snprintf(what, sizeof(what), "AIR TIME %.1fs", airT);
      trick(what, min(10, (int)(airT * 3)));
    }
    airT = flipAcc = 0;
  }

  // dust behind the wheels, spray on the water
  if (sim.grounded && sp > 70 && random(100) < 40)
    spawnPuff(0, sim.x + extLo, sim.y + extDown + 6, latZ + random(-12, 13), -sim.vx * 0.1f, -14, random(-10, 11), 0.6f);
  if (wet && sp > 40 && random(100) < 50)
    spawnPuff(1, sim.x + extLo, WATER_Y, latZ + random(-14, 15), -sim.vx * 0.2f, -random(70, 130), random(-30, 31), 0.6f);
  updatePuffs(dt);

  // camera: behind, above and a little to the left of the vehicle
  camFx += (sim.x + sim.vx * 0.15f - camFx) * min(1.0f, dt * 6);
  camFz += (latZ - camFz) * min(1.0f, dt * 5);
  camTy += (sim.y - 18 - camTy) * min(1.0f, dt * 6);
  float px = camFx - 195;
  float wantY = sim.y - 85;
  static const float ts[3] = {0.0f, 0.3f, 0.6f};
  for (float t : ts) {  // never let a hill get between the camera and the vehicle
    float lim = (camGround(px + (sim.x - px) * t) - 38 - t * sim.y) / (1 - t);
    if (lim < wantY) wantY = lim;
  }
  // a submarine goes deep, but the camera stays above the water (and the ice) and looks down at it
  if (sim.inLake(sim.x) && wantY > WATER_Y - 70) wantY = WATER_Y - 70;
  camPy += (wantY - camPy) * min(1.0f, dt * (wantY < camPy ? 9.0f : 3.0f));
}

// ---------- camera ----------
V3 camP, camR, camU, camF;

void lookAt(float px, float py, float pz, float tx, float ty, float tz) {
  camP = {px, py, pz};
  float fx = tx - px, fy = ty - py, fz = tz - pz;
  float l = 1.0f / sqrtf(fx * fx + fy * fy + fz * fz);
  camF = {fx * l, fy * l, fz * l};
  float fl = sqrtf(camF.x * camF.x + camF.z * camF.z);
  if (fl < 0.01f) fl = 0.01f;
  camR = {-camF.z / fl, 0, camF.x / fl};
  camU = {camF.x * camF.y / fl, -fl, camF.y * camF.z / fl};
}

inline V3 toCam(float x, float y, float z) {
  float dx = x - camP.x, dy = y - camP.y, dz = z - camP.z;
  return {dx * camR.x + dy * camR.y + dz * camR.z, dx * camU.x + dy * camU.y + dz * camU.z,
          dx * camF.x + dy * camF.y + dz * camF.z};
}
inline V3 rotCam(const V3& v) {
  return {v.x * camR.x + v.y * camR.y + v.z * camR.z, v.x * camU.x + v.y * camU.y + v.z * camU.z,
          v.x * camF.x + v.y * camF.y + v.z * camF.z};
}
inline void proj(const V3& p, int& sx, int& sy) {
  float k = FOC / p.z;
  sx = (int)(vcX + p.x * k);
  sy = (int)(vcY - p.y * k);
}

uint16_t shade(uint16_t c, int k) {  // k = 256 keeps the colour, less is darker
  int r = ((c >> 11) & 31) * k >> 8, g = ((c >> 5) & 63) * k >> 8, b = (c & 31) * k >> 8;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

inline uint16_t lit(uint16_t c) { return landK == 256 ? c : shade(c, landK); }  // darker at sunset and at night

// ---------- land: flat polygons, cut off at the edges of the view ----------
const float KX = 162.0f / FOC, KYT = (VCY - VIEW_Y0 + 2) / FOC, KYB = (VIEW_Y1 - VCY + 2) / FOC;

inline float planeDist(const V3& p, int pl) {
  switch (pl) {
    case 0: return p.z - NEARZ;
    case 1: return p.x + p.z * KX;
    case 2: return p.z * KX - p.x;
    case 3: return p.z * KYT - p.y;
    default: return p.y + p.z * KYB;
  }
}

// draws a flat polygon given by corners in the world (at most 8 of them)
void polyW(const V3* w, int n, uint16_t col) {
  V3 a[16], b[16];
  for (int i = 0; i < n; i++) a[i] = toCam(w[i].x, w[i].y, w[i].z);
  V3 *in = a, *out = b;
  for (int pl = 0; pl < 5; pl++) {
    int m = 0;
    for (int i = 0; i < n; i++) {
      const V3& p = in[i];
      const V3& q = in[i + 1 < n ? i + 1 : 0];
      float dp = planeDist(p, pl), dq = planeDist(q, pl);
      if (dp >= 0) out[m++] = p;
      if ((dp >= 0) != (dq >= 0)) {
        float t = dp / (dp - dq);
        out[m++] = {p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t, p.z + (q.z - p.z) * t};
      }
    }
    n = m;
    if (n < 3) return;
    V3* tmp = in; in = out; out = tmp;
  }
  int xs[16], ys[16];
  for (int i = 0; i < n; i++) proj(in[i], xs[i], ys[i]);
  for (int i = 1; i + 1 < n; i++) cv.fillTriangle(xs[0], ys[0], xs[i], ys[i], xs[i + 1], ys[i + 1], col);
}

// a rectangle of ground from x0 to x1 (heights y0, y1) and from z0 to z1
void groundQuad(float x0, float y0, float x1, float y1, float z0, float z1, uint16_t col) {
  V3 q[4] = {{x0, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {x0, y0, z1}};
  polyW(q, 4, col);
}

// a stretch of land with the road on it; i = segment number (for the stripes)
void landStrip(float x0, float y0, float x1, float y1, int i, bool detail) {
  int th = sim.lv->theme;  // 0 = earth, 1 = moon, 2 = volcano
  static const uint16_t cCliff[3] = {G_CLIFF, M_CLIFF, V_CLIFF}, cG1[3] = {G_GRASS1, M_GROUND1, V_GROUND1};
  static const uint16_t cG2[3] = {G_GRASS2, M_GROUND2, V_GROUND2}, cR1[3] = {G_ROAD1, M_ROAD1, V_ROAD1};
  static const uint16_t cR2[3] = {G_ROAD2, M_ROAD2, V_ROAD2};
  bool deep = y0 > 600 && y1 > 600;
  bool cliff = fabsf(y1 - y0) > (x1 - x0) * 1.4f;
  uint16_t g = deep ? G_ABYSS : cliff ? cCliff[th] : (i & 1) ? cG1[th] : cG2[th];
  groundQuad(x0, y0, x1, y1, -FAR_Z, FAR_Z, lit(g));
  if (deep || cliff) return;
  groundQuad(x0, y0, x1, y1, -ROAD_W, ROAD_W, lit((i & 1) ? cR1[th] : cR2[th]));
  if (!detail) return;
  uint16_t kerb = lit((i & 1) ? C_RED : C_WHITE);
  groundQuad(x0, y0, x1, y1, -ROAD_W - 8, -ROAD_W, kerb);
  groundQuad(x0, y0, x1, y1, ROAD_W, ROAD_W + 8, kerb);
  if (i & 1) groundQuad(x0, y0, x1, y1, -2.5f, 2.5f, C_WHITE);
}

void drawSegmentLand(int i, bool detail) {
  const Level& lv = *sim.lv;
  float x0 = i * SEG, x1 = x0 + SEG, y0 = lv.h[i], y1 = lv.h[i + 1];
  bool lake = lv.lake0 >= 0 && i >= lv.lake0 && i < lv.lake1;
  uint16_t wcol = lv.theme == 2 ? ((i & 1) ? V_LAVA1 : V_LAVA2) : lit((i & 1) ? G_WATER1 : G_WATER2);
  if (!lake || (y0 <= WATER_Y && y1 <= WATER_Y)) { landStrip(x0, y0, x1, y1, i, detail); return; }
  if (y0 > WATER_Y && y1 > WATER_Y) { groundQuad(x0, WATER_Y, x1, WATER_Y, -FAR_Z, FAR_Z, wcol); return; }
  float xm = x0 + (WATER_Y - y0) / (y1 - y0) * SEG;  // the shore line
  if (y0 > WATER_Y) {
    groundQuad(x0, WATER_Y, xm, WATER_Y, -FAR_Z, FAR_Z, wcol);
    landStrip(xm, WATER_Y, x1, y1, i, detail);
  } else {
    landStrip(x0, y0, xm, WATER_Y, i, detail);
    groundQuad(xm, WATER_Y, x1, WATER_Y, -FAR_Z, FAR_Z, wcol);
  }
}

// one segment of land or water, and the ice sheet if it lies on this one
void drawSegment(int i, bool detail) {
  const Level& lv = *sim.lv;
  drawSegmentLand(i, detail);
  if (lv.ice1 <= lv.ice0 || i < lv.ice0 || i >= lv.ice1) return;
  float x0 = i * SEG, x1 = x0 + SEG;
  groundQuad(x0, ICE_TOP, x1, ICE_TOP, -FAR_Z, FAR_Z, lit((i & 1) ? G_ICE1 : G_ICE2));
  if (i == lv.ice0 && lv.h[i] > ICE_TOP + 1) {  // the edge you see as you come up to it
    V3 q[4] = {{x0, ICE_TOP, -FAR_Z}, {x0, ICE_TOP, FAR_Z}, {x0, WATER_Y, FAR_Z}, {x0, WATER_Y, -FAR_Z}};
    polyW(q, 4, lit(G_ICEWALL));
  }
}

// a low striped wall across the road, from yTop down to yBot
void stripedWall(float x, float yTop, float yBot, int rows, uint16_t c1, uint16_t c2) {
  const int N = 8;
  float dz = 2 * ROAD_W / N, dy = (yBot - yTop) / rows;
  for (int r = 0; r < rows; r++)
    for (int c = 0; c < N; c++) {
      float z0 = -ROAD_W + c * dz, ya = yTop + r * dy;
      V3 q[4] = {{x, ya, z0}, {x, ya, z0 + dz}, {x, ya + dy, z0 + dz}, {x, ya + dy, z0}};
      polyW(q, 4, (r + c) & 1 ? c1 : c2);
    }
}

// ---------- solid things: boxes and wheels in the frame of a body ----------
struct Frame3 { V3 c, f, d, r, eye; };  // centre and axes as the camera sees them; eye = camera in body space
Frame3 bodyFr[MAX_BODIES], tmpFr;
const Frame3* fr = &tmpFr;

void makeFrame(Frame3& o, float x, float y, float z, float pitch, float yaw) {
  float c = cosf(pitch), s = sinf(pitch), cy = cosf(yaw), sy = sinf(yaw);
  V3 F = {c * cy, s, c * sy}, D = {-s * cy, c, -s * sy}, R = {-sy, 0, cy};
  o.c = toCam(x, y, z);
  o.f = rotCam(F); o.d = rotCam(D); o.r = rotCam(R);
  float ex = camP.x - x, ey = camP.y - y, ez = camP.z - z;
  o.eye = {ex * F.x + ey * F.y + ez * F.z, ex * D.x + ey * D.y + ez * D.z, ex * R.x + ey * R.y + ez * R.z};
}

// u = forward, v = down, w = right, measured from the centre of the body
inline V3 lc(float u, float v, float w) {
  return {fr->c.x + u * fr->f.x + v * fr->d.x + w * fr->r.x, fr->c.y + u * fr->f.y + v * fr->d.y + w * fr->r.y,
          fr->c.z + u * fr->f.z + v * fr->d.z + w * fr->r.z};
}

inline void quad2(const int* xs, const int* ys, int i0, int i1, int i2, int i3, uint16_t col) {
  cv.fillTriangle(xs[i0], ys[i0], xs[i1], ys[i1], xs[i2], ys[i2], col);
  cv.fillTriangle(xs[i0], ys[i0], xs[i2], ys[i2], xs[i3], ys[i3], col);
}

// box with centre (u, v, w) and half sizes a (long), b (high), c (wide)
void box(float u, float v, float w, float a, float b, float c, uint16_t col) {
  V3 cc = lc(u, v, w);
  if (cc.z < 40) return;
  int xs[8], ys[8];
  for (int k = 0; k < 8; k++) {
    float sa = (k & 1) ? a : -a, sb = (k & 2) ? b : -b, sc = (k & 4) ? c : -c;
    V3 p = {cc.x + sa * fr->f.x + sb * fr->d.x + sc * fr->r.x, cc.y + sa * fr->f.y + sb * fr->d.y + sc * fr->r.y,
            cc.z + sa * fr->f.z + sb * fr->d.z + sc * fr->r.z};
    proj(p, xs[k], ys[k]);
  }
  float eu = fr->eye.x - u, ev = fr->eye.y - v, ew = fr->eye.z - w;
  if (ev > b) quad2(xs, ys, 2, 3, 7, 6, shade(col, 120));        // underside
  if (eu > a) quad2(xs, ys, 1, 3, 7, 5, shade(col, 230));        // front
  else if (eu < -a) quad2(xs, ys, 0, 2, 6, 4, shade(col, 170));  // back
  if (ew > c) quad2(xs, ys, 4, 5, 7, 6, shade(col, 200));        // right side
  else if (ew < -c) quad2(xs, ys, 0, 1, 3, 2, shade(col, 212));  // left side
  if (ev < -b) quad2(xs, ys, 0, 1, 5, 4, col);                   // top
}

// flat, two-sided shape with four corners given in body space
void flat4(float u0, float v0, float w0, float u1, float v1, float w1, float u2, float v2, float w2,
           float u3, float v3, float w3, uint16_t col) {
  V3 p[4] = {lc(u0, v0, w0), lc(u1, v1, w1), lc(u2, v2, w2), lc(u3, v3, w3)};
  int xs[4], ys[4];
  for (int k = 0; k < 4; k++) {
    if (p[k].z < 40) return;
    proj(p[k], xs[k], ys[k]);
  }
  quad2(xs, ys, 0, 1, 2, 3, col);
}

// wheel on a sideways axle: centre (u, v, w), radius r, half thickness t
void wheel3(float u, float v, float w, float r, float t, float spin, uint16_t tyre, uint16_t hub) {
  const int N = 8;
  V3 cc = lc(u, v, w);
  if (cc.z < 40) return;
  int ax[N], ay[N], bx[N], by[N];
  for (int k = 0; k < N; k++) {
    float a = spin + k * (6.2832f / N), du = cosf(a) * r, dv = sinf(a) * r;
    proj(lc(u + du, v + dv, w + t), ax[k], ay[k]);
    proj(lc(u + du, v + dv, w - t), bx[k], by[k]);
  }
  float eu = fr->eye.x - u, ev = fr->eye.y - v, ew = fr->eye.z - w;
  for (int k = 0; k < N; k++) {  // the tread, where it faces the camera
    float a = spin + (k + 0.5f) * (6.2832f / N);
    if (eu * cosf(a) + ev * sinf(a) < r * 0.92f) continue;
    int j = (k + 1) % N;
    uint16_t c = shade(tyre, (k & 1) ? 256 : 150);
    cv.fillTriangle(ax[k], ay[k], ax[j], ay[j], bx[j], by[j], c);
    cv.fillTriangle(ax[k], ay[k], bx[j], by[j], bx[k], by[k], c);
  }
  const int* fx = ew > t ? ax : (ew < -t ? bx : nullptr);
  const int* fy = ew > t ? ay : by;
  if (!fx) return;
  int cx, cy;
  proj(lc(u, v, ew > t ? w + t : w - t), cx, cy);
  for (int k = 0; k < N; k++) {
    int j = (k + 1) % N;
    cv.fillTriangle(cx, cy, fx[k], fy[k], fx[j], fy[j], shade(tyre, 200));
  }
  int hx[N], hy[N];
  for (int k = 0; k < N; k++) {
    hx[k] = cx + (fx[k] - cx) * 5 / 9;
    hy[k] = cy + (fy[k] - cy) * 5 / 9;
  }
  for (int k = 0; k < N; k++) {
    int j = (k + 1) % N;
    cv.fillTriangle(cx, cy, hx[k], hy[k], hx[j], hy[j], hub);
  }
  cv.drawLine(hx[0], hy[0], hx[4], hy[4], tyre);
  cv.drawLine(hx[2], hy[2], hx[6], hy[6], tyre);
}

// rocket and jet flames: a flickering spike behind the part
void flame3(float u, float v, float w, float len, float wide, uint16_t outer, uint16_t inner) {
  V3 a = lc(u, v, w - wide), b = lc(u, v, w + wide), c = lc(u, v - wide, w), d = lc(u, v + wide, w), tip = lc(u - len, v, w);
  if (a.z < 40 || b.z < 40 || c.z < 40 || d.z < 40 || tip.z < 40) return;
  int x[5], y[5];
  proj(a, x[0], y[0]); proj(b, x[1], y[1]); proj(c, x[2], y[2]); proj(d, x[3], y[3]); proj(tip, x[4], y[4]);
  cv.fillTriangle(x[0], y[0], x[1], y[1], x[4], y[4], outer);
  cv.fillTriangle(x[2], y[2], x[3], y[3], x[4], y[4], outer);
  int mx = (x[0] + x[1]) / 2, my = (y[0] + y[1]) / 2;
  cv.fillTriangle((x[0] + mx) / 2, (y[0] + my) / 2, (x[1] + mx) / 2, (y[1] + my) / 2, (x[4] + mx) / 2, (y[4] + my) / 2, inner);
}

// one part of a vehicle, in its own lane (wheels are drawn separately, see drawItems)
void drawPart3D(const Sim& b, int i) {
  float u = b.lx[i], v = b.ly[i], w = b.lz[i];
  float out = w > 1 ? 1.0f : (w < -1 ? -1.0f : 0.0f);  // which side of the vehicle this lane is on
  const float H = BODY_W;
  bool burn = b.firing && b.fuel > 0;
  switch (b.type[i]) {
    case P_BLOCK:
      box(u, v, w, 8, 8, H, C_WOOD);
      break;
    case P_ENGINE:
      box(u, v + 1, w, 8, 7, H - 1, b.flooded ? rgb(70, 90, 130) : rgb(200, 50, 50));
      box(u - 3, v - 7.5f, w - 4, 1.5f, 2, 1.5f, C_STEEL);
      box(u + 3, v - 7.5f, w + 4, 1.5f, 2, 1.5f, C_STEEL);
      break;
    case P_FLOAT:
      box(u, v + 1, w, 8, 6, H, rgb(240, 130, 30));
      break;
    case P_SAIL: {
      float d = b.lv->wind >= 0 ? 2.5f : -2.5f;
      box(u, v + 7, w, 4, 1, H, C_WOODD);
      box(u, v, w, 1, 8, 1, C_WOODD);
      flat4(u + d, v - 8, w - H - 2, u + d, v - 8, w + H + 2, u + d, v + 4, w + H + 2, u + d, v + 4, w - H - 2,
            rgb(255, 250, 225));
      break;
    }
    case P_WING:  // sticks out sideways: both ways in the middle lane, outwards in a side lane
      box(u, v + 5, w, 1, 3, 1, C_STEEL);
      box(u, v + 1, w + out * 10, 8, 1.5f, out ? H + 10 : H + 16, rgb(150, 190, 240));
      break;
    case P_BALLOON: {
      V3 a = lc(u, v + 8, w), c = lc(u, v - 2, w);
      if (a.z < 40 || c.z < 40) break;
      int x0, y0, x1, y1;
      proj(a, x0, y0); proj(c, x1, y1);
      int r = max(2, (int)(8 * FOC / c.z));
      cv.drawLine(x0, y0, x1, y1, C_WHITE);
      cv.fillCircle(x1, y1, r, rgb(230, 50, 90));
      cv.fillCircle(x1 - r / 3, y1 - r / 3, max(1, r / 4), rgb(255, 150, 170));
      break;
    }
    case P_ROCKET:
      if (burn) flame3(u - 8, v, w, 10 + random(10), 3, C_ORANGE, C_YELLOW);
      box(u - 7, v, w, 1.5f, 6, 1, C_RED);
      box(u - 7, v, w, 1.5f, 1, 6, C_RED);
      box(u - 1, v, w, 7, 3.5f, 3.5f, rgb(232, 236, 244));
      box(u + 7, v, w, 1.5f, 2.2f, 2.2f, C_RED);
      break;
    case P_PROP: {
      box(u - 2, v, w, 5, 3, 3, rgb(90, 96, 110));
      box(u + 4.5f, v, w, 1.5f, 1.5f, 1.5f, C_RED);
      for (int k = 0; k < 2; k++) {  // two blades, turning with the gas
        float a = pushSpin + k * 1.5708f, cv_ = cosf(a) * 8, sw = sinf(a) * 8, pv = -sinf(a) * 1.5f, pw = cosf(a) * 1.5f;
        flat4(u + 6, v + cv_ + pv, w + sw + pw, u + 6, v + cv_ - pv, w + sw - pw, u + 6, v - cv_ - pv, w - sw - pw, u + 6,
              v - cv_ + pv, w - sw + pw, rgb(250, 210, 60));
      }
      break;
    }
    case P_ROTOR: {
      box(u, v + 6, w, 4, 2, 4, rgb(90, 96, 110));
      box(u, v, w, 1, 6, 1, C_STEEL);
      for (int k = 0; k < 2; k++) {
        float a = pushSpin + k * 1.5708f, cu = cosf(a) * 15, sw = sinf(a) * 15, pu = -sinf(a) * 2, pw = cosf(a) * 2;
        flat4(u + cu + pu, v - 7, w + sw + pw, u + cu - pu, v - 7, w + sw - pw, u - cu - pu, v - 7, w - sw - pw,
              u - cu + pu, v - 7, w - sw + pw, rgb(250, 210, 60));
      }
      break;
    }
    case P_JET:
      if (jetOn) flame3(u - 8, v, w, 6 + random(6), 3, rgb(120, 190, 255), C_WHITE);
      box(u - 7.5f, v, w, 1.5f, 4, 4, rgb(60, 62, 72));
      box(u, v, w, 7, 4.5f, 4.5f, rgb(110, 130, 180));
      box(u + 7, v, w, 1.5f, 5.5f, 5.5f, C_STEEL);
      break;
    case P_SUB:  // a yellow hull with a periscope
      box(u, v + 1, w, 8, 6, H, rgb(250, 210, 50));
      box(u, v - 6, w, 3, 1.5f, 3, rgb(200, 160, 20));
      box(u + 1, v - 9.5f, w, 1, 2.5f, 1, C_STEEL);
      break;
    case P_HOVER: {  // skirt, deck, and a fan that always turns
      box(u, v + 5, w, 8, 3, H + 1, rgb(44, 44, 52));
      box(u, v, w, 7, 2.5f, H - 1, rgb(230, 90, 40));
      box(u, v - 5, w, 1, 3, 1, C_STEEL);
      for (int k = 0; k < 2; k++) {
        float a = frameNo * 0.9f + k * 1.5708f, cu = cosf(a) * 8, sw = sinf(a) * 8, pu = -sinf(a) * 1.5f, pw = cosf(a) * 1.5f;
        flat4(u + cu + pu, v - 8, w + sw + pw, u + cu - pu, v - 8, w + sw - pw, u - cu - pu, v - 8, w - sw - pw,
              u - cu + pu, v - 8, w - sw + pw, rgb(250, 210, 60));
      }
      break;
    }
    case P_GYRO:
      box(u, v, w, 7, 7, 7, rgb(70, 74, 88));
      box(u, v, w, 7.6f, 1.5f, 7.6f, rgb(250, 210, 60));
      box(u, v - 7, w, 2, 1, 2, C_RED);
      break;
    default: break;
  }
}

void star2D(int cx, int cy, float r, float squash, uint16_t col) {
  int px[10], py[10];
  for (int i = 0; i < 10; i++) {
    float a = -1.5708f + i * 0.62832f, rr = (i % 2) ? r * 0.45f : r;
    px[i] = cx + (int)(cosf(a) * rr * squash);
    py[i] = cy + (int)(sinf(a) * rr);
  }
  for (int i = 0; i < 10; i++) cv.fillTriangle(cx, cy, px[i], py[i], px[(i + 1) % 10], py[(i + 1) % 10], col);
}

// ---------- the drawing list: everything except the land, far things first ----------
enum : uint8_t { K_PART, K_AXLE, K_WHEEL, K_ROCK, K_STAR, K_POLE, K_BANNER, K_BARRIER, K_COIN, K_PUFF, K_TREE };
struct Item3 { float d; int16_t seg; uint8_t kind, a, b; int8_t s; };
const int MAX_ITEMS = 200;
Item3 items[MAX_ITEMS];
int nItems = 0;

void addItem(uint8_t kind, uint8_t a, uint8_t b, int8_t s, float worldX, float depth) {
  if (nItems >= MAX_ITEMS || depth < 20) return;
  items[nItems++] = {depth, (int16_t)floorf(worldX / SEG), kind, a, b, s};
}

void gatherBody(int bi) {
  const Sim& b = bodies[bi];
  fr = &bodyFr[bi];
  float c = cosf(b.ang), s = sinf(b.ang);
  for (int i = 0; i < b.n; i++) {
    float wx = b.x + b.lx[i] * c - b.ly[i] * s;
    float lz = b.lz[i];
    if (!isWheel(b.type[i])) {
      addItem(K_PART, bi, i, 0, wx, lc(b.lx[i], b.ly[i], lz).z);
    } else if (lz == 0) {  // middle lane: a pair of wheels on an axle
      addItem(K_AXLE, bi, i, 0, wx, lc(b.lx[i], b.ly[i], 0).z);
      addItem(K_WHEEL, bi, i, -1, wx, lc(b.lx[i], b.ly[i], -BODY_W - 4).z);
      addItem(K_WHEEL, bi, i, 1, wx, lc(b.lx[i], b.ly[i], BODY_W + 4).z);
    } else {  // side lane: one wheel
      addItem(K_WHEEL, bi, i, 0, wx, lc(b.lx[i], b.ly[i], lz).z);
    }
  }
}

void sortItems() {  // far segments first, and inside a segment far things first
  for (int i = 1; i < nItems; i++) {
    Item3 t = items[i];
    int j = i - 1;
    while (j >= 0 && (items[j].seg < t.seg || (items[j].seg == t.seg && items[j].d < t.d))) {
      items[j + 1] = items[j];
      j--;
    }
    items[j + 1] = t;
  }
}

void drawItem(const Item3& it) {
  switch (it.kind) {
    case K_PART:
      fr = &bodyFr[it.a];
      drawPart3D(bodies[it.a], it.b);
      break;
    case K_AXLE: {
      fr = &bodyFr[it.a];
      const Sim& b = bodies[it.a];
      box(b.lx[it.b], b.ly[it.b], 0, 1.5f, 1.5f, BODY_W + 1, rgb(70, 74, 88));
      break;
    }
    case K_WHEEL: {
      fr = &bodyFr[it.a];
      const Sim& b = bodies[it.a];
      uint8_t tp = b.type[it.b];
      uint16_t tyre = tp == P_PADDLE ? rgb(40, 90, 160) : rgb(44, 44, 52);
      uint16_t hub = tp == P_MWHEEL ? rgb(250, 210, 60) : tp == P_PADDLE ? C_WHITE : tp == P_TRACK ? rgb(90, 140, 70) : C_STEEL;
      if (tp == P_TRACK) {  // a track: a long belt with the wheel inside it
        float z = it.s ? it.s * (BODY_W + 4) : b.lz[it.b], t = it.s ? 3.5f : 5;
        box(b.lx[it.b], b.ly[it.b] + 2, z, 9.5f, 7, t, tyre);
        wheel3(b.lx[it.b], b.ly[it.b] + 2, z, 6, t + 0.6f, b.wheelRot, tyre, hub);
        break;
      }
      if (it.s) wheel3(b.lx[it.b], b.ly[it.b], it.s * (BODY_W + 4), 9, 3.5f, b.wheelRot, tyre, hub);
      else wheel3(b.lx[it.b], b.ly[it.b], b.lz[it.b], 9, 5, b.wheelRot, tyre, hub);
      break;
    }
    case K_ROCK: {
      const Rock3& k = rocks[it.a];
      bool moon = sim.lv->theme == 1;
      float spin = k.t > 0 ? k.t * 9 : 0;
      makeFrame(tmpFr, k.x, k.y, k.z, spin, it.a * 1.3f);
      fr = &tmpFr;
      uint16_t c = moon ? rgb(200, 90, 60) : rgb(120, 120, 130);
      box(0, -9, 0, 12, 9, 11, c);
      box(-2, -21, 1, 7, 4, 6, shade(c, 215));
      break;
    }
    case K_STAR: {
      const Star3& s = stars3[it.a];
      V3 c = toCam(s.x, s.y + sinf(stateT * 4 + it.a) * 4, s.z);
      if (c.z < 30) break;
      int sx, sy;
      proj(c, sx, sy);
      float r = min(14 * FOC / c.z, 60.0f), sq = 0.35f + 0.65f * fabsf(cosf(stateT * 3 + it.a));
      if (r < 2) { cv.fillRect(sx - 1, sy - 1, 3, 3, C_YELLOW); break; }
      star2D(sx, sy, r + 2, sq, C_ORANGE);
      star2D(sx, sy, r, sq, C_YELLOW);
      break;
    }
    case K_POLE: {
      float x = sim.lv->flag * SEG;
      makeFrame(tmpFr, x, sim.groundY(x), it.s * (ROAD_W + 4), 0, 0);
      fr = &tmpFr;
      box(0, -28, 0, 2.5f, 28, 2.5f, C_WHITE);
      break;
    }
    case K_BANNER: {
      float x = sim.lv->flag * SEG, g = sim.groundY(x);
      stripedWall(x, g - 56, g - 38, 2, C_BLACK, C_WHITE);
      break;
    }
    case K_BARRIER:
      stripedWall(SEG, sim.lv->h[1] - 14, sim.lv->h[1], 1, C_RED, C_WHITE);
      break;
    case K_COIN: {
      const Coin3& cn = coins[it.a];
      V3 c = toCam(cn.x, cn.y, cn.z);
      if (c.z < 30) break;
      int sx, sy;
      proj(c, sx, sy);
      int r = (int)min(8 * FOC / c.z, 40.0f);
      if (r < 2) { cv.fillRect(sx - 1, sy - 1, 2, 2, C_YELLOW); break; }
      int rw = max(1, (int)(r * fabsf(cosf(stateT * 4 + it.a))));  // it spins
      cv.fillEllipse(sx, sy, rw, r, C_ORANGE);
      cv.fillEllipse(sx, sy, max(1, rw - 2), max(1, r - 2), C_YELLOW);
      break;
    }
    case K_PUFF: {
      const Puff3& p = puffs[it.a];
      V3 c = toCam(p.x, p.y, p.z);
      if (c.z < 30) break;
      int sx, sy;
      proj(c, sx, sy);
      float age = 1 - p.life / p.max, k = FOC / c.z;
      static const uint16_t party[4] = {C_RED, C_YELLOW, C_GREEN, rgb(60, 220, 255)};
      if (p.kind == 0) cv.fillCircle(sx, sy, max(1, (int)((3 + age * 7) * k)), sim.lv->theme == 1 ? M_GROUND1 : rgb(216, 200, 160));
      else if (p.kind == 1) cv.fillCircle(sx, sy, max(1, (int)(3 * k)), C_WHITE);
      else if (p.kind == 2) cv.fillRect(sx, sy, max(2, (int)(5 * k)), max(2, (int)(5 * k)), rgb(120, 120, 130));
      else cv.fillRect(sx, sy, max(2, (int)(4 * k)), max(2, (int)(4 * k)), party[it.a & 3]);
      break;
    }
    case K_TREE: {  // a tree beside the road (a crystal on the Moon)
      float x = (it.a + 0.5f) * SEG;
      makeFrame(tmpFr, x, sim.groundY(x), it.s * (ROAD_W + 40 + (it.a * 37) % 50), 0, it.a * 0.9f);
      fr = &tmpFr;
      if (sim.lv->theme == 1) {
        box(0, -14, 0, 4, 14, 4, rgb(60, 220, 255));
        box(6, -8, 3, 3, 8, 3, rgb(60, 150, 255));
      } else if (sim.lv->theme == 2) {  // a burnt tree
        box(0, -12, 0, 2.5f, 12, 2.5f, rgb(30, 24, 24));
        box(5, -16, 0, 5, 1.5f, 1.5f, rgb(30, 24, 24));
      } else {
        box(0, -8, 0, 2.5f, 8, 2.5f, lit(rgb(140, 96, 50)));
        box(0, -24, 0, 10, 9, 10, lit(rgb(36, 144, 40)));
        box(0, -38, 0, 6, 6, 6, lit(rgb(72, 180, 60)));
      }
      break;
    }
  }
}

// ---------- the whole picture ----------
void setDriveCamera() {
  float jx = 0, jy = 0;
  if (shake3 > 0) { jx = (random(200) - 100) * 0.05f * shake3 * 3; jy = (random(200) - 100) * 0.05f * shake3 * 3; }
  float sideY = camTy - 70;
  if (sim.inLake(sim.x) && sideY > WATER_Y - 40) sideY = WATER_Y - 40;  // never from under the water
  if (camMode == 2) lookAt(camFx + 30, sideY + jy, camFz - 300 + jx, camFx + 30, camTy - 5, camFz);
  else if (camMode == 1) lookAt(camFx - 290, camPy - 90 + jy, camFz * 0.5f - 30 + jx, camFx + 80, camTy, camFz * 0.9f);
  else lookAt(camFx - 195, camPy + jy, camFz * 0.7f - 62 + jx, camFx + 50, camTy, camFz * 0.9f);
}

void drawSky3D() {
  bool moon = sim.lv->theme == 1, hot = sim.lv->theme == 2;
  static const uint16_t skies[3] = {C_SKY, rgb(255, 150, 80), rgb(8, 12, 60)};
  cv.fillRect(0, VIEW_Y0, W, VIEW_Y1 - VIEW_Y0, moon ? rgb(8, 8, 24) : hot ? rgb(70, 22, 18) : skies[tod]);
  float fl = sqrtf(camF.x * camF.x + camF.z * camF.z);
  int hy = (int)(VCY - FOC * camF.y / max(fl, 0.05f));
  if (moon || tod == 2) {  // stars
    for (int i = 0; i < 40; i++) {
      int sx = (int)(i * 53 - camP.x * 0.03f) % 340;
      if (sx < 0) sx += 340;
      cv.drawPixel(sx - 10, hy - 6 - (i * 37) % 150, C_WHITE);
    }
  }
  if (moon) {
    cv.fillCircle(240, hy - 70, 16, rgb(60, 120, 230));  // the Earth
    cv.fillCircle(235, hy - 74, 6, C_GRASS);
  } else if (hot) {  // a volcano far away, and sparks
    cv.fillTriangle(150, hy, 290, hy, 220, hy - 80, rgb(40, 16, 14));
    cv.fillTriangle(211, hy - 68, 229, hy - 68, 220, hy - 80, V_LAVA1);
    for (int i = 0; i < 14; i++)
      cv.fillRect((i * 67) % 320, hy - (int)(stateT * (20 + i * 3) + i * 41) % 150, 2, 2, i & 1 ? C_ORANGE : C_YELLOW);
  } else if (tod == 2) {
    cv.fillCircle(236, hy - 72, 13, C_WHITE);  // the Moon
    cv.fillCircle(242, hy - 76, 11, skies[2]);
  } else {
    if (tod == 1) cv.fillCircle(226, hy - 8, 20, C_YELLOW);  // the setting sun
    uint16_t cloud = tod == 1 ? rgb(255, 200, 170) : C_CLOUD;
    for (int i = 0; i < 5; i++) {
      int sx = (int)(i * 97 - camP.x * 0.04f) % 420;
      if (sx < 0) sx += 420;
      sx -= 50;
      int sy = hy - 28 - (i * 23) % 60;
      cv.fillEllipse(sx, sy, 24, 7, cloud);
      cv.fillEllipse(sx + 12, sy - 5, 14, 7, cloud);
    }
  }
  if (hy < VIEW_Y1) cv.fillRect(0, max(hy, VIEW_Y0), W, VIEW_Y1 - max(hy, VIEW_Y0), moon ? M_FAR : hot ? V_FAR : lit(G_FAR));
}

// things that lie flat on the road in segment i: boost pads and the shadow of the vehicle
void drawOnGround(int i) {
  float x0 = i * SEG, x1 = x0 + SEG;
  for (int q = 0; q < nPads; q++) {
    const Pad3& pd = pads[q];
    if (pd.x < x0 || pd.x >= x1) continue;
    float ya = sim.groundY(pd.x - 16) - 0.5f, yb = sim.groundY(pd.x + 16) - 0.5f, ym = (ya + yb) / 2;
    groundQuad(pd.x - 16, ya, pd.x + 16, yb, pd.z - 24, pd.z + 24, C_ORANGE);
    uint16_t c = (frameNo / 4) % 2 ? C_YELLOW : C_WHITE;  // an arrow pointing forwards
    V3 t1[3] = {{pd.x - 12, ya, pd.z - 16}, {pd.x - 12, ya, pd.z + 16}, {pd.x, ym, pd.z}};
    V3 t2[3] = {{pd.x, ym, pd.z - 16}, {pd.x, ym, pd.z + 16}, {pd.x + 12, yb, pd.z}};
    polyW(t1, 3, c);
    polyW(t2, 3, c);
  }
  float a = max(x0, sim.x + extLo - 12), b = min(x1, sim.x + extHi + 12);
  if (a >= b || bodyGone[0]) return;
  float ya = sim.groundY(a), yb = sim.groundY(b);
  if (sim.inLake(a) && ya > WATER_Y) ya = WATER_Y;
  if (sim.inLake(b) && yb > WATER_Y) yb = WATER_Y;
  if (ya > 600 || yb > 600 || sim.y - 12 > ya) return;  // no shadow over a canyon or once it has sunk
  static const uint16_t cShadow[3] = {rgb(40, 80, 30), rgb(50, 50, 60), rgb(36, 26, 24)};
  groundQuad(a, ya - 0.5f, b, yb - 0.5f, latZ - 26, latZ + 26, lit(cShadow[sim.lv->theme]));
}

void drawWorld3D() {
  const Level& lv = *sim.lv;
  setDriveCamera();
  cv.setClipRect(0, VIEW_Y0, W, VIEW_Y1 - VIEW_Y0);
  drawSky3D();

  nItems = 0;
  for (int bi = 0; bi < nBodies; bi++) {
    if (bodyGone[bi]) continue;
    const Sim& b = bodies[bi];
    makeFrame(bodyFr[bi], b.x, b.y, bi == 0 ? latZ : 0, b.ang, bi == 0 ? yawVis : 0);
    gatherBody(bi);
  }
  for (int r = 0; r < nRocks; r++)
    if (rocks[r].t < 1.5f) addItem(K_ROCK, r, 0, 0, rocks[r].x, toCam(rocks[r].x, rocks[r].y - 10, rocks[r].z).z);
  for (int k = 0; k < 3; k++)
    if (!stars3[k].got) addItem(K_STAR, k, 0, 0, stars3[k].x, toCam(stars3[k].x, stars3[k].y, stars3[k].z).z);
  float fx = lv.flag * SEG, fg = sim.groundY(fx);
  addItem(K_POLE, 0, 0, -1, fx, toCam(fx, fg - 28, -ROAD_W).z);
  addItem(K_POLE, 0, 0, 1, fx, toCam(fx, fg - 28, ROAD_W).z);
  addItem(K_BANNER, 0, 0, 0, fx, toCam(fx, fg - 47, 0).z + 1);
  addItem(K_BARRIER, 0, 0, 0, SEG + 1, toCam(SEG, lv.h[1], 0).z);
  for (int k = 0; k < MAX_COINS; k++)
    if (!coins[k].got) addItem(K_COIN, k, 0, 0, coins[k].x, toCam(coins[k].x, coins[k].y, coins[k].z).z);
  for (int k = 0; k < MAX_PUFFS; k++)
    if (puffs[k].life > 0) addItem(K_PUFF, k, 0, 0, puffs[k].x, toCam(puffs[k].x, puffs[k].y, puffs[k].z).z);

  // from the side everything is about as far away, so the land is drawn first and the rest on top
  bool side = camMode == 2;
  int iCam = (int)floorf(camP.x / SEG);
  int iNear = max(1, iCam - (side ? 12 : 1)), iFar = min(lv.n - 2, iCam + (side ? 12 : 36));
  for (int i = iNear; i <= min(iFar, iCam + 18); i++) {  // trees here and there, on dry flat ground
    if ((i * 7 + level) % 3 || lv.h[i] > 600 || lv.h[i + 1] > 600 || abs(lv.h[i + 1] - lv.h[i]) > 30) continue;
    float x = (i + 0.5f) * SEG, g = sim.groundY(x);
    if (sim.inLake(x) && g > WATER_Y - 4) continue;
    int8_t sd = (side || (i & 1)) ? 1 : -1;  // from the side: only behind the road, so they do not block the view
    addItem(K_TREE, i, 0, sd, x, toCam(x, g - 20, sd * (ROAD_W + 40 + (i * 37) % 50)).z);
  }
  if (side)
    for (int i = 0; i < nItems; i++) items[i].seg = 0;
  // a vehicle under water is drawn last of all, so that it shows through the water and the ice
  if (sim.inLake(sim.x) && sim.y > WATER_Y && lv.theme != 2)
    for (int i = 0; i < nItems; i++)
      if (items[i].kind <= K_WHEEL && items[i].a == 0) items[i].seg = -30000;
  sortItems();
  if (iFar == lv.n - 2)  // flat land after the last height sample
    landStrip((lv.n - 1) * SEG, lv.h[lv.n - 1], (lv.n - 1) * SEG + 3000, lv.h[lv.n - 1], lv.n - 1, false);
  int k = 0;
  while (!side && k < nItems && items[k].seg > iFar) drawItem(items[k++]);
  for (int i = iFar; i >= iNear; i--) {
    drawSegment(i, side || i - iCam < 14);
    drawOnGround(i);
    while (k < nItems && items[k].seg >= i) drawItem(items[k++]);
  }
  if (iNear == 1) landStrip(-600, lv.h[1], SEG, lv.h[1], 0, true);  // behind the start line
  while (k < nItems) drawItem(items[k++]);
  cv.clearClipRect();
}

// stars in the bar at the top, and the wind
void drawHud3D() {
  bool moon = sim.lv->theme != 0;  // the Moon and the volcano have a dark sky
  for (int i = 0; i < 3; i++) star2D(16 + i * 20, 48, 8, 1, i < starsGot ? C_YELLOW : (moon || tod == 2 ? C_DARK : C_GREY));
  bool darkSky = moon || tod == 2;
  if (sim.lv->wind != 0)
    text(sim.lv->wind > 0 ? "WIND >>>" : "<<< WIND", 160, 26, &fonts::Font0, darkSky ? C_WHITE : C_BLACK);
  char buf[24];
  cv.fillCircle(14, 68, 6, C_ORANGE);  // coins collected on this run
  cv.fillCircle(14, 68, 4, C_YELLOW);
  snprintf(buf, sizeof(buf), "%d", coinsRun);
  text(buf, 25, 61, &fonts::Font2, darkSky ? C_WHITE : C_BLACK, textdatum_t::top_left);
  // speedometer
  int kmh = (int)(fabsf(sim.vx) * 0.5f);
  cv.fillRoundRect(4, 196, 82, 20, 5, C_PANEL);
  cv.fillRect(8, 211, min(74, kmh * 74 / 200), 3, kmh > 150 ? C_RED : C_GREEN);
  snprintf(buf, sizeof(buf), "%d km/h", kmh);
  text(buf, 45, 199, &fonts::Font0, C_WHITE);
}

// ---------- the garage in 3D ----------
void line3(float u0, float v0, float w0, float u1, float v1, float w1, uint16_t col) {
  V3 a = lc(u0, v0, w0), b = lc(u1, v1, w1);
  if (a.z < 40 || b.z < 40) return;
  int x0, y0, x1, y1;
  proj(a, x0, y0); proj(b, x1, y1);
  cv.drawLine(x0, y0, x1, y1, col);
}

// the edges of one grid cell, as a wire box
void wireCell(int gx, int gy, int gz, uint16_t col) {
  float u = (gx - 3) * CELL, v = (gy - 2) * CELL, w = (gz - 1) * CELL, h = CELL / 2 + 0.5f;
  for (int s = -1; s <= 1; s += 2) {
    line3(u - h, v - h, w + s * h, u + h, v - h, w + s * h, col);
    line3(u + h, v - h, w + s * h, u + h, v + h, w + s * h, col);
    line3(u + h, v + h, w + s * h, u - h, v + h, w + s * h, col);
    line3(u - h, v + h, w + s * h, u - h, v - h, w + s * h, col);
    line3(u + s * h, v - h, w - h, u + s * h, v - h, w + h, col);
    line3(u + s * h, v + h, w - h, u + s * h, v + h, w + h, col);
  }
}

// The vehicle you are building, as a model in a little hall. It has three lanes side by
// side: tip the M5 away from you for the far lane, towards you for the near one. The
// camera swings slowly from side to side; the front of the vehicle is on the right.
void drawGarage3D(int rx, int ry, int rw, int rh) {
  cv.fillRect(rx, ry, rw, rh, rgb(40, 44, 58));
  cv.setClipRect(rx, ry, rw, rh);
  vcX = rx + rw / 2; vcY = ry + rh / 2 + 8;
  float a = sinf(stateT * 0.6f) * 0.6f;
  lookAt(sinf(a) * 205, -95, cosf(a) * 205, 0, 8, 0);

  sim.n = 0;  // a model of what is on the grid; the real vehicle is made when you press GO
  sim.lv = &L();
  sim.x = sim.y = sim.ang = sim.wheelRot = 0;
  sim.firing = sim.flooded = false;
  for (int gz = 0; gz < GD; gz++)
    for (int gy = 0; gy < GH; gy++)
      for (int gx = 0; gx < GW; gx++) {
        uint8_t p = grids[level][gz][gy][gx];
        if (!p) continue;
        sim.type[sim.n] = p;
        sim.lx[sim.n] = (gx - 3) * CELL;
        sim.ly[sim.n] = (gy - 2) * CELL;
        sim.lz[sim.n] = (gz - 1) * CELL;
        sim.n++;
      }
  makeFrame(bodyFr[0], 0, 0, 0, 0, 0);
  fr = &bodyFr[0];

  const float fl = 2.5f * CELL + 10, bw = -1.5f * CELL - 8, fw = 1.5f * CELL + 8;  // floor, back wall, front edge
  flat4(-64, fl, bw, 64, fl, bw, 64, fl, fw, -64, fl, fw, rgb(72, 80, 108));
  for (int i = 0; i <= GW; i++) {  // the build grid on the back wall, and its columns on the floor
    float u = (i - 3.5f) * CELL;
    line3(u, -2.5f * CELL, bw, u, 2.5f * CELL, bw, C_GRID);
    line3(u, fl, -1.5f * CELL, u, fl, 1.5f * CELL, C_GRID);
  }
  for (int i = 0; i <= GH; i++) {
    float v = (i - 2.5f) * CELL;
    line3(-3.5f * CELL, v, bw, 3.5f * CELL, v, bw, C_GRID);
  }
  for (int i = 0; i <= GD; i++) {  // the three lanes on the floor; the one you are in is yellow
    float w = (i - 1.5f) * CELL;
    line3(-3.5f * CELL, fl, w, 3.5f * CELL, fl, w, (i == curZ || i == curZ + 1) ? C_YELLOW : C_GRID);
  }

  nItems = 0;
  gatherBody(0);
  for (int i = 0; i < nItems; i++) items[i].seg = 0;
  sortItems();
  for (int i = 0; i < nItems; i++) drawItem(items[i]);

  fr = &bodyFr[0];
  for (int gz = 0; gz < GD; gz++)  // red boxes: parts that are not attached
    for (int gy = 0; gy < GH; gy++)
      for (int gx = 0; gx < GW; gx++)
        if (partLabel[gz][gy][gx] && partLabel[gz][gy][gx] != mainLabel) wireCell(gx, gy, gz, C_RED);
  wireCell(curX, curY, curZ, (frameNo / 6) % 2 ? C_YELLOW : C_WHITE);
  float cu = (curX - 3) * CELL, cw = (curZ - 1) * CELL;
  line3(cu, (curY - 2) * CELL + CELL / 2, cw, cu, fl, cw, C_YELLOW);  // drop line to the floor
  cv.clearClipRect();
  vcX = VCX; vcY = VCY;

  static const char* const lanes[GD] = {"LANE: far side", "LANE: middle", "LANE: near side"};
  text(lanes[curZ], rx + 4, ry + 3, &fonts::Font0, C_YELLOW, textdatum_t::top_left);
  text(tiltSteers() ? "tip the M5 away / towards you" : imuOk ? "hold B + UP / DOWN: the lane" : "turn the knob for the lane",
       rx + rw / 2, ry + rh - 10, &fonts::Font0, C_GREY);
}

// ---------- title screen: a silly vehicle turning on a stand ----------
void buildDemo3D() {
  static const uint8_t mid[GH][GW] = {
    {0, 0, 0, 0, 0, 0, 0},
    {0, P_BALLOON, 0, P_SAIL, 0, 0, 0},
    {0, P_ROCKET, P_BLOCK, P_BLOCK, P_ENGINE, P_PROP, 0},
    {0, 0, P_BLOCK, P_BLOCK, P_BLOCK, 0, 0},
    {0, 0, 0, 0, 0, 0, 0}};
  static const uint8_t side[GH][GW] = {
    {0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, P_WING, 0, 0, 0},
    {0, 0, P_BLOCK, P_BLOCK, P_BLOCK, 0, 0},
    {0, 0, P_WHEEL, 0, P_MWHEEL, 0, 0}};
  static uint8_t g[GD][GH][GW], lab[GD][GH][GW];
  memcpy(g[0], side, sizeof(side));
  memcpy(g[1], mid, sizeof(mid));
  memcpy(g[2], side, sizeof(side));
  for (int z = 0; z < GD; z++)
    for (int y = 0; y < GH; y++)
      for (int x = 0; x < GW; x++) lab[z][y][x] = g[z][y][x] ? 1 : 0;
  bodies[0].build(g, lab, 1, &LEVELS[0], 3, 0);
  nBodies = 1;
  bodyGone[0] = false;
  sim.x = sim.y = 0;
  sim.firing = true;
  extDown = 0;
  for (int i = 0; i < sim.n; i++) extDown = max(extDown, sim.ly[i]);
}

void drawTitle3D(float dt) {
  pushSpin += dt * 14;
  sim.wheelRot += dt * 5;
  float a = stateT * 0.8f + 2.4f;
  lookAt(cosf(a) * 150, -64, sinf(a) * 150, 0, 4, 0);
  cv.fillRect(0, 0, W, H, C_SKY);
  cv.fillEllipse(60, 70, 30, 10, C_CLOUD);
  cv.fillEllipse(262, 96, 36, 11, C_CLOUD);
  cv.setClipRect(0, VIEW_Y0, W, VIEW_Y1 - VIEW_Y0);
  float fl = sqrtf(camF.x * camF.x + camF.z * camF.z);
  int hy = (int)(VCY - FOC * camF.y / fl);
  cv.fillRect(0, hy, W, VIEW_Y1 - hy, G_GRASS1);
  V3 pad[8];
  for (int i = 0; i < 8; i++) pad[i] = {cosf(i * 0.7854f) * 84, extDown + 9, sinf(i * 0.7854f) * 84};
  polyW(pad, 8, G_ROAD1);
  makeFrame(bodyFr[0], 0, 0, 0, 0, 0);
  nItems = 0;
  gatherBody(0);
  for (int i = 0; i < nItems; i++) items[i].seg = 0;
  sortItems();
  for (int i = 0; i < nItems; i++) drawItem(items[i]);
  cv.clearClipRect();
}
