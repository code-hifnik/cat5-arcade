// Vehicle physics and level data for JUNK JALOPY.
// The vehicle is one rigid body made of grid parts; every part is a small
// circle that can touch the ground, float, and push the body around.
// Tuned with a PC prototype: change the constants with care.
#pragma once
#include <math.h>
#include <stdint.h>

enum PartType : uint8_t {
  P_NONE, P_BLOCK, P_WHEEL, P_ENGINE, P_SAIL, P_FLOAT, P_WING, P_BALLOON, P_ROCKET, P_PROP, P_MWHEEL,
  P_ROTOR, P_JET, P_PADDLE, P_GYRO, N_PTYPES
};

struct PartInfo {
  const char* name;
  uint16_t cost;
  float mass;
  float buoy;  // how much mass it can hold up when fully under water
};
// not const: cost, weight and lift in water come from your own designs (workshop.h)
static PartInfo PARTS[N_PTYPES] = {
  {"-",       0,  0.0f, 0.0f},
  {"Block",   10, 1.0f, 0.7f},
  {"Wheel",   15, 0.8f, 0.5f},
  {"Engine",  40, 2.0f, 0.3f},
  {"Sail",    25, 0.5f, 0.2f},
  {"Float",   20, 0.6f, 4.0f},
  {"Wing",    30, 0.5f, 0.3f},
  {"Balloon", 25, 0.2f, 1.0f},
  {"Rocket",  35, 1.0f, 0.4f},
  {"Prop",    30, 0.8f, 0.3f},
  {"E-Wheel", 30, 1.0f, 0.5f},
  {"Rotor",   35, 0.8f, 0.3f},
  {"Jet",     60, 1.5f, 0.3f},
  {"Paddle",  20, 0.9f, 0.8f},
  {"Gyro",    30, 0.5f, 0.3f},
};

const int GW = 7, GH = 5, GD = 3; // build grid: long, high, and lanes side by side (far, middle, near)
const int MAX_PARTS = GW * GH * GD;
const int MAX_BODIES = 16;        // the vehicle plus loose pieces
const float CELL = 16.0f;         // size of one part in the world
const float SEG = 40.0f;          // distance between terrain height samples
const float GRAV = 300.0f;
static float engineF = 1100.0f;   // push of one engine, shared by all wheels (set by the workshop)
const float VMAX = 170.0f;        // engines fade out towards this speed
const float WING_CL = 0.10f, WING_CN = 0.02f, WING_MAX = 1500.0f, WING_DRAG = 0.03f, WING_STAB = 8.0f;
const float SAIL_C = 0.03f;
const float BALLOON_F = 540.0f;
const float CEIL_Y = -330.0f;     // balloons and wings stop lifting up here
const float PROP_F = 600.0f, PROP_VMAX = 260.0f;  // propeller: pushes in air and water
const float MOTOR_F = 500.0f;                     // electric wheel: drives itself
const float ROTOR_F = 900.0f;                     // rotor: lifts while you hold the gas
static float jetF = 1200.0f;      // jet: strong forward push, not under water (set by the workshop)
const float JET_VMAX = 450.0f;
const float PADDLE_K = 0.6f;                      // paddle wheel: share of engine power it gets in water
const float GYRO_K = 14.0f;                       // gyro: keeps the vehicle upright
const float ROCKET_F = 1400.0f;
static float rocketFuel = 3.0f;   // seconds of burning (set by the workshop)
static float pMul[N_PTYPES] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};  // power of every part: 1 = normal (workshop)
const float WATER_Y = 14.0f;      // lake surface
const float WATER_D = 1.5f;
const float START_X = 140.0f;
const float FALL_Y = 700.0f;
const float SPACE_Y = -1500.0f;

inline bool isWheel(uint8_t p) { return p == P_WHEEL || p == P_MWHEEL || p == P_PADDLE; }

#define PBIT(p) (1u << (p))

struct Level {
  const char* name;
  const char* hint1;
  const char* hint2;
  const int16_t* h;  // ground height every SEG pixels (negative = higher)
  uint8_t n;
  uint8_t flag;      // finish line, as a sample index
  int16_t wind;      // + blows towards the finish
  int8_t lake0, lake1;  // sample range that holds water, or -1
  uint16_t budget;
  uint16_t allowed;  // bit mask of part types
  int16_t grav;      // 0 = normal gravity
  uint8_t theme;     // 0 = earth, 1 = moon
};

static const int16_t H1[] = {-600,0,0,0,0,0,0,-5,-12,-18,-12,-5,0,0,-8,-18,-28,-18,-8,0,5,8,5,0,-10,-22,-34,-40,-34,-22,-10,0,0,-6,-12,-6,0,0,-12,-24,-36,-24,-12,0,0,0,0,0,0,0};
static const int16_t H2[] = {-600,0,0,0,0,0,-4,-8,-12,-16,-20,-24,-28,-30,-30,-26,-20,-12,-6,0,0,-6,-12,-20,-28,-36,-44,-50,-54,-54,-48,-40,-30,-20,-10,0,0,0,-8,-16,-24,-30,-36,-40,-40,-34,-26,-16,-8,0,0,0,0,0,0};
static const int16_t H3[] = {-600,0,0,0,0,0,0,0,0,0,0,10,24,50,100,150,150,150,150,150,150,150,150,150,150,110,72,44,24,10,0,0,-4,-8,-4,0,0,0,0,0,0,0,0};
static const int16_t H4[] = {-600,0,0,0,0,0,0,0,0,-6,-16,-37,-58,-79,-100,-121,-142,-163,-184,-205,-205,-205,-205,-205,-205,-205,-205,-205,-205,-205};
static const int16_t H5[] = {-600,0,0,0,0,0,0,0,0,0,0,-6,-14,-24,2000,2000,2000,2000,2000,2000,20,20,10,0,0,0,0,0,0,0,0,0,0};
static const int16_t H6[] = {-600,0,0,0,0,0,0,0,0,0,0,-200,-200,-200,-200,-200,-200,-200,-200,-200,-200,-200,-200};
static const int16_t H7[] = {-600,0,0,0,0,0,0,0,-8,-18,-28,-18,-8,0,0,10,24,50,100,150,150,150,150,150,150,150,150,110,72,44,24,10,0,0,0,0,-12,-26,-40,-52,-40,-26,-12,0,0,0,0,0,0,0,0,0};

static const int16_t H8[] = {-600,0,0,0,0,0,0,0,0,8,16,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,40,24,10,0,0,0,0,0,0,0,0,0};
static const int16_t H9[] = {-600,0,0,0,0,0,0,0,0,0,2000,2000,2000,2000,2000,-10,-10,-10,-10,2000,2000,2000,2000,2000,2000,10,10,10,10,2000,2000,2000,2000,2000,2000,2000,-20,-20,-20,-20,-20,-20,-20,-20,-20};
static const int16_t H10[] = {-600,0,0,0,0,0,0,0,0,-8,-22,-45,-68,-91,-114,-137,-160,-183,-206,-229,-252,-275,-275,-275,-275,-275,-275,-275,-275,-275,-275};
static const int16_t H11[] = {-600,0,0,0,0,0,0,-6,-16,-6,10,24,10,-4,2000,2000,2000,2000,0,0,-20,-50,-20,0,2000,2000,2000,2000,2000,2000,-10,-10,0,14,30,14,0,2000,2000,2000,2000,2000,2000,2000,2000,-30,-30,-30,-30,-30,-30,-30,-30};
static const int16_t H12[] = {-600,0,0,0,0,0,0,-10,-22,-34,-40,-34,-22,-10,0,8,16,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,40,24,10,0,0,0,0,0,0,-6,-14,-24,2000,2000,2000,2000,20,20,10,0,0,0,0,0,0,0,0,0};

static const int16_t H13[] = {-600,0,0,0,0,0,0,0,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,40,24,10,0,0,0,0,0,0,0,0,0};
static const int16_t H14[] = {-600,0,0,0,0,0,0,0,0,-120,-120,-120,-120,-120,2000,2000,2000,2000,-60,-60,-60,-60,-60,2000,2000,2000,2000,-180,-180,-180,-180,2000,2000,2000,-100,-100,-100,-100,-100,-100,-100,-100,-100};
static const int16_t H15[] = {-600,-300,-300,-300,-300,-300,-300,-300,-300,-300,-300,-300,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,0,0,0,0,0,0,0,0,0,0};
static const int16_t H16[] = {-600,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-6,-14,-24,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,20,20,10,0,0,0,0,0,0,0,0,0,0};
static const int16_t H17[] = {-600,0,0,0,0,0,0,0,0,-10,-28,-62,-96,-130,-164,-198,-232,-266,-300,-334,-334,-334,-334,-334,-334,-334,-334,-334,-334};
static const int16_t H18[] = {-600,0,0,0,0,0,0,0,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,40,24,10,0,0,-10,-22,-30,-22,-10,0,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,40,24,10,0,0,0,0,0,0,0,0,0};
static const int16_t H19[] = {-600,0,0,0,0,0,0,2000,2000,2000,2000,2000,2000,20,20,20,20,2000,2000,2000,2000,2000,2000,40,40,40,40,2000,2000,2000,2000,2000,2000,2000,30,30,30,30,30,30,30,30,30};
static const int16_t H20[] = {-600,0,0,0,0,0,0,-10,-22,-30,-22,-10,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,2000,40,24,10,0,0,0,0,0,0,-6,-14,-24,2000,2000,2000,2000,20,20,10,0,0,0,0,-10,-28,-51,-74,-97,-120,-143,-143,-143,-143,-143,-143,-143,-143,-143,-143};

// levels 21 to 26
static const int16_t H21[] = {-600,0,0,0,0,0,0,0,0,-8,-18,-30,-44,-60,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,-20,-20,-10,0,0,0,0,0,0,0,0};
static const int16_t H22[] = {-600,0,0,0,0,0,0,0,8,16,30,2000,2000,2000,2000,2000,2000,40,24,10,0,-12,-24,-12,0,8,16,30,2000,2000,2000,2000,2000,2000,40,24,10,0,-10,-20,-10,0,8,16,30,2000,2000,2000,2000,2000,2000,40,24,10,0,0,0,0,0,0,0,0};
static const int16_t H23[] = {-600,0,0,0,0,0,0,0,0,8,16,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,40,24,10,0,0,0,0,0,0,0,0,0};
static const int16_t H24[] = {-600,0,0,0,0,0,0,0,0,-150,-150,-150,-150,-150,2000,2000,2000,2000,2000,-90,-90,-90,-90,-90,2000,2000,2000,2000,2000,-230,-230,-230,-230,-230,2000,2000,2000,2000,-140,-140,-140,-140,-140,-140,-140,-140,-140};
static const int16_t H25[] = {-600,0,0,0,0,0,0,2000,2000,2000,2000,2000,2000,-10,-10,-10,-10,2000,2000,2000,2000,2000,2000,-40,-40,-40,-40,2000,2000,2000,2000,2000,2000,2000,-20,-20,-20,-20,-20,-20,-20,-20,-20};
static const int16_t H26[] = {-600,0,0,0,0,0,0,-10,-22,-30,-22,-10,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,40,24,10,0,0,0,0,-6,-14,-24,2000,2000,2000,2000,2000,2000,20,20,10,0,0,0,-12,-30,-55,-80,-105,-130,-130,-130,-130,-130,-130,-130};

#define LV_N(a) (uint8_t)(sizeof(a) / sizeof(a[0]))
static const Level LEVELS[] = {
  {"Test Track", "Build your engine first: hold C.", "Then add blocks and wheels!",
   H1, LV_N(H1), 46, 0, -1, -1, 120, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE)},
  {"Windy Road", "No engines today...", "but the wind is behind you.",
   H2, LV_N(H2), 51, 150, -1, -1, 120, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_SAIL)},
  {"The Lake", "Engines die under water.", "Float across, roll up the beach.",
   H3, LV_N(H3), 39, 150, 10, 31, 180, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_SAIL) | PBIT(P_FLOAT)},
  {"Steep Hill", "It needs power: two engines,", "or more pistons (hold C).",
   H4, LV_N(H4), 25, 0, -1, -1, 180, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE)},
  {"The Canyon", "Rockets fire when you tap B.", "Wings lift you when you are fast.",
   H5, LV_N(H5), 29, 0, -1, -1, 200, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_WING) | PBIT(P_ROCKET)},
  {"Sky Cliff", "Balloons go up. The wind is", "against you. What pushes?",
   H6, LV_N(H6), 18, -30, -1, -1, 250,
   PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_SAIL) | PBIT(P_WING) | PBIT(P_BALLOON) | PBIT(P_ROCKET)},
  {"Playground", "Every part, lots of money.", "Build anything you like!",
   H7, LV_N(H7), 48, 80, 14, 32, 999, 0x7FFE},
  {"Deep Lake", "No wind and no bottom!", "A propeller pushes anywhere.",
   H8, LV_N(H8), 33, 0, 8, 28, 180, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_FLOAT) | PBIT(P_PROP)},
  {"Island Hop", "Three gaps and no rockets.", "Propeller + wings = a plane!",
   H9, LV_N(H9), 41, 0, -1, -1, 220, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_WING) | PBIT(P_PROP)},
  {"Big Mountain", "A long climb. E-Wheels drive", "themselves, without an engine.",
   H10, LV_N(H10), 27, 0, -1, -1, 180, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_MWHEEL)},
  {"The Moon", "Low gravity and no air.", "Careful with that rocket...",
   H11, LV_N(H11), 49, 0, -1, -1, 200,
   PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_MWHEEL) | PBIT(P_ROCKET), 80, 1},
  {"Grand Tour", "A hill, a deep lake, a canyon.", "One vehicle for all of it!",
   H12, LV_N(H12), 51, 0, 14, 31, 220,
   PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_SAIL) | PBIT(P_FLOAT) | PBIT(P_ROCKET) |
     PBIT(P_PROP) | PBIT(P_MWHEEL)},
  {"Paddle Pond", "Paddle wheels push in water,", "if a dry engine turns them.",
   H13, LV_N(H13), 36, 0, 8, 32, 180, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_FLOAT) | PBIT(P_PADDLE)},
  {"Chopper Cliffs", "Rotors lift while you hold C.", "Let go to come back down.",
   H14, LV_N(H14), 39, 0, -1, -1, 200, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_ROTOR) | PBIT(P_PROP)},
  {"Long Glide", "A high start and a huge drop.", "Get fast, then glide across.",
   H15, LV_N(H15), 36, 0, -1, -1, 200, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_WING)},
  {"Jet Runway", "The widest canyon yet.", "A jet is fast. Is it enough?",
   H16, LV_N(H16), 42, 0, -1, -1, 220, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_WING) | PBIT(P_JET)},
  {"Mad Mountain", "So steep that cars flip over.", "A gyro keeps you upright.",
   H17, LV_N(H17), 25, 0, -1, -1, 220, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_MWHEEL) | PBIT(P_GYRO)},
  {"Twin Lakes", "Two deep lakes and a hill", "in between. No wind at all.",
   H18, LV_N(H18), 51, 0, 8, 47, 200, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_FLOAT) | PBIT(P_PADDLE)},
  {"Moon Canyons", "Three canyons on the Moon.", "Fire early, and stay level!",
   H19, LV_N(H19), 39, 0, -1, -1, 220,
   PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_MWHEEL) | PBIT(P_ROCKET) | PBIT(P_GYRO), 80, 1},
  {"Victory Lap", "A bit of everything, and", "every part. Show off!",
   H20, LV_N(H20), 60, 0, 12, 29, 400, 0x7FFE},
  {"Rocket Ramp", "A ramp, then a huge gap.", "Fire at the top. Stay level!",
   H21, LV_N(H21), 33, 0, -1, -1, 240, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_WING) | PBIT(P_ROCKET) | PBIT(P_GYRO)},
  {"Swamp Run", "Three ponds, two little hills.", "Swim, climb, swim, climb...",
   H22, LV_N(H22), 58, 0, 8, 54, 220, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_FLOAT) | PBIT(P_PROP) | PBIT(P_PADDLE)},
  {"Headwind Bay", "The wind blows you back!", "A sail is a bad idea today.",
   H23, LV_N(H23), 35, -120, 8, 30, 200, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_SAIL) | PBIT(P_FLOAT) | PBIT(P_PROP)},
  {"Sky Islands", "Islands high in the sky.", "Up with rotors or balloons.",
   H24, LV_N(H24), 43, 0, -1, -1, 260,
   PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_BALLOON) | PBIT(P_PROP) | PBIT(P_ROTOR) | PBIT(P_GYRO)},
  {"Moon Stairs", "Moon canyons, going up.", "Each landing is higher.",
   H25, LV_N(H25), 39, 0, -1, -1, 240,
   PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_MWHEEL) | PBIT(P_ROCKET) | PBIT(P_GYRO), 80, 1},
  {"Cat's Cradle", "Hill, lake, canyon, mountain.", "Every part. The big finale!",
   H26, LV_N(H26), 57, 0, 13, 29, 500, 0x7FFE},
};
const int N_LEVELS = sizeof(LEVELS) / sizeof(LEVELS[0]);

struct Sim {
  const Level* lv = nullptr;
  int n = 0;
  uint8_t type[MAX_PARTS];
  float lx[MAX_PARTS], ly[MAX_PARTS];  // part positions relative to the centre of mass
  float lz[MAX_PARTS];                 // sideways position (lane); only the 3D view uses it, the physics is side-on
  float mass = 1, inertia = 1;
  int nWheels = 0, nEngines = 0, nRockets = 0, nProps = 0, nMotors = 0;
  float x = 0, y = 0, vx = 0, vy = 0, ang = 0, w = 0;
  float fuel = 0, t = 0, wheelRot = 0;
  bool firing = false, flooded = false, grounded = false;

  float groundY(float px) const {
    float f = px / SEG;
    int i = (int)floorf(f);
    if (i < 0) return lv->h[0];
    if (i >= lv->n - 1) return lv->h[lv->n - 1];
    return lv->h[i] + (lv->h[i + 1] - lv->h[i]) * (f - i);
  }

  bool inLake(float px) const {
    return lv->lake0 >= 0 && px > lv->lake0 * SEG && px < lv->lake1 * SEG;
  }

  // how deep a circle is in the ground (>0 = touching) and the push-out direction
  float contact(float px, float py, float rad, float& nx, float& ny) const {
    int i0 = (int)floorf(px / SEG);
    nx = 0; ny = -1;
    if (i0 < 0 || i0 >= lv->n - 1) {
      float g = i0 < 0 ? lv->h[0] : lv->h[lv->n - 1];
      return rad - (g - py);
    }
    float best = 1e9f, bx = 0, by = 0, bnx = 0, bny = -1;
    int a = i0 > 0 ? i0 - 1 : 0, b = i0 + 1 < lv->n - 1 ? i0 + 1 : lv->n - 2;
    for (int i = a; i <= b; i++) {
      float x0 = i * SEG, y0 = lv->h[i], dy = lv->h[i + 1] - y0;
      float u = ((px - x0) * SEG + (py - y0) * dy) / (SEG * SEG + dy * dy);
      u = u < 0 ? 0 : (u > 1 ? 1 : u);
      float cx = x0 + u * SEG, cy = y0 + u * dy;
      float d = sqrtf((px - cx) * (px - cx) + (py - cy) * (py - cy));
      if (d < best) {
        best = d; bx = cx; by = cy;
        float inv = 1.0f / sqrtf(SEG * SEG + dy * dy);
        bnx = dy * inv; bny = -SEG * inv;
      }
    }
    nx = bnx; ny = bny;
    if (py > groundY(px)) return rad + best;  // centre is under the surface
    if (best >= rad || best < 1e-4f) return rad - best;
    nx = (px - bx) / best; ny = (py - by) / best;
    return rad - best;
  }

  // Builds the body from the grid cells whose label is `id` (one connected group).
  // refCx = grid column that sits on the start line, yBase = world y of grid row 0.
  void build(const uint8_t grid[GD][GH][GW], const uint8_t label[GD][GH][GW], uint8_t id, const Level* level,
             float refCx, float yBase) {
    lv = level;
    n = 0; mass = 0; nWheels = nEngines = nRockets = nProps = nMotors = 0;
    float cx = 0, cy = 0;
    for (int gz = 0; gz < GD; gz++)
     for (int gy = 0; gy < GH; gy++)
      for (int gx = 0; gx < GW; gx++) {
        uint8_t p = grid[gz][gy][gx];
        if (p == P_NONE || label[gz][gy][gx] != id) continue;
        type[n] = p; lx[n] = gx; ly[n] = gy; lz[n] = (gz - 1) * CELL; n++;
        float m = PARTS[p].mass;
        mass += m; cx += m * gx; cy += m * gy;
        if (isWheel(p)) nWheels++;
        if (p == P_MWHEEL) nMotors++;
        if (p == P_PROP || p == P_ROTOR || p == P_JET) nProps++;  // anything the gas button drives
        if (p == P_ENGINE) nEngines++;
        if (p == P_ROCKET) nRockets++;
      }
    if (n == 0) { mass = 1; return; }
    cx /= mass; cy /= mass;
    inertia = 0;
    for (int i = 0; i < n; i++) {
      lx[i] = (lx[i] - cx) * CELL;
      ly[i] = (ly[i] - cy) * CELL;
      inertia += PARTS[type[i]].mass * (lx[i] * lx[i] + ly[i] * ly[i] + CELL * CELL / 6);
    }
    if (inertia < mass * 40) inertia = mass * 40;
    x = START_X + (cx - refCx) * CELL; vx = vy = w = ang = 0;
    y = yBase + cy * CELL;
    fuel = rocketFuel; t = 0; wheelRot = 0;
    firing = flooded = grounded = false;
  }

  // one physics step of h seconds; gas is -1 (reverse) .. +1 (forward)
  void step(float h, float gas) {
    float c = cosf(ang), s = sinf(ang);
    float fx = c, fy = s;  // body forward
    float grav = lv->grav ? (float)lv->grav : GRAV;
    float Fx = -vx * 0.02f * mass, Fy = mass * grav - vy * 0.02f * mass, T = -w * inertia * 0.6f;
    float wind = lv->wind;
    int eng = flooded ? 0 : nEngines;
    bool touch = false;
    for (int i = 0; i < n; i++) {
      uint8_t tp = type[i];
      float rx = lx[i] * c - ly[i] * s, ry = lx[i] * s + ly[i] * c;
      float px = x + rx, py = y + ry;
      float vpx = vx - w * ry, vpy = vy + w * rx;
      bool wheel = isWheel(tp);
      float rad = wheel ? 9.0f : 8.0f;
      float nx, ny;
      float pen = contact(px, py, rad, nx, ny);
      if (pen > 0) {
        touch = true;
        if (pen > 12) pen = 12;
        float tx = -ny, ty = nx;
        float vn = vpx * nx + vpy * ny, vt = vpx * tx + vpy * ty;
        float fn = wheel ? mass * (140 * pen - 12 * vn) : mass * (260 * pen - 18 * vn);
        if (fn < 0) fn = 0;
        if (fn > mass * 4000) fn = mass * 4000;
        float ft = 0;
        if (wheel) {
          float grip = tp == P_PADDLE ? 1.0f : pMul[tp];  // tyres
          if (eng > 0 && gas != 0) {
            float d = gas * eng * engineF / nWheels;
            float fade = 1 - vt * gas / VMAX;
            d *= fade < 0 ? 0 : (fade > 1 ? 1 : fade);
            float lim = fn * 1.1f * grip;
            ft = d > lim ? lim : (d < -lim ? -lim : d);
          }
          if (tp == P_MWHEEL && gas != 0) {
            float fade = 1 - vt * gas / VMAX;
            float d = ft + gas * MOTOR_F * pMul[P_MWHEEL] * (fade < 0 ? 0 : (fade > 1 ? 1 : fade));
            float lim = fn * 1.1f * grip;
            ft = d > lim ? lim : (d < -lim ? -lim : d);
          }
          ft -= vt * mass * 0.02f;
        } else {
          float lim = 0.6f * fn, f = vt * mass * 10;
          ft = -(f > lim ? lim : (f < -lim ? -lim : f));
        }
        float ax = nx * fn + tx * ft, ay = ny * fn + ty * ft;
        float qx = rx - nx * rad, qy = ry - ny * rad;
        Fx += ax; Fy += ay; T += qx * ay - qy * ax;
      }
      bool wet = false;
      if (inLake(px) && py + rad > WATER_Y) {
        float sub = (py + rad - WATER_Y) / (2 * rad);
        if (sub > 1) sub = 1;
        wet = py > WATER_Y;
        if (tp == P_PADDLE && eng > 0 && gas != 0) {
          float fade = 1 - vx * gas / VMAX;
          fade = fade < 0 ? 0 : (fade > 1 ? 1 : fade);
          Fx += gas * eng * engineF * PADDLE_K * pMul[P_PADDLE] / nWheels * sub * fade;
        }
        float ax = -vpx * sub * WATER_D;
        float ay = -PARTS[tp].buoy * grav * sub - vpy * sub * WATER_D * 2;
        Fx += ax; Fy += ay; T += rx * ay - ry * ax;
        if (tp == P_ENGINE && py > WATER_Y) flooded = true;
      }
      if (tp == P_WING) {
        float sf = vx - wind;
        float fade = (py - CEIL_Y) / 80;
        fade = fade < 0 ? 0 : (fade > 1 ? 1 : fade);
        float lift = 0;
        if (sf > 0) {
          lift = WING_CL * sf * sf;
          if (lift > WING_MAX) lift = WING_MAX;
          lift *= pMul[P_WING];
          lift *= fade;
        }
        Fy -= lift + WING_CN * vy * fabsf(vy);
        Fx -= WING_DRAG * lift;
        float a = remainderf(ang, 6.2831853f);
        float k = fabsf(sf) / 80;
        if (k > 1) k = 1;
        T -= inertia * (WING_STAB * a * k + 2.0f * w);  // wings keep the craft level
      } else if (tp == P_SAIL) {
        float rel = wind - vpx;
        float sc = SAIL_C * pMul[P_SAIL];
        float ax = sc * fabsf(rel) * rel, ay = -sc * 0.3f * fabsf(vpy) * vpy;
        Fx += ax; Fy += ay; T += rx * ay - ry * ax;
      } else if (tp == P_BALLOON) {
        float fade = (py - CEIL_Y) / 80;
        fade = fade < 0 ? 0 : (fade > 1 ? 1 : fade);
        float rel = wind - vpx;
        Fx += SAIL_C * 0.3f * fabsf(rel) * rel;
        float ay = -BALLOON_F * pMul[P_BALLOON] * fade - vpy * 3.0f;
        Fy += ay; T += rx * ay;
      } else if (tp == P_PROP && gas != 0) {
        float fade = 1 - (vx * fx + vy * fy) * gas / PROP_VMAX;
        fade = fade < 0 ? 0 : (fade > 1 ? 1 : fade);
        float pf = PROP_F * pMul[P_PROP] * gas * fade;
        Fx += fx * pf; Fy += fy * pf;
      } else if (tp == P_ROTOR) {
        if (gas != 0) {
          float fade = (py - CEIL_Y) / 80;
          Fy -= ROTOR_F * pMul[P_ROTOR] * (fade < 0 ? 0 : (fade > 1 ? 1 : fade));
        }
        T -= inertia * (6.0f * remainderf(ang, 6.2831853f) + 2.0f * w);
      } else if (tp == P_GYRO) {
        T -= inertia * (GYRO_K * pMul[P_GYRO] * remainderf(ang, 6.2831853f) + 4.0f * w);
      } else if (tp == P_JET && gas > 0 && !wet) {
        float fade = 1 - (vx * fx + vy * fy) / JET_VMAX;
        fade = fade < 0 ? 0 : (fade > 1 ? 1 : fade);
        Fx += fx * jetF * fade; Fy += fy * jetF * fade;
      } else if (tp == P_ROCKET && firing && fuel > 0) {
        Fx += fx * ROCKET_F * pMul[P_ROCKET]; Fy += fy * ROCKET_F * pMul[P_ROCKET];
      }
    }
    if (firing && fuel > 0) fuel -= h;
    grounded = touch;
    vx += Fx / mass * h; vy += Fy / mass * h; w += T / inertia * h;
    float sp = sqrtf(vx * vx + vy * vy);
    if (sp > 900) { vx *= 900 / sp; vy *= 900 / sp; }
    if (w > 12) w = 12;
    if (w < -12) w = -12;
    x += vx * h; y += vy * h; ang += w * h;
    wheelRot += (vx * c + vy * s) / 9.0f * h;
    t += h;
  }
};
