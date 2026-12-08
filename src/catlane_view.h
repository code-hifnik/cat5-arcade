// CATLANE - the 3D picture: the camera, the sea, the islands and hills, and planes made of boxes.
// This file is included inside namespace catlane, after catlane_sim.h.
// The world has y up and the screen has y down. One unit is one metre.
//
// The order of drawing: sky and sea, the islands, what lies flat on them (fields, runways), the far
// clouds, the hills (the far ones first), then everything that stands or flies, the far things
// first. A thing behind a hill is not drawn at all (hidden()), so a hill can never be painted over
// a plane.

struct V3 { float x, y, z; };

const float VCX = 160, VCY = 120, FOC = 200, NEARZ = 1.0f;
float vcX = VCX, vcY = VCY;  // centre of the picture; small windows move it
float foc = FOC;             // the lens: the hangar looks from far away through a long one
V3 camP, camR, camU, camF;   // where the camera is, and its right, up and forward

// The screen buffer keeps 8 levels of red and green and 4 of blue, so these are picked to fit.
static const uint16_t C_SKY = rgb(109, 182, 255), C_HAZE = rgb(182, 219, 255), C_SUN = rgb(255, 255, 182);
static const uint16_t C_SEA_FAR = rgb(73, 146, 255), C_SEA = rgb(36, 109, 255), C_FOAM = rgb(182, 219, 255);
static const uint16_t C_SAND = rgb(255, 219, 146), C_GRASS = rgb(73, 182, 36), C_GRASS2 = rgb(36, 146, 0);
static const uint16_t C_TOP = rgb(109, 219, 36), C_TARMAC = rgb(73, 73, 85), C_SHADOW = rgb(0, 73, 0), C_SHADOW_SEA = rgb(0, 73, 170);
static const uint16_t PAL_GREEN[4] = {rgb(0, 109, 0), rgb(36, 146, 0), rgb(73, 182, 0), rgb(109, 219, 0)};
static const uint16_t PAL_ROCK[4] = {rgb(73, 73, 85), rgb(109, 109, 85), rgb(146, 146, 170), rgb(182, 182, 170)};
static const uint16_t PAL_SNOW[4] = {rgb(146, 182, 255), rgb(182, 219, 255), rgb(219, 255, 255), rgb(255, 255, 255)};
static const uint16_t C_FIELD[4] = {rgb(146, 219, 36), rgb(219, 219, 73), rgb(36, 146, 36), rgb(182, 146, 73)};
static const uint16_t C_WOOD = rgb(146, 109, 36), C_TRUNK = rgb(109, 73, 0), C_LEAF = rgb(0, 146, 36), C_LEAF2 = rgb(36, 182, 36);
static const uint16_t C_WALL = rgb(219, 219, 170), C_ROOF = rgb(219, 73, 36), C_GLASS = rgb(109, 219, 255);
static const uint16_t C_STRUT = rgb(146, 146, 170), C_TYRE = rgb(36, 36, 0), C_ENGINE = rgb(109, 109, 85), C_JETC = rgb(73, 73, 85);
static const uint16_t C_WINGC = rgb(255, 255, 255), C_GLIDER = rgb(219, 255, 255), C_DELTA = rgb(146, 182, 170);
static const uint16_t C_SWEPT = rgb(182, 219, 255), C_JUMBO = rgb(146, 219, 109), C_TURBO = rgb(255, 109, 0);
static const uint16_t C_STUNT = rgb(255, 146, 170), C_AUTO = rgb(36, 255, 170);
// the colour of a wing: every kind of wing looks a little different
inline uint16_t wingColour(const PartInfo& part) {
  if (part.letter == 'Z') return C_STUNT;
  if (part.area > 2.2f) return C_JUMBO;
  if (part.cl0 > 0.3f) return C_GLIDER;
  if (part.cl0 < 0.1f) return C_DELTA;
  if (part.slope < 0.9f) return C_SWEPT;
  return C_WINGC;
}
static const uint16_t C_AILERON = rgb(255, 146, 0), C_FLAPC = rgb(36, 109, 255), C_TANKC = rgb(219, 182, 0), C_GYROC = rgb(73, 73, 255);
static const uint16_t C_FLOATC = rgb(219, 219, 255), C_BAYC = rgb(73, 73, 0), C_CRATE = rgb(182, 109, 36), C_SMOKE1 = rgb(182, 182, 170);
static const uint16_t C_SMOKE2 = rgb(109, 109, 85), C_DUST = rgb(219, 182, 109), C_SAIL = rgb(255, 255, 219), C_HULL = rgb(109, 73, 36);

// A hill is drawn with this many flat sides. The ground itself is round (groundAt()) and the drawn
// rock stands inside it: with 12 sides up to 21 m inside on Mount Meow, with 24 up to 5 m.
// More sides are more work for every picture: set it back to 12 if the M5 gets too slow.
const int HILL_SIDES = 24;
float cs16[17], sn16[17];
float csH[HILL_SIDES + 1], snH[HILL_SIDES + 1], cmH[HILL_SIDES], smH[HILL_SIDES];  // a hill: its corners, and the middle of every side
float cosHalfSide;          // the cosine of half the angle of one side of a hill
V3 SUN;                     // the way to the sun
int8_t rwHill[N_RUNWAYS];   // the hill a runway lies on, or -1
float hillD[N_HILLS];       // how far every hill is from the camera
uint16_t paint = rgb(255, 73, 36);  // the colour of the plane that is being drawn

// ---------- the camera ----------
// at p, looking at t; it never leans to the side
void lookAt(float px, float py, float pz, float tx, float ty, float tz) {
  camP = {px, py, pz};
  float fx = tx - px, fy = ty - py, fz = tz - pz;
  float fl = sqrtf(fx * fx + fz * fz);
  if (fl < 0.05f) { fx = 0.05f; fz = 0; fl = 0.05f; }  // never straight up or down
  float l = 1.0f / sqrtf(fl * fl + fy * fy);
  fx *= l; fy *= l; fz *= l; fl *= l;
  camF = {fx, fy, fz};
  camR = {-fz / fl, 0, fx / fl};
  camU = {-fx * fy / fl, fl, -fz * fy / fl};
}

// at p, looking the way a body looks (the pilot's eyes): it leans with the plane
void lookFrom(const float p[3], const float R[3][3]) {
  camP = {p[0], p[1], p[2]};
  camF = {R[0][0], R[1][0], R[2][0]};
  camU = {R[0][1], R[1][1], R[2][1]};
  camR = {R[0][2], R[1][2], R[2][2]};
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
  float k = foc / p.z;
  sx = (int)(vcX + p.x * k);
  sy = (int)(vcY - p.y * k);
}

// where a place in the world is on the screen; false = behind the camera
bool toScreen(float x, float y, float z, int& sx, int& sy) {
  V3 c = toCam(x, y, z);
  if (c.z < NEARZ) return false;
  proj(c, sx, sy);
  return true;
}

uint16_t shade(uint16_t c, int k) {  // k = 256 keeps the colour, less is darker
  int r = ((c >> 11) & 31) * k >> 8, g = ((c >> 5) & 63) * k >> 8, b = (c & 31) * k >> 8;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

uint32_t hash2(int i, int j, uint32_t k) {
  uint32_t h = ((uint32_t)i * 73856093u) ^ ((uint32_t)j * 19349663u) ^ (k * 83492791u);
  h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
  return h;
}

// ---------- flat shapes, cut off at the edges of the view ----------
const float KX = 162.0f / FOC, KYT = 122.0f / FOC, KYB = 122.0f / FOC;

inline float edgeDist(const V3& p, int k) {
  switch (k) {
    case 0: return p.z - NEARZ;
    case 1: return p.x + p.z * KX;
    case 2: return p.z * KX - p.x;
    case 3: return p.z * KYT - p.y;
    default: return p.y + p.z * KYB;
  }
}

// a flat shape whose corners are given as the camera sees them. a must have room for 16 corners.
void polyC(V3* a, int n, uint16_t col) {
  V3 b[16];
  V3 *in = a, *out = b;
  for (int k = 0; k < 5; k++) {
    int m = 0;
    for (int i = 0; i < n; i++) {
      const V3& p = in[i];
      const V3& q = in[i + 1 < n ? i + 1 : 0];
      float dp = edgeDist(p, k), dq = edgeDist(q, k);
      if (dp >= 0 && m < 15) out[m++] = p;
      if ((dp >= 0) != (dq >= 0) && m < 15) {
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

// the same with corners in the world (at most 8 of them)
void polyW(const V3* w, int n, uint16_t col) {
  V3 a[16];
  for (int i = 0; i < n; i++) a[i] = toCam(w[i].x, w[i].y, w[i].z);
  polyC(a, n, col);
}

// a round flat patch on the ground
void disc(float x, float y, float z, float rx, float rz, uint16_t col) {
  V3 q[3];
  q[0] = {x, y, z};
  for (int i = 0; i < 16; i++) {
    q[1] = {x + rx * cs16[i], y, z + rz * sn16[i]};
    q[2] = {x + rx * cs16[i + 1], y, z + rz * sn16[i + 1]};
    polyW(q, 3, col);
  }
}

// ---------- scenery that is worked out once ----------
struct Tree { float x, y, z; uint8_t kind; };
const int MAX_TREES = 48;
Tree trees[MAX_TREES];
int nTrees = 0;
struct Field { V3 c[4]; uint16_t col; };
const int MAX_FIELDS = 24;
Field fields[MAX_FIELDS];
int nFields = 0;

bool nearRunway(float x, float z, float margin) {
  for (int i = 0; i < N_RUNWAYS; i++) {
    const Runway& r = RUNWAYS[i];
    float dx = x - r.cx, dz = z - r.cz, c = cosf(r.hdg), sn = sinf(r.hdg);
    float s = dx * c + dz * sn, y = -dx * sn + dz * c;
    if (fabsf(s) < r.len / 2 + margin && fabsf(y) < r.wid / 2 + margin) return true;
  }
  for (int i = 0; i < N_TARGETS; i++)
    if (fabsf(x - TARGETS[i].cx) < TARGETS[i].r + margin && fabsf(z - TARGETS[i].cz) < TARGETS[i].r + margin) return true;
  return false;
}

void viewBegin() {
  for (int i = 0; i <= 16; i++) { cs16[i] = cosf(i * 0.3926991f); sn16[i] = sinf(i * 0.3926991f); }
  const float step = 6.2831853f / HILL_SIDES;  // the angle from one corner of a hill to the next
  for (int i = 0; i <= HILL_SIDES; i++) { csH[i] = cosf(i * step); snH[i] = sinf(i * step); }
  for (int i = 0; i < HILL_SIDES; i++) { cmH[i] = cosf((i + 0.5f) * step); smH[i] = sinf((i + 0.5f) * step); }
  cosHalfSide = cosf(0.5f * step);
  SUN = {cosf(0.6f) * cosf(0.6f), sinf(0.6f), sinf(0.6f) * cosf(0.6f)};
  for (int i = 0; i < N_RUNWAYS; i++) {
    rwHill[i] = -1;
    for (int h = 0; h < N_HILLS; h++) {
      float dx = RUNWAYS[i].cx - HILLS[h].cx, dz = RUNWAYS[i].cz - HILLS[h].cz;
      if (dx * dx + dz * dz < HILLS[h].r * HILLS[h].r) rwHill[i] = h;
    }
  }
  // trees and fields: always in the same places, on the flat part of the islands, away from the runways
  nTrees = nFields = 0;
  for (int i = 0; i < N_ISLANDS; i++) {
    const Island& s = ISLANDS[i];
    int got = 0;
    for (int k = 0; k < 60 && got < 12 && nTrees < MAX_TREES; k++) {
      uint32_t h = hash2(i, k, 7);
      float a = (h & 1023) * (6.2832f / 1024), e = 0.2f + ((h >> 10) & 255) * (0.66f / 256);
      float x = s.cx + s.rx * e * cosf(a), z = s.cz + s.rz * e * sinf(a);
      if (fabsf(groundAt(x, z) - s.h) > 0.01f || nearRunway(x, z, 45)) continue;
      trees[nTrees++] = {x, s.h, z, (uint8_t)(e > 0.7f ? 0 : 1)};  // palms near the beach
      got++;
    }
    got = 0;
    for (int k = 0; k < 40 && got < 6 && nFields < MAX_FIELDS; k++) {
      uint32_t h = hash2(i, k, 19);
      float a = (h & 1023) * (6.2832f / 1024), e = 0.15f + ((h >> 10) & 255) * (0.6f / 256);
      float x = s.cx + s.rx * e * cosf(a), z = s.cz + s.rz * e * sinf(a);
      float turn = ((h >> 18) & 255) * (3.1416f / 256), c = cosf(turn), sn = sinf(turn);
      float hl = 50 + ((h >> 26) & 31) * 3.0f, hw = 35 + ((h >> 22) & 15) * 3.0f;
      Field f;
      bool ok = !nearRunway(x, z, 110);
      for (int q = 0; q < 4 && ok; q++) {
        float u = (q == 0 || q == 3) ? -hl : hl, v = q < 2 ? -hw : hw;
        f.c[q] = {x + u * c - v * sn, s.h + 0.04f, z + u * sn + v * c};
        ok = fabsf(groundAt(f.c[q].x, f.c[q].z) - s.h) < 0.01f;
      }
      if (!ok) continue;
      f.col = C_FIELD[(h >> 8) & 3];
      fields[nFields++] = f;
      got++;
    }
  }
}

// true when the hills hide a place from the camera
bool hidden(float x, float y, float z) {
  float dx = x - camP.x, dy = y - camP.y, dz = z - camP.z;
  float l2 = dx * dx + dz * dz;
  if (l2 < 1) return false;
  float l = sqrtf(l2);
  for (int i = 0; i < N_HILLS; i++) {
    const Hill& s = HILLS[i];
    if (hillD[i] - s.r > l) continue;  // the whole hill is further away than the thing
    float t0 = ((s.cx - camP.x) * dx + (s.cz - camP.z) * dz) / l2;  // where the line of sight is closest to the middle of the hill
    float span = 0.4f * s.r / l;
    for (int k = -1; k <= 1; k++) {
      float t = clampf(t0 + k * span, 0.0f, 0.97f);
      float px = camP.x + dx * t - s.cx, pz = camP.z + dz * t - s.cz, d2 = px * px + pz * pz;
      if (d2 >= s.r * s.r) continue;
      float hh = s.base + s.h * min(1.0f, (s.r - sqrtf(d2)) / (s.r - s.top));
      if (camP.y + dy * t < hh - 1.5f) return true;
    }
  }
  return false;
}

// ---------- sky, sea and land ----------
void drawSky() {
  cv.fillRect(0, 0, W, H, C_SKY);
  const float D = 150000, HZ = 14000;
  V3 q[4];
  for (int i = 0; i < 16; i += 2) {  // a band of haze over the horizon: eight walls far away
    q[0] = {camP.x + D * cs16[i], 0, camP.z + D * sn16[i]};
    q[1] = {camP.x + D * cs16[i + 2], 0, camP.z + D * sn16[i + 2]};
    q[2] = {q[1].x, HZ, q[1].z};
    q[3] = {q[0].x, HZ, q[0].z};
    polyW(q, 4, C_HAZE);
  }
  V3 s = rotCam(SUN);
  if (s.z > 0.1f) {
    int sx, sy;
    proj(s, sx, sy);
    if (sx > -20 && sx < W + 20 && sy > -20 && sy < H + 20) cv.fillCircle(sx, sy, 10, C_SUN);
  }
  q[0] = {camP.x, 0, camP.z};
  for (int i = 0; i < 16; i += 2) {  // the sea: light far away
    q[1] = {camP.x + D * cs16[i], 0, camP.z + D * sn16[i]};
    q[2] = {camP.x + D * cs16[i + 2], 0, camP.z + D * sn16[i + 2]};
    polyW(q, 3, C_SEA_FAR);
  }
  for (int i = 0; i < 16; i++) {  // and darker near
    q[1] = {camP.x + 6000 * cs16[i], 0, camP.z + 6000 * sn16[i]};
    q[2] = {camP.x + 6000 * cs16[i + 1], 0, camP.z + 6000 * sn16[i + 1]};
    polyW(q, 3, C_SEA);
  }
}

// little marks on the water and on the grass. They stay where they are, so you can see how fast
// and how high you fly.
void drawMarks() {
  for (int pass = 0; pass < 2; pass++) {
    if (pass == 0 && camP.y > 300) continue;  // too high to see the small ones
    float S = pass ? 400.0f : 50.0f, size = pass ? 16.0f : 3.0f;
    int n = pass ? 7 : 6;
    int i0 = (int)floorf(camP.x / S), j0 = (int)floorf(camP.z / S);
    for (int i = i0 - n; i <= i0 + n; i++)
      for (int j = j0 - n; j <= j0 + n; j++) {
        uint32_t h = hash2(i, j, pass);
        float x = (i + (h & 255) / 256.0f) * S, z = (j + ((h >> 8) & 255) / 256.0f) * S;
        V3 c = toCam(x, 0, z);
        if (c.z < 2 || fabsf(c.x) > c.z * KX) continue;
        float g = groundAt(x, z);
        if (g > 3.5f) continue;  // on a hill: its own faces are drawn later
        if (g > 0) c = toCam(x, g + 0.05f, z);
        int sx, sy;
        proj(c, sx, sy);
        if (sy < 0 || sy >= H) continue;
        int len = (int)(FOC * size / c.z);
        if (len < 1) len = 1;
        if (len > 14) len = 14;
        cv.drawFastHLine(sx - len / 2, sy, len, g > 0 ? C_GRASS2 : C_FOAM);
      }
  }
}

void drawIsland(const Island& s) {
  disc(s.cx, 0.1f, s.cz, s.rx, s.rz, C_SAND);
  disc(s.cx, s.h, s.cz, s.rx * 0.9f, s.rz * 0.9f, C_GRASS);
}

void drawRunway(int i) {
  const Runway& r = RUNWAYS[i];
  float y = groundAt(r.cx, r.cz) + 0.06f, c = cosf(r.hdg), s = sinf(r.hdg);
  if (camP.y <= y) return;  // a runway cannot be seen from below (or it would be painted on the cliff under it)
  float L = r.len / 2, Wd = r.wid / 2;
  // a strip from a0 to a1 along the runway and from s0 to s1 across it
  auto strip = [&](float a0, float a1, float s0, float s1, float up, uint16_t col) {
    V3 q[4] = {{r.cx + c * a0 - s * s0, y + up, r.cz + s * a0 + c * s0}, {r.cx + c * a1 - s * s0, y + up, r.cz + s * a1 + c * s0},
               {r.cx + c * a1 - s * s1, y + up, r.cz + s * a1 + c * s1}, {r.cx + c * a0 - s * s1, y + up, r.cz + s * a0 + c * s1}};
    polyW(q, 4, col);
  };
  strip(-L, L, -Wd, Wd, 0, C_TARMAC);
  float dx = camP.x - r.cx, dz = camP.z - r.cz;
  if (dx * dx + dz * dz > 2200.0f * 2200.0f) return;  // too far away to see the paint
  if (dx * dx + dz * dz < 600.0f * 600.0f) {  // near: the stripes at both ends, like the keys of a piano
    float w = (r.wid - 4) / 11;
    for (int k = 0; k < 6; k++) {
      strip(-L + 2, -L + 10, -Wd + 2 + 2 * k * w, -Wd + 2 + (2 * k + 1) * w, 0.02f, C_WHITE);
      strip(L - 10, L - 2, -Wd + 2 + 2 * k * w, -Wd + 2 + (2 * k + 1) * w, 0.02f, C_WHITE);
    }
  } else {  // from far away they look like one bar
    strip(-L + 2, -L + 10, -Wd + 2, Wd - 2, 0.02f, C_WHITE);
    strip(L - 10, L - 2, -Wd + 2, Wd - 2, 0.02f, C_WHITE);
  }
  for (float a = -L + 30; a < L - 40; a += 40) strip(a, a + 18, -0.8f, 0.8f, 0.02f, C_WHITE);
}

void drawHill(int hi) {
  const Hill& s = HILLS[hi];
  bool snow = s.top <= 0 && s.h >= 250;
  int nb = snow ? 3 : 2;
  float tb[4] = {0, 0.5f, snow ? 0.82f : 1.0f, 1.0f};  // where the bands of grass, rock and snow end
  for (int b = 0; b < nb; b++) {
    float ra = s.r + (s.top - s.r) * tb[b], rb = s.r + (s.top - s.r) * tb[b + 1];
    float ya = s.base + s.h * tb[b], yb = s.base + s.h * tb[b + 1];
    const uint16_t* pal = b == 0 ? PAL_GREEN : (b == 1 ? PAL_ROCK : PAL_SNOW);
    for (int i = 0; i < HILL_SIDES; i++) {
      // the face looks outwards and up
      float nx = cmH[i] * s.h, ny = s.r - s.top, nz = smH[i] * s.h;
      // Do we see it? Ask the flat face that is drawn, not the round hill: one of its corners, and
      // its own slope, which is a little steeper. (The light keeps the slope of the round hill.)
      float px = s.cx + ra * csH[i], pz = s.cz + ra * snH[i];
      if (nx * (camP.x - px) + ny * cosHalfSide * (camP.y - ya) + nz * (camP.z - pz) <= 0) continue;  // it looks away from us
      float lightK = (nx * SUN.x + ny * SUN.y + nz * SUN.z) / sqrtf(nx * nx + ny * ny + nz * nz);
      int sh = lightK > 0.75f ? 3 : lightK > 0.45f ? 2 : lightK > 0.1f ? 1 : 0;
      V3 q[4] = {{s.cx + ra * csH[i], ya, s.cz + ra * snH[i]}, {s.cx + ra * csH[i + 1], ya, s.cz + ra * snH[i + 1]},
                 {s.cx + rb * csH[i + 1], yb, s.cz + rb * snH[i + 1]}, {s.cx + rb * csH[i], yb, s.cz + rb * snH[i]}};
      polyW(q, rb > 0.01f ? 4 : 3, pal[sh]);
    }
  }
  if (s.top > 0 && camP.y > s.base + s.h) {  // the flat top
    V3 q[3];
    q[0] = {s.cx, s.base + s.h, s.cz};
    for (int i = 0; i < HILL_SIDES; i++) {
      q[1] = {s.cx + s.top * csH[i], q[0].y, s.cz + s.top * snH[i]};
      q[2] = {s.cx + s.top * csH[i + 1], q[0].y, s.cz + s.top * snH[i + 1]};
      polyW(q, 3, C_TOP);
    }
  }
}

// rings painted on the grass, to drop catombs on
void drawGroundTarget(const Target& t) {
  float dx = camP.x - t.cx, dz = camP.z - t.cz;
  if (dx * dx + dz * dz > 3000.0f * 3000.0f) return;
  float y = groundAt(t.cx, t.cz) + 0.08f;
  disc(t.cx, y, t.cz, t.r, t.r, C_RED);
  disc(t.cx, y + 0.02f, t.cz, t.r * 0.66f, t.r * 0.66f, C_WHITE);
  disc(t.cx, y + 0.04f, t.cz, t.r * 0.33f, t.r * 0.33f, C_RED);
}

// a cloud: three white blobs
void drawCloudAt(float x, float y, float z, float r) {
  V3 c = toCam(x, y, z);
  if (c.z < 30) return;
  int sx, sy;
  proj(c, sx, sy);
  int rx = (int)(FOC * r / c.z), ry = rx * 2 / 5;
  if (rx < 2 || rx > 400) return;
  cv.fillEllipse(sx - rx / 2, sy + ry / 3, rx * 2 / 3, ry * 2 / 3, C_WHITE);
  cv.fillEllipse(sx + rx / 2, sy + ry / 3, rx * 3 / 5, ry * 3 / 5, C_WHITE);
  cv.fillEllipse(sx, sy, rx * 3 / 5, ry, C_WHITE);
  cv.fillEllipse(sx, sy + ry * 2 / 3, rx, ry / 3 + 1, C_HAZE);  // its flat grey foot
}

// clouds that are only there to look at, far away and high up. They are not in the list of things:
// drawTerrain() paints them before the hills, so a hill that stands in front of one covers it.
static const float FAR_CLOUDS[5][3] = {{5200, 2500, 2600}, {-6000, 2800, -1500}, {1500, 2400, -7000}, {-3000, 2600, 6200}, {7500, 3000, -4200}};

// sky, sea, islands, fields, runways, far clouds, hills
void drawTerrain() {
  drawSky();
  for (int i = 0; i < N_ISLANDS; i++) drawIsland(ISLANDS[i]);
  for (int i = 0; i < nFields; i++) polyW(fields[i].c, 4, fields[i].col);
  drawMarks();
  for (int i = 0; i < N_TARGETS; i++)
    if (TARGETS[i].kind == 0) drawGroundTarget(TARGETS[i]);
  for (int i = 0; i < N_RUNWAYS; i++)
    if (rwHill[i] < 0) drawRunway(i);
  int order[N_HILLS];
  for (int i = 0; i < N_HILLS; i++) {
    float dx = HILLS[i].cx - camP.x, dz = HILLS[i].cz - camP.z;
    hillD[i] = sqrtf(dx * dx + dz * dz);
    int k = i;
    while (k > 0 && hillD[order[k - 1]] < hillD[i]) { order[k] = order[k - 1]; k--; }
    order[k] = i;
  }
  // the far clouds first: from the islands they are further away than every hill, so the hills cover them
  for (int i = 0; i < 5; i++) drawCloudAt(FAR_CLOUDS[i][0], FAR_CLOUDS[i][1], FAR_CLOUDS[i][2], 700);
  for (int k = 0; k < N_HILLS; k++) {
    drawHill(order[k]);
    for (int i = 0; i < N_RUNWAYS; i++)
      if (rwHill[i] == order[k]) drawRunway(i);
  }
}

// ---------- solid things: boxes in the frame of a body ----------
struct Frame3 { V3 c, f, u, r, eye; };  // centre and axes as the camera sees them; eye = the camera in body space
Frame3 fr;

void setFrame(const float p[3], const float R[3][3]) {
  fr.c = toCam(p[0], p[1], p[2]);
  fr.f = rotCam({R[0][0], R[1][0], R[2][0]});
  fr.u = rotCam({R[0][1], R[1][1], R[2][1]});
  fr.r = rotCam({R[0][2], R[1][2], R[2][2]});
  float ex = camP.x - p[0], ey = camP.y - p[1], ez = camP.z - p[2];
  fr.eye = {ex * R[0][0] + ey * R[1][0] + ez * R[2][0], ex * R[0][1] + ey * R[1][1] + ez * R[2][1],
            ex * R[0][2] + ey * R[1][2] + ez * R[2][2]};
}

// a thing that stands upright and looks the way "yaw" says
void setFrameYaw(float x, float y, float z, float yaw) {
  float c = cosf(yaw), s = sinf(yaw);
  fr.c = toCam(x, y, z);
  fr.f = rotCam({c, 0, s});
  fr.u = rotCam({0, 1, 0});
  fr.r = rotCam({-s, 0, c});
  float ex = camP.x - x, ey = camP.y - y, ez = camP.z - z;
  fr.eye = {ex * c + ez * s, ey, -ex * s + ez * c};
}

// a = forward, b = up, c = right, measured from the centre of the body
inline V3 lc(float a, float b, float c) {
  return {fr.c.x + a * fr.f.x + b * fr.u.x + c * fr.r.x, fr.c.y + a * fr.f.y + b * fr.u.y + c * fr.r.y,
          fr.c.z + a * fr.f.z + b * fr.u.z + c * fr.r.z};
}

inline void quad2(const int* xs, const int* ys, int i0, int i1, int i2, int i3, uint16_t col) {
  cv.fillTriangle(xs[i0], ys[i0], xs[i1], ys[i1], xs[i2], ys[i2], col);
  cv.fillTriangle(xs[i0], ys[i0], xs[i2], ys[i2], xs[i3], ys[i3], col);
}

bool wire = false;     // draw only the edges of the boxes (the hangar: parts on the floors above)
uint16_t boxTint = 0;  // not 0: every box has this colour

// a box with its centre at (a, b, c) and half sizes ha (long), hb (high), hc (wide)
void box(float a, float b, float c, float ha, float hb, float hc, uint16_t col) {
  V3 cc = lc(a, b, c);
  if (cc.z - (ha + hb + hc) < NEARZ) return;
  int xs[8], ys[8];
  for (int k = 0; k < 8; k++) {
    float sa = (k & 1) ? ha : -ha, sb = (k & 2) ? hb : -hb, sc = (k & 4) ? hc : -hc;
    V3 p = {cc.x + sa * fr.f.x + sb * fr.u.x + sc * fr.r.x, cc.y + sa * fr.f.y + sb * fr.u.y + sc * fr.r.y,
            cc.z + sa * fr.f.z + sb * fr.u.z + sc * fr.r.z};
    proj(p, xs[k], ys[k]);
  }
  if (boxTint) col = boxTint;
  if (wire) {
    for (int k = 0; k < 8; k++)
      for (int e = 1; e < 8; e <<= 1)
        if (!(k & e)) cv.drawLine(xs[k], ys[k], xs[k | e], ys[k | e], col);
    return;
  }
  float ea = fr.eye.x - a, eb = fr.eye.y - b, ec = fr.eye.z - c;
  if (eb < -hb) quad2(xs, ys, 0, 1, 5, 4, shade(col, 120));       // underside
  if (ea > ha) quad2(xs, ys, 1, 3, 7, 5, shade(col, 230));        // front
  else if (ea < -ha) quad2(xs, ys, 0, 2, 6, 4, shade(col, 170));  // back
  if (ec > hc) quad2(xs, ys, 4, 5, 7, 6, shade(col, 200));        // right side
  else if (ec < -hc) quad2(xs, ys, 0, 1, 3, 2, shade(col, 212));  // left side
  if (eb > hb) quad2(xs, ys, 2, 3, 7, 6, col);                    // top
}

// a flat, two-sided shape with four corners given in body space
void flat4(float a0, float b0, float c0, float a1, float b1, float c1, float a2, float b2, float c2,
           float a3, float b3, float c3, uint16_t col) {
  if (wire) return;
  V3 p[4] = {lc(a0, b0, c0), lc(a1, b1, c1), lc(a2, b2, c2), lc(a3, b3, c3)};
  int xs[4], ys[4];
  for (int k = 0; k < 4; k++) {
    if (p[k].z < NEARZ + 0.5f) return;
    proj(p[k], xs[k], ys[k]);
  }
  quad2(xs, ys, 0, 1, 2, 3, col);
}

// jet and rocket flames: a spike behind the part
void flame(float a, float b, float c, float len, float wide, uint16_t outer, uint16_t inner) {
  V3 p[5] = {lc(a, b, c - wide), lc(a, b, c + wide), lc(a, b - wide, c), lc(a, b + wide, c), lc(a - len, b, c)};
  int x[5], y[5];
  for (int k = 0; k < 5; k++) {
    if (p[k].z < NEARZ + 0.5f) return;
    proj(p[k], x[k], y[k]);
  }
  cv.fillTriangle(x[0], y[0], x[1], y[1], x[4], y[4], outer);
  cv.fillTriangle(x[2], y[2], x[3], y[3], x[4], y[4], outer);
  int mx = (x[0] + x[1]) / 2, my = (y[0] + y[1]) / 2;
  cv.fillTriangle((x[0] + mx) / 2, (y[0] + my) / 2, (x[1] + mx) / 2, (y[1] + my) / 2, (x[4] + mx) / 2, (y[4] + my) / 2, inner);
}

// ---------- a plane ----------
float propSpin = 0;  // how far the propellers have turned

// one part, in the frame of its plane (setFrame was called)
void drawPart(const Plane& P, int i) {
  const PartInfo& part = PARTS[P.typ[i]];
  float a = P.px[i] - P.com[0], b = P.py[i] - P.com[1], c = P.pz[i] - P.com[2];
  switch (part.kind) {
    case K_COCKPIT:
      box(a, b, c, 0.5f, 0.4f, 0.42f, paint);
      box(a - 0.05f, b + 0.55f, c, 0.3f, 0.16f, 0.3f, C_GLASS);
      if (part.ctrl == 1) box(a - 0.42f, b + 0.6f, c, 0.06f, 0.2f, 0.06f, C_AUTO);  // an autopilot: its aerial
      break;
    case K_BODY:
      if (part.ctrl == 1) {  // a nose cone: thinner and thinner to the front
        box(a + 0.38f, b, c, 0.12f, 0.12f, 0.12f, C_WHITE);
        box(a + 0.08f, b, c, 0.18f, 0.24f, 0.25f, paint);
        box(a - 0.3f, b, c, 0.2f, 0.34f, 0.36f, paint);
      } else if (part.kg > 20) box(a, b, c, 0.5f, 0.38f, 0.4f, paint);
      else {
        box(a, b, c, 0.5f, 0.09f, 0.09f, C_STRUT);
        if (!P.freeCell(P.flr[i] + 1, P.row[i], P.col[i])) box(a, b + 0.5f, c, 0.07f, 0.42f, 0.07f, C_STRUT);  // up to the next floor
      }
      break;
    case K_TANK:
      box(a, b, c, 0.5f, 0.38f, 0.4f, C_TANKC);
      if (part.power > 1) box(a, b + 0.42f, c, 0.4f, 0.06f, 0.06f, C_TURBO);  // a big tank
      break;
    case K_GYRO:
      box(a, b, c, 0.5f, 0.38f, 0.4f, C_GYROC);
      box(a, b + 0.45f, c, 0.2f, 0.08f, 0.2f, C_YELLOW);
      break;
    case K_WING: {
      float rise = DIHEDRAL * fabsf(P.pz[i]);  // the wings point up a little
      uint16_t col = wingColour(part);
      int f = P.flr[i];
      if (f > 0 && fabsf(P.pz[i]) > 1.5f && !P.freeCell(f - 1, P.row[i], P.col[i]))
        box(a, b + rise - 0.5f, c, 0.04f, 0.44f, 0.04f, C_STRUT);  // a post between two wings
      if (part.ctrl == 0) { box(a, b + rise, c, 0.5f, 0.06f, 0.5f, col); break; }
      box(a + 0.14f, b + rise, c, 0.36f, 0.06f, 0.5f, col);
      if (part.ctrl == 1) {  // the aileron goes up on one side and down on the other
        float up = P.da * (P.pz[i] > 0 ? 0.1f : -0.1f);
        box(a - 0.36f, b + rise + up, c, 0.14f, 0.05f, 0.46f, C_AILERON);
      } else box(a - 0.36f, b + rise - 0.14f * P.flap, c, 0.14f, 0.05f, 0.46f, C_FLAPC);
      break;
    }
    case K_TAIL:
      box(a, b, c, part.area > 1.5f ? 0.6f : 0.4f, 0.05f, 0.5f, C_WINGC);
      break;
    case K_FIN:
      box(a - 0.05f, b, c, 0.42f, 0.6f, 0.05f, paint);
      break;
    case K_PROP: {
      float way = part.ctrl == 1 ? -1.0f : 1.0f, big = part.power < 1 ? 0.2f : 0.3f;  // a push prop has its blades at the back
      box(a - 0.1f * way, b, c, 0.4f, big, big, C_ENGINE);
      if (part.power > 1) box(a + 0.2f, b, c, 0.08f, 0.32f, 0.32f, C_TURBO);  // a turbo prop: an orange ring
      float sp = propSpin + i, r = part.power < 1 ? 0.6f : 0.8f, cs = cosf(sp) * r, sn = sinf(sp) * r, u = a + 0.42f * way;
      flat4(u, b + cs + sn * 0.1f, c + sn - cs * 0.1f, u, b + cs - sn * 0.1f, c + sn + cs * 0.1f,
            u, b - cs - sn * 0.1f, c - sn + cs * 0.1f, u, b - cs + sn * 0.1f, c - sn - cs * 0.1f, C_TYRE);
      flat4(u, b + sn - cs * 0.1f, c - cs - sn * 0.1f, u, b + sn + cs * 0.1f, c - cs + sn * 0.1f,
            u, b - sn + cs * 0.1f, c + cs + sn * 0.1f, u, b - sn - cs * 0.1f, c + cs - sn * 0.1f, C_TYRE);
      break;
    }
    case K_JET:
    {
      float h = part.power < 1 ? 0.2f : 0.3f;  // a mini jet is thinner
      box(a, b, c, 0.5f, h, h, C_JETC);
      box(a + 0.46f, b, c, 0.05f, h * 0.8f, h * 0.8f, C_STRUT);
    }
      if (part.power > 1) box(a + 0.1f, b, c, 0.08f, 0.32f, 0.32f, C_TURBO);  // a turbofan: an orange ring
      if (P.spool > 0.05f && !P.flooded[i]) flame(a - 0.5f, b, c, 0.4f + 1.6f * P.spool, part.power < 1 ? 0.14f : 0.22f, C_ORANGE, C_YELLOW);
      break;
    case K_ROCKET:
      box(a, b, c, 0.45f, part.power > 1 ? 0.32f : 0.2f, part.power > 1 ? 0.32f : 0.2f, C_RED);
      box(a + 0.48f, b, c, 0.08f, 0.12f, 0.12f, C_WHITE);
      if (P.rocketOn && P.rocketT[i] > 0) flame(a - 0.45f, b, c, 3.0f, 0.3f, C_ORANGE, C_YELLOW);
      break;
    case K_BRAKE:
      box(a, b, c, 0.5f, 0.09f, 0.09f, C_STRUT);
      if (P.brk > 0.3f) box(a - 0.3f, b + 0.35f, c, 0.04f, 0.3f, 0.42f, C_RED);  // it stands up in the wind
      else box(a, b + 0.12f, c, 0.4f, 0.03f, 0.42f, C_RED);
      break;
    case K_WHEEL:
      if (part.ctrl == 1) {  // it folds up into the plane
        if (P.gear < 0.1f) break;
        b += 0.6f * (1 - P.gear);
      }
      box(a, b + 0.3f, c, 0.05f, 0.25f, 0.05f, part.ctrl == 1 ? C_TURBO : C_STRUT);
      if (part.ctrl == 3) box(a, b + 0.08f, c, 0.5f, 0.5f, 0.17f, C_TYRE);
      else box(a, b, c, 0.38f, 0.38f, 0.1f, C_TYRE);
      break;
    case K_FLOAT:
      box(a + 0.3f, b + 0.4f, c, 0.05f, 0.25f, 0.05f, C_STRUT);
      box(a - 0.3f, b + 0.4f, c, 0.05f, 0.25f, 0.05f, C_STRUT);
      if (part.ctrl == 1 && P.gear > 0.1f) {  // the wheels of a WHEEL FLOAT come out under it
        box(a + FLOAT_FRONT, b - 0.35f * P.gear, c, 0.16f, 0.16f, 0.12f, C_TYRE);
        box(a - FLOAT_BACK, b - 0.35f * P.gear, c, 0.16f, 0.16f, 0.12f, C_TYRE);
      }
      box(a + 0.6f, b - 0.05f, c, 1.3f, 0.3f, 0.28f, C_FLOATC);
      if (part.ctrl == 1) box(a + 0.6f, b + 0.26f, c, 0.5f, 0.03f, 0.2f, C_TURBO);
      break;
    case K_BAY:
      box(a, b, c, 0.45f, 0.22f, 0.32f, C_BAYC);
      break;
    case K_CARGO:
      box(a, b, c, 0.45f, 0.32f, 0.4f, C_CRATE);
      break;
    case K_SMOKE:
      box(a, b, c, 0.5f, 0.09f, 0.09f, C_STRUT);
      box(a - 0.1f, b + 0.22f, c, 0.35f, 0.15f, 0.15f, C_YELLOW);
      break;
    default: break;
  }
}

// the whole plane: the parts that are far from the camera first
void drawPlane(const Plane& P) {
  setFrame(P.p, P.R);
  uint8_t idx[MAXP];
  float dep[MAXP];
  int m = 0;
  for (int i = 0; i < P.n; i++) {
    if (!P.alive[i]) continue;
    float a = P.px[i] - P.com[0], b = P.py[i] - P.com[1], c = P.pz[i] - P.com[2];
    float d = fr.c.z + a * fr.f.z + b * fr.u.z + c * fr.r.z;
    int k = m++;
    while (k > 0 && dep[k - 1] < d) { dep[k] = dep[k - 1]; idx[k] = idx[k - 1]; k--; }
    dep[k] = d; idx[k] = i;
  }
  for (int k = 0; k < m; k++) drawPart(P, idx[k]);
}

// The plane on the building table of the hangar and the shop: no ground, no sky, seen from behind the tail and
// from above, from far away. The window is x, y, w, h; ppm: pixels for a metre; az: how far the camera has gone round.
// floor: the floor you build on (-1 = only show the plane): the floors above it are drawn as edges only.
// hang: something that hangs under the plane is in your hand: then the whole plane is edges, and what hangs is solid.
// It leaves the camera as it is, so that the hangar can draw its cursor. benchEnd() puts everything back.
void bench(const Plane& P, int x, int y, int w, int h, float ppm, float az, int floor, bool hang) {
  static const float ONE[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
  cv.setClipRect(x, y, w, h);
  vcX = x + w / 2; vcY = y + h / 2;
  foc = ppm * 30;
  lookAt(0.4f - 23 * cosf(az), 0.5f + 19.3f, -23 * sinf(az), 0.4f, 0.5f, 0);
  if (floor >= 0) {  // the squares of this floor
    float gy = floor * FLOOR_H - 0.5f;
    auto line = [&](float ax, float az2, float bx, float bz, uint16_t col) {
      int x0, y0, x1, y1;
      if (toScreen(ax, gy, az2, x0, y0) && toScreen(bx, gy, bz, x1, y1)) cv.drawLine(x0, y0, x1, y1, col);
    };
    const uint16_t col = rgb(73, 109, 170);
    for (int c = 0; c <= GW; c++) line(4.5f, c - 3.5f, -4.5f, c - 3.5f, col);
    for (int r = 0; r <= GH; r++) line(4.5f - r, -3.5f, 4.5f - r, 3.5f, col);
  }
  setFrame(P.com, ONE);  // (drawPart() takes the centre of weight off again: the plane stands still on the squares)
  // From above the lower layers are behind the higher ones: what hangs, then floor by floor; in a layer the far parts first.
  for (int l = -1; l < FLOORS; l++) {
    uint8_t idx[MAXP];
    float dep[MAXP];
    int m = 0;
    for (int i = 0; i < P.n; i++) {
      if ((isUnder(P.typ[i]) ? -1 : (int)P.flr[i]) != l) continue;
      float d = P.px[i] * camF.x + P.pz[i] * camF.z;
      int k = m++;
      while (k > 0 && dep[k - 1] < d) { dep[k] = dep[k - 1]; idx[k] = idx[k - 1]; k--; }
      dep[k] = d; idx[k] = i;
    }
    wire = floor >= 0 && l >= 0 && (hang || l > floor);
    for (int k = 0; k < m; k++) {
      boxTint = P.alive[idx[k]] ? 0 : (millis() / 250) % 2 ? C_RED : rgb(109, 0, 0);  // not joined to the cockpit
      drawPart(P, idx[k]);
    }
  }
  wire = false;
  boxTint = 0;
}

void benchEnd() {
  cv.clearClipRect();
  vcX = VCX; vcY = VCY;
  foc = FOC;
}

// its shadow, straight under it
void drawShadow(const Plane& P) {
  float g = groundAt(P.p[0], P.p[2]), y = max(g, 0.0f) + 0.12f;
  if (P.p[1] - y > 500 || hidden(P.p[0], y + 2, P.p[2])) return;
  uint16_t col = g > 0 ? C_SHADOW : C_SHADOW_SEA;
  float fx = P.R[0][0], fz = P.R[2][0], l = sqrtf(fx * fx + fz * fz);
  if (l < 0.2f) return;
  fx /= l; fz /= l;
  float x = P.p[0], z = P.p[2], hs = 0.5f * P.span + 0.3f;
  V3 body[4] = {{x + fx * 4 - fz * 0.45f, y, z + fz * 4 + fx * 0.45f}, {x + fx * 4 + fz * 0.45f, y, z + fz * 4 - fx * 0.45f},
                {x - fx * 4.5f + fz * 0.45f, y, z - fz * 4.5f - fx * 0.45f}, {x - fx * 4.5f - fz * 0.45f, y, z - fz * 4.5f + fx * 0.45f}};
  V3 wing[4] = {{x + fx * 0.6f - fz * hs, y, z + fz * 0.6f + fx * hs}, {x + fx * 0.6f + fz * hs, y, z + fz * 0.6f - fx * hs},
                {x - fx * 0.6f + fz * hs, y, z - fz * 0.6f - fx * hs}, {x - fx * 0.6f - fz * hs, y, z - fz * 0.6f + fx * hs}};
  polyW(body, 4, col);
  polyW(wing, 4, col);
}

// ---------- puffs: smoke, spray, dust, fire, bits ----------
enum : uint8_t { PF_SMOKE, PF_SPLASH, PF_DUST, PF_FIRE, PF_BIT, PF_TRAIL };
struct Puff { float x, y, z, vx, vy, vz, life, span, size; uint8_t kind; };
const int MAX_PUFFS = 80;
Puff puffs[MAX_PUFFS];

void spawnPuff(uint8_t kind, float x, float y, float z, float vx, float vy, float vz, float span, float size) {
  int at = 0;
  float least = 1e9f;
  for (int i = 0; i < MAX_PUFFS; i++) {
    if (puffs[i].life <= 0) { at = i; break; }
    if (puffs[i].life < least) { least = puffs[i].life; at = i; }
  }
  puffs[at] = {x, y, z, vx, vy, vz, span, span, size, kind};
}

void updatePuffs(float dt) {
  for (Puff& p : puffs) {
    if (p.life <= 0) continue;
    p.life -= dt;
    p.x += p.vx * dt; p.y += p.vy * dt; p.z += p.vz * dt;
    if (p.kind == PF_SPLASH || p.kind == PF_BIT) {
      p.vy -= GRAV * dt;
      if (p.y < max(groundAt(p.x, p.z), 0.0f)) p.life = 0;
    } else if (p.kind != PF_TRAIL) {  // (a smoke line stays where it was drawn)
      float k = max(0.0f, 1 - 1.5f * dt);
      p.vx *= k; p.vz *= k;
      p.vy += (p.kind == PF_FIRE ? 2.0f : 0.5f) * dt;
    }
  }
}

void drawPuff(const Puff& p) {
  V3 c = toCam(p.x, p.y, p.z);
  if (c.z < NEARZ) return;
  int sx, sy;
  proj(c, sx, sy);
  float age = 1 - p.life / p.span;
  float sz = p.size * (p.kind == PF_SPLASH || p.kind == PF_BIT ? 1.0f : 0.5f + 1.5f * age);
  int r = (int)(FOC * sz / c.z);
  if (r < 1) r = 1;
  if (r > 60) r = 60;
  uint16_t col;
  switch (p.kind) {
    case PF_SMOKE: col = age < 0.5f ? C_SMOKE1 : C_SMOKE2; break;
    case PF_SPLASH: col = C_FOAM; break;
    case PF_DUST: col = C_DUST; break;
    case PF_FIRE: col = age < 0.3f ? C_YELLOW : age < 0.6f ? C_ORANGE : C_SMOKE2; break;
    default: col = paint; break;
  }
  if (p.kind == PF_BIT) cv.fillRect(sx - r, sy - r, 2 * r + 1, 2 * r + 1, col);
  else cv.fillCircle(sx, sy, r, col);
}

// ---------- things in the world ----------
// a ring to fly through. It is really a ball: any way through it counts.
// style 0 = the one to fly through now, 1 = the one after it
void drawRingAt(float x, float y, float z, float r, int style, uint32_t blink) {
  V3 c = toCam(x, y, z);
  if (c.z < NEARZ) return;
  int sx, sy;
  proj(c, sx, sy);
  int rad = (int)(FOC * r / c.z);
  if (rad > 420) return;  // we are in it
  uint16_t col = style ? C_WHITE : ((blink / 4) % 2 ? C_YELLOW : C_ORANGE);
  if (rad < 3) { cv.fillRect(sx - 1, sy - 1, 3, 3, col); return; }
  cv.drawCircle(sx, sy, rad, col);
  if (style == 0) {
    cv.drawCircle(sx, sy, rad - 1, col);
    if (rad > 8) cv.drawCircle(sx, sy, rad + 1, col);
    if (rad > 30) cv.drawCircle(sx, sy, rad - 2, col);
  }
}

void drawTree(const Tree& t) {
  V3 c = toCam(t.x, t.y, t.z);
  if (c.z < 3 || c.z > 1800) return;
  V3 top = toCam(t.x, t.y + (t.kind ? 7.0f : 9.0f), t.z);
  if (top.z < 3) return;
  int x0, y0, x1, y1;
  proj(c, x0, y0);
  proj(top, x1, y1);
  int r = (int)(FOC * (t.kind ? 3.2f : 2.6f) / c.z), w = (int)(FOC * 0.5f / c.z);
  if (r < 1) { cv.drawPixel(x1, y1, C_LEAF); return; }
  if (w < 1) cv.drawLine(x0, y0, x1, y1, C_TRUNK);
  else cv.fillTriangle(x0 - w, y0, x0 + w, y0, x1, y1, C_TRUNK);
  if (t.kind) {  // a round tree
    cv.fillCircle(x1, y1 + r / 3, r, C_LEAF);
    if (r > 3) cv.fillCircle(x1 - r / 4, y1, r * 2 / 3, C_LEAF2);
  } else {  // a palm: leaves hang out to both sides
    cv.fillTriangle(x1, y1 - r / 3, x1 - r * 3 / 2, y1 + r / 2, x1, y1 + r / 4, C_LEAF);
    cv.fillTriangle(x1, y1 - r / 3, x1 + r * 3 / 2, y1 + r / 2, x1, y1 + r / 4, C_LEAF);
    cv.fillTriangle(x1 - r / 2, y1 + r / 3, x1 + r / 2, y1 + r / 3, x1, y1 - r, C_LEAF2);
  }
}

// where the hangar of a runway stands
void housePlace(int i, float& x, float& y, float& z) {
  const Runway& r = RUNWAYS[i];
  float c = cosf(r.hdg), s = sinf(r.hdg), a = -r.len / 2 + 60, sd = r.wid / 2 + 38;
  x = r.cx + c * a - s * sd;
  z = r.cz + s * a + c * sd;
  y = groundAt(x, z);
}

void drawHouse(int i) {
  float x, y, z;
  housePlace(i, x, y, z);
  setFrameYaw(x, y, z, RUNWAYS[i].hdg);
  auto tower = []() {  // home has a tower too, 22 m in front of the hangar
    box(22, 6, 0, 1.8f, 6, 1.8f, C_WALL);
    box(22, 13, 0, 2.6f, 1.2f, 2.6f, C_GLASS);
    box(22, 14.5f, 0, 2.9f, 0.3f, 2.9f, C_ROOF);
  };
  // The far one comes first. Along the house the hangar ends at 9.6 and the tower begins at 19.1.
  // A camera behind 14 (fr.eye: the camera in the house's own frame) is on the hangar's side: from
  // there the hangar can cover the tower, never the other way round.
  bool towerFirst = i == 0 && fr.eye.x < 14;
  if (towerFirst) tower();
  box(0, 3.5f, 0, 9, 3.5f, 7, C_WALL);
  box(0, 7.4f, 0, 9.6f, 0.4f, 7.6f, C_ROOF);
  if (i == 0 && !towerFirst) tower();
}

// a buoy: they mark where to land on the water
void drawBuoyAt(float x, float z, uint32_t blink) {
  V3 c = toCam(x, 0.8f, z);
  if (c.z < 2 || c.z > 2500) return;
  int sx, sy;
  proj(c, sx, sy);
  int w = (int)(FOC * 1.2f / c.z), h = (int)(FOC * 1.6f / c.z);
  if (w < 1) w = 1;
  if (h < 2) h = 2;
  cv.fillRect(sx - w, sy - h, 2 * w + 1, 2 * h + 1, C_RED);
  cv.fillRect(sx - w, sy - h, 2 * w + 1, h / 2 + 1, (blink / 6) % 2 ? C_YELLOW : C_WHITE);
}

void drawRaftAt(float x, float z, bool hit) {
  setFrameYaw(x, 0, z, 0.4f);
  box(0, 0.3f, 0, 8, 0.5f, 6, hit ? C_SMOKE2 : C_WOOD);
  box(-1, 1.6f, 0, 2.5f, 0.9f, 2, C_CRATE);
  box(3, 5, 0, 0.25f, 4.5f, 0.25f, C_TRUNK);
  box(1.6f, 8.6f, 0, 1.4f, 0.9f, 0.08f, hit ? C_WHITE : C_RED);  // the flag: white once it has been hit
}

void drawShipAt(float x, float z, float hdg, bool hit) {
  setFrameYaw(x, 0, z, hdg);
  box(0, 1.5f, 0, 15, 2.5f, 4.5f, C_HULL);
  box(-9, 5.5f, 0, 5, 1.5f, 4, C_WOOD);
  box(15.5f, 3, 0, 2.5f, 0.4f, 0.4f, C_WOOD);
  box(4, 11, 0, 0.4f, 7, 0.4f, C_TRUNK);
  box(-5, 10, 0, 0.4f, 6, 0.4f, C_TRUNK);
  box(4.6f, 11, 0, 0.15f, 4.5f, 5.5f, hit ? C_SMOKE2 : C_SAIL);
  box(-4.4f, 10, 0, 0.15f, 3.5f, 4.5f, hit ? C_SMOKE2 : C_SAIL);
  box(2.8f, 18.8f, 0, 1.3f, 0.8f, 0.08f, hit ? C_WHITE : C_BLACK);  // the pirate flag
}

// a catomb on its way down: a black ball with two ears
void drawBombAt(const float p[3]) {
  V3 c = toCam(p[0], p[1], p[2]);
  if (c.z < NEARZ) return;
  int sx, sy;
  proj(c, sx, sy);
  int r = (int)(FOC * 0.6f / c.z);
  if (r < 2) r = 2;
  cv.fillCircle(sx, sy, r, C_BLACK);
  cv.fillTriangle(sx - r, sy - r / 2, sx - r / 3, sy - r, sx - r, sy - r * 3 / 2 - 1, C_BLACK);
  cv.fillTriangle(sx + r, sy - r / 2, sx + r / 3, sy - r, sx + r, sy - r * 3 / 2 - 1, C_BLACK);
  if (r > 3) {
    cv.fillRect(sx - r / 2, sy - r / 4, r / 3 + 1, r / 3 + 1, C_YELLOW);
    cv.fillRect(sx + r / 4, sy - r / 4, r / 3 + 1, r / 3 + 1, C_YELLOW);
  }
}

// ---------- the list of things to draw, far ones first ----------
enum : uint8_t { IT_PLANE, IT_RING, IT_CLOUD, IT_TREE, IT_HOUSE, IT_BUOY, IT_RAFT, IT_SHIP, IT_BOMB, IT_PUFF };
struct Item { float d; uint8_t kind, a; };
const int MAX_ITEMS = 190;
Item items[MAX_ITEMS];
int nItems = 0;

void addItem(uint8_t kind, uint8_t a, float x, float y, float z, bool check) {
  if (nItems >= MAX_ITEMS) return;
  V3 c = toCam(x, y, z);
  if (c.z < 0.5f || fabsf(c.x) > c.z * KX * 1.6f + 60) return;  // behind us, or far off to one side
  if (check && hidden(x, y, z)) return;
  int k = nItems++;
  while (k > 0 && items[k - 1].d < c.z) { items[k] = items[k - 1]; k--; }
  items[k] = {c.z, kind, a};
}

// the things that are always there: trees, hangars, the clouds over the thermals
// (the far clouds are not in the list: see drawTerrain())
void addScenery() {
  for (int i = 0; i < nTrees; i++) {
    float dx = trees[i].x - camP.x, dz = trees[i].z - camP.z;
    if (dx * dx + dz * dz < 1800.0f * 1800.0f) addItem(IT_TREE, i, trees[i].x, trees[i].y + 4, trees[i].z, true);
  }
  for (int i = 0; i < N_RUNWAYS; i++) {
    // A hangar on the flat top of a hill is not seen from below, like the top itself. hidden() can
    // miss that: it looks at only three places on the line of sight.
    int h = rwHill[i];
    if (h >= 0 && HILLS[h].top > 0 && camP.y <= HILLS[h].base + HILLS[h].h) continue;
    float x, y, z;
    housePlace(i, x, y, z);
    if (fabsf(x - camP.x) + fabsf(z - camP.z) < 5000) addItem(IT_HOUSE, i, x, y + 4, z, true);
  }
  for (int i = 0; i < N_THERMALS; i++) addItem(IT_CLOUD, i, THERMALS[i].cx, THERMALS[i].top + 60, THERMALS[i].cz, true);
}

void drawSceneryItem(const Item& it) {
  switch (it.kind) {
    case IT_TREE: drawTree(trees[it.a]); break;
    case IT_HOUSE: drawHouse(it.a); break;
    case IT_CLOUD: drawCloudAt(THERMALS[it.a].cx, THERMALS[it.a].top + 60, THERMALS[it.a].cz, THERMALS[it.a].r * 0.9f); break;
    default: break;
  }
}
