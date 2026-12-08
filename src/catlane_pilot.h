// CATLANE - the rules of a mission, and the pilots: the co-pilot that helps a person, and the robot
// that flies a mission by itself (the demo in the game, and the tests).
// This file is included inside namespace catlane, after catlane_view.h.
// tools/catlane_pilot.py is a copy of the rules and of the robot in Python: change both together.

const float PI_F = 3.14159265f;
const int FRAME_STEPS = 8;  // physics steps for every step of the robot (25 a second)
const float FRAME_DT = SIM_DT * FRAME_STEPS;

inline float wrapPi(float a) {
  while (a > PI_F) a -= 2 * PI_F;
  while (a < -PI_F) a += 2 * PI_F;
  return a;
}
inline float hyp(float a, float b) { return sqrtf(a * a + b * b); }

// ---------- one try at a mission ----------
enum : uint8_t { RES_NONE, RES_WIN, RES_CRASH, RES_SPLASH, RES_FLIPPED, RES_TIME, RES_NOBOMBS };

Plane pl;      // the plane that flies (the hangar and the shop use it too, to work out their numbers)
Controls ctl;  // its stick, gas and switches
int misN = 0;  // which mission
const Mission* mis = &MISSIONS[0];
int gi = 0;    // the goal that is next
float flightT = 0;
uint8_t result = RES_NONE;
bool robotOn = false;  // the robot flies, not a person
float topSpeed = 0, topAlt = 0;

struct Bomb { float p[3], v[3]; bool on; };
const int MAX_BOMBS = 6;
Bomb bombs[MAX_BOMBS];  // the catombs on their way down

inline const Goal& goalAt(int i) { return GOALS[mis->goal0 + i]; }

int bombsInAir() {
  int n = 0;
  for (const Bomb& b : bombs) n += b.on ? 1 : 0;
  return n;
}

// where a target is at time t (the pirate ship sails round in a circle)
void targetPos(const Target& tg, float t, float& x, float& z) {
  if (tg.orbit <= 0) { x = tg.cx; z = tg.cz; return; }
  float a = tg.speed * t / tg.orbit;
  x = tg.cx + tg.orbit * cosf(a);
  z = tg.cz + tg.orbit * sinf(a);
}

// the game shows and sounds these (catlane_fly.h)
void onGoal(const Goal& g);                   // a goal was reached
void onBombDown(const float p[3], bool hit);  // a catomb came down

// builds the plane and puts it where mission n starts. design: see Plane::build
void flightBegin(int n, const uint8_t* design) {
  misN = n;
  mis = &MISSIONS[n];
  windX = mis->windX; windZ = mis->windZ; windGust = mis->gust;
  pl.build(design);
  if (mis->start == START_RUNWAY) {
    const Runway& r = RUNWAYS[(int)mis->sx];
    pl.placeOnGround(r.cx - cosf(r.hdg) * (r.len / 2 - 15), r.cz - sinf(r.hdg) * (r.len / 2 - 15), r.hdg);
  } else if (mis->start == START_WATER) pl.placeOnGround(mis->sx, mis->sz, mis->sh);
  else pl.place(mis->sx, mis->sy, mis->sz, mis->sh, mis->sv);
  ctl = Controls();
  gi = 0;
  flightT = 0;
  result = RES_NONE;
  topSpeed = topAlt = 0;
  for (Bomb& b : bombs) b.on = false;
}

void flightSteps(int n) {
  for (int i = 0; i < n; i++) {
    pl.step(ctl, SIM_DT);
    if (pl.crashed) break;
  }
}

bool dropCatomb() {
  for (Bomb& b : bombs) {
    if (b.on) continue;
    if (!pl.dropBomb(b.p, b.v)) return false;
    b.on = true;
    return true;
  }
  return false;
}

// after the physics: dt seconds have gone by. Moves the catombs and looks at the goals.
void flightRules(float dt) {
  flightT += dt;
  for (Bomb& b : bombs) {
    float rem = dt;
    while (b.on && rem > 1e-5f) {
      float h = min(rem, FRAME_DT);
      bombStep(b.p, b.v, h);
      rem -= h;
      if (b.p[1] > groundAt(b.p[0], b.p[2])) continue;
      b.on = false;
      bool hit = false;
      if (gi < mis->nGoals && goalAt(gi).type == G_BOMB) {
        const Goal& g = goalAt(gi);
        const Target& tg = TARGETS[(int)g.a];
        float tx, tz;
        targetPos(tg, flightT, tx, tz);
        if (hyp(b.p[0] - tx, b.p[2] - tz) < tg.r) {
          hit = true;
          gi++;
          onGoal(g);
        }
      }
      onBombDown(b.p, hit);
    }
  }
  float sp = sqrtf(pl.v[0] * pl.v[0] + pl.v[1] * pl.v[1] + pl.v[2] * pl.v[2]);
  topSpeed = max(topSpeed, pl.airspeed);
  topAlt = max(topAlt, pl.p[1]);
  if (pl.crashed) { result = RES_CRASH; return; }
  if (pl.wetT > 2) { result = RES_SPLASH; return; }
  if (pl.onGround && pl.R[1][1] < 0 && sp < 3) { result = RES_FLIPPED; return; }
  if (mis->limit && flightT > mis->limit) { result = RES_TIME; return; }
  if (gi < mis->nGoals) {
    const Goal& g = goalAt(gi);
    bool up = pl.R[1][1] > 0.7f;
    int was = gi;
    if (g.type == G_RING) {
      float dx = pl.p[0] - g.a, dy = pl.p[1] - g.b, dz = pl.p[2] - g.c;
      if (dx * dx + dy * dy + dz * dz < g.d * g.d) gi++;
    } else if (g.type == G_LAND) {
      if (pl.onGround && sp < 1.5f && up && onRunwayAt(pl.p[0], pl.p[2], (int)g.a)) gi++;
    } else if (g.type == G_WATER) {
      if (pl.onWater && sp < 2.0f && up && hyp(pl.p[0] - g.a, pl.p[2] - g.b) < g.c) gi++;
    }
    if (gi != was && (g.type == G_LAND || g.type == G_WATER)) {  // landed where it should: new fuel and new catombs
      pl.fuel = pl.fuelMax;
      pl.bombs = pl.nBays * BAY_BOMBS;
      pl.massProps();
    }
    if (g.type == G_ALT) {
      if (pl.p[1] > g.a) gi++;
    } else if (g.type == G_SPEED) {
      if (pl.airspeed > g.a) gi++;
    } else if (g.type == G_BOMB) {
      // a person may land and fetch new catombs; the robot has failed
      if (robotOn && pl.bombs == 0 && bombsInAir() == 0) result = RES_NOBOMBS;
    }
    if (gi != was) onGoal(g);
  }
  if (mis->nGoals > 0 && gi >= mis->nGoals) result = RES_WIN;
}

// ---------- what both pilots know about the plane ----------
enum : uint8_t { AP_TAKEOFF, AP_CLIMBOUT, AP_FLY };
struct PilotState {
  float f = 0.05f;                      // the drag of the whole plane, as a flat plate (m2)
  float vs = 20, vy = 25, cruise = 31;  // its slowest speed, the speed it climbs best at, and its travelling speed
  bool power = true;                    // false: it can only glide
  float taxi = 0.4f;                    // gas for rolling slowly on the ground or the water
  float pint = 0;                       // what the stick has learned to hold
  // the robot only
  uint8_t mode = AP_FLY, phase = 0;
  int goalWas = -1;
  bool ext = false;      // flying away from a point that is too close to turn onto
  bool hold = false;     // circling to get up or down to a ring
  bool lineSet = false;  // the way to come down onto the water has been picked
  float hdg0 = 0, alt0 = 0, line = 0, farD = 650;
  // the co-pilot only
  float bank = 0, gam = 0;  // the bank and the climb the person asks for, a little at a time
  float hdgHold = 0;        // the way to keep rolling on the ground
  bool wasDown = false;
};
PilotState ap;

// what the engines can give at this speed
float apPush(float sp) {
  if (pl.fuel <= 0) return 0;
  float T = 0;
  for (int i = 0; i < pl.n; i++) {
    if (!pl.alive[i] || pl.flooded[i]) continue;
    uint8_t k = kindOf(pl.typ[i]);
    if (k == K_PROP) T += PROP_PUSH * PARTS[pl.typ[i]].power * clampf(1 - sp / PROP_VMAX, 0.0f, 1.15f) * pl.clearK[i];
    else if (k == K_JET) T += JET_PUSH * PARTS[pl.typ[i]].power * pl.clearK[i];
  }
  return T * expf(-pl.p[1] / 8000.0f);
}

// how steeply it can climb at this speed (less than 0: it can only glide). gas: how far the gas is open
float apClimbs(float v, float gas = 1) {
  float Wt = pl.mass * GRAV;
  float q = 0.5f * RHO0 * v * v;
  float drag = q * ap.f + (pl.area > 0 ? pl.kInd * Wt * Wt / (q * pl.area) : Wt);
  return (apPush(v) * gas - drag) / Wt;
}

// what this plane can do: its slowest speed, and the speed at which it climbs and glides best
void apSpeeds() {
  float f = 0;
  for (int i = 0; i < pl.n; i++) {
    if (!pl.alive[i]) continue;
    const PartInfo& part = PARTS[pl.typ[i]];
    bool fold = part.kind == K_WHEEL && part.ctrl == 1;
    f += pl.dx[i] * (fold ? GEAR_IN + (1 - GEAR_IN) * pl.gear : 1.0f) + part.area * part.cd0;
  }
  ap.f = max(f, 0.05f);
  ap.vs = pl.stallSpeed();
  float Wt = pl.mass * GRAV;
  float vmd = 30;
  if (pl.area > 0) vmd = sqrtf(2 * Wt * sqrtf(pl.kInd / (pl.area * ap.f)) / RHO0);
  ap.vy = max(1.25f * ap.vs, vmd);
  ap.cruise = max(1.55f * ap.vs, ap.vy + 4.0f);
  ap.power = apPush(ap.vy) > 0;
  float strong = 1;  // stronger propellers (turbo props) want less gas to roll slowly
  for (int i = 0; i < pl.n; i++)
    if (pl.alive[i] && kindOf(pl.typ[i]) == K_PROP) strong = max(strong, PARTS[pl.typ[i]].power);
  ap.taxi = 0.4f / strong;
}

// The hands of both pilots: hold this bank and this climb angle. Speed comes first, then height:
// a plane that is too slow does not climb, it sinks.
// person: a person has the gas. (Only the co-pilot says so: the robot must fly exactly like the Python one.)
// nose: how far that person pushes the nose down, 0 .. 1
void apHold(Controls& c, float bankT, float gamW, float spdT, float gas, float dt, bool person = false, float nose = 0) {
  float sp = max(pl.airspeed, 5.0f);
  float agl = pl.p[1] - groundAt(pl.p[0], pl.p[2]);
  c.roll = clampf(2.0f * (bankT - pl.bank()) - 0.5f * pl.w[0], -1, 1);
  float gam = pl.v[1] / sp;
  float vref = clampf(spdT, 1.15f * ap.vs, ap.vy);
  if (person) vref /= sqrtf(max(cosf(pl.bank()), 0.5f));  // a banked wing carries more: it needs more speed
  float gmax = 0.85f * apClimbs(vref, gas) + 0.05f * (sp - vref);
  // Low over the ground: do not sink just because the speed is still building up after the take-off.
  // But a person who has taken the gas off wants to land: then the plane must keep its speed and come
  // down. Held level it would get slower and slower and fall out of the sky.
  if (agl < 15 && (!person || apClimbs(vref, gas) > 0)) gmax = max(gmax, 0.0f);
  // How steeply it may go down to get its speed back. A plane with a lot of drag and no push (a jet
  // with an empty tank) needs more than the robot ever does. High up it may go down much more steeply:
  // if it may not, the co-pilot pulls the nose up against the sinking, and that is what stalls the plane.
  float lo = -0.15f;
  if (person) {
    float high = clampf((pl.p[1] - max(groundAt(pl.p[0], pl.p[2]), 0.0f) - 30) / 100, 0.0f, 1.0f);
    lo = -0.3f - 0.4f * high;
    gmax = max(gmax, lo) - 0.2f * nose * high * clampf((1.6f - sp / ap.vs) / 0.3f, 0.0f, 1.0f);  // slow and DOWN: always lower
    lo = -1;
  }
  float gamT = min(gamW, max(gmax, lo));
  ap.pint = clampf(ap.pint + (gamT - gam) * 1.5f * dt, -0.6f, 0.6f);
  c.pitch = clampf(5 * (gamT - gam) + ap.pint - 0.4f * pl.w[2], -1, 1);
  if (fabsf(pl.bank()) > 0.8f) c.pitch = min(c.pitch, 0.1f);                     // far over on one wing: roll level before pulling
  if (pl.stall > 0.3f || sp < 1.08f * ap.vs) {                                   // never fly it into a stall
    c.pitch = min(c.pitch, -0.25f - 0.5f * nose);
    if (person) ap.pint = min(ap.pint, 0.0f);  // forget the pulling
  }
}

// ---------- the robot ----------
// fly towards a heading, a height and a speed
void apFly(Controls& c, float hdgT, float altT, float spdT, float dt, float maxbank = 0.6f, bool hills = true, bool steep = false) {
  float sp = max(pl.airspeed, 5.0f);
  float h = pl.heading();
  if (hills) {  // where will the plane be in the next seconds? never fly into a mountain
    float rate = GRAV * tanf(maxbank) / sp * 1.5f;
    float x = pl.p[0], z = pl.p[2], hh = h;
    float top = 0, nearG = 0;
    for (int k = 0; k < 12; k++) {
      hh += clampf(wrapPi(hdgT - hh), -rate, rate);
      x += cosf(hh) * sp * 1.5f;
      z += sinf(hh) * sp * 1.5f;
      float g = groundAt(x, z);
      if (g > top) top = g;
      if (k < 6 && g > nearG) nearG = g;
    }
    altT = max(altT, top + 50);
    if (nearG + 15 > pl.p[1]) {  // too close to climb over: turn to the side where the ground is lower
      float left = 0, right = 0;
      for (int k = 1; k <= 3; k++) {
        float d = 150.0f * k;
        left = max(left, groundAt(pl.p[0] + cosf(h - 0.9f) * d, pl.p[2] + sinf(h - 0.9f) * d));
        right = max(right, groundAt(pl.p[0] + cosf(h + 0.9f) * d, pl.p[2] + sinf(h + 0.9f) * d));
      }
      hdgT = h + (right <= left ? 1.2f : -1.2f);
    }
  }
  float bankT = clampf(1.3f * wrapPi(hdgT - h), -maxbank, maxbank);
  float err = altT - pl.p[1];
  float lo = !ap.power ? -0.22f : err < -250 ? -0.25f : -0.12f;
  float vsT = clampf(0.6f * err, lo * sp, (steep ? 0.6f : 0.14f) * sp);
  float gamW = vsT / sp;
  apHold(c, bankT, gamW, spdT, 1.0f, dt);
  float e = 0.55f + 0.15f * (spdT - sp) + 3 * gamW;
  c.thr = clampf(e, 0, 1);
  c.brake = e < -0.3f;
  c.yaw = 0;
}

// The way to a point, over the ground. A point inside the turning circle cannot be reached: then
// the plane flies straight on until there is room to turn onto it.
float apReach(float x, float z, float bank, float slack) {
  float sp = max(pl.airspeed, 10.0f);
  float h = pl.heading();
  float trk = hyp(pl.v[0], pl.v[2]) > 8 ? atan2f(pl.v[2], pl.v[0]) : h;
  float d = hyp(x - pl.p[0], z - pl.p[2]);
  float brg = atan2f(z - pl.p[2], x - pl.p[0]);
  float Rt = 1.15f * sp * sp / (GRAV * tanf(bank));
  float rel = wrapPi(brg - trk);
  float miss = Rt - hyp(d * cosf(rel), fabsf(d * sinf(rel)) - Rt);
  if (ap.ext) ap.ext = miss > -0.3f * Rt;
  else ap.ext = miss > slack;
  if (ap.ext) return h;
  return h + rel;
}

// how far the ground stays flat in one direction (for a take-off)
float apRoom(float hh, float here) {
  float d = 0;
  while (d < 600 && fabsf(groundAt(pl.p[0] + cosf(hh) * (d + 20), pl.p[2] + sinf(hh) * (d + 20)) - here) < 0.5f) d += 20;
  return d;
}

// call once after flightBegin()
void apBegin() {
  ap = PilotState();
  ap.mode = mis->start != START_AIR ? AP_TAKEOFF : AP_FLY;
  ap.hdg0 = ap.hdgHold = pl.heading();
  apSpeeds();
}

// one step of the robot: it looks at the next goal and sets the controls
void apUpdate(float dt) {
  Controls& c = ctl;
  if (gi >= mis->nGoals) return;
  const Goal& g = goalAt(gi);
  apSpeeds();
  float vs = ap.vs, cruise = ap.cruise;
  c.flaps = false; c.brake = false; c.rocket = false; c.yaw = 0;
  bool down = pl.onGround || pl.onWater;
  float gsp = hyp(pl.v[0], pl.v[2]);
  float here = groundAt(pl.p[0], pl.p[2]);
  float agl = pl.p[1] - here;
  c.gear = pl.gearWanted(here);  // the robot works the folding wheels like an autopilot
  if (gi != ap.goalWas) {
    ap.goalWas = gi;
    ap.phase = 0;
    ap.lineSet = false;
    ap.ext = ap.hold = false;
    if (down && gsp < 8 && !(g.type == G_LAND && onRunwayAt(pl.p[0], pl.p[2], (int)g.a))) {
      ap.mode = AP_TAKEOFF;
      float h = pl.heading();
      if (here > 0) {  // on land: if there is more room behind than in front, turn round first
        float a = apRoom(h, here), b = apRoom(h + PI_F, here);
        if (a < 400 && b > a + 50) h += PI_F;
      }
      ap.hdg0 = wrapPi(h);
    }
  }
  if (ap.mode == AP_TAKEOFF) {
    float err = wrapPi(ap.hdg0 - pl.heading());
    c.roll = clampf(-2 * pl.bank() - 0.5f * pl.w[0], -1, 1);
    if (ap.phase == 0 && fabsf(err) > 0.3f && down) {  // turn round on the spot
      c.thr = gsp < 3 ? ap.taxi : 0.0f;
      c.yaw = err > 0 ? 1.0f : -1.0f;
      c.brake = gsp > 5;
      c.pitch = 0;
      return;
    }
    ap.phase = 1;
    c.thr = 1;
    c.yaw = clampf(3 * err + 1.0f * pl.w[1], -1, 1);
    if (pl.airspeed < 1.05f * vs) c.pitch = 0.1f;
    else c.pitch = clampf(4 * (0.14f - pl.pitch()) - 0.4f * pl.w[2], -1, 1);
    c.flaps = true;
    // (a plane with parts on the upper floors has its middle higher up while it still stands)
    if (!down && agl > 1.5f + max(0.0f, pl.com[1] - pl.lowest() - 1.35f)) { ap.mode = AP_CLIMBOUT; ap.pint = 0; ap.alt0 = pl.p[1]; }
    return;
  }
  if (ap.mode == AP_CLIMBOUT) {  // straight on, low, until it is fast enough to climb
    apFly(c, ap.hdg0, pl.p[1] + 60, cruise, dt, 0.25f);
    c.thr = 1;
    c.flaps = pl.airspeed < 1.25f * vs;
    if (pl.p[1] > ap.alt0 + 30) ap.mode = AP_FLY;
    return;
  }
  if (g.type == G_RING) {
    float d = hyp(g.a - pl.p[0], g.c - pl.p[2]);
    float dy = g.b - pl.p[1];
    float up = max(0.03f, 0.7f * apClimbs(ap.vy));
    float dn = ap.power ? 0.12f : 0.2f;
    if (ap.hold) ap.hold = dy > 0.5f * up * d + 8 || dy < -(0.7f * dn * d + 15);
    else ap.hold = dy > up * d + 15 || dy < -(dn * d + 30);
    if (ap.hold && !ap.power && dy > 0) ap.hold = false;  // a glider cannot get up by circling
    float alt = g.b;
    if (!ap.power)  // a glider cannot hold its height: it aims straight down the line to the ring
      alt = pl.p[1] + clampf(dy / max(d, 60.0f), -0.25f, 0.0f) * max(pl.airspeed, 5.0f) / 0.6f;
    if (ap.hold) apFly(c, pl.heading() + 0.5f, g.b, cruise, dt, 0.4f);  // circle up (or down) to it first
    else apFly(c, apReach(g.a, g.c, 0.6f, 0.5f * g.d), alt, cruise, dt);
  } else if (g.type == G_ALT) {
    apFly(c, pl.heading() + 0.15f, g.a + 60, cruise, dt, 0.3f, true, true);
    c.thr = 1;
  } else if (g.type == G_SPEED) {
    apFly(c, pl.heading(), max(pl.p[1], 150.0f), 999, dt);
    c.thr = 1;
    c.rocket = pl.airspeed > 0.65f * g.a;
  } else if (g.type == G_BOMB) {
    const Target& tg = TARGETS[(int)g.a];
    float p0[3] = {pl.p[0], pl.p[1] - 1, pl.p[2]};
    float ix, iz, tf, tx, tz;
    bombFall(p0, pl.v, ix, iz, tf);
    targetPos(tg, flightT + tf, tx, tz);
    float elev = groundAt(tx, tz);
    if (bombsInAir()) {  // one is on its way down: straight on, and see where it lands
      apFly(c, pl.heading(), elev + 110, cruise, dt);
      return;
    }
    apFly(c, apReach(tx, tz, 0.6f, 0.3f * tg.r), elev + 110, cruise, dt);
    if (hyp(ix - tx, iz - tz) < 0.4f * tg.r && fabsf(pl.bank()) < 0.3f) dropCatomb();
  } else {  // land on a runway, or on the water
    bool power = ap.power;
    float slope = power ? 0.085f : 0.14f;  // with no engine: come down steeply, the air brake sets the speed
    float farD = power ? 1100.0f : 650.0f;
    float cx, cz, hdg, aim, flareH;
    if (g.type == G_LAND) {
      const Runway& r = RUNWAYS[(int)g.a];
      cx = r.cx; cz = r.cz; hdg = r.hdg;
      aim = r.len / 2 - 35;
      flareH = 5;
    } else {
      if (!ap.lineSet) {  // come down into the wind, or the way we are going
        if (fabsf(windX) + fabsf(windZ) > 1) ap.line = atan2f(-windZ, -windX);
        else ap.line = atan2f(g.b - pl.p[2], g.a - pl.p[0]);
        ap.lineSet = true;
      }
      cx = g.a; cz = g.b; hdg = ap.line;
      aim = g.c * 0.7f;
      flareH = 4;
    }
    float e = groundAt(cx, cz);
    float dx = pl.p[0] - cx, dz = pl.p[2] - cz;
    float ch = cosf(hdg), sh = sinf(hdg);
    float s = dx * ch + dz * sh + aim;  // along the runway, 0 at the aiming point
    float y = -dx * sh + dz * ch;       // to the right of the middle line
    float rest = -pl.lowest() + pl.com[1];
    float app = max(1.3f * vs, 20.0f);
    float crab = gsp > 8 ? wrapPi(pl.heading() - atan2f(pl.v[2], pl.v[0])) : 0.0f;
    if (ap.phase == 0) {  // to a point far out on the middle line
      if (!power) {  // a glider has only its height: the higher it is, the further out it turns in
        float Hh = pl.p[1] - e - 15;
        for (int k = 0; k < 4; k++) {
          float d = hyp(cx - ch * (aim + farD) - pl.p[0], cz - sh * (aim + farD) - pl.p[2]);
          farD = clampf((Hh - 0.125f * d) / 0.14f, 300.0f, 2500.0f);
        }
        ap.farD = farD;
      }
      float ix = cx - ch * (aim + farD), iz = cz - sh * (aim + farD);
      if (fabsf(wrapPi(atan2f(iz - pl.p[2], ix - pl.p[0]) - hdg)) > 1.75f) {
        // coming from the wrong side: fly past beside the runway, then turn round onto the middle line
        float off = clampf(2.3f * pl.airspeed * pl.airspeed / (GRAV * 0.55f), 250.0f, 600.0f) * (y >= 0 ? 1.0f : -1.0f);
        ix -= sh * off;
        iz += ch * off;
      }
      bool nearP = hyp(ix - pl.p[0], iz - pl.p[2]) < 220;
      if (nearP && power && pl.p[1] > e + 150) ap.hold = true;  // far too high: circle down here
      if (ap.hold) {
        apFly(c, pl.heading() + 0.5f, e + 100, app + 4, dt, 0.5f);
        if (pl.p[1] < e + 125) ap.hold = false;
      } else {
        float alt = e + 100;
        if (!power) {  // a glider: straight down the line to that point, and no lower
          float d = hyp(ix - pl.p[0], iz - pl.p[2]);
          alt = pl.p[1] + clampf((e + farD * 0.14f + 10 - pl.p[1]) / max(d, 60.0f), -0.25f, 0.0f) * max(pl.airspeed, 5.0f) / 0.6f;
        }
        apFly(c, apReach(ix, iz, 0.6f, 150), alt, cruise, dt);
        if (nearP) ap.phase = 1;
      }
    } else if (ap.phase == 1) {  // down the slope
      if (!power) farD = ap.farD;
      float want = e + rest + clampf(-s, 0, farD + 200) * slope + 1.0f;
      apFly(c, hdg - clampf(y / 120, -0.9f, 0.9f) + crab, power ? min(want, e + 100) : want, app, dt, 0.45f, false);
      c.flaps = s > -700;
      if (s > -500 && fabsf(y) > 160) ap.phase = 0;
      if (s > 200) ap.phase = 0;  // missed it: round again
      if (pl.p[1] - e - rest < flareH && s > -150) ap.phase = 2;
    } else {  // hold the nose up and let it sink onto the ground
      c.flaps = true;
      c.thr = 0;
      c.roll = clampf(-2 * pl.bank() - 0.5f * pl.w[0] - clampf(y / 60, -0.2f, 0.2f), -1, 1);
      c.pitch = clampf(5 * ((down ? 0.02f : 0.09f) - pl.pitch()) - 0.5f * pl.w[2], -1, 1);
      c.yaw = clampf(3 * wrapPi(hdg - clampf(y / 40, -0.3f, 0.3f) - pl.heading()) + 1.0f * pl.w[1], -1, 1);
      c.brake = down;
      if (g.type == G_WATER && down && gsp < 6) {  // stopped outside the buoys: taxi in
        float d = hyp(g.a - pl.p[0], g.b - pl.p[2]);
        if (d > g.c * 0.8f) {
          c.thr = ap.taxi;
          c.brake = false;
          c.yaw = clampf(2 * wrapPi(atan2f(g.b - pl.p[2], g.a - pl.p[0]) - pl.heading()), -1, 1);
        }
      }
      if (!down && agl > 25) ap.phase = 0;
    }
  }
}

// one line about the robot's flight, the same as tools/catlane_levels.py prints with a trace
void apTrace() {
  static const char* const names[3] = {"takeof", "climbo", "fly"};
  Serial.printf("CATLANE t=%5.1f goal=%d %s%d x=%7.0f y=%6.1f z=%7.0f v=%5.1f pitch=%5.1f bank=%5.1f thr=%.2f fuel=%4.1f %s%s%s",
                flightT, gi, names[ap.mode], ap.phase, pl.p[0], pl.p[1], pl.p[2], pl.airspeed, pl.pitch() * 57.2958f,
                pl.bank() * 57.2958f, ctl.thr, pl.fuel, pl.onGround ? "G" : pl.onWater ? "W" : "", ap.ext ? " ext" : "",
                ap.hold ? " hold" : "");
  // a person flies: a test that presses the keys wants to know more
  if (!robotOn) Serial.printf(" hdg=%.1f up=%.1f", pl.heading() * 57.2958f, pl.v[1]);
  Serial.println();
}

// ---------- the co-pilot ----------
// A person says where to go and the co-pilot moves the stick, with the same hands as the robot.
// inRoll: -1 (left) .. 1 (right). inPitch: -1 (nose down) .. 1 (nose up). The gas is the person's.
void coPilot(float inRoll, float inPitch, float dt) {
  Controls& c = ctl;
  apSpeeds();
  bool down = pl.onGround || pl.onWater;
  float gsp = hyp(pl.v[0], pl.v[2]);
  float rest = -pl.lowest() + pl.com[1];
  float above = pl.p[1] - groundAt(pl.p[0], pl.p[2]) - rest;  // how high the wheels are over the ground
  if (down) {  // on the ground or on the water: left and right steer, up lifts off
    ap.bank = ap.gam = 0;
    ap.pint = 0;
    c.roll = clampf(-2 * pl.bank() - 0.5f * pl.w[0], -1, 1);
    if (!ap.wasDown) ap.hdgHold = pl.heading();
    if (fabsf(inRoll) > 0.05f) {  // turn, but never so fast that it tips over
      float want = inRoll * min(0.6f, 6.0f / max(gsp, 1.0f));
      c.yaw = clampf(2.5f * (want + pl.w[1]), -1, 1);
      ap.hdgHold = pl.heading();
    } else c.yaw = clampf(3 * wrapPi(ap.hdgHold - pl.heading()) + 1.0f * pl.w[1], -1, 1);  // keep rolling straight
    if (inPitch > 0.3f) {
      if (pl.airspeed < 1.05f * ap.vs) c.pitch = 0.1f;
      else c.pitch = clampf(4 * (0.14f - pl.pitch()) - 0.4f * pl.w[2], -1, 1);
    } else c.pitch = inPitch < -0.3f ? -0.4f : 0.0f;
    ap.wasDown = true;
    return;
  }
  ap.wasDown = false;
  c.yaw = 0;
  bool noPush = c.thr < 0.35f || apPush(ap.vy) <= 0;  // the gas nearly off, the tank empty or no engine (left)
  if (above < max(5.0f, -1.5f * pl.v[1]) && noPush && pl.v[1] < 1.0f) {
    // low, with nothing pushing: this is a landing. Hold the nose up and let it sink onto the ground.
    float want = inPitch > 0.3f ? 0.14f : inPitch < -0.3f ? 0.02f : 0.09f;
    ap.bank = clampf(inRoll * 0.3f, -0.3f, 0.3f);
    ap.gam = 0;
    ap.pint = 0;
    c.roll = clampf(2.0f * (ap.bank - pl.bank()) - 0.5f * pl.w[0], -1, 1);
    c.pitch = clampf(5 * (want - pl.pitch()) - 0.5f * pl.w[2], -1, 1);
    return;
  }
  // in the air: the keys ask for a bank and for a climb, a little at a time
  ap.bank += clampf(inRoll * 0.75f - ap.bank, -1.4f * dt, 1.4f * dt);
  // A banked wing must carry more, so a slow plane stalls in a steep turn: the slower, the less bank.
  float slow = 1.2f * ap.vs / max(pl.airspeed, 1.0f);
  float bankMax = max(slow < 1 ? acosf(slow * slow) : 0.0f, 0.12f);
  ap.bank = clampf(ap.bank, -bankMax, bankMax);
  ap.gam += clampf(inPitch * 0.22f - ap.gam, -0.3f * dt, 0.3f * dt);
  if (pl.airspeed < 1.3f * ap.vs) c.brake = false;  // slow enough: the air brakes would stall it
  apHold(c, ap.bank, ap.gam, ap.vy, c.thr, dt, true, max(0.0f, -inPitch));
}
