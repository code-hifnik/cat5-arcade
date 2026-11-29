// Vehicle physics and level data for JUNK JALOPY.
// The vehicle is one rigid body made of grid parts; every part is a small
// circle that can touch the ground, float, and push the body around.
// Tuned with a PC prototype: change the constants with care.
#pragma once
#include <math.h>
#include <stdint.h>

enum PartType : uint8_t {
  P_NONE, P_BLOCK, P_WHEEL, P_ENGINE, P_SAIL, P_FLOAT, P_WING, P_BALLOON, P_ROCKET, P_PROP, P_MWHEEL,
  P_ROTOR, P_JET, P_PADDLE, P_GYRO, P_SUB, P_HOVER, P_TRACK, N_PTYPES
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
  {"Sub",     40, 1.1f, 0.5f},
  {"Hover",   38, 1.0f, 0.5f},
  {"Track",   27, 1.5f, 0.4f},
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
static float pMul[N_PTYPES] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};  // power of every part: 1 = normal (workshop)
const float SUB_F = 1500.0f, SUB_DEPTH = 90.0f, SUB_DAMP = 6.0f;  // sub tank: dives to this depth and stays there
static float subBuoy = 6.0f;      // ...and is a float while it is not diving (set by the workshop)
const float HOVER_F = 1500.0f, HOVER_H = 30.0f, HOVER_DAMP = 5.0f;  // hover fan: pushes up when this near the ground or the water
const float TRACK_GRIP = 2.5f;    // tracks grip where tyres spin
const float WATER_Y = 14.0f;      // lake surface
const float ICE_TOP = WATER_Y - 24, ICE_BOT = WATER_Y + 30, ICE_GRIP = 0.3f;  // the ice sheet on some lakes
const float WATER_D = 1.5f;
const float START_X = 140.0f;
const float FALL_Y = 700.0f;
const float SPACE_Y = -1500.0f;

inline bool isWheel(uint8_t p) { return p == P_WHEEL || p == P_MWHEEL || p == P_PADDLE || p == P_TRACK; }

#define PBIT(p) (1u << (p))
#define ALL_PARTS 0x3FFFEu  // every part there is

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
  uint32_t allowed;  // bit mask of part types
  int16_t grav;      // 0 = normal gravity
  uint8_t theme;     // 0 = earth, 1 = moon, 2 = volcano: the lake is lava, and lava melts everything
  uint8_t ice0, ice1;  // sample range of the ice sheet on the lake (none if ice1 <= ice0)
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

// levels 27 to 60: made and checked with tools/jalopy_levels.py (change them there, not here)
static const int16_t H27[] = {-600,0,0,0,0,0,0,0,0,-10,-35,-75,-125,-175,-225,-275,-325,-375,-375,-375,-375,-375,-375,-375,-375,-375};
static const int16_t H28[] = {-600,0,0,0,0,0,0,0,0,10,24,50,100,150,150,150,150,150,150,110,72,44,24,10,0,0,0,0,0,0,0};
static const int16_t H29[] = {-600,0,0,0,0,0,0,0,0,10,30,60,60,60,60,60,60,60,60,60,60,60,60,60,30,10,0,0,0,0,0,0,0};
static const int16_t H30[] = {-600,0,0,0,0,0,0,0,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,64,44,24,8,0,0,0,0,0,0,0};
static const int16_t H31[] = {-600,0,0,0,0,0,0,0,0,-9,-32,-69,-115,-161,-207,-253,-299,-299,-299,-299,-299,-269,-239,-209,-179,-149,-149,-149,-149,-149,-159,-185,-227,-279,-331,-383,-435,-435,-435,-435,-435,-435,-435,-435,-435};
static const int16_t H32[] = {-600,0,0,0,0,0,0,0,0,10,30,60,60,60,60,60,60,60,30,10,0,0,0,-7,-22,-30,-23,-7,0,0,0,10,30,60,60,60,60,60,60,60,60,60,30,10,0,0,0,0,0,0,0};
static const int16_t H33[] = {-600,0,0,0,0,0,0,0,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,64,44,24,8,0,0,0,0,0,0,0};
static const int16_t H34[] = {-600,0,0,0,0,0,0,0,0,-10,-34,-72,-120,-168,-216,-264,-264,-264,-264,-264,-264,-275,-303,-348,-404,-460,-516,-572,-572,-572,-572,-572,-572,-572,-572,-572};
static const int16_t H35[] = {-600,0,0,0,0,0,0,0,0,10,30,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,30,10,0,0,0,0,0,0,0};
static const int16_t H36[] = {-600,0,0,0,0,0,0,0,0,10,30,60,60,60,60,60,60,60,30,10,0,0,0,0,0,0,0,2000,2000,2000,2000,2000,0,0,0,0,0,0,0,0,0};
static const int16_t H37[] = {-600,-10,-10,-10,-10,-10,-10,-10,-10,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,-10,-10,-10,-10,-10,-10,-10};
static const int16_t H38[] = {-600,0,0,0,0,0,0,0,0,10,24,50,100,150,150,150,150,110,72,44,24,10,0,0,0,-4,-14,-30,-50,-70,-90,-110,-130,-150,-150,-150,-150,-150,-150,-150,-150,-150};
static const int16_t H39[] = {-600,0,0,0,0,0,0,0,0,10,30,60,60,60,60,30,10,0,0,0,0,10,30,60,60,60,60,60,30,10,0,0,0,0,10,30,60,60,60,60,60,60,30,10,0,0,0,0,0,0,0};
static const int16_t H40[] = {-600,0,0,0,0,0,0,0,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,64,44,24,8,0,0,0,-6,-20,-34,-40,-34,-20,-6,0,0,0,0,0,0,0};
static const int16_t H41[] = {-600,0,0,0,0,0,0,0,0,-10,-34,-72,-120,-168,-216,-264,-264,-264,-264,-264,-264,-264,-264,-264,2000,2000,2000,-174,-174,-174,-174,-174,-174,-174,-174,-174};
static const int16_t H42[] = {-600,0,0,0,0,0,0,0,0,10,30,60,60,60,60,60,60,60,60,60,60,60,30,10,0,0,0,0,10,30,60,60,60,60,60,60,60,30,10,0,0,0,0,0,0,0};
static const int16_t H43[] = {-600,-10,-10,-10,-10,-10,-10,-10,-10,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,-10,-10,-10,-10,-10,-20,-45,-85,-135,-185,-235,-285,-335,-335,-335,-335,-335,-335,-335,-335,-335};
static const int16_t H44[] = {-600,0,0,0,0,0,0,0,0,-8,-28,-60,-100,-140,-180,-220,-220,-220,-220,-220,-220,-220,-220,-220,2000,2000,2000,2000,2000,2000,-220,-220,-220,-220,-220,-220,-220,-220,-220};
static const int16_t H45[] = {-600,0,0,0,0,0,0,0,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,64,44,24,8,0,0,0,0,-5,-17,-36,-60,-84,-108,-132,-156,-156,-156,-156,-156,-156,-156,-156,-156};
static const int16_t H46[] = {-600,0,0,0,0,0,0,0,0,10,30,60,60,60,60,60,60,30,10,0,0,0,-4,-13,-18,-14,-4,0,0,0,10,30,60,60,60,60,60,60,30,10,0,0,0,-6,-18,-24,-18,-6,0,0,0,10,30,60,60,60,60,60,60,30,10,0,0,0,0,0,0,0};
static const int16_t H47[] = {-600,0,0,0,0,0,0,0,0,10,30,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,30,10,0,0,0,0,0,0,0};
static const int16_t H48[] = {-600,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,10,30,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,60,30,10,0,0,0,0,0,0,0,0,0,0,0};
static const int16_t H49[] = {-600,0,0,0,0,0,0,0,0,10,30,60,60,60,60,60,30,10,-90,-90,-90,-90,-90,-90,-90,-90,-90,-90,-90,-90};
static const int16_t H50[] = {-600,0,0,0,0,0,0,0,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,64,44,24,8,0,0,0,0,-8,-27,-57,-95,-133,-171,-209,-209,-209,-209,-209,-209,-209,-209,-209,2000,2000,2000,2000,2000,-209,-209,-209,-209,-209,-209,-209,-209,-209};
static const int16_t H51[] = {-600,0,0,0,0,0,0,0,0,10,24,50,100,150,150,150,150,110,72,44,24,10,0,-6,-18,-24,-18,-6,0,10,24,50,100,150,150,150,150,150,110,72,44,24,10,0,-7,-22,-30,-23,-7,0,0,0,0,0,0,0};
static const int16_t H52[] = {-600,0,0,0,0,0,0,0,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,64,44,24,8,0,0,0,0,0,0,0};
static const int16_t H53[] = {-600,0,0,0,0,0,0,0,0,-12,-41,-87,-145,-203,-261,-319,-377,-435,-493,-551,-551,-551,-551,-551,-551,-551,-551,-551};
static const int16_t H54[] = {-600,0,0,0,0,0,0,0,0,2000,2000,2000,0,0,0,0,0,2000,2000,2000,-20,-20,-20,-20,-20,2000,2000,2000,2000,0,0,0,0,0,2000,2000,2000,0,0,0,0,0,0,0,0,0};
static const int16_t H55[] = {-600,0,0,0,0,0,0,0,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,64,44,24,8,0,0,0,0,0,0,0};
static const int16_t H56[] = {-600,0,0,0,0,0,0,0,0,-10,-34,-72,-120,-168,-216,-264,-312,-312,-312,-312,-312,-312,-312,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,0,0,0,0,0,0,0,0,0,0,0,0};
static const int16_t H57[] = {-600,0,0,0,0,0,0,0,0,10,30,60,60,60,60,60,60,60,60,60,30,10,0,0,0,0,0,0,2000,2000,2000,2000,2000,2000,2000,0,0,0,0,10,30,60,60,60,60,60,30,10,0,0,0,0,0,0,0,0,0};
static const int16_t H58[] = {-600,0,0,0,0,0,0,0,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,64,44,24,8,0,0,0,0,0,0,0};
static const int16_t H59[] = {-600,0,0,0,0,0,0,0,0,10,30,60,60,60,60,60,60,60,30,10,0,0,0,0,-6,-20,-34,-40,-34,-20,-6,0,0,0,0,0,0,0,2000,2000,2000,2000,2000,0,0,0,0,0,10,30,60,60,60,60,60,30,10,0,0,0,0,0,0,0,0,0};
static const int16_t H60[] = {-600,0,0,0,0,0,0,0,0,8,16,30,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,2000,64,44,24,8,0,0,0,0,-8,-28,-60,-100,-140,-180,-180,-180,-180,-180,-180,-180,-180,-180,2000,2000,2000,2000,2000,-180,-180,-180,-180,-180,-188,-202,-210,-202,-188,-180,-180,-180,-180,-180,-180,-180,-180,-180};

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
   H7, LV_N(H7), 48, 80, 14, 32, 999, ALL_PARTS},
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
  // 27 to 60, from tools/jalopy_levels.py
  {"Tank Hill", "Too steep: wheels just spin.", "Tracks grip. Gyros stop flips.",
   H27, LV_N(H27), 21, 0, -1, -1, 200, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_TRACK) | PBIT(P_GYRO)},
  {"Hover Pond", "Hover fans ride on air. Each fan", "needs a block on top. Add a prop!",
   H28, LV_N(H28), 26, 0, 8, 24, 180, PBIT(P_BLOCK) | PBIT(P_HOVER) | PBIT(P_PROP)},
  {"Lava Lake", "Lava melts everything!", "Hover across. Stay light.",
   H29, LV_N(H29), 28, 0, 8, 26, 200, PBIT(P_BLOCK) | PBIT(P_HOVER) | PBIT(P_PROP), 0, 2},
  {"Under the Ice", "Sub: wrap an engine in blocks, on", "all 4 sides. Then B dives!",
   H30, LV_N(H30), 38, 0, 8, 36, 240, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_PROP) | PBIT(P_SUB) | PBIT(P_FLOAT), 0, 0, 18, 27},
  {"Tank Peaks", "Up, down, and up again.", "Brake on the way down!",
   H31, LV_N(H31), 40, 0, -1, -1, 220, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_TRACK) | PBIT(P_GYRO) | PBIT(P_MWHEEL)},
  {"Fire Hills", "Two lava pools, and a hill", "in between. Fans at both ends!",
   H32, LV_N(H32), 46, 0, 8, 44, 200, PBIT(P_BLOCK) | PBIT(P_HOVER) | PBIT(P_PROP), 0, 2},
  {"Long Dive", "A very long sheet of ice.", "Dive early, come up late.",
   H33, LV_N(H33), 48, 0, 8, 46, 260, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_PROP) | PBIT(P_SUB), 0, 0, 17, 38},
  {"Moon Tank", "Moon mountains. Low gravity,", "but just as steep.",
   H34, LV_N(H34), 31, 0, -1, -1, 220, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_TRACK) | PBIT(P_GYRO) | PBIT(P_MWHEEL), 80, 1},
  {"Lava Sailing", "No propeller today. But the", "wind blows your way...",
   H35, LV_N(H35), 30, 150, 8, 28, 180, PBIT(P_BLOCK) | PBIT(P_HOVER) | PBIT(P_SAIL), 0, 2},
  {"Hot Jump", "Lava, then a canyon.", "Hover, then fire the rocket!",
   H36, LV_N(H36), 36, 0, 8, 20, 280, PBIT(P_BLOCK) | PBIT(P_HOVER) | PBIT(P_PROP) | PBIT(P_ROCKET) | PBIT(P_WING), 0, 2},
  {"Ice Road", "The lake is frozen solid.", "Drive on it. It is slippery!",
   H37, LV_N(H37), 29, 0, 8, 27, 140, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_MWHEEL), 0, 0, 8, 27},
  {"Hover Hill", "Air has no grip, so a hill", "pushes you back. Stay light!",
   H38, LV_N(H38), 37, 0, 8, 22, 200, PBIT(P_BLOCK) | PBIT(P_HOVER) | PBIT(P_PROP)},
  {"Lava Hop", "Three small pools of lava.", "Do not slow down!",
   H39, LV_N(H39), 46, 0, 8, 44, 220, PBIT(P_BLOCK) | PBIT(P_HOVER) | PBIT(P_PROP) | PBIT(P_GYRO), 0, 2},
  {"Deep Blue", "Under the ice, then over", "a hill. E-Wheels like water.",
   H40, LV_N(H40), 46, 0, 8, 34, 300, PBIT(P_BLOCK) | PBIT(P_ENGINE) | PBIT(P_MWHEEL) | PBIT(P_PROP) | PBIT(P_SUB) | PBIT(P_GYRO), 0, 0, 17, 26},
  {"Sky Tank", "A steep climb, then a canyon.", "The far side is lower. Jump!",
   H41, LV_N(H41), 31, 0, -1, -1, 300, PBIT(P_BLOCK) | PBIT(P_ENGINE) | PBIT(P_TRACK) | PBIT(P_GYRO) | PBIT(P_ROCKET) | PBIT(P_WING)},
  {"Hot Headwind", "The wind blows you back.", "Sails are no use here.",
   H42, LV_N(H42), 41, -120, 8, 39, 220, PBIT(P_BLOCK) | PBIT(P_HOVER) | PBIT(P_PROP) | PBIT(P_SAIL), 0, 2},
  {"Frozen Bay", "Over the ice, then up a wall.", "Slippery, then steep.",
   H43, LV_N(H43), 37, 0, 8, 21, 240, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_MWHEEL) | PBIT(P_TRACK) | PBIT(P_GYRO), 0, 0, 8, 21},
  {"Moon Leap", "A Moon mountain with a hole", "in it. Rockets are strong here!",
   H44, LV_N(H44), 34, 0, -1, -1, 280, PBIT(P_BLOCK) | PBIT(P_ENGINE) | PBIT(P_TRACK) | PBIT(P_GYRO) | PBIT(P_ROCKET) | PBIT(P_MWHEEL), 80, 1},
  {"Sub Hill", "Dive, come up, then climb.", "A dry engine turns wheels too.",
   H45, LV_N(H45), 47, 0, 8, 32, 320, PBIT(P_BLOCK) | PBIT(P_ENGINE) | PBIT(P_MWHEEL) | PBIT(P_PROP) | PBIT(P_SUB) | PBIT(P_GYRO), 0, 0, 16, 24},
  {"Lava Steps", "Lava, a hill, lava, a hill...", "A rocket helps you over.",
   H46, LV_N(H46), 63, 0, 8, 61, 260, PBIT(P_BLOCK) | PBIT(P_HOVER) | PBIT(P_PROP) | PBIT(P_ROCKET), 0, 2},
  {"Balloon Fire", "A huge lake of lava. No fans!", "Float high, let the wind work.",
   H47, LV_N(H47), 34, 120, 8, 32, 200, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_BALLOON) | PBIT(P_SAIL), 0, 2},
  {"Jet Volcano", "A runway, then lava as far", "as you can see. Take off!",
   H48, LV_N(H48), 50, 0, 16, 44, 260, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_WING) | PBIT(P_JET), 0, 2},
  {"Chopper Fire", "Rock towers in a sea of lava.", "Rotors up! Props forward.",
   H49, LV_N(H49), 25, 0, 8, 18, 240, PBIT(P_BLOCK) | PBIT(P_ROTOR) | PBIT(P_PROP) | PBIT(P_GYRO), 0, 2},
  {"Half-Way Hero", "A frozen lake, a wall, a gap.", "Every part. Go for it!",
   H50, LV_N(H50), 58, 0, 8, 30, 500, ALL_PARTS, 0, 0, 16, 22},
  {"Windy Ponds", "Two ponds, two hills, and the", "wind in your face.",
   H51, LV_N(H51), 51, -80, 8, 43, 220, PBIT(P_BLOCK) | PBIT(P_HOVER) | PBIT(P_PROP)},
  {"Polar Sea", "The longest dive of all.", "More props make a faster sub.",
   H52, LV_N(H52), 58, 0, 8, 56, 300, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_PROP) | PBIT(P_SUB) | PBIT(P_PADDLE), 0, 0, 16, 49},
  {"Tank Mountain", "The steepest, tallest climb.", "More engines? Lighter tank?",
   H53, LV_N(H53), 23, 0, -1, -1, 260, PBIT(P_BLOCK) | PBIT(P_ENGINE) | PBIT(P_TRACK) | PBIT(P_GYRO)},
  {"Moon Craters", "Four craters in a row.", "One rocket, so glide well...",
   H54, LV_N(H54), 41, 0, -1, -1, 260, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_MWHEEL) | PBIT(P_ROCKET) | PBIT(P_GYRO), 80, 1},
  {"Storm Lake", "A deep lake and a storm", "against you. Stay low!",
   H55, LV_N(H55), 40, -150, 8, 38, 220, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_FLOAT) | PBIT(P_PROP) | PBIT(P_PADDLE)},
  {"Glider Peak", "Climb like a tank, then", "jump off and glide like a bird.",
   H56, LV_N(H56), 42, 0, -1, -1, 320, PBIT(P_BLOCK) | PBIT(P_ENGINE) | PBIT(P_TRACK) | PBIT(P_GYRO) | PBIT(P_WING) | PBIT(P_ROCKET)},
  {"Lava Canyon", "Lava, then a canyon in the", "hot rock. Hover, then fly!",
   H57, LV_N(H57), 52, 0, 8, 48, 320, PBIT(P_BLOCK) | PBIT(P_HOVER) | PBIT(P_PROP) | PBIT(P_ROCKET) | PBIT(P_WING) | PBIT(P_GYRO), 0, 2},
  {"Sail Sub", "Sail to the ice, dive under,", "then let the wind take you.",
   H58, LV_N(H58), 42, 120, 8, 40, 300, PBIT(P_BLOCK) | PBIT(P_WHEEL) | PBIT(P_ENGINE) | PBIT(P_SAIL) | PBIT(P_SUB) | PBIT(P_PROP) | PBIT(P_FLOAT), 0, 0, 22, 28},
  {"Triple Fire", "Lava, a hill, a canyon, and", "more lava. One machine for all!",
   H59, LV_N(H59), 61, 0, 8, 57, 420, PBIT(P_BLOCK) | PBIT(P_HOVER) | PBIT(P_PROP) | PBIT(P_ROCKET) | PBIT(P_WING) | PBIT(P_GYRO), 0, 2},
  {"Junk King", "Ice, a wall and a big canyon.", "Every part. You are the king!",
   H60, LV_N(H60), 69, 0, 8, 32, 650, ALL_PARTS, 0, 0, 15, 25},
};
const int N_LEVELS = sizeof(LEVELS) / sizeof(LEVELS[0]);

struct Sim {
  const Level* lv = nullptr;
  int n = 0;
  uint8_t type[MAX_PARTS];
  float lx[MAX_PARTS], ly[MAX_PARTS];  // part positions relative to the centre of mass
  float lz[MAX_PARTS];                 // sideways position (lane); only the 3D view uses it, the physics is side-on
  // The building rules of the new vehicles, worked out in build():
  //   an engine with a part on all four sides (in its own lane) is sealed: it never floods
  //   a hover fan only blows with a part on top of it (its deck)
  bool special[MAX_PARTS];             // this engine is sealed / this fan has its deck
  int nSealed = 0;
  float mass = 1, inertia = 1;
  int nWheels = 0, nEngines = 0, nRockets = 0, nProps = 0, nMotors = 0, nSubs = 0;
  float x = 0, y = 0, vx = 0, vy = 0, ang = 0, w = 0;
  float fuel = 0, t = 0, wheelRot = 0;
  bool firing = false, flooded = false, grounded = false;
  bool diving = false;  // sub tanks: full of water, going down
  bool melted = false;  // it touched the lava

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

  // The ice sheet: a slab lying on the lake. You can dive under it, or land on top of it.
  // Returns how deep a circle is in the ice (> 0 = touching) and the push-out direction.
  float iceContact(float px, float py, float rad, float& nx, float& ny) const {
    if (lv->ice1 <= lv->ice0) return -1;
    float x0 = lv->ice0 * SEG, x1 = lv->ice1 * SEG;
    float cx = px < x0 ? x0 : (px > x1 ? x1 : px), cy = py < ICE_TOP ? ICE_TOP : (py > ICE_BOT ? ICE_BOT : py);
    float dx = px - cx, dy = py - cy, d2 = dx * dx + dy * dy;
    if (d2 > rad * rad) return -1;
    if (d2 > 1e-6f) {
      float d = sqrtf(d2);
      nx = dx / d; ny = dy / d;
      return rad - d;
    }
    // the centre is inside the ice: out through the nearest side
    float dl = px - x0, dr = x1 - px, dt = py - ICE_TOP, db = ICE_BOT - py;
    float m = fminf(fminf(dl, dr), fminf(dt, db));
    if (m == dt) { nx = 0; ny = -1; return rad + dt; }
    if (m == db) { nx = 0; ny = 1; return rad + db; }
    if (m == dl) { nx = -1; ny = 0; return rad + dl; }
    nx = 1; ny = 0;
    return rad + dr;
  }

  // Builds the body from the grid cells whose label is `id` (one connected group).
  // refCx = grid column that sits on the start line, yBase = world y of grid row 0.
  void build(const uint8_t grid[GD][GH][GW], const uint8_t label[GD][GH][GW], uint8_t id, const Level* level,
             float refCx, float yBase) {
    lv = level;
    n = 0; mass = 0; nWheels = nEngines = nRockets = nProps = nMotors = nSubs = nSealed = 0;
    auto has = [&](int z, int y, int x) {
      return x >= 0 && y >= 0 && x < GW && y < GH && grid[z][y][x] != P_NONE && label[z][y][x] == id;
    };
    float cx = 0, cy = 0;
    for (int gz = 0; gz < GD; gz++)
     for (int gy = 0; gy < GH; gy++)
      for (int gx = 0; gx < GW; gx++) {
        uint8_t p = grid[gz][gy][gx];
        if (p == P_NONE || label[gz][gy][gx] != id) continue;
        special[n] = p == P_ENGINE ? has(gz, gy, gx - 1) && has(gz, gy, gx + 1) && has(gz, gy - 1, gx) && has(gz, gy + 1, gx)
                                   : p == P_HOVER && has(gz, gy - 1, gx);
        if (p == P_ENGINE && special[n]) nSealed++;
        type[n] = p; lx[n] = gx; ly[n] = gy; lz[n] = (gz - 1) * CELL; n++;
        float m = PARTS[p].mass;
        mass += m; cx += m * gx; cy += m * gy;
        if (isWheel(p)) nWheels++;
        if (p == P_MWHEEL) nMotors++;
        if (p == P_PROP || p == P_ROTOR || p == P_JET) nProps++;  // anything the gas button drives
        if (p == P_ENGINE) nEngines++;
        if (p == P_ROCKET) nRockets++;
        if (p == P_SUB) nSubs++;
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
    firing = flooded = grounded = diving = melted = false;
  }

  // one physics step of h seconds; gas is -1 (reverse) .. +1 (forward)
  void step(float h, float gas) {
    float c = cosf(ang), s = sinf(ang);
    float fx = c, fy = s;  // body forward
    float grav = lv->grav ? (float)lv->grav : GRAV;
    float Fx = -vx * 0.02f * mass, Fy = mass * grav - vy * 0.02f * mass, T = -w * inertia * 0.6f;
    float wind = lv->wind;
    int eng = flooded ? nSealed : nEngines;  // sealed engines keep running under water
    bool pump = diving && eng > 0;           // the sub tanks' pump needs a running engine
    bool touch = false;
    for (int i = 0; i < n; i++) {
      uint8_t tp = type[i];
      float rx = lx[i] * c - ly[i] * s, ry = lx[i] * s + ly[i] * c;
      float px = x + rx, py = y + ry;
      float vpx = vx - w * ry, vpy = vy + w * rx;
      bool wheel = isWheel(tp);
      float rad = wheel ? 9.0f : 8.0f;
      for (int surface = 0; surface < 2; surface++) {  // 0 = the ground, 1 = the ice sheet
        float nx, ny;
        float pen = surface == 0 ? contact(px, py, rad, nx, ny) : iceContact(px, py, rad, nx, ny);
        if (pen <= 0) continue;
        float slip = surface == 1 ? ICE_GRIP : 1.0f;
        touch = true;
        if (pen > 12) pen = 12;
        float tx = -ny, ty = nx;
        float vn = vpx * nx + vpy * ny, vt = vpx * tx + vpy * ty;
        float fn = wheel ? mass * (140 * pen - 12 * vn) : mass * (260 * pen - 18 * vn);
        if (fn < 0) fn = 0;
        if (fn > mass * 4000) fn = mass * 4000;
        float ft = 0;
        if (wheel) {
          float grip = tp == P_PADDLE ? 1.0f : tp == P_TRACK ? TRACK_GRIP * pMul[tp] : pMul[tp];  // tyres
          grip *= slip;
          if (ny > 0.3f) grip = 0;  // a wheel under the ice has nothing to push on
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
          float lim = 0.6f * fn * slip, f = vt * mass * 10;
          ft = -(f > lim ? lim : (f < -lim ? -lim : f));
        }
        float ax = nx * fn + tx * ft, ay = ny * fn + ty * ft;
        float qx = rx - nx * rad, qy = ry - ny * rad;
        Fx += ax; Fy += ay; T += qx * ay - qy * ax;
      }
      bool wet = false;
      if (inLake(px) && py + rad > WATER_Y) {
        if (lv->theme == 2 && py + rad > WATER_Y + 3) melted = true;  // lava
        float sub = (py + rad - WATER_Y) / (2 * rad);
        if (sub > 1) sub = 1;
        wet = py > WATER_Y;
        if (tp == P_PADDLE && eng > 0 && gas != 0) {
          float fade = 1 - vx * gas / VMAX;
          fade = fade < 0 ? 0 : (fade > 1 ? 1 : fade);
          Fx += gas * eng * engineF * PADDLE_K * pMul[P_PADDLE] / nWheels * sub * fade;
        }
        float ax = -vpx * sub * WATER_D;
        float buoy = tp == P_SUB && !pump ? subBuoy : PARTS[tp].buoy;  // a sub tank full of air is a float
        float ay = -buoy * grav * sub - vpy * sub * WATER_D * 2;
        if (tp == P_SUB && pump) {  // full of water: it goes down, holds its depth and keeps level
          float k = (py - (WATER_Y + SUB_DEPTH)) * 0.08f;
          k = k < -1 ? -1 : (k > 1 ? 1 : k);
          ay += -k * SUB_F * pMul[P_SUB] * sub - vpy * SUB_DAMP * mass * sub;
          T -= inertia * (4.0f * remainderf(ang, 6.2831853f) + 2.0f * w) * sub;
        }
        Fx += ax; Fy += ay; T += rx * ay - ry * ax;
        if (tp == P_ENGINE && py > WATER_Y && !special[i]) flooded = true;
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
      } else if (tp == P_HOVER && special[i]) {  // a cushion of air: the nearer the ground or the water, the harder it pushes
        float surf = groundY(px);
        if (inLake(px) && surf > WATER_Y) surf = WATER_Y;
        if (lv->ice1 > lv->ice0 && px > lv->ice0 * SEG && px < lv->ice1 * SEG && py < ICE_TOP) surf = ICE_TOP;
        float gap = surf - (py + rad);
        if (gap < HOVER_H) {
          float k = 1 - gap / HOVER_H;
          if (k > 1.3f) k = 1.3f;
          float ay = -HOVER_F * pMul[P_HOVER] * k - vpy * HOVER_DAMP * mass * 0.25f;
          Fy += ay; T += rx * ay;
        }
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
