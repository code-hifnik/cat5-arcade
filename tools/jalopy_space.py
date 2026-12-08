# The space levels of JUNK JALOPY: the rock tunnels, what is in the way, and a test ship for each.
#
#   python tools/jalopy_space.py          checks every level with its test ship. All ok: writes src/space_levels.h
#                                         and tools/jalopy_space_tapes.txt
#   python tools/jalopy_space.py 7 -v     shows one flight and a map of the level
#   python tools/jalopy_space.py needs    which engines can be left out? (a long search: half an hour)
#   python tools/jalopy_space.py needs 7  the same for one level
#
# The flights use jalopy_sim.py, a PC copy of the physics in src/sim.h.
#
# How the robot flies: plan() looks for the shortest way through the level that keeps away from the walls.
# Pilot follows that way. It decides 10 times a second and only has the arrows, like a player.
# Every level is also flown with the decisions 0.15 s late and some of them wrong: most of those must win too.
import heapq
import multiprocessing
import os
import random
import re
import struct
import sys
from jalopy_sim import *

HERE = os.path.dirname(os.path.abspath(__file__))
STEP, FRAME, HOLD = 1 / 180.0, 6, 3  # a frame is 6 steps, a decision is held for 3 frames
CELL8 = 8                            # the map of plan() has squares of 8 pixels
# The test ships. Letters: ^ v < > engines, f fuel tank, p pump (touches a tank), r reactor, c cooler (touches a reactor),
# a armor, s shield, t turret (free square in front), b fix bot, u solar panel (free square above), B block, S sail
SHIP = [">v<", "fpr", ".^c"]         # the natural ship, $170
WARM = [">v<", "fpr", ".^."]         # without a cooler, $160
LONG = [">v<", "fpr", "f^c"]         # two tanks, $185
EVERY = "B^v<>fprca"                 # the parts of most levels
FUEL_LEFT = 0.35                     # the robot must bring home this much of its fuel: people burn more
SEEDS = 12                           # flights with late and wrong decisions
MIN_WINS = 8                         # so many of them must win


# ---------- building a level ----------
class Space:
    """A level under construction. The rock is given by corner points (x, above, below), straight lines between them."""

    def __init__(self, name, hint1, hint2, ship=SHIP, speed=95, budget=None, allowed=EVERY, wind=0):
        self.name, self.hints, self.ship, self.speed = name, (hint1, hint2), ship, speed
        self.budget = budget or int(math.ceil(cost(ship) * 1.35 / 5) * 5)
        self.allowed, self.wind = allowed, wind
        self.pts, self.things = [], []
        self.wrong = None  # a ship without the part this level is about: it must not get through

    def rock(self, *pts):
        self.pts += pts
        return self

    def at(self, x, k):  # the rock above (k = 1) or below (k = 2) at x, as the M5 sees it: one sample every 40 pixels
        def raw(q):
            p = self.pts
            if q <= p[0][0]: return p[0][k]
            for a, b in zip(p, p[1:]):
                if q <= b[0]: return round(a[k] + (b[k] - a[k]) * (q - a[0]) / (b[0] - a[0]))
            return p[-1][k]
        i = math.floor(x / SEG)
        return raw(i * SEG) + (raw((i + 1) * SEG) - raw(i * SEG)) * (x / SEG - i)

    def gate(self, x, y, gap, thick=24, amp=0, per=0, phase=0):
        self.things.append(Thing(T_GATE, x, y, gap // 2, thick, amp, per, phase))
        return self

    def ball(self, x, y, r, amp=0, per=0, phase=0):
        self.things.append(Thing(T_ROCK, x, y, r, 0, amp, per, phase))
        return self

    def slab(self, x0, y0, x1, y1, amp=0, per=0, phase=0):
        self.things.append(Thing(T_SLAB, x0, y0, x1 - x0, y1 - y0, amp, per, phase))
        return self

    def laser(self, x, per, phase=0, y0=None, y1=None):  # from rock to rock, or from y0 to y1
        y0 = round(self.at(x, 1)) + 3 if y0 is None else y0
        y1 = round(self.at(x, 2)) - 3 if y1 is None else y1
        self.things.append(Thing(T_LASER, x, y0, y1 - y0, 0, 0, per, phase))
        return self

    def beam(self, x, y0=None, y1=None):  # a laser that never goes off: only a ship with a shield gets through
        self.laser(x, 50, 0, y0, y1)
        self.things[-1].b = 1
        return self

    def storm(self, x0, x1):  # stones fly from right to left, from rock to rock: every row needs armor in front
        y0 = min(round(self.at(x, 1)) for x in range(x0, x1 + 1, 20))
        y1 = max(round(self.at(x, 2)) for x in range(x0, x1 + 1, 20))
        self.things.append(Thing(T_STORM, x0, y0, x1 - x0, y1 - y0))
        return self

    def hole(self, x, y, reach, pull):
        self.things.append(Thing(T_HOLE, x, y, reach, pull))
        return self

    def sbend(self, x0, x1, up=True, lane=110, thick=20, mouth=None):
        """The way goes right, back to the LEFT, and right again, one lane higher (up) or lower each time.
        The rock there must be 3 lanes + 2 * thick high. mouth = how wide the turns are."""
        mouth = mouth or lane
        a = round(self.at((x0 + x1) / 2, 1))
        s1, s2 = a + lane, a + 2 * lane + thick   # the two shelves
        b = s2 + thick + lane
        if up:  # in at the bottom, out at the top
            self.slab(x0, a - 60, x0 + thick, s2 + thick)
            self.slab(x0 + thick, s2, x1 - mouth, s2 + thick)
            self.slab(x0 + thick + mouth, s1, x1, s1 + thick)
            self.slab(x1, s1, x1 + thick, b + 60)
        else:
            self.slab(x0, s1, x0 + thick, b + 60)
            self.slab(x0 + thick, s1, x1 - mouth, s1 + thick)
            self.slab(x0 + thick + mouth, s2, x1, s2 + thick)
            self.slab(x1, a - 60, x1 + thick, s2 + thick)
        return self

    def end(self, x):
        flag = round(x / SEG)
        n = flag + 9
        top = [int(self.at(i * SEG, 1)) for i in range(n)]
        bot = [int(self.at(i * SEG, 2)) for i in range(n)]
        bot[0] = -600
        self.things.sort(key=lambda g: g.x)
        self.lv = Level(self.name, bot, flag, wind=self.wind, budget=self.budget, allowed=self.allowed, theme=3,
                        hints=self.hints, top=top, things=self.things)
        return self


# ---------- the levels ----------
LEVELS = []


MORE = "tbu"                          # the turret, the fix bot and the solar panel: in the list from S11 on


def level(f):
    late = len(LEVELS) >= 10
    def made():
        sp = f()
        if late:
            sp.allowed += "".join(c for c in MORE if c not in sp.allowed)
            sp.lv.allowed = sp.allowed
        return sp
    LEVELS.append(made)
    return f


@level
def l1():
    s = Space("First Flight", "GO RIGHT pushes you right.", "In space you keep on drifting!", [".v.", ">B.", ".^."], 100, allowed="B^v<>")
    s.rock((0, -200, 0), (1800, -200, 0))
    s.gate(700, -100, 130)
    return s.end(1400)


@level
def l2():
    s = Space("Up and Down", "Engines need a FUEL TANK now.", "Add GO UP and GO DOWN too.", [".v.", ">f.", ".^."], 80, allowed="B^v<>f")
    s.rock((0, -200, 0), (320, -200, 0), (480, -240, 40), (2200, -240, 40))
    for i, y in enumerate((-170, -40, -170, -30)):
        s.gate(560 + 320 * i, y, 115)
    return s.end(1840)


@level
def l3():
    s = Space("Hit the Brakes", "A PUMP must touch the TANK.", "GO LEFT is your brake.", [">v<", "fp.", ".^."], 90, allowed="B^v<>fp")
    s.rock((0, -200, 0), (240, -200, 0), (400, -240, 40), (2200, -240, 40))
    for i, y in enumerate((-168, -32, -168, -32, -168, -32)):
        s.gate(520 + 210 * i, y, 110, 40)
    return s.end(1840)


@level
def l4():
    s = Space("Asteroid Belt", "The PUMP needs a REACTOR now.", "ARMOR is for hard bumps.", WARM, 90, allowed="B^v<>fpra")
    s.rock((0, -200, 0), (280, -200, 0), (400, -260, 60), (1960, -260, 60), (2120, -200, 0), (2500, -200, 0))
    for x, y, r in ((560, -90, 42), (740, -230, 40), (800, 20, 46), (980, -120, 38), (1150, 30, 44), (1190, -230, 44),
                    (1380, -80, 44), (1560, -230, 40), (1620, 10, 44), (1800, -130, 40)):
        s.ball(x, y, r)
    return s.end(2160)


@level
def l5():
    s = Space("There and Back", "The way goes back to the LEFT.", "Stop, go up, then GO LEFT!", WARM, 85, allowed="B^v<>fpra")
    s.rock((0, -50, 120), (440, -50, 120), (480, -250, 120), (1080, -250, 120), (1120, -250, -100), (2000, -250, -100))
    s.sbend(520, 1040, True, 110)
    s.gate(1400, -175, 115)
    return s.end(1680)


@level
def l6():
    s = Space("Wiggle Cave", "The REACTOR gets hot: put a", "COOLER next to it.", SHIP, 80)
    s.rock((0, -180, 0), (280, -180, 0))
    for i in range(0, 41):
        x = 400 + 40 * i
        c = -90 + 85 * math.sin(i * 40 / 560 * 2 * math.pi)
        s.rock((x, round(c - 62), round(c + 62)))
    s.rock((2200, -180, 0), (2600, -180, 0))
    return s.end(2280)


@level
def l7():
    s = Space("Sliding Doors", "These doors move up and down.", "Wait in front, then go.", SHIP, 80)
    s.rock((0, -200, 0), (280, -200, 0), (400, -250, 50), (2600, -250, 50))
    for i, (y, amp, per, ph) in enumerate(((-100, 45, 90, 0), (-100, 60, 90, 128), (-130, 50, 80, 64), (-70, 60, 85, 0),
                                           (-100, 70, 95, 128))):
        s.gate(620 + 320 * i, y, 112, 28, amp, per, ph)
    return s.end(2200)


@level
def l8():
    s = Space("Laser Lights", "Wait until the laser is off.", "GO LEFT stops you in time.", SHIP, 90)
    s.rock((0, -190, -10), (640, -190, -10), (800, -290, -110), (1120, -290, -110), (1280, -170, 10), (1600, -170, 10), (1760, -250, -70), (2800, -250, -70))
    for x, per, ph in ((560, 50, 0), (960, 45, 100), (1420, 45, 30), (1900, 45, 0)):
        s.laser(x, per, ph)
    return s.end(2160)


@level
def l9():
    s = Space("Solar Wind", "No GO RIGHT here. Use a SAIL!", "The sun blows. GO LEFT brakes.", ["Sv<", "fpr", ".^c"], 80,
              allowed="B^v<Sfprca", wind=110)
    s.rock((0, -200, 0), (320, -200, 0), (440, -250, 50), (2800, -250, 50))
    s.gate(640, -160, 115).gate(960, -40, 115).laser(1280, 50, 0).gate(1600, -170, 112).gate(1880, -50, 112).laser(2120, 50, 60)
    return s.end(2400)


@level
def l10():
    s = Space("Black Hole", "Black holes pull you in.", "Stay far away and push back!", SHIP, 100)
    s.rock((0, -200, 0), (320, -200, 0), (440, -280, 80), (2400, -280, 80), (2500, -200, 0), (2900, -200, 0))
    s.hole(760, -50, 160, 100).hole(1200, -160, 160, 110).hole(1640, -40, 170, 110).hole(2080, -150, 170, 120)
    return s.end(2560)


FLAT = [">fp^vr<"]


@level
def l11():
    s = Space("Letter Slots", "Tall ships do not fit here.", "Build one that is very flat!", FLAT, 80)
    s.rock((0, -180, 0), (2800, -180, 0))
    for i, y in enumerate((-90, -130, -60, -110, -50, -120)):
        s.gate(600 + 270 * i, y, 46, 40)
    return s.end(2240)


@level
def l12():
    s = Space("Penny Pincher", "Little money! No COOLER?", "Then fly gently: it gets hot.", WARM, 75, budget=160)
    s.rock((0, -230, -90), (440, -230, -90), (480, -230, 110), (1080, -230, 110), (1120, -50, 110), (1500, -50, 110),
           (1640, -90, 110), (2600, -90, 110))
    s.sbend(520, 1040, False, 100)
    s.gate(1400, 30, 90).ball(1640, -10, 34).gate(1840, 50, 85)
    return s.end(2120)


ARMORED = [">v<.a", "fprca", "f^..a"]  # GO LEFT needs a free square in front of it, the armor comes after that


@level
def l13():
    s = Space("Rolling Rocks", "Flying stones too! Put ARMOR", "in front of EVERY row.", ARMORED, 85)
    s.rock((0, -200, 0), (320, -200, 0), (440, -280, 80), (2500, -280, 80), (2620, -200, 0), (3000, -200, 0))
    for x, y, r, amp, per, ph in ((640, -190, 40, 40, 70, 0), (860, 0, 42, 40, 75, 60), (1080, -200, 42, 40, 80, 128), (1100, 50, 38, 0, 0, 0),
                                  (1320, -60, 42, 40, 80, 0), (1560, -220, 46, 25, 60, 0), (1580, 20, 44, 45, 80, 128),
                                  (1820, -150, 42, 45, 75, 40), (2060, 0, 44, 45, 80, 200), (2080, -240, 38, 0, 0, 0), (2320, -150, 46, 40, 80, 0)):
        s.ball(x, y, r, amp, per, ph)
    s.storm(960, 1500)
    s.wrong = LONG
    return s.end(2640)


STRONG = [">vf<", "fprc", "p^^^"]


@level
def l14():
    s = Space("Heavy Pull", "Add GO UPs. One PUMP feeds", "only two engines at a time.", STRONG, 90)
    s.rock((0, -230, -50), (400, -230, -50), (560, -230, 100), (1440, -230, 100), (1600, -230, -50), (2400, -230, -50))
    for x in range(640, 1401, 190):
        s.hole(x, 60, 430, 104)
    s.gate(880, -145, 116).gate(1240, -150, 116).gate(1720, -150, 100)
    s.wrong = SHIP
    return s.end(1880)


@level
def l15():
    s = Space("Laser Maze", "Lasers in the bends! Park,", "wait for green, then go.", LONG, 90)
    s.rock((0, -50, 120), (360, -50, 120), (400, -250, 120), (880, -250, 120), (920, -250, -110), (1080, -250, -110),
           (1120, -250, 120), (1600, -250, 120), (1640, 0, 120), (2300, 0, 120))
    s.sbend(420, 840, True).laser(640, 46, 0, -118, -12)
    s.sbend(1140, 1560, False).laser(1360, 46, 40, -118, -12)
    s.laser(1740, 46, 0)
    return s.end(1880)


@level
def l16():
    s = Space("Keyhole", "A long ship gets stuck here.", "Small is good: build 3 by 3!", SHIP, 75)
    s.rock((0, -180, -20), (320, -180, -20), (400, -143, -57), (480, -143, -57), (640, -103, -17), (800, -143, -57), (880, -143, -57),
           (920, -343, -57), (1280, -343, -57), (1320, -343, -257), (1440, -335, -257), (1600, -295, -217),
           (1720, -330, -160), (2240, -330, -160))
    s.sbend(940, 1260, True, 82, 20, 84)
    s.gate(1840, -250, 76, 60)
    return s.end(2000)


@level
def l17():
    s = Space("Event Horizon", "Holes, rocks and doors.", "Fly fast past the holes!", LONG, 95)
    s.rock((0, -200, 0), (320, -200, 0), (440, -280, 80), (3000, -280, 80), (3120, -200, 0), (3500, -200, 0))
    s.hole(720, -100, 120, 130).gate(1020, -190, 90).hole(1300, 10, 180, 150).gate(1580, -180, 90, 24, 40, 80, 0)
    s.hole(1840, -240, 190, 150).ball(2060, 10, 44).ball(2080, -200, 42).hole(2360, 40, 190, 160).hole(2420, -260, 170, 130).gate(2720, -60, 88)
    return s.end(3160)


@level
def l18():
    s = Space("Door Dance", "Doors and lasers take turns.", "Stop between them and look.", LONG, 85)
    s.rock((0, -200, 0), (320, -200, 0), (440, -260, 60), (3400, -260, 60))
    s.gate(640, -100, 94, 28, 60, 85, 0).gate(880, -100, 94, 28, 60, 85, 128).laser(1140, 45, 0)
    s.gate(1380, -100, 92, 28, 70, 85, 64).laser(1640, 42, 50).gate(1880, -120, 90, 60, 70, 88, 0).laser(2140, 40, 0)
    return s.end(2320)


@level
def l19():
    s = Space("Space Snake", "Right, left, right, left...", "Narrow! Stop at every corner.", LONG, 85)
    s.rock((0, -6, 80), (360, -6, 80), (400, -218, 80), (840, -218, 80), (880, -218, -132),
           (960, -218, -132), (1000, -430, -132), (1440, -430, -132), (1480, -430, -344), (1600, -430, -344), (1760, -340, -254), (2400, -340, -254))
    s.sbend(420, 800, True, 86, 20, 88).sbend(1020, 1400, True, 86, 20, 88)
    return s.end(1880)


@level
def l20():
    s = Space("Cat Galaxy", "Everything at once! You can", "do it, space captain cat.", LONG, 100)
    s.rock((0, -200, 0), (280, -200, 0), (400, -250, 50), (1320, -250, 50))
    s.gate(600, -100, 90, 28, 60, 85, 0).laser(860, 45, 0).ball(1060, -40, 46).ball(1110, -230, 36).ball(1270, 30, 44).ball(1290, -180, 38)
    s.rock((1440, -155, -45), (1600, -105, 5), (1760, -155, -45), (1880, -105, 0), (1920, -105, 0))  # the narrow cave
    s.rock((1960, -350, 0), (2440, -350, 0), (2480, -350, -240), (2560, -350, -240))
    s.sbend(1980, 2400, True, 100, 25, 100).laser(2200, 45, 0, -223, -127)
    s.rock((2720, -430, -60), (3240, -430, -60), (3360, -330, -150), (4000, -330, -150))
    s.hole(2860, -120, 180, 140).hole(3140, -370, 180, 140)
    s.gate(3320, -240, 84)
    return s.end(3400)


@level
def l21():
    s = Space("Stone Storm", "A big storm! Is there ARMOR in", "front of every row?", ARMORED, 80)
    s.rock((0, -200, 0), (320, -200, 0), (440, -240, 40), (3000, -240, 40))
    s.storm(480, 1000).gate(1140, -60, 110).gate(1480, -140, 110).storm(1600, 2300)
    s.ball(1860, -20, 40).ball(2100, -190, 40)
    s.wrong = LONG
    return s.end(2480)


SHIELDED = [">vs<", "fprc", "f^.."]


@level
def l22():
    s = Space("Laser Curtain", "These lasers never go off!", "A SHIELD holds for a second.", SHIELDED, 90, allowed=EVERY + "s")
    s.rock((0, -200, 0), (320, -200, 0), (440, -240, 40), (3400, -240, 40))
    s.beam(640).gate(960, -50, 104).gate(1260, -150, 104).beam(1560).ball(1860, -100, 48)
    s.gate(2120, -60, 100, 24, 40, 90, 0).beam(2460)
    s.wrong = LONG
    return s.end(2640)


FAR = [">vf<", "fprc", "f^.."]


@level
def l23():
    s = Space("Long Haul", "So far! Three TANKS or more.", "Drifting costs no fuel.", FAR, 105)
    s.rock((0, -200, 0), (320, -200, 0), (440, -260, 60), (1960, -260, 60), (2160, -340, -20), (2600, -340, -20), (2800, -240, 80), (4200, -240, 80),
           (4360, -200, 0), (6000, -200, 0))
    for i, y in enumerate((-160, -40, -170, -60)): s.gate(700 + 330 * i, y, 112)
    s.ball(2040, -60, 40).ball(2300, -290, 44).ball(2420, -80, 46).hole(3000, 20, 170, 100)
    s.gate(3320, -150, 108, 24, 40, 90, 0).ball(3600, -20, 46).ball(3640, -200, 40).hole(3960, -190, 170, 100)
    s.gate(4300, -70, 104).gate(4620, -130, 104).gate(4900, -70, 100)
    return s.end(5200)


CHILLED = [">vf<", "fprc", "p^c^"]


@level
def l24():
    s = Space("Too Hot", "GO UP burns all the way. Hot!", "More COOLERS at the REACTOR.", CHILLED, 80)
    s.rock((0, -230, -50), (400, -230, -50), (560, -230, 100), (2080, -230, 100), (2280, -230, 0), (3000, -230, 0))
    for x in range(640, 1900, 190): s.hole(x, 70, 430, 78)
    s.gate(900, -140, 120).gate(1440, -110, 120)
    s.wrong = [">vf<", "fpr.", "p^^."]
    return s.end(2440)


MOTHER = [">vsf<.a", "fprpaaa", ">^c^..a"]


@level
def l25():
    s = Space("Cat Planet", "Storms, beams, holes, doors.", "Build the biggest ship ever!", MOTHER, 90, allowed=EVERY + "s")
    s.rock((0, -200, 0), (320, -200, 0), (480, -260, 60), (1600, -260, 60), (1760, -200, 0), (2240, -200, 0), (2400, -280, 80), (4200, -280, 80),
           (4360, -200, 0), (5000, -200, 0))
    s.storm(520, 1100).beam(1300).gate(1560, -100, 116, 24, 30, 95, 0).storm(1760, 2240).hole(2640, 60, 200, 90).gate(3000, -170, 120)
    s.laser(3320, 60, 0).hole(3640, -260, 200, 90).gate(3980, -60, 116).beam(4400)
    return s.end(4640)


GUNNER = [">v<.", "fprt", "f^c."]


@level
def l26():
    s = Space("Turret Time", "Rocks block the way! A TURRET", "shoots them. Wait, then go.", GUNNER, 80)
    s.rock((0, -200, 0), (3000, -200, 0))
    for x in (560, 960, 1360): s.ball(x, -168, 36).ball(x, -100, 38).ball(x, -32, 36)
    s.gate(1640, -60, 104)
    for x in (1900, 1990): s.ball(x, -168, 36).ball(x, -100, 38).ball(x, -32, 36)
    s.wrong = LONG
    return s.end(2240)


MENDER = [">v<.", "fprb", "f^cb"]


@level
def l27():
    s = Space("Fix It, Bot!", "Many little storms, no ARMOR.", "FIX BOTS mend the hull.", MENDER, 80, allowed="B^v<>fprc")
    s.rock((0, -200, 0), (320, -200, 0), (440, -230, 30), (3400, -230, 30))
    for k in range(6): s.storm(560 + 340 * k, 590 + 340 * k)
    s.gate(760, -60, 120).gate(1440, -140, 120).gate(2120, -70, 120)
    s.wrong = LONG
    return s.end(2520)




BATTLE = [">vs<.", "fprt.", "f^cbu"]


@level
def l28():
    s = Space("Battle Cat", "Turrets, bots and a shield!", "SOLAR gives the extra power.", BATTLE, 85, allowed=EVERY + "s")
    s.rock((0, -200, 0), (3600, -200, 0))
    for x in (560, 1180, 1270, 2040): s.ball(x, -168, 36).ball(x, -100, 38).ball(x, -32, 36)
    s.beam(860).storm(1500, 1540).gate(1740, -70, 116).beam(2400)
    s.ball(2700, -150, 40, 30, 80, 0).ball(2720, -50, 40, 30, 80, 128)
    s.wrong = SHIELDED
    return s.end(2960)


# LEVELS END


# ---------- the way through ----------
class Plan:
    """A map of one level for one ship: how far it is to the finish from everywhere, and the best way from the start."""

    def __init__(self, sp, rows):
        lv = self.lv = sp.lv
        sim = start(lv, rows)
        sim.t = 0.0
        self.parts = list(zip(sim.lx, sim.ly))
        self.half = max(abs(a) for a, _ in self.parts) + 8  # half as long as the ship
        self.y0 = int(min(lv.top) // CELL8) * CELL8
        self.ny = int((max(lv.h[1:]) - self.y0) // CELL8) + 2
        self.nx = int((lv.flag + 4) * SEG // CELL8)
        # moving things: a gate counts where its middle is (the pilot follows it), the others everywhere they come
        solid = []
        for g in lv.things:
            if g.kind in (T_LASER, T_STORM) or g.kind == T_ROCK and sim.gunRate > 0: continue  # (a turret shoots the rocks away)
            if g.kind == T_HOLE: solid.append((g, Thing(T_ROCK, g.x, g.y, int(HOLE_CORE) + 22)))
            elif g.kind == T_GATE or not g.amp: solid.append((g, Thing(g.kind, g.x, g.y, g.a, g.b)))
            else:
                for k in range(-2, 3): solid.append((g, Thing(g.kind, g.x, g.y + g.amp * k / 2, g.a, g.b)))
        R = 56.0
        nx, ny = self.nx, self.ny
        free = [0.0] * (nx * ny)  # how far the next wall is
        for i in range(nx):
            x = i * CELL8
            near = [t for g, t in solid if (t.x - 150 if t.kind != T_SLAB else t.x - 70) < x < (t.x + 150 if t.kind != T_SLAB else t.x + t.a + 70)]
            for j in range(ny):
                y = self.y0 + j * CELL8
                c = max(sim.contact(x, y, R)[0], sim.topContact(x, y, R)[0])
                for t in near:
                    if c >= R: break
                    c = max(c, sim.thingContact(t, x, y, R)[0])
                free[i * ny + j] = R - max(c, 0.0)
        # the same for the whole ship
        off = sorted({(round(a / CELL8), round(b / CELL8)) for a, b in self.parts})
        self.room = room = [-9.0] * (nx * ny)
        for i in range(nx):
            for j in range(ny):
                m = 99.0
                for a, b in off:
                    u, v = i + a, j + b
                    if not (0 <= u < nx and 0 <= v < ny): m = -9.0; break
                    f = free[u * ny + v]
                    if f < m: m = f
                room[i * ny + j] = m - 8.0
        # from the finish backwards: far from the walls is cheaper
        self.far = far = [1e9] * (nx * ny)
        heap = []
        for i in range(int(lv.flag * SEG // CELL8) + 1, nx):
            for j in range(ny):
                if room[i * ny + j] > 2:
                    far[i * ny + j] = 0.0; heap.append((0.0, i * ny + j))
        heapq.heapify(heap)
        moves = [(a, b, 8 * math.hypot(a, b)) for a in (-1, 0, 1) for b in (-1, 0, 1) if a or b]
        while heap:
            d, k = heapq.heappop(heap)
            if d > far[k]: continue
            i, j = divmod(k, ny)
            for a, b, l in moves:
                u, v = i + a, j + b
                if not (0 <= u < nx and 0 <= v < ny): continue
                q = u * ny + v
                r = room[q]
                if r < 1: continue
                e = d + l * (1 + (16 / (r + 4)) ** 2)
                if e < far[q]: far[q] = e; heapq.heappush(heap, (e, q))
        # walk down from the start
        k = round(sim.x / CELL8) * ny + round((sim.y - self.y0) / CELL8)
        self.ok = far[k] < 1e8
        way = [k]
        while self.ok and far[k] > 0:
            i, j = divmod(k, ny)
            k = min(((far[(i + a) * ny + j + b], (i + a) * ny + j + b) for a, b, _ in moves if 0 <= i + a < nx and 0 <= j + b < ny))[1]
            way.append(k)
        pts = [(k // ny * CELL8, self.y0 + k % ny * CELL8) for k in way]
        def space(x, y): return room[round(x / CELL8) * ny + round((y - self.y0) / CELL8)]
        for _ in range(2):  # round the corners a little, but not into the wall
            new = []
            for i, q in enumerate(pts):
                few = pts[max(0, i - 3):i + 4]
                r = (sum(a for a, _ in few) / len(few), sum(b for _, b in few) / len(few))
                new.append(r if space(*r) >= min(space(*q) - 3, 22) else q)
            pts = new
        for k in range(1, 12): pts.append((pts[-1][0] + CELL8, pts[-1][1]))
        self.way = pts
        n = len(pts)
        self.len = [math.hypot(pts[min(i + 1, n - 1)][0] - pts[i][0], pts[min(i + 1, n - 1)][1] - pts[i][1]) for i in range(n)]
        # how fast: slow in bends and where it is narrow, and brake in time
        self.vmax = []
        for i in range(n):
            a, b, c = pts[max(0, i - 5)], pts[i], pts[min(n - 1, i + 5)]
            turn = abs(math.remainder(math.atan2(c[1] - b[1], c[0] - b[0]) - math.atan2(b[1] - a[1], b[0] - a[0]), 2 * math.pi)) if 0 < i < n - 1 else 0
            r = self.room[way[min(i, len(way) - 1)]]
            self.vmax.append(min(sp.speed, math.sqrt(40 * 40 / max(turn, 0.01)), 32 + 3 * max(r, 0)))
        for i in range(n - 2, -1, -1): self.vmax[i] = min(self.vmax[i], math.sqrt(self.vmax[i + 1] ** 2 + 2 * 45 * self.len[i]))
        # the lasers on the way: where the ship is in the beam
        self.beams = []
        for g in lv.things:
            if g.kind != T_LASER or g.b: continue  # (there is no waiting for a beam that never goes off)
            on = [any(abs(x + a - g.x) < 15 and g.y - 12 < y + b < g.y + g.a + 12 for a, b in self.parts) for x, y in pts]
            i = 0
            while i < n:
                if on[i]:
                    j = i
                    while j + 1 < n and on[j + 1]: j += 1
                    self.beams.append((i, j, g)); i = j
                i += 1
        self.beams.sort(key=lambda b: b[0])

    def dist(self, x, y):
        i, j = round(x / CELL8), round((y - self.y0) / CELL8)
        if not (0 <= i < self.nx and 0 <= j < self.ny): return 1e9
        d = self.far[i * self.ny + j]
        if d > 1e8:  # touching a wall: look next to it
            d = min(self.far[u * self.ny + v] for u in range(max(0, i - 2), min(self.nx, i + 3)) for v in range(max(0, j - 2), min(self.ny, j + 3))) + 20
        return d


class Pilot:
    def __init__(self, sp, plan):
        self.sp, self.p, self.i, self.go = sp, plan, 0, None

    def decide(self, sim):
        p = self.p
        n = len(p.way)
        # where on the way are we?
        lo, hi = max(0, self.i - 6), min(n, self.i + 14)
        self.i = i = min(range(lo, hi), key=lambda k: (p.way[k][0] - sim.x) ** 2 + (p.way[k][1] - sim.y) ** 2)
        speed = math.hypot(sim.vx, sim.vy)
        want = p.vmax[i]
        # a laser: only go when it will be off all the time we are in it
        for j0, j1, g in p.beams:
            stop = j0 - 4
            if i >= j0 - 1 or j0 - i > 40: continue
            v, t, t0, k = min(speed, want), 0.0, 0.0, i
            while k <= min(j1 + 1, n - 1):
                if k == j0: t0 = t
                v = min(max(20.0, p.vmax[k]), math.sqrt(v * v + 2 * 75 * p.len[k]) + 0.1)
                t += p.len[k] / max(v, 12.0); k += 1
            per = g.per * 0.1
            f = (sim.t + t0 - 0.15) / per + g.phase / 256.0
            f -= math.floor(f)
            if f < 0.5 or f + (t - t0 + 0.45) / per > 1.0:
                d = sum(p.len[i:stop])
                if i > stop: d = -sum(p.len[stop:i])
                d -= speed * 0.15
                want = min(want, math.sqrt(2 * 40 * d) if d > 0 else max(-15.0, d))  # too near: back off a little
            break
        if sim.gunRate > 0:  # asteroids ahead: wait until the turret has shot them
            for k, g in enumerate(p.lv.things):
                if g.kind != T_ROCK or g.x < sim.x or sim.rockGone(k): continue
                d = g.x - g.a - sim.x - p.half - 45 - speed * 0.15
                if d < 200: want = min(want, math.sqrt(2 * 40 * d) if d > 0 else max(-15.0, d))
        k, d = i, 0.0
        ahead = 14 + 0.4 * speed * min(1.0, p.vmax[i] / 60)
        while k < n - 1 and d < ahead: d += p.len[k]; k += 1
        tx, ty = p.way[k]
        fy = 0.0
        for g in p.lv.things:  # a door that moves: go with it
            if g.kind == T_GATE and g.amp and abs(g.x - sim.x) < 170:
                w = min(1.0, (170 - abs(g.x - sim.x)) / 80)
                ty += w * g.off(sim.t + 0.3)
                if abs(g.x - sim.x) < 90: fy = g.vel(sim.t + 0.2)
        dx, dy = tx - sim.x, ty - sim.y
        l = max(math.hypot(dx, dy), 1.0)
        ux, uy = dx / l * want, dy / l * want
        if fy: uy = max(-60.0, min(60.0, dy * 1.6 + fy * 0.5))
        ex, ey = ux - sim.vx, uy - sim.vy
        for g in p.lv.things:  # a black hole: push back in time
            if g.kind == T_HOLE:
                hx, hy = g.x - sim.x, g.y - sim.y
                d = max(math.hypot(hx, hy), 1.0)
                if d < g.a:
                    f = g.b * (1 - d / g.a) / d * 0.12
                    ex -= hx * f; ey -= hy * f
        dead = 7.0
        return (1 if ex > dead else -1 if ex < -dead else 0), (-1 if ey > dead else 1 if ey < -dead else 0)


def outcome(sim, lv):
    if sim.doom: return sim.doom
    if sim.x > lv.flag * SEG: return "WIN"
    if sim.y > FALL_Y or sim.y < SPACE_Y: return "LOST"
    return None


def fly(sp, rows, plan, seed=None, tmax=90.0, show=False):
    """One flight. With a seed the decisions come 0.15 s late and some are wrong. Returns (result, time, sim, decisions, touched)."""
    lv = sp.lv
    sim, pilot = start(lv, rows), Pilot(sp, plan)
    rnd = random.Random(seed)
    late = 0 if seed is None else 27  # in steps
    queue = []                        # (step when it reaches the engines, gas, lift)
    said, wrong, gas, step, touched, last = [], 0, 0, 0, 0, -1.0
    while sim.t < tmax:
        a = pilot.decide(sim)
        if seed is not None:
            if wrong > 0: wrong -= 1; a = bad
            elif rnd.random() < 0.06: wrong = rnd.randint(0, 2); a = bad = (rnd.randint(-1, 1), rnd.randint(-1, 1))
        said.append(a)
        queue.append((step + late,) + a)
        if show and sim.t - last >= 0.5:
            last = sim.t
            print("  t=%5.1f x=%7.1f y=%7.1f vx=%6.1f vy=%6.1f want %5.1f engines %2d %2d %s"
                  % (sim.t, sim.x, sim.y, sim.vx, sim.vy, plan.vmax[pilot.i], a[0], a[1], "TOUCH" if sim.grounded else ""))
        for _ in range(HOLD):
            for _ in range(FRAME):
                while queue and queue[0][0] <= step: _, gas, sim.lift = queue.pop(0)
                sim.step(STEP, gas)
                step += 1
                touched += sim.grounded
            end = outcome(sim, lv)
            if end: return end, sim.t, sim, said, touched
    return "TIMEOUT", sim.t, sim, said, touched


NUMBERS = ("x", "y", "vx", "vy", "w", "ang", "t", "tank", "heat", "shield", "hull", "dry", "gun")


def f32(v):
    return struct.unpack("f", struct.pack("f", v))[0]


def replay(sp, rows, said, nudge=0.0):
    """Flies a tape without looking, with numbers as short as on the M5. nudge = start this far from the right place."""
    sim = start(sp.lv, rows)
    sim.x += nudge; sim.y -= nudge
    for gas, lift in said + [said[-1]] * 3:
        sim.lift = lift
        for _ in range(HOLD):
            for _ in range(FRAME):
                sim.step(STEP, gas)
                for k in NUMBERS: setattr(sim, k, f32(getattr(sim, k)))
            end = outcome(sim, sp.lv)
            if end: return end, sim.t
    return "TAPE OVER", sim.t


def tape(said):
    out, i = "", 0
    while i < len(said):
        j = i
        while j < len(said) and said[j] == said[i]: j += 1
        out += "abcdefghi"[(said[i][0] + 1) * 3 + said[i][1] + 1] + str(j - i)
        i = j
    return out


# ---------- which engines can be left out ----------
def without(rows, engine):
    """The ship without that engine: an empty square, or a block where the ship would fall apart."""
    out = [r.replace(engine, ".") for r in rows]
    cells = {(x, y) for x, y, _ in parse(out)}
    if not cells: return None
    seen, todo = set(), [next(iter(cells))]
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or (x, y) not in cells: continue
        seen.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return out if seen == cells else [r.replace(engine, "B") for r in rows]


def search(sp, rows, plan, most, bump):
    """Looks for any way at all to the finish with this ship: always goes on from the place nearest to the finish, never
    twice from the same place with the same speed. bump = it may touch the walls: then a ship without an engine can
    bounce off a wall to turn round. Returns (won, places tried, nearest or the time, gave up)."""
    lv = sp.lv
    sim = start(lv, rows)
    keys = NUMBERS + ("hot", "hits")
    clock = any(g.kind == T_LASER or g.amp for g in lv.things)
    has = {p for p, ok in zip(sim.type, sim.special) if ok}
    acts = [(g, l) for g in (1, 0, -1) for l in (0, 1, -1)
            if not (g > 0 and P_GORIGHT not in has or g < 0 and P_GOLEFT not in has or l > 0 and P_GOUP not in has or l < 0 and P_GODOWN not in has)]
    heap, seen, num = [(plan.dist(sim.x, sim.y), 0, [getattr(sim, k) for k in keys])], set(), 0
    best = heap[0][0]
    tried = 0
    while heap and tried < most:
        _, _, st = heapq.heappop(heap)
        for gas, lift in acts:
            for k, v in zip(keys, st): setattr(sim, k, v)
            sim.doom, sim.lift = "", lift
            end = None
            for _ in range(7):
                for _ in range(FRAME // 2): sim.step(STEP * 2, gas)  # steps twice as big: only to save time
                end = outcome(sim, lv) or ("BUMP" if sim.grounded and not bump else None)
                if end: break
            tried += 1
            if end == "WIN": return True, tried, sim.t, False
            if end or sim.t > 100: continue
            key = (round(sim.x / 14), round(sim.y / 14), round(sim.vx / 22), round(sim.vy / 22), int(sim.t / 0.8) if clock else 0)
            if key in seen: continue
            seen.add(key)
            d = plan.dist(sim.x, sim.y)
            best = min(best, d)
            num += 1
            heapq.heappush(heap, (d + sim.t * (2 if clock else 0), num, [getattr(sim, k) for k in keys]))
    return False, tried, best, bool(heap)


def needs(job):
    n, e, most, bump = job
    sp = LEVELS[n - 1]()
    rows = without(sp.ship, e)
    if rows is None: return n, e, bump, (False, 0, 0, False)
    plan = Plan(sp, rows)
    if not plan.ok: return n, e, bump, (False, 0, 0, False)
    return n, e, bump, search(sp, rows, plan, most, bump)


# ---------- checking ----------
def rules(sp, names):
    """What is wrong with the numbers and the texts of a level."""
    lv, bad = sp.lv, []
    if not 1 <= len(sp.name) <= 14: bad.append("name too long")
    if sp.name in names: bad.append("name used twice")
    names.add(sp.name)
    for h in sp.hints:
        if not 1 <= len(h) <= 30 or any(not 32 <= ord(c) < 127 or c in '"\\' for c in h): bad.append("hint: " + h)
    if lv.n > 250 or lv.flag > 250 or lv.n <= lv.flag: bad.append("too long")
    if not all(-32768 <= v <= 32767 for v in lv.h + lv.top): bad.append("rock height")
    if any(a <= t for a, t in zip(lv.h[1:], lv.top[1:])): bad.append("rock above and below meet")
    if min(lv.top) < SPACE_Y + 100 or max(lv.h) > FALL_Y - 30 or lv.top[0] <= -600: bad.append("too high or too low")
    if len(lv.things) > 255 or lv.things != sorted(lv.things, key=lambda g: g.x): bad.append("things")
    for g in lv.things:
        if not all(isinstance(v, int) and -32768 <= v <= 32767 for v in (g.x, g.y, g.a, g.b, g.amp)): bad.append("thing at %s" % g.x)
        if not (0 <= g.per <= 255 and 0 <= g.phase <= 255): bad.append("per or phase at %s" % g.x)
        if g.amp and (not g.per or g.amp * 6.2832 / (g.per * 0.1) > 60): bad.append("moves too fast at %s" % g.x)
        if g.kind == T_LASER and not g.b and g.per < 25: bad.append("laser too fast at %s" % g.x)
        if g.kind == T_GATE and g.b % 2: bad.append("gate thickness at %s" % g.x)
    for x in range(0, int(lv.n * SEG), 10):  # the M5 looks at no more than 10 things at once
        wide = (T_SLAB, T_STORM)
        c = sum(1 for g in lv.things if (g.x if g.kind in wide else g.x - 60) - 90 < x < (g.x + g.a if g.kind in wide else g.x + 60) + 90)
        if c > 10: bad.append("%d things around %d" % (c, x)); break
    gates = [g for g in lv.things if g.kind == T_GATE]
    for a, b in zip(gates, gates[1:]):  # the picture shows about 90 pixels above and below the ship
        if abs(a.y - b.y) - b.a > 90 and b.x - a.x < 400: bad.append("the gap at %d is not in the picture" % b.x)
    if cost(sp.ship) > sp.budget: bad.append("ship too expensive")
    if any(c != "." and c not in sp.allowed for r in sp.ship for c in r): bad.append("part not allowed")
    sim = start(lv, sp.ship)
    if not all(ok for q, ok in zip(sim.type, sim.special) if is_thruster(q) or q in (P_PUMP, P_COOLER, P_TURRET, P_SOLAR)): bad.append("a part of the ship does not work")
    return bad


def check(n):
    sp = LEVELS[n - 1]()
    plan = Plan(sp, sp.ship)
    if not plan.ok: return n, "NO WAY", 0, None, [], [], 0, None
    end, t, sim, said, touched = fly(sp, sp.ship, plan)
    again, wins = [], []
    if end == "WIN":
        again = [replay(sp, sp.ship, said, q) for q in (0.0, 0.002, -0.002)]
        for s in range(SEEDS):
            r = fly(sp, sp.ship, plan, seed=s)
            wins.append((r[0], r[1], r[2].x))
        if sp.wrong:
            plan = Plan(sp, sp.wrong)
            lucky = sum(fly(sp, sp.wrong, plan, seed=s)[0] == "WIN" for s in [None] + list(range(5))) if plan.ok else 0
            if lucky > 1: end = "TOO EASY without the new part"
    return n, end, t, (sim.x, sim.y), said, (again, wins), touched, (sim.tank / sim.tankMax if sim.tankMax else 1.0, sim.peak, sim.hull)


def land_names():
    s = open(os.path.join(HERE, "..", "src", "sim.h"), encoding="utf-8").read()
    s = s[s.index("static const Level LEVELS[]"):s.index("const int N_LAND")]
    return set(re.findall(r'^\s*\{"([^"]+)"', s, re.M))


def picture(sp, plan):
    """A map in letters: # rock and steel, o the way, | laser, @ black hole"""
    lv = sp.lv
    sim = start(lv, sp.ship)
    way = {(int(x // 20), int(y // 20)) for x, y in plan.way}
    for j in range(min(lv.top) // 20 - 1, max(lv.h[1:]) // 20 + 2):
        row = ""
        for i in range(0, int((lv.flag + 2) * 2)):
            x, y = i * 20 + 10, j * 20 + 10
            c = "o" if (i, j) in way else " "
            if c == " " and i == lv.flag * 2: c = ":"
            if y > sim.groundY(x) or y < sim.topY(x): c = "#"
            for g in lv.things:
                if g.kind == T_LASER:
                    if abs(x - g.x) <= 10 and g.y < y < g.y + g.a and c == " ": c = "|"
                elif g.kind == T_STORM:
                    if g.x < x < g.x + g.a and c == " ": c = "'"
                elif g.kind == T_HOLE:
                    if math.hypot(x - g.x, y - g.y) < 22: c = "@"
                elif sim.thingContact(g, x, y, 4)[0] > 0: c = "%"
            row += c
        print(row)


ENUM = {"B": "P_BLOCK", "S": "P_SAIL", "G": "P_GYRO", "R": "P_ROCKET", "^": "P_GOUP", "v": "P_GODOWN", "<": "P_GOLEFT", ">": "P_GORIGHT",
        "f": "P_TANK", "p": "P_PUMP", "r": "P_REACTOR", "c": "P_COOLER", "a": "P_ARMOR", "s": "P_SHIELD",
        "t": "P_TURRET", "b": "P_FIXBOT", "u": "P_SOLAR"}


def header(specs):
    out = ["// written by tools/jalopy_space.py: do not edit by hand"]
    rows = []
    for k, sp in enumerate(specs, 1):
        lv = sp.lv
        out.append("static const int16_t SH%d[] = {%s};" % (k, ",".join(map(str, lv.h))))
        out.append("static const int16_t ST%d[] = {%s};" % (k, ",".join(map(str, lv.top))))
        if lv.things:
            out.append("static const Thing SG%d[] = {%s};" % (k, ", ".join(
                "{%s, %d, %d, %d, %d, %d, %d, %d}" % (THING_NAMES[g.kind], g.x, g.y, g.a, g.b, g.amp, g.per, g.phase) for g in lv.things)))
        rows.append('  {"%s", "%s", "%s",\n   SH%d, LV_N(SH%d), %d, %d, -1, -1, %d, %s, 0, 3, 0, 0, ST%d, %s, %d},' % (
            sp.name, sp.hints[0], sp.hints[1], k, k, lv.flag, lv.wind, sp.budget, " | ".join("PBIT(%s)" % ENUM[c] for c in sp.allowed),
            k, "SG%d" % k if lv.things else "nullptr", len(lv.things)))
    return "\n".join(out + ["static const Level SPACE_LEVELS[] = {"] + rows +
                     ["};", "const int N_SPACE = sizeof(SPACE_LEVELS) / sizeof(SPACE_LEVELS[0]);", ""])


def main():
    args = sys.argv[1:]
    nums = [int(a) for a in args if a.isdigit()] or list(range(1, len(LEVELS) + 1))
    if "needs" in args:
        table = {}
        jobs = [(n, e, 20000, b) for b in (False, True) for n in nums for e in "^v><" if any(e in r for r in LEVELS[n - 1]().ship)]
        with multiprocessing.Pool() as pool:
            for n, e, b, (won, tried, best, gave) in pool.imap_unordered(needs, jobs):
                table[n, e, b] = won, tried, best, gave
                print("  %d without %s, %s: %s, %d tries%s" % (n, e, "bumping" if b else "clean", "WINS in %.0f s" % best if won else "no way, %d short" % best,
                                                               tried, " (search was cut off)" if gave else ""), flush=True)
        for b, title in ((False, "Flying without touching anything"), (True, "Bouncing off the walls is allowed")):
            print(chr(10) + "%s (NEED = no way found without that engine, ? = the search was cut off, a number = the way found takes so long)" % title)
            print("                        ^      v      >      <")
            for n in nums:
                print("%2d %-15s" % (n, LEVELS[n - 1]().name) + "".join("%7s" % (
                    "-" if (n, e, b) not in table else "%.0f s" % table[n, e, b][2] if table[n, e, b][0] else
                    "NEED?" if table[n, e, b][3] else "NEED") for e in "^v><"))
        return
    if "-v" in args:
        for n in nums:
            sp = LEVELS[n - 1]()
            plan = Plan(sp, sp.ship)
            picture(sp, plan)
            if plan.ok:
                r = fly(sp, sp.ship, plan, show=True)
                print(r[0], "t=%.1f x=%.1f y=%.1f, %d steps touching" % (r[1], r[2].x, r[2].y, r[4]))
        return
    names, good, specs, tapes = land_names(), 0, [], []
    with multiprocessing.Pool() as pool:
        for n, end, t, place, said, checks, touched, left in pool.imap(check, nums):
            sp = LEVELS[n - 1]()
            specs.append(sp)
            bad = rules(sp, names)
            if end != "WIN": bad.append("%s at x=%s" % (end, place and round(place[0])))
            else:
                again, wins = checks
                won = sum(w[0] == "WIN" for w in wins)
                if any(r != "WIN" or abs(q - t) > 0.15 for r, q in again): bad.append("the tape is shaky: %s" % again)
                if won < MIN_WINS: bad.append("too hard for a clumsy pilot")
                if touched: bad.append("the robot touched something")
                if left[0] < FUEL_LEFT: bad.append("too little fuel left")
                lost = " ".join("%s@%d" % (w[0], w[2]) for w in wins if w[0] != "WIN")
                said = said[:math.ceil(t / (STEP * FRAME * HOLD) - 1e-6)]
                tapes.append("%d %s %.2f %.1f %.1f %s" % (n, "/".join(sp.ship), t, place[0], place[1], tape(said)))
            print("%2d %-14s %-4s %5.1f s  $%d/$%d  %-14s %s%s%s" % (
                n, sp.name, "FAIL" if bad else "ok", t, cost(sp.ship), sp.budget, "/".join(sp.ship),
                "fuel left %d%% hottest %d%% hull %d%%  " % tuple(100 * v for v in left) if left else "",
                "clumsy %d/%d %s" % (won, SEEDS, lost) if end == "WIN" else "", "  <-- " + "; ".join(bad) if bad else ""), flush=True)
            good += not bad
    print("%d of %d ok" % (good, len(nums)))
    if good == len(nums) == len(LEVELS):
        with open(os.path.join(HERE, "..", "src", "space_levels.h"), "w", newline="\n") as f: f.write(header(specs))
        with open(os.path.join(HERE, "jalopy_space_tapes.txt"), "w", newline="\n") as f: f.write("\n".join(tapes) + "\n")
        print("wrote src/space_levels.h and tools/jalopy_space_tapes.txt")
    elif len(nums) == len(LEVELS): sys.exit("nothing written")


if __name__ == "__main__":
    main()
