// CATLANE - the flight physics. This file is included inside namespace catlane.
// tools/catlane_sim.py is a copy of it in Python: change both together.
//
// A plane is built on a grid seen from above, 7 wide and 9 long, nose at row 0. A square can
// hold one "main" part and one part that hangs under it (wheel, float, catomb bay, cargo box).
// On top of that are two more floors of main parts, each 1 metre higher: biplanes, high wings, T-tails.
// The plane is one stiff body. Every part has its own weight, and its own lift, drag, push or
// ground contact at the place where it was built. So a plane with one wing rolls over, a tail
// heavy plane stalls, and a plane with too little wing never leaves the runway.
//
// Units: metres, kilograms, seconds, newtons. Body axes: x forward, y up, z to the right.
// World axes: y up, the sea is at y = 0. Heading 0 looks along +x, a right turn goes towards +z.

const int GW = 7, GH = 9;
const int FLOORS = 3;       // floors of main parts
const int LAYERS = 4;       // the layers of a design: floor 0, what hangs under it, floor 1, floor 2
const float FLOOR_H = 1.0f;
inline int layerOf(int floor) { return floor ? floor + 1 : 0; }
const int MAXP = 60;  // the most parts one plane can have
const float GRAV = 9.81f, RHO0 = 1.225f;
const float SIM_DT = 1.0f / 200;

const float FUEL_COCKPIT = 12, FUEL_TANK = 45;  // kg of fuel a cockpit and a tank hold
const int BAY_BOMBS = 2;                        // a catomb bay holds two catombs
const float BOMB_KG = 20;
const float ROLL_RUNWAY = 0.02f, ROLL_GRASS = 0.07f;  // how hard wheels roll on a runway and on grass
const float WHEEL_BRAKE = 0.45f;
const float PROP_PUSH = 1500, PROP_VMAX = 78, PROP_BURN = 0.05f;
const float JET_PUSH = 2600, JET_BURN = 0.32f;
const float ROCKET_PUSH = 4500, ROCKET_TIME = 5;
const float FLOAT_LIFT = 4500, FLOAT_PLANE = 20;    // what one end of a float carries when it is under, and what speed adds
const float FLOAT_FRONT = 1.7f, FLOAT_BACK = 0.3f;  // where a float carries: far in front of its square, and just behind it (its step)
const float PROP_WASH = 0.4f;     // how much of a propeller's wind reaches the parts behind it
const float PROP_TWIST = 0.012f;  // a propeller turns the plane the other way a little
const float DIHEDRAL = 0.14f;     // the wings point up a little (8 degrees): this keeps a plane level
const float INCIDENCE = 0.052f;   // and are set at 3 degrees to the body
const float WASHOUT = 0.012f;     // less for every square out from the middle
const float TRIM_SPEED = 1.3f;    // the mechanic sets the tail plane so that a plane flies level by itself
                                  // at this many times its slowest speed
const float ELEVATOR = 0.20f;     // how far the tail plane turns (radians)
const float TRIM_RATE = 0.05f;    // holding the stick slowly moves the trim: let go and the plane keeps its new speed
const float TRIM_LO = -0.15f, TRIM_HI = 0.30f;  // how far the trim can set the tail plane
const float WING_E = 0.8f;
const float BIPLANE = 0.10f;      // wings on one more floor work like a span this much longer
const float ROLL_BIG = 0.03f;     // a BIG WHEEL on grass
const float BIG_BREAK = 1.4f;     // and how much harder it may hit the ground
const float GEAR_H = 60, GEAR_RATE = 0.5f, GEAR_IN = 0.2f;  // folding wheels: an autopilot has them out over land below this
                                                            // height; how fast they move; their drag when in
const float FLOAT_WHEEL_Y = -1.4f;  // the wheels of a WHEEL FLOAT
// how hard a part may hit the ground (m/s) before it breaks, by kind
const float BREAK_V[16] = {7.0f, 6.0f, 4.5f, 4.5f, 4.5f, 5.0f, 5.0f, 5.0f, 6.0f, 8.5f, 5.0f, 6.0f, 5.0f, 5.0f, 6.0f, 5.0f};

inline uint8_t kindOf(uint8_t t) { return PARTS[t].kind; }
inline bool isUnder(uint8_t t) { uint8_t k = PARTS[t].kind; return k == K_WHEEL || k == K_FLOAT || k == K_BAY || k == K_CARGO; }
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// ---------- the world ----------
float windX = 0, windZ = 0, windGust = 0;  // set by the mission

float groundAt(float x, float z) {
  float h = 0;
  for (int i = 0; i < N_ISLANDS; i++) {
    const Island& s = ISLANDS[i];
    float dx = (x - s.cx) / s.rx, dz = (z - s.cz) / s.rz, e2 = dx * dx + dz * dz;
    if (e2 < 1) {
      float hh = s.h * min(1.0f, (1 - sqrtf(e2)) * 10);
      if (hh > h) h = hh;
    }
  }
  for (int i = 0; i < N_HILLS; i++) {
    const Hill& s = HILLS[i];
    float dx = x - s.cx, dz = z - s.cz, d2 = dx * dx + dz * dz;
    if (d2 < s.r * s.r) {
      float hh = s.base + s.h * min(1.0f, (s.r - sqrtf(d2)) / (s.r - s.top));
      if (hh > h) h = hh;
    }
  }
  return h;
}

bool onRunwayAt(float x, float z, int only = -1) {  // only = -1: on any runway
  for (int i = 0; i < N_RUNWAYS; i++) {
    if (only >= 0 && i != only) continue;
    const Runway& r = RUNWAYS[i];
    float dx = x - r.cx, dz = z - r.cz, c = cosf(r.hdg), sn = sinf(r.hdg);
    float s = dx * c + dz * sn, y = -dx * sn + dz * c;
    if (fabsf(s) < r.len / 2 + 5 && fabsf(y) < r.wid / 2 + 3) return true;
  }
  return false;
}

void windAt(float x, float y, float z, float t, float& wx, float& wy, float& wz) {
  float k = 1 + windGust * (0.6f * sinf(0.7f * t) + 0.4f * sinf(1.9f * t + 1));
  wy = 0;
  for (int i = 0; i < N_THERMALS; i++) {
    const Thermal& s = THERMALS[i];
    float dx = x - s.cx, dz = z - s.cz, d2 = dx * dx + dz * dz;
    if (d2 < s.r * s.r && y < s.top) wy += s.up * (1 - d2 / (s.r * s.r));
  }
  wx = windX * k; wz = windZ * k;
}

struct Controls {
  float pitch = 0;  // + = nose up
  float roll = 0;   // + = to the right
  float yaw = 0;    // + = nose to the right
  float thr = 0;
  bool brake = false;  // wheel brakes and air brakes
  bool flaps = false;
  bool rocket = false;
  bool gear = true;  // folding wheels out (an AUTO COCKPIT does not ask)
};

// ---------- the plane ----------
struct Plane {
  int n = 0;
  uint8_t typ[MAXP], row[MAXP], col[MAXP], flr[MAXP];
  bool alive[MAXP], flooded[MAXP], touch[MAXP * 3];
  float px[MAXP], py[MAXP], pz[MAXP], rocketT[MAXP];
  float dx[MAXP], dy[MAXP], dz[MAXP], clearK[MAXP];
  int8_t grid[FLOORS][GH][GW];  // which main part is on every square, -1 = none
  float gear = 1;               // folding wheels: 1 = out, 0 = in
  bool autoGear = false;        // an AUTO COCKPIT works them by itself
  int nFold = 0;                // parts with folding wheels
  float p[3], v[3], q[4], w[3], R[3][3];
  float t = 0, pw = 0, spool = 0, de = 0, da = 0, dr = 0, flap = 0, trim = 0, brk = 0;
  bool rocketOn = false, crashed = false, dirty = false, onGround = false, onWater = false, hasGyro = false;
  int bombs = 0, cock = -1, steer = -1;
  int nWheels = 0, nFloats = 0, nBays = 0, nEngines = 0, nCargo = 0, nSmoke = 0;
  float wetT = 0, stall = 0, gload = 1, airspeed = 0, thrust = 0;
  float fuel = 0, fuelMax = 0, fuelAt = 0;
  float mass = 1, com[3], I[3][3], Iinv[3][3];
  float area = 0, span = 1, slope = 4, kInd = 0.1f;
  float liftMax = 0;  // the most lift the wings can give: wing area times lift number
  float tailSet = 0;  // how the mechanic set the tail plane
  float kWheel = 0, cWheel = 0, kHull = 0, cHull = 0;
  uint8_t propRow[FLOORS][GW];
  uint8_t lost[MAXP];  // parts that broke off since the game last looked
  int nLost = 0;

  // g: the main parts row by row (GH rows of GW), then what hangs under them, then the two upper floors
  void build(const uint8_t* g) {
    n = 0;
    for (int l = 0; l < LAYERS; l++)
      for (int r = 0; r < GH; r++)
        for (int c = 0; c < GW; c++) {
          uint8_t tp = g[(l * GH + r) * GW + c];
          if (!tp || n >= MAXP || (l >= 2 && isUnder(tp))) continue;
          flr[n] = l >= 2 ? l - 1 : 0;
          typ[n] = tp; row[n] = r; col[n] = c; alive[n] = true; flooded[n] = false;
          rocketT[n] = ROCKET_TIME;
          px[n] = 4.0f - r; pz[n] = c - 3.0f;
          uint8_t k = kindOf(tp);
          py[n] = k == K_WHEEL ? -0.8f : k == K_FLOAT ? -0.9f : k == K_BAY ? -0.5f : k == K_CARGO ? -0.7f : k == K_FIN ? 0.6f : 0.0f;
          py[n] += flr[n] * FLOOR_H;
          n++;
        }
    memset(touch, 0, sizeof(touch));
    p[0] = p[1] = p[2] = v[0] = v[1] = v[2] = w[0] = w[1] = w[2] = 0;
    q[0] = 1; q[1] = q[2] = q[3] = 0;
    setR();
    t = pw = spool = de = da = dr = flap = trim = brk = 0;
    rocketOn = crashed = dirty = onGround = onWater = false;
    wetT = stall = airspeed = thrust = 0;
    gload = 1;
    nLost = 0;
    bombs = 0;
    fuel = 0;
    gear = 1;
    structure();
    nLost = 0;  // parts that were never joined on are not "lost"
    fuel = fuelMax;
    bombs = nBays * BAY_BOMBS;
    massProps();
  }

  bool freeCell(int f, int r, int c) const { return f < 0 || f >= FLOORS || r < 0 || r >= GH || c < 0 || c >= GW || grid[f][r][c] < 0; }

  // which parts are still joined to the cockpit, and everything that depends on the shape
  void structure() {
    memset(grid, -1, sizeof(grid));
    int ck = -1;
    for (int i = 0; i < n; i++)
      if (alive[i] && !isUnder(typ[i])) {
        grid[flr[i]][row[i]][col[i]] = i;
        if (kindOf(typ[i]) == K_COCKPIT && ck < 0) ck = i;
      }
    bool seen[MAXP];
    memset(seen, 0, sizeof(seen));
    if (ck >= 0) {
      uint8_t stack[MAXP];
      int sp = 0;
      stack[sp++] = ck;
      seen[ck] = true;
      static const int8_t DF[6] = {0, 0, 0, 0, 1, -1}, DR[6] = {1, -1, 0, 0, 0, 0}, DC[6] = {0, 0, 1, -1, 0, 0};
      while (sp) {
        int i = stack[--sp];
        for (int d = 0; d < 6; d++) {
          int f = flr[i] + DF[d], r = row[i] + DR[d], c = col[i] + DC[d];
          if (freeCell(f, r, c) || seen[grid[f][r][c]]) continue;
          seen[grid[f][r][c]] = true;
          stack[sp++] = grid[f][r][c];
        }
      }
    }
    for (int i = 0; i < n; i++) {
      if (!alive[i]) continue;
      bool ok;
      if (isUnder(typ[i])) {
        int j = grid[0][row[i]][col[i]];
        ok = j >= 0 && seen[j];
      } else ok = seen[i];
      if (ok) continue;
      alive[i] = false;
      if (nLost < MAXP) lost[nLost++] = i;
    }
    for (int i = 0; i < n; i++)
      if (!alive[i] && !isUnder(typ[i]) && grid[flr[i]][row[i]][col[i]] == i) grid[flr[i]][row[i]][col[i]] = -1;
    cock = ck >= 0 && alive[ck] ? ck : -1;
    if (cock < 0) crashed = true;
    autoGear = cock >= 0 && PARTS[typ[cock]].ctrl == 1;

    // drag of every part: only the faces that are in the wind count
    int zmin = 9, zmax = -9;
    area = 0;
    nWheels = nFloats = nBays = nEngines = nCargo = nSmoke = nFold = 0;
    bool wingFloor[FLOORS] = {false, false, false};
    hasGyro = false;
    fuelMax = 0;
    memset(propRow, 99, sizeof(propRow));
    steer = -1;
    float farD = -1;
    for (int i = 0; i < n; i++) {
      dx[i] = dy[i] = dz[i] = 0;
      clearK[i] = 1;
      if (!alive[i]) continue;
      uint8_t tp = typ[i], k = kindOf(tp);
      int f = flr[i], r = row[i], c = col[i];
      uint8_t ctrl = PARTS[tp].ctrl;
      bool front = freeCell(f, r - 1, c), back = freeCell(f, r + 1, c);
      int sides = (freeCell(f, r, c - 1) ? 1 : 0) + (freeCell(f, r, c + 1) ? 1 : 0);
      float a0 = 0, a1 = 0, a2 = 0, a3 = 0.01f;
      switch (k) {
        case K_COCKPIT: a0 = 0.10f; a1 = 0.06f; a2 = 0.9f; a3 = 0.25f; fuelMax += FUEL_COCKPIT; break;
        case K_BODY:
          if (ctrl == 1) { a0 = 0.05f; a1 = 0.10f; a2 = 0.6f; a3 = 0.15f; }          // a nose cone
          else if (PARTS[tp].kg > 20) { a0 = 0.22f; a1 = 0.10f; a2 = 1.0f; a3 = 0.25f; }  // a body
          else { a0 = 0.08f; a1 = 0.03f; a2 = 0.3f; a3 = 0.08f; }                    // a strut
          break;
        case K_TANK: a0 = 0.22f; a1 = 0.10f; a2 = 1.0f; a3 = 0.25f; fuelMax += FUEL_TANK * PARTS[tp].power; break;
        case K_GYRO: a0 = 0.15f; a1 = 0.08f; a2 = 0.8f; a3 = 0.2f; hasGyro = true; break;
        case K_BRAKE: a0 = 0.03f; a1 = 0.02f; a2 = 0.3f; a3 = 0.05f; break;
        case K_SMOKE: a0 = 0.03f; a1 = 0.02f; a2 = 0.2f; a3 = 0.05f; nSmoke++; break;
        case K_PROP: a0 = 0.06f; a1 = 0.08f; a2 = 0.6f; a3 = 0.12f; clearK[i] = (ctrl == 1 ? back : front) ? 1.0f : 0.25f; break;
        case K_JET: a0 = 0.10f; a1 = 0.05f; a2 = 0.6f; a3 = 0.12f; clearK[i] = back ? 1.0f : 0.25f; break;
        case K_ROCKET: a0 = 0.06f; a1 = 0.04f; a2 = 0.5f; a3 = 0.12f; clearK[i] = back ? 1.0f : 0.25f; break;
        default: break;
      }
      if (k == K_WHEEL) { dx[i] = ctrl == 3 ? 0.11f : 0.07f; dy[i] = 0.1f; dz[i] = 0.1f; nWheels++; if (ctrl == 1) nFold++; }
      else if (k == K_FLOAT) {
        dx[i] = ctrl == 1 ? 0.12f : 0.10f; dy[i] = 0.5f; dz[i] = 0.3f;
        nFloats++;
        if (ctrl == 1) { nWheels += 2; nFold++; }
      }
      else if (k == K_BAY) { dx[i] = 0.05f; dz[i] = 0.05f; nBays++; }
      else if (k == K_CARGO) { dx[i] = 0.20f; dz[i] = 0.3f; nCargo++; }
      else {
        dx[i] = (front ? a0 : 0) + (back ? a1 : 0);
        dy[i] = freeCell(f - 1, r, c) && freeCell(f + 1, r, c) ? a2 : 0.5f * a2;  // a part on top of another shares its face
        dz[i] = a3 * sides;
      }
      if (k == K_PROP || k == K_JET || k == K_ROCKET) nEngines++;
      if (k == K_PROP && ctrl == 0 && r < propRow[f][c]) propRow[f][c] = r;
      if (k == K_WING) {
        zmin = min(zmin, c - 3); zmax = max(zmax, c - 3);
        area += PARTS[tp].area;
        wingFloor[f] = true;
      }
      if (k == K_WHEEL) {
        float d = fabsf(px[i] - 1.5f);
        if (d > farD) { farD = d; steer = i; }
      }
    }
    span = area > 0 ? zmax - zmin + 1 : 1;
    int wf = wingFloor[0] + wingFloor[1] + wingFloor[2];
    float sa = span * (1 + BIPLANE * max(0, wf - 1));
    float ar = area > 0 ? clampf(sa * sa / area, 1.5f, 10.0f) : 1.5f;
    slope = 6.2832f * ar / (ar + 2);
    kInd = 1 / (3.14159f * WING_E * ar);
    bombs = min(bombs, nBays * BAY_BOMBS);
    // the most lift the wings can give: try every angle, but stop when the ailerons stall,
    // because a plane that cannot be held level is not flying any more
    float best = 0;
    bool stop = false;
    for (float a = 0.05f; a < 0.6f && !stop; a += 0.01f) {
      float tot = 0;
      for (int i = 0; i < n; i++) {
        if (!alive[i]) continue;
        const PartInfo& part = PARTS[typ[i]];
        if (part.kind != K_WING) continue;
        float ae = a + INCIDENCE - WASHOUT * fabsf(pz[i]);
        float lin = part.cl0 + slope * part.slope * ae;
        float tt = clampf((ae - part.stall) / part.soft, 0.0f, 1.0f);
        float sig = 1 - tt * tt * (3 - 2 * tt);
        tot += part.area * (sig * lin + (1 - sig) * 1.1f * sinf(2 * ae));
        if (part.ctrl == 1 && tt > 0.25f) stop = true;
      }
      if (tot > best) best = tot;
    }
    liftMax = best;
  }

  void massProps() {
    float m = 0, cx = 0, cy = 0, cz = 0, ms[MAXP];
    int b = bombs;
    for (int i = 0; i < n; i++) {
      ms[i] = 0;
      if (!alive[i]) continue;
      uint8_t k = kindOf(typ[i]);
      float mi = PARTS[typ[i]].kg;
      if (fuelMax > 0) {
        if (k == K_COCKPIT) mi += fuel * FUEL_COCKPIT / fuelMax;
        if (k == K_TANK) mi += fuel * FUEL_TANK * PARTS[typ[i]].power / fuelMax;
      }
      if (k == K_BAY && b > 0) {
        int nb = min(b, BAY_BOMBS);
        mi += BOMB_KG * nb;
        b -= nb;
      }
      ms[i] = mi;
      m += mi; cx += mi * px[i]; cy += mi * py[i]; cz += mi * pz[i];
    }
    if (m <= 0) m = 1;
    cx /= m; cy /= m; cz /= m;
    mass = m;
    com[0] = cx; com[1] = cy; com[2] = cz;
    float ixx = 0, iyy = 0, izz = 0, ixy = 0, ixz = 0, iyz = 0;
    for (int i = 0; i < n; i++) {
      if (!alive[i]) continue;
      float x = px[i] - cx, y = py[i] - cy, z = pz[i] - cz, mi = ms[i], own = mi / 6;
      ixx += mi * (y * y + z * z) + own; iyy += mi * (x * x + z * z) + own; izz += mi * (x * x + y * y) + own;
      ixy -= mi * x * y; ixz -= mi * x * z; iyz -= mi * y * z;
    }
    I[0][0] = ixx; I[0][1] = ixy; I[0][2] = ixz;
    I[1][0] = ixy; I[1][1] = iyy; I[1][2] = iyz;
    I[2][0] = ixz; I[2][1] = iyz; I[2][2] = izz;
    float a = ixx, bb = ixy, c = ixz, d = iyy, e = iyz, f = izz;
    float det = a * (d * f - e * e) - bb * (bb * f - e * c) + c * (bb * e - d * c);
    if (fabsf(det) < 1e-6f) det = 1e-6f;
    Iinv[0][0] = (d * f - e * e) / det; Iinv[0][1] = (c * e - bb * f) / det; Iinv[0][2] = (bb * e - c * d) / det;
    Iinv[1][0] = Iinv[0][1];            Iinv[1][1] = (a * f - c * c) / det;  Iinv[1][2] = (bb * c - a * e) / det;
    Iinv[2][0] = Iinv[0][2];            Iinv[2][1] = Iinv[1][2];             Iinv[2][2] = (a * d - bb * bb) / det;
    fuelAt = fuel;
    // The mechanic sets the tail plane for you: at TRIM_SPEED the lift of the wings and of the tail
    // balance about the centre of weight. (A plane with no tail plane cannot be set.)
    {
      float V = TRIM_SPEED * stallSpeed();
      float need = m * GRAV / (0.5f * RHO0 * V * V);
      float Sa = 0, S0 = 0, St = 0;
      for (int i = 0; i < n; i++) {
        if (!alive[i]) continue;
        const PartInfo& part = PARTS[typ[i]];
        if (part.kind == K_WING) {
          float sl = slope * part.slope;
          Sa += part.area * sl;
          S0 += part.area * (part.cl0 + sl * (INCIDENCE - WASHOUT * fabsf(pz[i])));
        } else if (part.kind == K_TAIL) St += part.area * 3.2f;
      }
      float al = Sa + St > 0 ? (need - S0) / (Sa + St) : 0.0f;
      float Mw = 0, Mt = 0, den = 0;
      for (int i = 0; i < n; i++) {
        if (!alive[i]) continue;
        const PartInfo& part = PARTS[typ[i]];
        float r = px[i] - cx;
        if (part.kind == K_WING) {
          float sl = slope * part.slope;
          Mw += part.area * (part.cl0 + sl * (al + INCIDENCE - WASHOUT * fabsf(pz[i]))) * r;
        } else if (part.kind == K_TAIL) {
          Mt += part.area * 3.2f * al * r;
          den += part.area * 3.2f * fabsf(r);
        }
      }
      tailSet = den > 0.01f ? clampf(-(Mw + Mt) / den, -0.1f, 0.3f) : 0.0f;
    }
    int nw = max(1, nWheels);
    kWheel = m * GRAV / (0.12f * nw) * 1.5f;  // springs fit the weight, so every plane sits about as deep
    cWheel = 1.0f * sqrtf(kWheel * m / nw);
    kHull = m * GRAV / 0.04f;
    cHull = 0.5f * sqrtf(kHull * m);
  }

  float stallSpeed() const { return liftMax <= 0 ? 999.0f : sqrtf(2 * mass * GRAV / (RHO0 * liftMax)); }

  float lowest() const {
    float y = -0.5f;
    for (int i = 0; i < n; i++) {
      if (!alive[i]) continue;
      uint8_t k = kindOf(typ[i]);
      bool fold = PARTS[typ[i]].ctrl == 1;
      if (k == K_WHEEL) { if (!fold || gear > 0.5f) y = min(y, -1.2f); }
      else if (k == K_FLOAT) y = min(y, fold && gear > 0.5f ? FLOAT_WHEEL_Y : -1.25f);
      else if (k == K_BAY || k == K_CARGO) y = min(y, -1.0f);
    }
    return y;
  }

  void place(float x, float y, float z, float heading, float speed) {
    p[0] = x; p[1] = y; p[2] = z;
    q[0] = cosf(-heading / 2); q[1] = 0; q[2] = sinf(-heading / 2); q[3] = 0;
    setR();
    v[0] = cosf(heading) * speed; v[1] = 0; v[2] = sinf(heading) * speed;
    w[0] = w[1] = w[2] = 0;
  }

  void placeOnGround(float x, float z, float heading) {
    float g = groundAt(x, z);
    gear = g > 0 ? 1 : 0;
    place(x, g - lowest() + com[1] + 0.02f, z, heading, 0);
  }

  // should the folding wheels be out here? Low over land yes, over water and higher up no
  bool gearWanted(float gnd) const { return gnd > 0 && p[1] - gnd < GEAR_H; }

  void setR() {
    float qw = q[0], x = q[1], y = q[2], z = q[3];
    R[0][0] = 1 - 2 * (y * y + z * z); R[0][1] = 2 * (x * y - qw * z);     R[0][2] = 2 * (x * z + qw * y);
    R[1][0] = 2 * (x * y + qw * z);     R[1][1] = 1 - 2 * (x * x + z * z); R[1][2] = 2 * (y * z - qw * x);
    R[2][0] = 2 * (x * z - qw * y);     R[2][1] = 2 * (y * z + qw * x);     R[2][2] = 1 - 2 * (x * x + y * y);
  }

  float pitch() const { return asinf(clampf(R[1][0], -1, 1)); }
  float heading() const { return atan2f(R[2][0], R[0][0]); }
  float bank() const { return atan2f(-R[1][2], R[1][1]); }

  // slow enough on land to put the folding wheels out
  bool canJack() const { return v[0] * v[0] + v[1] * v[1] + v[2] * v[2] < 4; }

  void breakPart(int i) {
    if (!alive[i]) return;
    alive[i] = false;
    if (nLost < MAXP) lost[nLost++] = i;
    dirty = true;
    if (i == cock) crashed = true;
  }

  // lets one catomb go: where it is and how fast. false = none left
  bool dropBomb(float bp[3], float bv[3]) {
    if (bombs <= 0) return false;
    bombs--;
    massProps();
    for (int k = 0; k < 3; k++) { bp[k] = p[k] - R[k][1]; bv[k] = v[k]; }
    return true;
  }

  // one contact point: at (bx, by, bz) of the body, belonging to part i.
  // kind: 0 = hull, 1 = wheel, 2 = float, 3 = the tip of a propeller
  void point(int slot, int i, float bx, float by, float bz, int kind, float Fw[3], float T[3]) {
    float rx = bx - com[0], ry = by - com[1], rz = bz - com[2];
    float X = p[0] + R[0][0] * rx + R[0][1] * ry + R[0][2] * rz;
    float Y = p[1] + R[1][0] * rx + R[1][1] * ry + R[1][2] * rz;
    float Z = p[2] + R[2][0] * rx + R[2][1] * ry + R[2][2] * rz;
    float g = groundAt(X, Z);
    bool was = touch[slot];
    if (Y >= g) { touch[slot] = false; return; }
    float ux = w[1] * rz - w[2] * ry, uy = w[2] * rx - w[0] * rz, uz = w[0] * ry - w[1] * rx;
    float vx = v[0] + R[0][0] * ux + R[0][1] * uy + R[0][2] * uz;
    float vy = v[1] + R[1][0] * ux + R[1][1] * uy + R[1][2] * uz;
    float vz = v[2] + R[2][0] * ux + R[2][1] * uy + R[2][2] * uz;
    uint8_t k = kindOf(typ[i]);
    touch[slot] = true;
    float fx = 0, fy = 0, fz = 0;
    if (g <= 0) {  // ---- water
      float sub = clampf(-Y / 0.6f, 0, 1);
      float sp = sqrtf(vx * vx + vy * vy + vz * vz);
      if (!was && -vy > BREAK_V[k] * (k == K_FLOAT ? 1.6f : 2.0f)) { breakPart(i); return; }
      if (kind == 2 || k == K_FLOAT) {  // a float: it carries, and it slides well forwards but not sideways
        onWater = true;
        float fwx = R[0][0], fwz = R[2][0], l = sqrtf(fwx * fwx + fwz * fwz) + 1e-6f;
        fwx /= l; fwz /= l;
        float vf = vx * fwx + vz * fwz, vs = -vx * fwz + vz * fwx;
        fy = sub * (FLOAT_LIFT + FLOAT_PLANE * vf * vf) - sub * 1500 * vy;  // at speed it rides up on the water
        // (wheels that are out plough the water)
        float ff = -sub * (3 * fabsf(vf) + 60) * vf * (kind == 1 ? 6.0f : 1.0f), fs = -sub * 3000 * vs;
        if (bx < com[0]) fs -= sub * dr * 300 * vf;  // little rudders on the back of the floats
        fx = ff * fwx - fs * fwz; fz = ff * fwz + fs * fwx;
      } else if (kind == 1) {  // a wheel in the water
        fx = -sub * 40 * sp * vx; fy = -sub * 40 * sp * vy; fz = -sub * 40 * sp * vz;
      } else {  // anything else digs in
        if ((k == K_PROP || k == K_JET || k == K_ROCKET) && sub > 0.5f) flooded[i] = true;
        const float dg = 150;
        fx = -sub * dg * sp * vx; fy = sub * 300 - sub * dg * sp * vy; fz = -sub * dg * sp * vz;
      }
    } else {  // ---- land
      float nx = 0, ny = 1, nz = 0;
      float sx = groundAt(X + 1, Z) - groundAt(X - 1, Z), sz = groundAt(X, Z + 1) - groundAt(X, Z - 1);
      if (sx != 0 || sz != 0) {
        nx = -sx / 2; nz = -sz / 2;
        float l = 1 / sqrtf(nx * nx + 1 + nz * nz);
        nx *= l; ny = l; nz *= l;
      }
      float vn = vx * nx + vy * ny + vz * nz;
      float tx = vx - vn * nx, ty = vy - vn * ny, tz = vz - vn * nz;
      float ts = sqrtf(tx * tx + ty * ty + tz * tz);
      bool big = k == K_WHEEL && PARTS[typ[i]].ctrl == 3;
      if (!was && -vn > BREAK_V[k] * (kind == 3 ? 0.3f : big ? BIG_BREAK : 1.0f)) { breakPart(i); return; }
      if (kind != 1 && ts > 45) { breakPart(i); return; }       // dragged along the ground far too fast
      if (kind == 3 && pw > 0.1f) { breakPart(i); return; }     // a turning propeller hit the ground
      float d = (g - Y) * ny;
      onGround = true;
      if (kind == 1) {  // a wheel rolls forwards and grips sideways
        float N = max(0.0f, kWheel * d - cWheel * vn);
        float s = 0;
        if (i == steer) s = dr * 0.35f * (bx > com[0] ? 1.0f : -1.0f);
        else if (steer < 0 && k == K_FLOAT && bx > com[0]) s = dr * 0.35f;  // only wheel floats: their front wheels steer
        float cs = cosf(s), sn = sinf(s);
        float ax = R[0][0] * cs + R[0][2] * sn, ay = R[1][0] * cs + R[1][2] * sn, az = R[2][0] * cs + R[2][2] * sn;
        float an = ax * nx + ay * ny + az * nz;
        ax -= an * nx; ay -= an * ny; az -= an * nz;
        float l = 1 / (sqrtf(ax * ax + ay * ay + az * az) + 1e-6f);
        ax *= l; ay *= l; az *= l;
        float vl = tx * ax + ty * ay + tz * az;
        float sx_ = tx - vl * ax, sy_ = ty - vl * ay, sz_ = tz - vl * az;
        float vs = sqrtf(sx_ * sx_ + sy_ * sy_ + sz_ * sz_);
        float mu = (onRunwayAt(X, Z) ? ROLL_RUNWAY : big ? ROLL_BIG : ROLL_GRASS) + WHEEL_BRAKE * brk;
        float fl = -mu * N * vl / (fabsf(vl) + 0.3f), fs = -0.8f * N / (vs + 0.3f);
        fx = N * nx + fl * ax + fs * sx_; fy = N * ny + fl * ay + fs * sy_; fz = N * nz + fl * az + fs * sz_;
      } else {
        float N = max(0.0f, kHull * d - cHull * vn);
        float fr = -0.5f * N / (ts + 0.5f);
        fx = N * nx + fr * tx; fy = N * ny + fr * ty; fz = N * nz + fr * tz;
      }
    }
    Fw[0] += fx; Fw[1] += fy; Fw[2] += fz;
    float bxf = R[0][0] * fx + R[1][0] * fy + R[2][0] * fz;
    float byf = R[0][1] * fx + R[1][1] * fy + R[2][1] * fz;
    float bzf = R[0][2] * fx + R[1][2] * fy + R[2][2] * fz;
    T[0] += ry * bzf - rz * byf; T[1] += rz * bxf - rx * bzf; T[2] += rx * byf - ry * bxf;
  }

  void contacts(float Fw[3], float T[3]) {
    float down = clampf(2 * gear - 1, 0.0f, 1.0f);  // folding wheels slide out: they must not jump into the ground
    for (int i = 0; i < n; i++) {
      if (!alive[i]) continue;
      uint8_t k = kindOf(typ[i]);
      float x = px[i], z = pz[i];
      int s = i * 3;
      uint8_t ctrl = PARTS[typ[i]].ctrl;
      if (k == K_WHEEL) { if (ctrl != 1 || gear > 0.5f) point(s, i, x, ctrl == 1 ? -1.2f + 0.7f * (1 - down) : -1.2f, z, 1, Fw, T); }
      else if (k == K_FLOAT && ctrl == 1 && gear > 0.5f) {  // on land a WHEEL FLOAT rolls
        float wy = FLOAT_WHEEL_Y + (-1.25f - FLOAT_WHEEL_Y) * (1 - down);
        point(s, i, x + FLOAT_FRONT, wy, z, 1, Fw, T);
        if (alive[i]) point(s + 1, i, x - FLOAT_BACK, wy, z, 1, Fw, T);
      } else if (k == K_FLOAT) {
        point(s, i, x + FLOAT_FRONT, -1.25f, z, 2, Fw, T);
        if (alive[i]) point(s + 1, i, x - FLOAT_BACK, -1.25f, z, 2, Fw, T);
      } else if (k == K_BAY || k == K_CARGO) point(s, i, x, -1.0f, z, 0, Fw, T);
      else {
        int f = flr[i];
        float hh = f * FLOOR_H;
        if (freeCell(f - 1, row[i], col[i])) point(s, i, x, hh - 0.5f, z, 0, Fw, T);
        if (alive[i] && freeCell(f + 1, row[i], col[i])) point(s + 1, i, x, hh + (k == K_FIN ? 1.5f : 0.5f), z, 0, Fw, T);
        if (k == K_PROP && alive[i]) point(s + 2, i, x + (ctrl == 1 ? -0.5f : 0.5f), hh - 0.85f, z, 3, Fw, T);
      }
    }
  }

  // ---- one step of dt seconds
  void step(const Controls& c, float dt) {
    t += dt;
    if (fabsf(fuel - fuelAt) > 2.0f) massProps();
    float rho = RHO0 * expf(-p[1] / 8000.0f);
    float wnx, wny, wnz;
    windAt(p[0], p[1], p[2], t, wnx, wny, wnz);
    float ax = v[0] - wnx, ay = v[1] - wny, az = v[2] - wnz;
    float vb0 = R[0][0] * ax + R[1][0] * ay + R[2][0] * az;
    float vb1 = R[0][1] * ax + R[1][1] * ay + R[2][1] * az;
    float vb2 = R[0][2] * ax + R[1][2] * ay + R[2][2] * az;
    float speed = sqrtf(vb0 * vb0 + vb1 * vb1 + vb2 * vb2);
    airspeed = speed;
    float wx = w[0], wy = w[1], wz = w[2];

    // the stick: the surfaces follow it, and move less at speed so that the wings stay on
    float pitchIn = c.pitch, rollIn = c.roll;
    if (hasGyro) {  // the gyro steadies the plane, and levels the wings when the stick is let go
      pitchIn -= 0.3f * wz;
      if (fabsf(c.roll) < 0.05f) rollIn = clampf(-1.5f * bank() - 0.5f * wx, -1, 1);
      else rollIn -= 0.2f * wx;
    }
    float yawIn = clampf(c.yaw + rollIn * (onGround ? 1.0f : 0.3f), -1, 1);
    float rate = 5 * dt;
    de += clampf(clampf(pitchIn, -1, 1) - de, -rate, rate);
    da += clampf(clampf(rollIn, -1, 1) - da, -rate, rate);
    dr += clampf(yawIn - dr, -rate, rate);
    flap += clampf((c.flaps ? 1.0f : 0.0f) - flap, -0.7f * dt, 0.7f * dt);
    brk += clampf((c.brake ? 1.0f : 0.0f) - brk, -3 * dt, 3 * dt);
    float fe = 38.0f / max(speed, 1.0f);
    float feelE = clampf(fe * fe, 0.12f, 1.0f);
    float feelA = clampf(45.0f / max(speed, 1.0f), 0.2f, 1.0f);
    trim = clampf(trim + c.pitch * TRIM_RATE * max(feelE, 0.3f) * dt, TRIM_LO - tailSet, TRIM_HI - tailSet);

    float F[3] = {0, 0, 0}, T[3] = {0, 0, 0};  // in body axes

    // engines
    float want = fuel > 0 ? c.thr : 0.0f;
    pw += clampf(want - pw, -1.2f * dt, 1.2f * dt);
    spool += clampf(want - spool, -0.45f * dt, 0.45f * dt);
    if (c.rocket) rocketOn = true;
    float wash[FLOORS][GW];
    memset(wash, 0, sizeof(wash));
    float burn = 0;
    thrust = 0;
    for (int i = 0; i < n; i++) {
      if (!alive[i] || flooded[i]) continue;
      uint8_t k = kindOf(typ[i]);
      float push;
      if (k == K_PROP) {
        push = pw * PROP_PUSH * PARTS[typ[i]].power * clampf(1 - vb0 / PROP_VMAX, 0.0f, 1.15f) * rho / RHO0 * clearK[i];
        burn += pw * PROP_BURN * PARTS[typ[i]].power * rho / RHO0;
        T[0] += -(col[i] >= 3 ? 1.0f : -1.0f) * PROP_TWIST * push;  // the engine twists the plane the other way
        if (PARTS[typ[i]].ctrl == 0 && row[i] == propRow[flr[i]][col[i]]) wash[flr[i]][col[i]] = PROP_WASH * (sqrtf(vb0 * vb0 + push / rho) - fabsf(vb0));
      } else if (k == K_JET) {
        push = spool * JET_PUSH * PARTS[typ[i]].power * rho / RHO0 * clearK[i];
        burn += spool * JET_BURN * PARTS[typ[i]].power * rho / RHO0;
      } else if (k == K_ROCKET) {
        if (!rocketOn || rocketT[i] <= 0) continue;
        rocketT[i] -= dt;
        push = ROCKET_PUSH * PARTS[typ[i]].power * clearK[i];
      } else continue;
      thrust += push;
      F[0] += push;
      T[1] += (pz[i] - com[2]) * push;
      T[2] -= (py[i] - com[1]) * push;
    }
    fuel = max(0.0f, fuel - burn * dt);

    // how high above the ground: near it the wings have less drag
    float gnd = groundAt(p[0], p[2]);
    float hg = max(0.0f, p[1] - gnd) / span;
    float ge = 16 * hg;
    ge *= ge;
    ge = max(0.35f, ge / (1 + ge));
    bool out = autoGear ? gearWanted(gnd) : c.gear;
    if (!onGround || (out && canJack())) {  // the folding wheels move. On land they can only come out, when the plane stands
      gear += clampf((out ? 1.0f : 0.0f) - gear, -GEAR_RATE * dt, GEAR_RATE * dt);
    }

    const float cd_ = cosf(DIHEDRAL), sd_ = sinf(DIHEDRAL);
    int nStall = 0, nWing = 0;
    float lift = 0;
    const float q5 = 0.5f * rho;
    for (int i = 0; i < n; i++) {
      if (!alive[i]) continue;
      const PartInfo& part = PARTS[typ[i]];
      uint8_t k = part.kind;
      float rx = px[i] - com[0], ry = py[i] - com[1], rz = pz[i] - com[2];
      float lx = vb0 + wy * rz - wz * ry;
      float ly = vb1 + wz * rx - wx * rz;
      float lz = vb2 + wx * ry - wy * rx;
      // plain drag of the part
      float dxx = dx[i] + (k == K_BRAKE ? 1.3f * brk : 0.0f);
      if (k == K_WHEEL && part.ctrl == 1) dxx *= GEAR_IN + (1 - GEAR_IN) * gear;
      float fx = -q5 * dxx * fabsf(lx) * lx, fy = -q5 * dy[i] * fabsf(ly) * ly, fz = -q5 * dz[i] * fabsf(lz) * lz;
      float S = part.area;
      if (S > 0) {
        if (row[i] > propRow[flr[i]][col[i]]) lx += wash[flr[i]][col[i]];
        float cl0 = part.cl0, cd0 = part.cd0, ny, nz, vn, dA, sl, ki;
        if (k == K_WING) {
          float sg = pz[i] > 0 ? 1.0f : (pz[i] < 0 ? -1.0f : 0.0f);
          if (sg != 0) { ny = cd_; nz = -sg * sd_; } else { ny = 1; nz = 0; }
          vn = ly * ny + lz * nz;
          dA = INCIDENCE - WASHOUT * fabsf(pz[i]);  // the tips are twisted down: the middle stalls first
          if (part.ctrl == 1) dA -= da * sg * 0.12f * feelA;
          if (part.ctrl == 2) { cl0 += 0.55f * flap; cd0 += 0.045f * flap; }
          sl = slope * part.slope; ki = kInd * ge;
        } else if (k == K_TAIL) {
          ny = 1; nz = 0;
          vn = ly;
          dA = -(de * ELEVATOR * feelE + tailSet + trim) * (rx < 0 ? 1.0f : -1.0f);
          sl = 3.2f; ki = 0.10f;
        } else {  // the fin stands upright
          ny = 0; nz = 1;
          vn = lz;
          dA = -dr * (rx < 0 ? 1.0f : -1.0f) * 0.18f * feelA;
          sl = 3.0f; ki = 0.10f;
        }
        float V2 = lx * lx + vn * vn;
        if (V2 > 0.01f) {
          float ae = atan2f(-vn, lx) + dA;
          float lin = cl0 + sl * ae;
          float tt = clampf((fabsf(ae) - part.stall) / part.soft, 0.0f, 1.0f);
          float sig = 1 - tt * tt * (3 - 2 * tt);
          float sa = sinf(ae);
          float CL = sig * lin + (1 - sig) * 1.1f * sinf(2 * ae);
          float CD = cd0 + sig * ki * lin * lin + (1 - sig) * 1.8f * sa * sa;
          float qS = q5 * V2 * S, iv = 1 / sqrtf(V2);
          float L = qS * CL, D = qS * CD;
          float ax_ = (-L * vn - D * lx) * iv, an = (L * lx - D * vn) * iv;
          if (ax_ * ax_ + an * an > part.snap * part.snap) { breakPart(i); continue; }  // too much: it snaps off
          fx += ax_; fy += an * ny; fz += an * nz;
          if (k == K_WING) {
            nWing++;
            lift += an;
            if (tt > 0.5f) nStall++;
          }
        }
      }
      F[0] += fx; F[1] += fy; F[2] += fz;
      T[0] += ry * fz - rz * fy; T[1] += rz * fx - rx * fz; T[2] += rx * fy - ry * fx;
    }
    stall = nWing ? (float)nStall / nWing : 0.0f;
    gload = lift / (mass * GRAV);

    // to world axes, add the weight
    float Fw[3] = {R[0][0] * F[0] + R[0][1] * F[1] + R[0][2] * F[2],
                   R[1][0] * F[0] + R[1][1] * F[1] + R[1][2] * F[2] - mass * GRAV,
                   R[2][0] * F[0] + R[2][1] * F[1] + R[2][2] * F[2]};

    // ground and water
    onGround = onWater = false;
    if (p[1] - gnd < 14 || p[1] < 14) contacts(Fw, T);
    if (cock >= 0) {
      int i = cock;
      float cy = p[1] + R[1][0] * (px[i] - com[0]) + R[1][1] * (py[i] - com[1]) + R[1][2] * (pz[i] - com[2]);
      // (a plane without floats that lies still in the sea is lost, also when its cockpit is high up and dry)
      bool lies = !onWater && !onGround && p[1] < 3 && v[0] * v[0] + v[1] * v[1] + v[2] * v[2] < 9;
      if ((cy < -0.3f || lies) && gnd <= 0) wetT += dt;
      else wetT = 0;
    }

    // move
    float m = mass;
    v[0] += Fw[0] / m * dt; v[1] += Fw[1] / m * dt; v[2] += Fw[2] / m * dt;
    p[0] += v[0] * dt; p[1] += v[1] * dt; p[2] += v[2] * dt;
    float Iw0 = I[0][0] * wx + I[0][1] * wy + I[0][2] * wz, Iw1 = I[1][0] * wx + I[1][1] * wy + I[1][2] * wz,
          Iw2 = I[2][0] * wx + I[2][1] * wy + I[2][2] * wz;
    float g0 = T[0] - (wy * Iw2 - wz * Iw1), g1 = T[1] - (wz * Iw0 - wx * Iw2), g2 = T[2] - (wx * Iw1 - wy * Iw0);
    wx += (Iinv[0][0] * g0 + Iinv[0][1] * g1 + Iinv[0][2] * g2) * dt;
    wy += (Iinv[1][0] * g0 + Iinv[1][1] * g1 + Iinv[1][2] * g2) * dt;
    wz += (Iinv[2][0] * g0 + Iinv[2][1] * g1 + Iinv[2][2] * g2) * dt;
    float wl = wx * wx + wy * wy + wz * wz;
    if (wl > 400) {  // nothing spins faster than this
      float s = 20 / sqrtf(wl);
      wx *= s; wy *= s; wz *= s;
    }
    w[0] = wx; w[1] = wy; w[2] = wz;
    float qw = q[0], qx = q[1], qy = q[2], qz = q[3], h = 0.5f * dt;
    float nw_ = qw + h * (-qx * wx - qy * wy - qz * wz);
    float nx_ = qx + h * (qw * wx + qy * wz - qz * wy);
    float ny_ = qy + h * (qw * wy + qz * wx - qx * wz);
    float nz_ = qz + h * (qw * wz + qx * wy - qy * wx);
    float l = 1 / sqrtf(nw_ * nw_ + nx_ * nx_ + ny_ * ny_ + nz_ * nz_);
    q[0] = nw_ * l; q[1] = nx_ * l; q[2] = ny_ * l; q[3] = nz_ * l;
    setR();
    if (dirty) {  // something broke off: what is left is a new, lighter plane
      dirty = false;
      structure();
      if (!crashed) massProps();
    }
  }
};

// ---------- catombs ----------
void bombStep(float p[3], float v[3], float dt) {
  float sp = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]), k = 0.004f * sp;
  v[0] -= v[0] * k * dt; v[1] -= (v[1] * k + GRAV) * dt; v[2] -= v[2] * k * dt;
  p[0] += v[0] * dt; p[1] += v[1] * dt; p[2] += v[2] * dt;
}

// where and when a catomb let go now would land
void bombFall(const float p0[3], const float v0[3], float& ix, float& iz, float& tf) {
  float p[3] = {p0[0], p0[1], p0[2]}, v[3] = {v0[0], v0[1], v0[2]};
  tf = 0;
  while (p[1] > groundAt(p[0], p[2]) && tf < 30) {
    bombStep(p, v, 0.05f);
    tf += 0.05f;
  }
  ix = p[0]; iz = p[2];
}
