# The JUNK JALOPY levels from 27 on: how the ground is made, and one vehicle that can finish each.
#
#   python tools/jalopy_levels.py          checks every level with its test vehicle
#   python tools/jalopy_levels.py --c      also prints the C code for src/sim.h
#   python tools/jalopy_levels.py 31 -v    shows one level's drive step by step
#
# The drive uses jalopy_sim.py, a PC copy of the physics in src/sim.h.
import sys
from jalopy_sim import *

ALL = "BoESFWQRPMTJDGUHK"


class Ground:
    """Builds the list of ground heights. One sample every 40 pixels; smaller y = higher."""

    def __init__(self, lead=8, y=0):
        self.h = [-600] + [y] * lead
        self.y = y
        self.lake = None
        self.ice = (0, 0)
        self.marks = {}
        self.nc = self.nw = 0

    def x(self):
        return (len(self.h) - 1) * SEG

    def flat(self, n):
        self.h += [self.y] * n
        return self

    def ramp(self, per, n):  # per < 0 climbs
        for _ in range(n):
            self.y += per
            self.h.append(round(self.y))
        self.y = self.h[-1]
        return self

    def climb(self, per, n):  # a ramp with a soft start, so nothing bangs into it
        for k in (0.2, 0.5, 0.8):
            self.y -= per * k
            self.h.append(round(self.y))
        self.y = self.h[-1]
        return self.ramp(-per, n)

    def hill(self, high, half):
        base = self.y
        for k in range(1, 2 * half):
            self.h.append(round(base - high * math.sin(math.pi * k / (2 * half)) ** 2))
        self.h.append(base)
        return self

    def canyon(self, n):
        self.nc += 1
        self.marks["c%d" % self.nc] = self.x()
        self.h += [2000] * n
        self.h.append(self.y)
        return self

    def drop(self, d):  # the land after a canyon is this much lower
        self.y += d
        self.h[-1] = self.y
        return self

    def island(self, n, y):
        self.y = y
        self.h[-1] = y
        return self.flat(n - 1)

    def _wet(self, first, last):
        self.nw += 1
        self.marks["w%d" % self.nw] = first * SEG
        self.marks["e%d" % self.nw] = last * SEG
        self.lake = (first, last) if not self.lake else (self.lake[0], last)

    def pond(self, n, deep=150):  # a lake with a bottom
        assert self.y == 0
        a = len(self.h) - 1
        self.h += [10, 24, 50, 100] + [deep] * n + [110, 72, 44, 24, 10, 0]
        self._wet(a, len(self.h) - 1)
        return self

    def deep(self, n, ice=None):  # a lake without a bottom; ice = (first, last) counted in samples of deep water
        assert self.y == 0
        a = len(self.h) - 1
        self.h += [8, 16, 30]
        d0 = len(self.h)
        self.h += [2000] * n + [64, 44, 24, 8, 0]  # a long ramp out: a heavy boat lies deep in the water
        self._wet(a, len(self.h) - 1)
        if ice:
            self.ice = (d0 + ice[0], d0 + ice[1])
            self.marks["i0"], self.marks["i1"] = self.ice[0] * SEG, self.ice[1] * SEG
        return self

    def lava(self, n):  # a pool of lava (the level must have theme 2)
        assert self.y == 0
        a = len(self.h) - 1
        self.h += [10, 30, 60] + [60] * n + [30, 10, 0]
        self._wet(a, len(self.h) - 1)
        return self

    def frozen(self, n):  # a lake frozen right up to both banks: the land is as high as the ice
        assert self.y == round(ICE_TOP)
        a = len(self.h) - 1
        self.h += [2000] * n + [self.y]
        self.ice = (a, a + n + 1)
        self._wet(a, a + n + 1)
        return self

    def end(self, n=6):
        self.flat(n)
        self.flag = len(self.h) - 5
        return self


LEVELS = []


def make(name, hint1, hint2, g, parts, budget, car, plan=(), wind=0, grav=0, theme=0, tmax=90):
    assert len(hint1) <= 33 and len(hint2) <= 33 and len(name) <= 14, name
    lv = Level(name, g.h, g.flag, wind=wind, lake=g.lake or (-1, -1), budget=budget, allowed=parts, grav=grav,
               theme=theme, ice=g.ice, hints=(hint1, hint2))
    lv.car = car
    lv.plan = [(what, g.marks[m] + off if isinstance(m, str) else m) for what, m, *rest in plan for off in [rest[0] if rest else 0]]
    lv.tmax = tmax
    lv.marks = g.marks
    return lv


def level(*a, **k):
    LEVELS.append(make(*a, **k))


FIRST = 27  # the number of the first level in this file

# ---------------------------------------------------------------------------------------------
# 27: tracks
level("Tank Hill", "Too steep: wheels just spin.", "Tracks grip. Gyros stop flips.",
      Ground().climb(50, 6).end(8), "BoEKG", 200, ["EGE", "K.K"])
# 28: the hover fan
level("Hover Pond", "Hover fans ride on air. Each fan", "needs a block on top. Add a prop!",
      Ground().pond(6).end(), "BHP", 180, ["BPB", "H.H"])
# 29: lava
level("Lava Lake", "Lava melts everything!", "Hover across. Stay light.",
      Ground().lava(12).end(), "BHP", 200, ["BPB", "H.H"], theme=2)
# 30: the submarine
level("Under the Ice", "Sub: wrap an engine in blocks, on", "all 4 sides. Then B dives!",
      Ground().deep(20, ice=(6, 15)).end(), "BoEPUF", 240, [".U.", "PEB", "oBo"], [("dive", "w1", 150), ("up", "i1", 20)])
level("Tank Peaks", "Up, down, and up again.", "Brake on the way down!",
      Ground().climb(46, 5).flat(4).ramp(30, 5).flat(4).climb(52, 4).end(8), "BoEKGM", 220, ["EGE", "K.K"])
level("Fire Hills", "Two lava pools, and a hill", "in between. Fans at both ends!",
      Ground().lava(6).flat(2).hill(30, 3).flat(2).lava(8).end(), "BHP", 200, ["BPB", "H.H"], theme=2)
level("Long Dive", "A very long sheet of ice.", "Dive early, come up late.",
      Ground().deep(30, ice=(5, 26)).end(), "BoEPU", 260, [".U.", "PEB", "oBo"], [("dive", "w1", 140), ("up", "i1", 20)])
level("Moon Tank", "Moon mountains. Low gravity,", "but just as steep.",
      Ground().climb(48, 4).flat(5).climb(56, 4).end(8), "BoEKGM", 220, ["EGE", "K.K"], grav=80, theme=1)
level("Lava Sailing", "No propeller today. But the", "wind blows your way...",
      Ground().lava(14).end(), "BHS", 180, ["BSB", "H.H"], wind=150, theme=2)
level("Hot Jump", "Lava, then a canyon.", "Hover, then fire the rocket!",
      Ground().lava(6).flat(6).canyon(5).end(8), "BHPRW", 280, [".W..", "RBPB", "H..H"], [("fire", "c1", -120)], theme=2)
level("Ice Road", "The lake is frozen solid.", "Drive on it. It is slippery!",
      Ground(y=-10).frozen(18).end(), "BoEM", 140, ["BEB", "o.o"])
level("Hover Hill", "Air has no grip, so a hill", "pushes you back. Stay light!",
      Ground().pond(4).flat(2).climb(20, 6).end(8), "BHP", 200, ["BPB", "H.H"])
level("Lava Hop", "Three small pools of lava.", "Do not slow down!",
      Ground().lava(3).flat(3).lava(4).flat(3).lava(5).end(), "BHPG", 220, ["BPB", "H.H"], theme=2)
level("Deep Blue", "Under the ice, then over", "a hill. E-Wheels like water.",
      Ground().deep(18, ice=(5, 14)).flat(2).hill(40, 4).end(), "BEMPUG", 300, [".U.", "PEB", "MBM"],
      [("dive", "w1", 150), ("up", "i1", 20)])
level("Sky Tank", "A steep climb, then a canyon.", "The far side is lower. Jump!",
      Ground().climb(48, 4).flat(8).canyon(3).drop(90).end(8), "BEKGRW", 300, ["RW", "EGE", "K.K"], [("fire", "c1", -170)])
level("Hot Headwind", "The wind blows you back.", "Sails are no use here.",
      Ground().lava(10).flat(3).lava(6).end(), "BHPS", 220, ["BPB", "H.H"], wind=-120, theme=2)
level("Frozen Bay", "Over the ice, then up a wall.", "Slippery, then steep.",
      Ground(y=-10).frozen(12).flat(4).climb(50, 5).end(8), "BoEMKG", 240, ["EGE", "K.K"])
level("Moon Leap", "A Moon mountain with a hole", "in it. Rockets are strong here!",
      Ground().climb(40, 4).flat(8).canyon(6).end(8), "BEKGRM", 280, ["RG", "MM"], [("fire", "c1", -100)],
      grav=80, theme=1)
level("Sub Hill", "Dive, come up, then climb.", "A dry engine turns wheels too.",
      Ground().deep(16, ice=(4, 12)).flat(3).climb(24, 5).end(8), "BEMPUG", 320, [".U.", "PEB", "MBM"],
      [("dive", "w1", 150), ("up", "i1", 20)])
level("Lava Steps", "Lava, a hill, lava, a hill...", "A rocket helps you over.",
      Ground().lava(5).flat(2).hill(18, 3).flat(2).lava(5).flat(2).hill(24, 3).flat(2).lava(5).end(), "BHPR", 260, ["BPB", "H.H"], theme=2)
level("Balloon Fire", "A huge lake of lava. No fans!", "Float high, let the wind work.",
      Ground().lava(18).end(), "BoQS", 200, ["QSQ", "oBo"], wind=120, theme=2)
level("Jet Volcano", "A runway, then lava as far", "as you can see. Take off!",
      Ground(lead=16).lava(22).end(10), "BoEWJ", 260, ["JWB", "o.o"], theme=2)
level("Chopper Fire", "Rock towers in a sea of lava.", "Rotors up! Props forward.",
      Ground().lava(4).island(4, -90).ramp(0, 0).end(8), "BTPG", 240, ["T", "PB"], theme=2)
level("Half-Way Hero", "A frozen lake, a wall, a gap.", "Every part. Go for it!",
      Ground().deep(14, ice=(4, 10)).flat(3).climb(38, 4).flat(8).canyon(5).end(8), ALL, 500,
      ["WJW", "UGU", "M.M"], [("dive", "w1", 150), ("up", "i1", 20)], tmax=120)
level("Windy Ponds", "Two ponds, two hills, and the", "wind in your face.",
      Ground().pond(4).hill(24, 3).pond(5).hill(30, 3).end(), "BHP", 220, ["BPB", "H.H"], wind=-80)
level("Polar Sea", "The longest dive of all.", "More props make a faster sub.",
      Ground().deep(40, ice=(4, 37)).end(), "BoEPUD", 300, [".U.", "PEB", "oBo"], [("dive", "w1", 140), ("up", "i1", 20)])
level("Tank Mountain", "The steepest, tallest climb.", "More engines? Lighter tank?",
      Ground().climb(58, 8).end(8), "BEKG", 260, ["EGE", "K.K"])
level("Moon Craters", "Four craters in a row.", "One rocket, so glide well...",
      Ground().canyon(3).flat(4).canyon(3).island(5, -20).canyon(4).island(5, 0).canyon(3).end(8), "BoEMRG", 260,
      ["RG", "MM"], [("fire", "c1", -60)], grav=80, theme=1)
level("Storm Lake", "A deep lake and a storm", "against you. Stay low!",
      Ground().deep(22).end(), "BoEFPD", 220, ["FPF", "o.o"], wind=-150)
level("Glider Peak", "Climb like a tank, then", "jump off and glide like a bird.",
      Ground().climb(48, 5).flat(6).ramp(0, 0).canyon(12).island(8, 0).end(4), "BEKGWR", 320,
      ["RW", "EGE", "K.K"], [("fire", "c1", -150)])
level("Lava Canyon", "Lava, then a canyon in the", "hot rock. Hover, then fly!",
      Ground().lava(8).flat(5).canyon(7).flat(3).lava(4).end(8), "BHPRWG", 320, [".W..", "RBPB", "H..H"],
      [("fire", "c1", -120)], theme=2)
level("Sail Sub", "Sail to the ice, dive under,", "then let the wind take you.",
      Ground().deep(24, ice=(10, 16)).end(), "BoESUPF", 300, ["SU.", "PEB", "oBo"], [("dive", "i0", -150), ("up", "i1", 20)],
      wind=120)
level("Triple Fire", "Lava, a hill, a canyon, and", "more lava. One machine for all!",
      Ground().lava(6).flat(3).hill(40, 4).flat(6).canyon(5).flat(4).lava(4).end(8), "BHPRWG", 420,
      [".W..", "RBPB", "H..H"], [("fire", "c1", -150)], theme=2)
level("Junk King", "Ice, a wall and a big canyon.", "Every part. You are the king!",
      Ground().deep(16, ice=(3, 13)).flat(3).climb(40, 3).flat(8).canyon(5).flat(4).hill(30, 3).end(8), ALL, 650,
      ["WJW", "UGU", "M.M"], [("dive", "w1", 150), ("up", "i1", 20)], tmax=120)


def check(lv, trace=False):
    bad = [ch for r in lv.car for ch in r if ch != "." and ch not in lv.allowed]
    c = cost(lv.car)
    res, t, x = run(lv, lv.car, lv.plan, tmax=lv.tmax, trace=trace)
    note = ""
    if bad: note += " NOT ALLOWED: " + "".join(sorted(set(bad)))
    if c > lv.budget: note += " TOO DEAR"
    if lv.n > 255: note += " TOO LONG"
    return res == "WIN" and not note, f"{res:8s}{t:6.1f}s x={x:6.0f}/{lv.flag * SEG:.0f}  ${c}/{lv.budget}  {'/'.join(lv.car)}{note}"


from jalopy_more import add_more  # levels 61 and up are made by recipe
add_more(LEVELS, make, Ground, lambda lv: check(lv)[0])


def c_code():
    out = []
    for k, lv in enumerate(LEVELS):
        out.append("static const int16_t H%d[] = {%s};" % (FIRST + k, ",".join(str(v) for v in lv.h)))
    out.append("")
    for k, lv in enumerate(LEVELS):
        parts = "ALL_PARTS" if set(lv.allowed) == set(ALL) else " | ".join("PBIT(P_%s)" % NAMES[LETTER[ch]] for ch in lv.allowed)
        tail = ""
        if lv.grav or lv.theme or lv.ice1 > lv.ice0:
            tail = ", %d, %d" % (lv.grav, lv.theme)
            if lv.ice1 > lv.ice0:
                tail += ", %d, %d" % (lv.ice0, lv.ice1)
        out.append('  {"%s", "%s", "%s",' % (lv.name, lv.hints[0], lv.hints[1]))
        out.append("   H%d, LV_N(H%d), %d, %d, %d, %d, %d, %s%s}," % (FIRST + k, FIRST + k, lv.flag, lv.wind, lv.lake0, lv.lake1,
                                                               lv.budget, parts, tail))
    return "\n".join(out)


if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if not a.startswith("-")]
    only = int(args[0]) if args else None
    fails = 0
    for k, lv in enumerate(LEVELS):
        if only and FIRST + k != only: continue
        ok, line = check(lv, trace=0.5 if "-v" in sys.argv else False)
        fails += not ok
        print(f"{FIRST + k:2d} {lv.name:14s} {'ok  ' if ok else 'FAIL'} {line}")
    print(f"{len(LEVELS)} levels, {fails} to fix")
    if "--c" in sys.argv:
        print(c_code())
