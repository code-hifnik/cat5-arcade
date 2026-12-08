// CATLANE: the parts, the islands, the shop planes and the missions.
// Written by tools/catlane_levels.py. Do not edit by hand: edit that file and run it.
#pragma once

enum : uint8_t { K_COCKPIT, K_BODY, K_WING, K_TAIL, K_FIN, K_PROP, K_JET, K_ROCKET, K_TANK, K_WHEEL, K_FLOAT, K_BRAKE, K_BAY, K_CARGO, K_GYRO, K_SMOKE };
struct PartInfo { char letter; const char* name; uint8_t kind; float kg; uint16_t price; float area, cl0, stall, soft, cd0, snap; uint8_t ctrl; float slope, power; };
const int N_PARTS = 38;  // part 0 is "nothing"
const PartInfo PARTS[N_PARTS] = {
  {'.', "", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'C', "COCKPIT", K_COCKPIT, 70, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'B', "BODY", K_BODY, 25, 20, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'s', "STRUT", K_BODY, 8, 10, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'W', "WING", K_WING, 14, 40, 1.5, 0.25, 0.2618, 0.0698132, 0.012, 9000, 0, 1, 1},
  {'G', "GLIDER WING", K_WING, 9, 70, 1.6, 0.35, 0.20944, 0.0436333, 0.008, 4200, 0, 1.1, 1},
  {'D', "DELTA WING", K_WING, 18, 90, 2, 0.05, 0.418879, 0.174533, 0.009, 16000, 0, 0.7, 1},
  {'A', "AILERON", K_WING, 12, 50, 1.5, 0.25, 0.2618, 0.0698132, 0.012, 9000, 1, 1, 1},
  {'F', "FLAP", K_WING, 13, 60, 1.5, 0.25, 0.2618, 0.0698132, 0.012, 9000, 2, 1, 1},
  {'T', "TAIL PLANE", K_TAIL, 9, 40, 1.2, 0, 0.383973, 0.10472, 0.01, 8000, 0, 1, 1},
  {'V', "FIN", K_FIN, 8, 40, 1.2, 0, 0.279253, 0.0872665, 0.01, 8000, 0, 1, 1},
  {'P', "PROPELLER", K_PROP, 70, 150, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'J', "JET", K_JET, 110, 500, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'R', "ROCKET", K_ROCKET, 60, 250, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'U', "FUEL TANK", K_TANK, 15, 80, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'o', "WHEEL", K_WHEEL, 10, 25, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'f', "FLOAT", K_FLOAT, 22, 60, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'K', "AIR BRAKE", K_BRAKE, 8, 70, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'M', "CATOMB BAY", K_BAY, 15, 120, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'X', "CARGO BOX", K_CARGO, 90, 50, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'Y', "GYRO", K_GYRO, 12, 200, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'S', "SWEPT WING", K_WING, 16, 110, 1.5, 0.12, 0.331613, 0.122173, 0.007, 14000, 0, 0.85, 1},
  {'H', "JUMBO WING", K_WING, 21, 85, 2.3, 0.3, 0.2618, 0.0698132, 0.016, 12000, 0, 1, 1},
  {'E', "TURBO PROP", K_PROP, 95, 320, 0, 0, 0, 0, 0, 0, 0, 1, 1.6},
  {'N', "TURBOFAN", K_JET, 150, 900, 0, 0, 0, 0, 0, 0, 0, 1, 1.6},
  {'L', "BIG TANK", K_TANK, 24, 150, 0, 0, 0, 0, 0, 0, 0, 1, 2},
  {'Q', "PUSH PROP", K_PROP, 70, 160, 0, 0, 0, 0, 0, 0, 1, 1, 1},
  {'e', "MINI PROP", K_PROP, 32, 70, 0, 0, 0, 0, 0, 0, 0, 1, 0.5},
  {'j', "MINI JET", K_JET, 45, 220, 0, 0, 0, 0, 0, 0, 0, 1, 0.4},
  {'r', "BIG ROCKET", K_ROCKET, 110, 450, 0, 0, 0, 0, 0, 0, 0, 1, 2},
  {'n', "FOLD WHEEL", K_WHEEL, 14, 60, 0, 0, 0, 0, 0, 0, 1, 1, 1},
  {'O', "BIG WHEEL", K_WHEEL, 18, 45, 0, 0, 0, 0, 0, 0, 3, 1, 1},
  {'h', "WHEEL FLOAT", K_FLOAT, 30, 110, 0, 0, 0, 0, 0, 0, 1, 1, 1},
  {'Z', "STUNT WING", K_WING, 13, 60, 1.5, 0, 0.296706, 0.0872665, 0.011, 15000, 0, 1, 1},
  {'t', "BIG TAIL", K_TAIL, 16, 75, 2, 0, 0.383973, 0.10472, 0.01, 12000, 0, 1, 1},
  {'v', "NOSE CONE", K_BODY, 12, 45, 0, 0, 0, 0, 0, 0, 1, 1, 1},
  {'c', "SMOKE POT", K_SMOKE, 8, 90, 0, 0, 0, 0, 0, 0, 0, 1, 1},
  {'a', "AUTO COCKPIT", K_COCKPIT, 78, 400, 0, 0, 0, 0, 0, 0, 1, 1, 1},
};

struct Island { float cx, cz, rx, rz, h; };
struct Hill { float cx, cz, r, h, top, base; };
struct Runway { float cx, cz, hdg, len, wid; const char* name; };
struct Thermal { float cx, cz, r, up, top; };
struct Target { float cx, cz, r, orbit, speed; uint8_t kind; };
const Island ISLANDS[] = {
  {0, 0, 900, 600, 3},
  {2600, 900, 520, 380, 3},
  {700, -2700, 800, 700, 3},
  {-2500, 1300, 600, 500, 3},
};
const int N_ISLANDS = 4;
const Hill HILLS[] = {
  {-350, -250, 280, 160, 0, 3},
  {700, -2700, 620, 350, 240, 3},
  {-2700, 1150, 260, 300, 0, 3},
  {-2300, 1480, 260, 300, 0, 3},
};
const int N_HILLS = 4;
const Runway RUNWAYS[] = {
  {0, 150, 0, 500, 30, "WHISKER ISLAND"},
  {2600, 900, 1.5708, 300, 26, "TUNA ATOLL"},
  {700, -2700, 0, 320, 28, "MOUNT MEOW"},
};
const int N_RUNWAYS = 3;
const Thermal THERMALS[] = {
  {300, -1300, 260, 6, 900},
  {1300, -1900, 260, 6, 900},
};
const int N_THERMALS = 2;
const Target TARGETS[] = {
  {-500, 300, 30, 0, 0, 0},
  {1300, -700, 30, 0, 0, 1},
  {1700, 1900, 38, 350, 7, 2},
};
const int N_TARGETS = 3;

struct ShopPlane { const char* name; const char* blurb; const char* design; uint16_t price; };
const ShopPlane PLANES[] = {
  {"KITTEN", "Your first plane. Slow and kind.", "...P......C...AWWBWWA...B......B.....TVT.................................o.....o.o............................................", 530},
  {"PUDDLE JUMPER", "Floats: lands on water only.", "...P......C...AWWBWWA...B......B.....TVT.......................................f.f............................................", 560},
  {"CLOUD NAPPER", "A glider. No engine at all.", "...C...AGGBGGA...K......s.....TVT.................................o.............o.............................................", 520},
  {"YARN BOMBER", "Two engines, two catomb bays.", "...C.....PUP..AWWBWWA.FWBWF....B......B....TTVTT..................o......M.....oMo............................................", 1140},
  {"FAT CAT", "Three engines, flaps, a cargo box.", "...P.....PCP..AWWUWWAFFWBWFF...B......B....TTVTT.........................o............oXo.....................................", 1190},
  {"ZOOMIES", "A jet. Fast and thirsty.", "...C.....DUD...ADJDA...V.V...TT.TT................................o............o.o............................................", 1080},
  {"ROCKET PAWS", "A jet with two rockets. Hold on.", "...C.....DUD...ADJDA..RV.VR...TKT.................................o............o.o............................................", 1470},
  {"SWALLOW", "Swept wings and a turbo prop.", "...E......C...ASSUSSA...B......B.....TVT.................................o.....o.o............................................", 940},
  {"JUMBO PAWS", "Jumbo wings, two turbo props, big tank.", "...C.....EBE..AHHLHHA.FHBHF....B......B....TTVTT..................o...................oXo.....................................", 1540},
  {"TURBO TOM", "A turbofan jet. Very fast.", "...C.....SLS...ASNSA...V.V...TT.TT................................o............o.o............................................", 1520},
  {"SEA BISCUIT", "A flying boat with jumbo wings.", "...P......C...AHHUHHA...B......B.....TVT.......................................f.f............................................", 760},
  {"FLEA", "Tiny and light. One mini prop.", "...e......C...AGGsGGA...s.....TVT........................................o.....o.o............................................", 530},
  {"LOOPY", "Stunt wings. Good upside down too.", "...P......C...AZZBZZA...s......s.....TVT.................................o.....o.o............................................", 580},
  {"SKY PAINTER", "Draws smoke lines in the sky.", "...P......C...AAZBZAA...c......s.....TVT.................................o.....o.o............................................", 620},
  {"LUCKY DUCK", "Tail in front, engine at the back.", ".........TCT.....B......B...AWWBWWA..VQV.................................o...................o.o..............................", 570},
  {"BARON PURR", "Two wings, one above the other.", "...P......C...AWWBWWA...B......B.....TVT.................................o.....o.o...........................................................WWWWW...........................................", 690},
  {"SEA KITTEN", "Runway or water: you work the wheels.", "...P......C...AWWBWWA...B......B.....TVT.......................................h.h............................................", 640},
  {"MUD PAWS", "High wing and big wheels for grass.", "...E......C.....sUs.....B......B.....TVT.................................O.....O.O..........................................................AWWWWWA..........................................", 810},
  {"POCKET ROCKET", "A tiny jet. Its wheels fold in.", "...C......U....AWBWA....B.....TjT.................................n............n.n...........................................................................V...............................", 650},
  {"TWIN TABBY", "High wing, two engines under it.", "..........C.....PBP....sUs.....B.....TVT.................................o............o.o...................................................AWWWWWA.FFWFF....................................", 970},
  {"PELICAT", "A big one for water and runways.", "..........C.....PBP....sUs.....B.....TVT..............................................h.h...................................................AWWWWWA.FFWFF....................................", 1080},
  {"TRIPLE TROUBLE", "Three wings and a turbo prop.", "...E......C....AWUWA....B......B.....TVT.................................o.....o.o...........................................................AWWWA..........................................................AWWWA...........................................", 1000},
  {"CAT LINER", "Two mini jets, flaps and a T-tail.", "...v......C......L...ASSBSSA.FFBFF...jBj.....B......V....................n...................n.n.................................................................................TtT.........", 1490},
  {"CHEETAH", "Folding wheels, tail on top. Fast!", "...C.....DUD...ADJDA...V.V........................................n............n.n..................................................................TT.TT....................................", 1160},
  {"COMET CAT", "Two mini jets and a BIG ROCKET.", "...C.....SLS..ASSrSSA.jV.Vj.......................................n...........n...n.................................................................TT.TT....................................", 1770},
};
const int N_PLANES = 25;

enum : uint8_t { G_RING, G_LAND, G_WATER, G_BOMB, G_ALT, G_SPEED };
enum : uint8_t { START_RUNWAY, START_WATER, START_AIR };
enum : uint8_t { NEED_BAY = 1, NEED_FLOAT = 2, NEED_CARGO = 4, NO_ENGINE = 8 };
struct Goal { uint8_t type; float a, b, c, d; };  // ring: x y z r, land: runway, water: x z r, bomb: target, alt: y, speed: m/s
struct Mission { const char* name; const char* hint; uint8_t start; float sx, sy, sz, sh, sv; uint8_t goal0, nGoals, need;
                 float windX, windZ, gust; uint16_t limit, par, reward; uint8_t plane; const char* test; };
const Goal GOALS[] = {
  {G_RING, 600, 45, 150, 28},
  {G_RING, 1200, 90, 150, 28},
  {G_RING, 1800, 120, 300, 28},
  {G_RING, 900, 90, 150, 28},
  {G_RING, 1200, 120, 900, 28},
  {G_LAND, 0, 0, 0, 0},
  {G_RING, 1300, 120, 500, 28},
  {G_LAND, 1, 0, 0, 0},
  {G_RING, 1000, 110, 150, 28},
  {G_BOMB, 0, 0, 0, 0},
  {G_LAND, 0, 0, 0, 0},
  {G_RING, 2000, 100, 800, 28},
  {G_WATER, 3300, 500, 180, 0},
  {G_RING, 1300, 80, 500, 28},
  {G_LAND, 1, 0, 0, 0},
  {G_RING, 700, 60, 150, 28},
  {G_RING, 1300, 100, -300, 28},
  {G_RING, 600, 140, -900, 28},
  {G_RING, -500, 220, -900, 28},
  {G_RING, -1200, 120, -100, 28},
  {G_RING, -700, 80, 700, 28},
  {G_RING, 700, 300, -1200, 28},
  {G_LAND, 2, 0, 0, 0},
  {G_RING, 600, 570, -1900, 110},
  {G_RING, -700, 390, -900, 130},
  {G_RING, -1000, 200, 130, 130},
  {G_LAND, 0, 0, 0, 0},
  {G_BOMB, 1, 0, 0, 0},
  {G_LAND, 0, 0, 0, 0},
  {G_RING, 1000, 100, 150, 28},
  {G_RING, 1300, 120, 900, 28},
  {G_LAND, 0, 0, 0, 0},
  {G_RING, -1700, 150, 800, 28},
  {G_RING, -2500, 130, 1315, 40},
  {G_RING, -3200, 200, 1800, 28},
  {G_LAND, 0, 0, 0, 0},
  {G_BOMB, 2, 0, 0, 0},
  {G_LAND, 0, 0, 0, 0},
  {G_WATER, 900, 1000, 180, 0},
  {G_WATER, 3300, 500, 180, 0},
  {G_SPEED, 69.5, 0, 0, 0},
  {G_LAND, 0, 0, 0, 0},
  {G_ALT, 1500, 0, 0, 0},
  {G_LAND, 0, 0, 0, 0},
  {G_RING, 2600, 200, -400, 28},
  {G_LAND, 2, 0, 0, 0},
  {G_SPEED, 97.3, 0, 0, 0},
  {G_LAND, 0, 0, 0, 0},
  {G_BOMB, 1, 0, 0, 0},
  {G_LAND, 2, 0, 0, 0},
  {G_LAND, 1, 0, 0, 0},
  {G_RING, -2500, 130, 1315, 40},
  {G_LAND, 0, 0, 0, 0},
  {G_RING, 700, 60, 150, 28},
  {G_RING, 1300, 100, -300, 28},
  {G_RING, 600, 140, -900, 28},
  {G_RING, -500, 220, -900, 28},
  {G_RING, -1200, 120, -100, 28},
  {G_RING, -700, 80, 700, 28},
  {G_LAND, 0, 0, 0, 0},
  {G_RING, 1300, 120, 500, 28},
  {G_LAND, 1, 0, 0, 0},
  {G_RING, 2600, 200, -400, 28},
  {G_LAND, 2, 0, 0, 0},
  {G_WATER, 3300, 500, 180, 0},
  {G_WATER, 900, 1000, 180, 0},
  {G_SPEED, 111.2, 0, 0, 0},
  {G_LAND, 0, 0, 0, 0},
  {G_ALT, 3000, 0, 0, 0},
  {G_LAND, 1, 0, 0, 0},
  {G_RING, -1700, 150, 800, 28},
  {G_RING, -2500, 130, 1315, 40},
  {G_RING, -900, 300, -1500, 28},
  {G_RING, 700, 500, -2700, 40},
  {G_LAND, 0, 0, 0, 0},
};
const Mission MISSIONS[] = {
  {"FREE FLIGHT", "Fly where you like. No goals.", START_RUNWAY, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, "...P......C...AWWBWWA...B......B.....TVT.................................o.....o.o............................................"},
  {"FIRST HOP", "Take off and fly through the rings.", START_RUNWAY, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 75, 100, 0, "...P......C...AWWBWWA...B......B.....TVT.................................o.....o.o............................................"},
  {"ROUND AND DOWN", "Once round, then land where you started.", START_RUNWAY, 0, 0, 0, 0, 0, 3, 3, 0, 0, 0, 0, 0, 210, 150, 0, "...P......C...AWWBWWA...B......B.....TVT.................................o.....o.o............................................"},
  {"TUNA RUN", "Fly to Tuna Atoll and land there.", START_RUNWAY, 0, 0, 0, 0, 0, 6, 2, 0, 0, 0, 0, 0, 150, 200, 0, "...P......C...AWWBWWA...B......B.....TVT.................................o.....o.o............................................"},
  {"CATOMB SCHOOL", "Drop a catomb on the rings in the grass.", START_RUNWAY, 0, 0, 0, 0, 0, 8, 3, 1, 0, 0, 0, 0, 225, 250, 0, "...P......C...AWWBWWA...B......B.....TVT.................................o.....oMo............................................"},
  {"SPLASHDOWN", "Start on the lagoon, land in the bay of the atoll.", START_WATER, 900, 0, 1000, 0, 0, 11, 2, 2, 0, 0, 0, 0, 155, 300, 1, "...P......C...AWWBWWA...B......B.....TVT.......................................f.f............................................"},
  {"SPECIAL DELIVERY", "Take a cargo box to Tuna Atoll.", START_RUNWAY, 0, 0, 0, 0, 0, 13, 2, 4, 0, 0, 0, 0, 155, 350, 0, "...P......C...AWWBWWA...B......B.....TVT.................................o.....oXo............................................"},
  {"RING RACE", "Six rings round the island. Be quick!", START_RUNWAY, 0, 0, 0, 0, 0, 15, 6, 0, 0, 0, 0, 230, 195, 400, 0, "...P......C...AWWBWWA...B......B.....TVT.................................o.....o.o............................................"},
  {"MOUNT MEOW", "Land on top of the table mountain.", START_RUNWAY, 0, 0, 0, 0, 0, 21, 2, 0, 0, 0, 0, 0, 245, 400, 0, "...P......C...AWWBWWA...B......B.....TVT.................................o.....o.o............................................"},
  {"GLIDE HOME", "No engine! Glide from Mount Meow to the home runway.", START_AIR, 700, 670, -2700, 1.5708, 30, 23, 4, 8, 0, 0, 0, 0, 200, 450, 2, "...C...AGGBGGA...K......s.....TVT.................................o.............o............................................."},
  {"RAFT RAID", "Catomb the raft out at sea, then come home.", START_RUNWAY, 0, 0, 0, 0, 0, 27, 2, 1, 0, 0, 0, 0, 220, 450, 0, "...P......C...AWWBWWA...B......B.....TVT.................................o.....oMo............................................"},
  {"WINDY DAY", "The wind blows across the runway. Land anyway.", START_RUNWAY, 0, 0, 0, 0, 0, 29, 3, 0, -3, 6, 0.3, 0, 225, 400, 0, "...P......C...AWWBWWA...B......B.....TVT.................................o.....o.o............................................"},
  {"THE FANGS", "Fly between the two peaks, then land at home.", START_RUNWAY, 0, 0, 0, 0, 0, 32, 4, 0, 0, 0, 0, 0, 300, 500, 0, "...P......C...AWWBWWA...B......B.....TVT.................................o.....o.o............................................"},
  {"PIRATE SHIP", "The dog pirates sail in a circle. Catomb them!", START_RUNWAY, 0, 0, 0, 0, 0, 36, 2, 1, 0, 0, 0, 0, 350, 600, 3, "...C.....PUP..AWWBWWA.FWBWF....B......B....TTVTT..................o......M.....oMo............................................"},
  {"SEA MAIL", "Atoll bay to the lagoon and back, all on water.", START_WATER, 3300, 0, 500, 3.14159, 0, 38, 2, 2, 0, 0, 0, 0, 365, 500, 1, "...P......C...AWWBWWA...B......B.....TVT.......................................f.f............................................"},
  {"SPEED CAT", "Fly faster than 250 km/h, then land.", START_RUNWAY, 0, 0, 0, 0, 0, 40, 2, 0, 0, 0, 0, 0, 165, 700, 5, "...C.....DUD...ADJDA...V.V...TT.TT................................o............o.o............................................"},
  {"HIGH CAT", "Climb above 1500 metres, then land.", START_RUNWAY, 0, 0, 0, 0, 0, 42, 2, 0, 0, 0, 0, 0, 330, 700, 5, "...C.....DUD...ADJDA...V.V...TT.TT................................o............o.o............................................"},
  {"HEAVY AND SHORT", "A cargo box from the short runway up to Mount Meow.", START_RUNWAY, 1, 0, 0, 0, 0, 44, 2, 4, 0, 0, 0, 0, 240, 800, 4, "...P.....PCP..AWWUWWAFFWBWFF...B......B....TTVTT.........................o............oXo....................................."},
  {"ROCKET CAT", "Fly faster than 350 km/h, then land.", START_RUNWAY, 0, 0, 0, 0, 0, 46, 2, 0, 0, 0, 0, 0, 175, 1000, 6, "...C.....DUD...ADJDA..RV.VR...TKT.................................o............o.o............................................"},
  {"THE GRAND TOUR", "Raft, Mount Meow, Tuna Atoll, Fangs, home.", START_RUNWAY, 0, 0, 0, 0, 0, 48, 5, 1, 0, 0, 0, 0, 815, 1500, 3, "...C.....PUP..AWWBWWA.FWBWF....B......B....TTVTT..................o......M.....oMo............................................"},
  {"SWALLOW SPRINT", "Six rings, quicker than ever. Then land.", START_RUNWAY, 0, 0, 0, 0, 0, 53, 7, 0, 0, 0, 0, 300, 250, 900, 7, "...E......C...ASSUSSA...B......B.....TVT.................................o.....o.o............................................"},
  {"BIG HAUL", "A cargo box to Tuna Atoll, then up to Mount Meow.", START_RUNWAY, 0, 0, 0, 0, 0, 60, 4, 4, 0, 0, 0, 0, 385, 1000, 8, "...C.....EBE..AHHLHHA.FHBHF....B......B....TTVTT..................o...................oXo....................................."},
  {"ISLAND HOPPER", "Lagoon, atoll bay, lagoon: water all the way.", START_WATER, 900, 0, 1000, 0, 0, 64, 2, 2, 0, 0, 0, 0, 340, 900, 10, "...P......C...AHHUHHA...B......B.....TVT.......................................f.f............................................"},
  {"TURBO DASH", "Fly faster than 400 km/h, then land.", START_RUNWAY, 0, 0, 0, 0, 0, 66, 2, 0, 0, 0, 0, 0, 230, 1200, 9, "...C.....SLS...ASNSA...V.V...TT.TT................................o............o.o............................................"},
  {"STRATOCAT", "Climb above 3000 metres, then land at Tuna Atoll.", START_RUNWAY, 0, 0, 0, 0, 0, 68, 2, 0, 0, 0, 0, 0, 465, 1300, 9, "...C.....SLS...ASNSA...V.V...TT.TT................................o............o.o............................................"},
  {"FANG SLALOM", "Between the Fangs, over Mount Meow, home.", START_RUNWAY, 0, 0, 0, 0, 0, 70, 5, 0, 0, 0, 0, 0, 420, 1200, 7, "...E......C...ASSUSSA...B......B.....TVT.................................o.....o.o............................................"},
};
const int N_MISSIONS = 26;
