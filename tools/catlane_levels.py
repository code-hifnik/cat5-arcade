# CATLANE: the islands, the planes in the shop and the missions.
#
#   python tools/catlane_levels.py            flies every mission with a robot pilot, then writes src/catlane_data.h
#   python tools/catlane_levels.py 7          flies only mission 7 and prints the flight (writes nothing)
#   python tools/catlane_levels.py checks     flies the planes that no mission is tried with, and writes tools/catlane_checks.txt
#   python tools/catlane_levels.py planes     prints what every shop plane weighs and how slow it can fly
#
# A plane is written as rows from the nose to the tail, 7 letters wide, "." = empty; after a "+" come
# the rows of the parts that hang under it, after two more "+" the two upper floors. The letters are in PARTS in catlane_sim.py.
# Every mission names the shop plane that the robot pilot flies it with (and what is added to it).
import math, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from catlane_sim import *
from catlane_pilot import run, Flight

PI = math.pi

world = World()
#                 x      z     rx   rz   height
world.islands = [(0, 0, 900, 600, 3),            # Whisker Island: home
                 (2600, 900, 520, 380, 3),       # Tuna Atoll
                 (700, -2700, 800, 700, 3),      # Mount Meow
                 (-2500, 1300, 600, 500, 3)]     # The Fangs
#               x      z     r    height  flat top  base
world.hills = [(-350, -250, 280, 160, 0, 3),
               (700, -2700, 620, 350, 240, 3),   # a table mountain with a runway on top
               (-2700, 1150, 260, 300, 0, 3),
               (-2300, 1480, 260, 300, 0, 3)]
#                 x     z     heading  long  wide
world.runways = [(0, 150, 0.0, 500, 30),
                 (2600, 900, PI / 2, 300, 26),
                 (700, -2700, 0.0, 320, 28)]
RUNWAY_NAMES = ["WHISKER ISLAND", "TUNA ATOLL", "MOUNT MEOW"]
#                  x     z      r    m/s up  top
world.thermals = [(300, -1300, 260, 6, 900), (1300, -1900, 260, 6, 900)]
# things to drop catombs on: x, z, radius, then for a ship the radius of its circle and its speed; kind 0 rings on the
# grass, 1 a raft, 2 the pirate ship
TARGETS = [(-500, 300, 30, 0, 0, 0), (1300, -700, 30, 0, 0, 1), (1700, 1900, 38, 350, 7, 2)]
# the places to land on water: x, z, radius (buoys mark them)
LAGOON, ATOLL_BAY = (900, 1000, 180), (3300, 500, 180)

KITTEN = "...P.../...C.../AWWBWWA/...B.../...B.../..TVT..+......./...o.../..o.o.."
PLANES = [
    # name, what the shop says, design
    ("KITTEN", "Your first plane. Slow and kind.", KITTEN),
    ("PUDDLE JUMPER", "Floats: lands on water only.",
     "...P.../...C.../AWWBWWA/...B.../...B.../..TVT..+......./......./..f.f.."),
    ("CLOUD NAPPER", "A glider. No engine at all.",
     "...C.../AGGBGGA/...K.../...s.../..TVT..+...o.../......./...o..."),
    ("YARN BOMBER", "Two engines, two catomb bays.",
     "...C.../..PUP../AWWBWWA/.FWBWF./...B.../...B.../.TTVTT.+...o.../...M.../..oMo.."),
    ("FAT CAT", "Three engines, flaps, a cargo box.",
     "...P.../..PCP../AWWUWWA/FFWBWFF/...B.../...B.../.TTVTT.+......./...o.../......./..oXo.."),
    ("ZOOMIES", "A jet. Fast and thirsty.",
     "...C.../..DUD../.ADJDA./..V.V../.TT.TT.+...o.../......./..o.o.."),
    ("ROCKET PAWS", "A jet with two rockets. Hold on.",
     "...C.../..DUD../.ADJDA./.RV.VR./..TKT..+...o.../......./..o.o.."),
    # the newer planes, made of the newer parts (only ever add at the end: missions name planes by number)
    ("SWALLOW", "Swept wings and a turbo prop.",
     "...E.../...C.../ASSUSSA/...B.../...B.../..TVT..+......./...o.../..o.o.."),
    ("JUMBO PAWS", "Jumbo wings, two turbo props, big tank.",
     "...C.../..EBE../AHHLHHA/.FHBHF./...B.../...B.../.TTVTT.+...o.../......./......./..oXo.."),
    ("TURBO TOM", "A turbofan jet. Very fast.",
     "...C.../..SLS../.ASNSA./..V.V../.TT.TT.+...o.../......./..o.o.."),
    ("SEA BISCUIT", "A flying boat with jumbo wings.",
     "...P.../...C.../AHHUHHA/...B.../...B.../..TVT..+......./......./..f.f.."),
    # planes with upper floors (main + under + floor 1 + floor 2) and the third lot of parts
    ("FLEA", "Tiny and light. One mini prop.",
     "...e.../...C.../AGGsGGA/...s.../..TVT..+......./...o.../..o.o.."),
    ("LOOPY", "Stunt wings. Good upside down too.",
     "...P.../...C.../AZZBZZA/...s.../...s.../..TVT..+......./...o.../..o.o.."),
    ("SKY PAINTER", "Draws smoke lines in the sky.",
     "...P.../...C.../AAZBZAA/...c.../...s.../..TVT..+......./...o.../..o.o.."),
    ("LUCKY DUCK", "Tail in front, engine at the back.",
     "......./..TCT../...B.../...B.../AWWBWWA/..VQV..+......./...o.../......./......./..o.o.."),
    ("BARON PURR", "Two wings, one above the other.",
     "...P.../...C.../AWWBWWA/...B.../...B.../..TVT..+......./...o.../..o.o..+......./......./.WWWWW."),
    ("SEA KITTEN", "Runway or water: you work the wheels.",
     "...P.../...C.../AWWBWWA/...B.../...B.../..TVT..+......./......./..h.h.."),
    ("MUD PAWS", "High wing and big wheels for grass.",
     "...E.../...C.../..sUs../...B.../...B.../..TVT..+......./...O.../..O.O..+......./......./AWWWWWA"),
    ("POCKET ROCKET", "A tiny jet. Its wheels fold in.",
     "...C.../...U.../.AWBWA./...B.../..TjT..+...n.../......./..n.n..+......./......./......./......./...V..."),
    ("TWIN TABBY", "High wing, two engines under it.",
     "......./...C.../..PBP../..sUs../...B.../..TVT..+......./...o.../......./..o.o..+......./......./AWWWWWA/.FFWFF."),
    ("PELICAT", "A big one for water and runways.",
     "......./...C.../..PBP../..sUs../...B.../..TVT..+......./......./......./..h.h..+......./......./AWWWWWA/.FFWFF."),
    ("TRIPLE TROUBLE", "Three wings and a turbo prop.",
     "...E.../...C.../.AWUWA./...B.../...B.../..TVT..+......./...o.../..o.o..+......./......./.AWWWA.+......./......./.AWWWA."),
    ("CAT LINER", "Two mini jets, flaps and a T-tail.",
     "...v.../...C.../...L.../ASSBSSA/.FFBFF./..jBj../...B.../...V...+......./...n.../......./......./..n.n..+......./......./......./......./......./......./......./..TtT.."),
    ("CHEETAH", "Folding wheels, tail on top. Fast!",
     "...C.../..DUD../.ADJDA./..V.V..+...n.../......./..n.n..+......./......./......./.TT.TT."),
    ("COMET CAT", "Two mini jets and a BIG ROCKET.",
     "...C.../..SLS../ASSrSSA/.jV.Vj.+...n.../......./.n...n.+......./......./......./.TT.TT."),
]
P_KITTEN, P_PUDDLE, P_NAPPER, P_BOMBER, P_FATCAT, P_ZOOMIES, P_ROCKET, P_SWALLOW, P_JUMBO, P_TURBO, P_BISCUIT = range(11)

NEED_BAY, NEED_FLOAT, NEED_CARGO, NO_ENGINE = 1, 2, 4, 8


def with_under(design, row, col, letter):
    """the same plane with one more part hung under it"""
    main, under, *upper = (design + "+" * (1 - min(1, design.count("+")))).split("+")
    rows = [list((r + ".......")[:7]) for r in under.split("/")] if under else []
    while len(rows) <= row: rows.append(list("......."))
    rows[row][col] = letter
    return "+".join([main, "/".join("".join(r) for r in rows)] + upper)


def ring(x, y, z, r=28): return ("ring", x, y, z, r)


MISSIONS = [
    dict(name="FREE FLIGHT", hint="Fly where you like. No goals.", start=("rw", 0), goals=[], free=True, plane=P_KITTEN,
         reward=0),
    dict(name="FIRST HOP", hint="Take off and fly through the rings.", start=("rw", 0), plane=P_KITTEN, reward=100,
         goals=[ring(600, 45, 150), ring(1200, 90, 150), ring(1800, 120, 300)]),
    dict(name="ROUND AND DOWN", hint="Once round, then land where you started.", start=("rw", 0), plane=P_KITTEN, reward=150,
         goals=[ring(900, 90, 150), ring(1200, 120, 900), ("land", 0)]),
    dict(name="TUNA RUN", hint="Fly to Tuna Atoll and land there.", start=("rw", 0), plane=P_KITTEN, reward=200,
         goals=[ring(1300, 120, 500), ("land", 1)]),
    dict(name="CATOMB SCHOOL", hint="Drop a catomb on the rings in the grass.", start=("rw", 0), plane=P_KITTEN,
         add=(2, 3, "M"), need=NEED_BAY, reward=250, goals=[ring(1000, 110, 150), ("bomb", 0), ("land", 0)]),
    dict(name="SPLASHDOWN", hint="Start on the lagoon, land in the bay of the atoll.", start=("water", 900, 1000, 0.0),
         plane=P_PUDDLE, need=NEED_FLOAT, reward=300, goals=[ring(2000, 100, 800), ("water",) + ATOLL_BAY]),
    dict(name="SPECIAL DELIVERY", hint="Take a cargo box to Tuna Atoll.", start=("rw", 0), plane=P_KITTEN,
         add=(2, 3, "X"), need=NEED_CARGO, reward=350, goals=[ring(1300, 80, 500), ("land", 1)]),
    dict(name="RING RACE", hint="Six rings round the island. Be quick!", start=("rw", 0), plane=P_KITTEN, reward=400, race=1.2,
         goals=[ring(700, 60, 150), ring(1300, 100, -300), ring(600, 140, -900), ring(-500, 220, -900),
                ring(-1200, 120, -100), ring(-700, 80, 700)]),
    dict(name="MOUNT MEOW", hint="Land on top of the table mountain.", start=("rw", 0), plane=P_KITTEN, reward=400,
         goals=[ring(700, 300, -1200), ("land", 2)]),
    dict(name="GLIDE HOME", hint="No engine! Glide from Mount Meow to the home runway.",
         start=("air", 700, 670, -2700, PI / 2, 30), plane=P_NAPPER, need=NO_ENGINE, reward=450,
         # big rings, for good gliders and for home-made ones (1 m down for 7 m on); the last one stands in line with the runway
         goals=[ring(600, 570, -1900, 110), ring(-700, 390, -900, 130), ring(-1000, 200, 130, 130), ("land", 0)]),
    dict(name="RAFT RAID", hint="Catomb the raft out at sea, then come home.", start=("rw", 0), plane=P_KITTEN,
         add=(2, 3, "M"), need=NEED_BAY, reward=450, goals=[("bomb", 1), ("land", 0)]),
    dict(name="WINDY DAY", hint="The wind blows across the runway. Land anyway.", start=("rw", 0), plane=P_KITTEN,
         reward=400, wind=(-3, 6, 0.3), goals=[ring(1000, 100, 150), ring(1300, 120, 900), ("land", 0)]),
    dict(name="THE FANGS", hint="Fly between the two peaks, then land at home.", start=("rw", 0), plane=P_KITTEN,
         reward=500, goals=[ring(-1700, 150, 800), ring(-2500, 130, 1315, 40), ring(-3200, 200, 1800), ("land", 0)]),
    dict(name="PIRATE SHIP", hint="The dog pirates sail in a circle. Catomb them!", start=("rw", 0), plane=P_BOMBER,
         need=NEED_BAY, reward=600, goals=[("bomb", 2), ("land", 0)]),
    dict(name="SEA MAIL", hint="Atoll bay to the lagoon and back, all on water.", start=("water", 3300, 500, PI),
         plane=P_PUDDLE, need=NEED_FLOAT, reward=500, goals=[("water",) + LAGOON, ("water",) + ATOLL_BAY]),
    dict(name="SPEED CAT", hint="Fly faster than 250 km/h, then land.", start=("rw", 0), plane=P_ZOOMIES, reward=700,
         goals=[("speed", 69.5), ("land", 0)]),
    dict(name="HIGH CAT", hint="Climb above 1500 metres, then land.", start=("rw", 0), plane=P_ZOOMIES, reward=700,
         goals=[("alt", 1500), ("land", 0)]),
    dict(name="HEAVY AND SHORT", hint="A cargo box from the short runway up to Mount Meow.", start=("rw", 1),
         plane=P_FATCAT, need=NEED_CARGO, reward=800, goals=[ring(2600, 200, -400), ("land", 2)]),
    dict(name="ROCKET CAT", hint="Fly faster than 350 km/h, then land.", start=("rw", 0), plane=P_ROCKET, reward=1000,
         goals=[("speed", 97.3), ("land", 0)]),
    dict(name="THE GRAND TOUR", hint="Raft, Mount Meow, Tuna Atoll, Fangs, home.", start=("rw", 0), plane=P_BOMBER,
         need=NEED_BAY, reward=1500,
         goals=[("bomb", 1), ("land", 2), ("land", 1), ring(-2500, 130, 1315, 40), ("land", 0)]),
    # the missions for the newer planes (only ever add at the end: stars and best times are saved by number)
    dict(name="SWALLOW SPRINT", hint="Six rings, quicker than ever. Then land.", start=("rw", 0), plane=P_SWALLOW,
         reward=900, race=1.2, goals=[ring(700, 60, 150), ring(1300, 100, -300), ring(600, 140, -900),
                                      ring(-500, 220, -900), ring(-1200, 120, -100), ring(-700, 80, 700), ("land", 0)]),
    dict(name="BIG HAUL", hint="A cargo box to Tuna Atoll, then up to Mount Meow.", start=("rw", 0), plane=P_JUMBO,
         need=NEED_CARGO, reward=1000, goals=[ring(1300, 120, 500), ("land", 1), ring(2600, 200, -400), ("land", 2)]),
    dict(name="ISLAND HOPPER", hint="Lagoon, atoll bay, lagoon: water all the way.", start=("water", 900, 1000, 0.0),
         plane=P_BISCUIT, need=NEED_FLOAT, reward=900, goals=[("water",) + ATOLL_BAY, ("water",) + LAGOON]),
    dict(name="TURBO DASH", hint="Fly faster than 400 km/h, then land.", start=("rw", 0), plane=P_TURBO, reward=1200,
         goals=[("speed", 111.2), ("land", 0)]),
    dict(name="STRATOCAT", hint="Climb above 3000 metres, then land at Tuna Atoll.", start=("rw", 0), plane=P_TURBO,
         reward=1300, goals=[("alt", 3000), ("land", 1)]),
    dict(name="FANG SLALOM", hint="Between the Fangs, over Mount Meow, home.", start=("rw", 0), plane=P_SWALLOW,
         reward=1200, goals=[ring(-1700, 150, 800), ring(-2500, 130, 1315, 40), ring(-900, 300, -1500),
                             ring(700, 500, -2700, 40), ("land", 0)]),
]


def design_of(m):
    d = PLANES[m["plane"]][2]
    if "add" in m: d = with_under(d, *m["add"])
    return d


def price(design):
    return sum(PARTS[t][4] for g in parse(design) for row in g for t in row if t)


def fly_mission(i, trace=None):
    m = dict(MISSIONS[i])
    m["targets"] = TARGETS
    t0 = time.time()
    fl = run(world, m, design_of(m), 900, trace)
    return fl, time.time() - t0


def pack(design):
    """the grids as rows of exactly 7 letters, so that the firmware can read them without thinking.
    Empty upper floors are left out: the planes without them keep the strings they always had."""
    g = parse(design)
    while len(g) > 2 and not any(t for row in g[-1] for t in row): g.pop()
    def rows(g): return "".join("".join(PARTS[t][0] if t else "." for t in row) for row in g)
    return "".join(rows(x) for x in g)


def write_header(times):
    out = ["// CATLANE: the parts, the islands, the shop planes and the missions.",
           "// Written by tools/catlane_levels.py. Do not edit by hand: edit that file and run it.", "#pragma once", ""]
    out.append("enum : uint8_t { " + ", ".join(KIND_NAMES) + " };")
    out.append("struct PartInfo { char letter; const char* name; uint8_t kind; float kg; uint16_t price; float area, cl0, stall, soft, cd0, snap; uint8_t ctrl; float slope, power; };")
    out.append("const int N_PARTS = %d;  // part 0 is \"nothing\"" % N_PARTS)
    out.append("const PartInfo PARTS[N_PARTS] = {")
    out.append('  {\'.\', "", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1},')
    for p in PARTS[1:]:
        out.append('  {\'%s\', "%s", %s, %g, %d, %g, %g, %g, %g, %g, %g, %d, %g, %g},' % (
            p[0], p[1], KIND_NAMES[p[2]], p[3], p[4], p[5], p[6], p[7] * 0.0174533, p[8] * 0.0174533, p[9], p[10], p[11], p[12], p[13]))
    out.append("};")
    out.append("")
    out.append("struct Island { float cx, cz, rx, rz, h; };")
    out.append("struct Hill { float cx, cz, r, h, top, base; };")
    out.append("struct Runway { float cx, cz, hdg, len, wid; const char* name; };")
    out.append("struct Thermal { float cx, cz, r, up, top; };")
    out.append("struct Target { float cx, cz, r, orbit, speed; uint8_t kind; };")
    def arr(kind, name, rows):
        out.append("const %s %s[] = {" % (kind, name))
        for r in rows: out.append("  {" + ", ".join(("%g" % v) if not isinstance(v, str) else v for v in r) + "},")
        out.append("};")
        out.append("const int N_%s = %d;" % (name, len(rows)))
    arr("Island", "ISLANDS", world.islands)
    arr("Hill", "HILLS", world.hills)
    arr("Runway", "RUNWAYS", [r + ('"%s"' % RUNWAY_NAMES[i],) for i, r in enumerate(world.runways)])
    arr("Thermal", "THERMALS", world.thermals)
    arr("Target", "TARGETS", TARGETS)
    out.append("")
    out.append("struct ShopPlane { const char* name; const char* blurb; const char* design; uint16_t price; };")
    out.append("const ShopPlane PLANES[] = {")
    for name, blurb, d in PLANES:
        out.append('  {"%s", "%s", "%s", %d},' % (name, blurb, pack(d), int(price(d) * 0.8 / 10) * 10))
    out.append("};")
    out.append("const int N_PLANES = %d;" % len(PLANES))
    out.append("")
    out.append("enum : uint8_t { G_RING, G_LAND, G_WATER, G_BOMB, G_ALT, G_SPEED };")
    out.append("enum : uint8_t { START_RUNWAY, START_WATER, START_AIR };")
    out.append("enum : uint8_t { NEED_BAY = 1, NEED_FLOAT = 2, NEED_CARGO = 4, NO_ENGINE = 8 };")
    out.append("struct Goal { uint8_t type; float a, b, c, d; };  // ring: x y z r, land: runway, water: x z r, bomb: target, alt: y, speed: m/s")
    out.append("struct Mission { const char* name; const char* hint; uint8_t start; float sx, sy, sz, sh, sv; uint8_t goal0, nGoals, need;")
    out.append("                 float windX, windZ, gust; uint16_t limit, par, reward; uint8_t plane; const char* test; };")
    goals, rows = [], []
    for i, m in enumerate(MISSIONS):
        st = m["start"]
        if st[0] == "rw": s = "START_RUNWAY, %g, 0, 0, 0, 0" % st[1]
        elif st[0] == "water": s = "START_WATER, %g, 0, %g, %g, 0" % (st[1], st[2], st[3])
        else: s = "START_AIR, %g, %g, %g, %g, %g" % st[1:]
        g0 = len(goals)
        for g in m["goals"]:
            kind = {"ring": "G_RING", "land": "G_LAND", "water": "G_WATER", "bomb": "G_BOMB", "alt": "G_ALT", "speed": "G_SPEED"}[g[0]]
            v = list(g[1:]) + [0] * 4
            goals.append("  {%s, %g, %g, %g, %g}," % (kind, v[0], v[1], v[2], v[3]))
        w = m.get("wind", (0, 0, 0))
        t = times.get(i, 0)
        limit = int(math.ceil(t * m["race"] / 5) * 5) if "race" in m else 0
        par = int(math.ceil(t / 5) * 5)
        rows.append('  {"%s", "%s", %s, %d, %d, %d, %g, %g, %g, %d, %d, %d, %d, "%s"},' % (
            m["name"], m["hint"], s, g0, len(m["goals"]), m.get("need", 0), w[0], w[1], w[2], limit, par, m["reward"],
            m["plane"], pack(design_of(m))))
    out.append("const Goal GOALS[] = {")
    out += goals
    out.append("};")
    out.append("const Mission MISSIONS[] = {")
    out += rows
    out.append("};")
    out.append("const int N_MISSIONS = %d;" % len(MISSIONS))
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "catlane_data.h")
    with open(path, "w", newline="\n") as f: f.write("\n".join(out) + "\n")
    print("wrote", os.path.normpath(path))


def checks():
    """(plane, mission) pairs: the planes that no mission names are flown on these"""
    used = set(m["plane"] for m in MISSIONS)
    out = []
    for k, (name, blurb, d) in enumerate(PLANES):
        if k in used: continue
        g = parse(d)
        letters = [PARTS[t][0] for x in g for row in x for t in row if t]
        ms = [2, 3, 8]                                    # round and down, the short runway, the mountain
        if "h" in letters: ms += [5, 14]                  # wheel floats: the water missions too
        if "J" in letters or "r" in letters: ms += [15, 18]   # fast ones: the speed missions
        out += [(k, m) for m in ms]
    return out


def fly_check(km):
    k, i = km
    m = dict(MISSIONS[i])
    m["targets"] = TARGETS
    fl = run(world, m, PLANES[k][2], 900)
    return k, i, fl.result, fl.t, [PARTS[fl.pl.typ[j]][1] for j in fl.pl.lost]


if __name__ == "__main__":
    arg = sys.argv[1] if len(sys.argv) > 1 else ""
    if arg == "planes":
        for name, blurb, d in PLANES:
            pl = Plane(d, world)
            com, lift, wheels = balance(pl)
            from catlane_pilot import Pilot
            ap = Pilot(Flight(world, dict(start=("air", 0, 300, 0, 0, 30), goals=[]), d))
            print("%-14s %4.0f kg  wing %4.1f m2  slowest %4.1f  best climb at %4.1f m/s: %4.1f m/s up  tail set %5.3f  weight at %.2f  lift at %.2f  wheels at %s  fuel %3.0f kg  $%d" % (
                name, pl.mass, pl.area, pl.stallSpeed(), ap.vy, ap.climbs(ap.vy) * ap.vy, pl.tailSet, com, lift, wheels, pl.fuelMax, int(price(d) * 0.8 / 10) * 10))
    elif arg == "checks":
        from multiprocessing import Pool
        lines, bad = [], 0
        with Pool() as pool:
            for k, i, res, t, lost in pool.imap(fly_check, checks()):
                print("%-15s %-16s %-9s %5.1f s %s" % (PLANES[k][0], MISSIONS[i]["name"], res, t, lost or ""))
                if res != "WIN" or lost: bad += 1
                lines.append("%d %d %.1f %s: %s" % (k, i, t, PLANES[k][0], MISSIONS[i]["name"]))
        if bad: print(bad, "flights NOT done cleanly: nothing written")
        else:
            path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "catlane_checks.txt")
            with open(path, "w", newline="\n") as f: f.write("\n".join(lines) + "\n")
            print("wrote", os.path.normpath(path))
    elif arg.isdigit():
        fl, took = fly_mission(int(arg), 25 if len(sys.argv) < 3 else int(sys.argv[2]))
        print(fl.result, "%.1f s" % fl.t, "lost", [PARTS[fl.pl.typ[i]][1] for i in fl.pl.lost])
    else:
        times, bad = {}, 0
        for i, m in enumerate(MISSIONS):
            if m.get("free"): continue
            fl, took = fly_mission(i)
            lost = [PARTS[fl.pl.typ[j]][1] for j in fl.pl.lost]
            print("%2d %-18s %-13s %-9s %5.0f s  fuel left %3.0f%%  top %3.0f km/h %s  (%.0f s)" % (
                i, m["name"], PLANES[m["plane"]][0], fl.result, fl.t, 100 * fl.pl.fuel / max(fl.pl.fuelMax, 1),
                fl.topSpeed * 3.6, ("LOST " + ",".join(lost)) if lost else "", took))
            if fl.result != "WIN" or lost: bad += 1
            times[i] = fl.t
        if bad: print(bad, "missions NOT done cleanly: nothing written")
        else: write_header(times)
