# CATLANE physics, as Python. This is a copy of src/catlane_sim.h: change both together.
#
# A plane is built on a grid seen from above, 7 wide and 9 long, nose at row 0. A square can
# hold one "main" part and one part that hangs under it (wheel, float, catomb bay, cargo box).
# On top of that are two more floors of main parts, each 1 metre higher: biplanes, high wings, T-tails.
# The plane is one stiff body. Every part has its own weight, and its own lift, drag, push or
# ground contact at the place where it was built. So a plane with one wing rolls over, a tail
# heavy plane stalls, and a plane with too little wing never leaves the runway.
#
# Units: metres, kilograms, seconds, newtons. Body axes: x forward, y up, z to the right.
# World axes: y up, the sea is at y = 0. Heading 0 looks along +x, a right turn goes towards +z.
import math

GW, GH = 7, 9
FLOORS = 3       # floors of main parts
LAYERS = 4       # the layers of a design: floor 0, what hangs under it, floor 1, floor 2
FLOOR_H = 1.0
G = 9.81
RHO0 = 1.225
DT = 1.0 / 200

(K_COCKPIT, K_BODY, K_WING, K_TAIL, K_FIN, K_PROP, K_JET, K_ROCKET, K_TANK, K_WHEEL, K_FLOAT,
 K_BRAKE, K_BAY, K_CARGO, K_GYRO, K_SMOKE) = range(16)
KIND_NAMES = ["K_COCKPIT", "K_BODY", "K_WING", "K_TAIL", "K_FIN", "K_PROP", "K_JET", "K_ROCKET", "K_TANK",
              "K_WHEEL", "K_FLOAT", "K_BRAKE", "K_BAY", "K_CARGO", "K_GYRO", "K_SMOKE"]

# letter, name, kind, kg, price, wing area, lift at 0 angle, stall angle, how soft the stall is (degrees),
# drag of the wing skin, the force that snaps it (N), control (0 none, 1 aileron, 2 flap), lift slope factor,
# and for the newer parts "power": how many times the push and thirst of a plain engine, or the fuel of a plain tank
# (left out = 1). "Control" also marks the odd ones among other parts: PUSH PROP 1 (it pushes: free air behind it),
# FOLD WHEEL 1 and WHEEL FLOAT 1 (they use the folding gear), BIG WHEEL 3, NOSE CONE 1, AUTO COCKPIT 1 (it works the
# folding gear by itself). Never 2: that is a flap.
# New parts go at the END: saved planes hold the numbers of their parts.
PARTS = [
    None,
    ("C", "COCKPIT", K_COCKPIT, 70, 0, 0, 0, 0, 0, 0, 0, 0, 1),
    ("B", "BODY", K_BODY, 25, 20, 0, 0, 0, 0, 0, 0, 0, 1),
    ("s", "STRUT", K_BODY, 8, 10, 0, 0, 0, 0, 0, 0, 0, 1),
    ("W", "WING", K_WING, 14, 40, 1.5, 0.25, 15, 4, 0.012, 9000, 0, 1),
    ("G", "GLIDER WING", K_WING, 9, 70, 1.6, 0.35, 12, 2.5, 0.008, 4200, 0, 1.1),
    ("D", "DELTA WING", K_WING, 18, 90, 2.0, 0.05, 24, 10, 0.009, 16000, 0, 0.7),
    ("A", "AILERON", K_WING, 12, 50, 1.5, 0.25, 15, 4, 0.012, 9000, 1, 1),
    ("F", "FLAP", K_WING, 13, 60, 1.5, 0.25, 15, 4, 0.012, 9000, 2, 1),
    ("T", "TAIL PLANE", K_TAIL, 9, 40, 1.2, 0, 22, 6, 0.010, 8000, 0, 1),
    ("V", "FIN", K_FIN, 8, 40, 1.2, 0, 16, 5, 0.010, 8000, 0, 1),
    ("P", "PROPELLER", K_PROP, 70, 150, 0, 0, 0, 0, 0, 0, 0, 1),
    ("J", "JET", K_JET, 110, 500, 0, 0, 0, 0, 0, 0, 0, 1),
    ("R", "ROCKET", K_ROCKET, 60, 250, 0, 0, 0, 0, 0, 0, 0, 1),
    ("U", "FUEL TANK", K_TANK, 15, 80, 0, 0, 0, 0, 0, 0, 0, 1),
    ("o", "WHEEL", K_WHEEL, 10, 25, 0, 0, 0, 0, 0, 0, 0, 1),
    ("f", "FLOAT", K_FLOAT, 22, 60, 0, 0, 0, 0, 0, 0, 0, 1),
    ("K", "AIR BRAKE", K_BRAKE, 8, 70, 0, 0, 0, 0, 0, 0, 0, 1),
    ("M", "CATOMB BAY", K_BAY, 15, 120, 0, 0, 0, 0, 0, 0, 0, 1),
    ("X", "CARGO BOX", K_CARGO, 90, 50, 0, 0, 0, 0, 0, 0, 0, 1),
    ("Y", "GYRO", K_GYRO, 12, 200, 0, 0, 0, 0, 0, 0, 0, 1),
    ("S", "SWEPT WING", K_WING, 16, 110, 1.5, 0.12, 19, 7, 0.007, 14000, 0, 0.85),
    ("H", "JUMBO WING", K_WING, 21, 85, 2.3, 0.3, 15, 4, 0.016, 12000, 0, 1),
    ("E", "TURBO PROP", K_PROP, 95, 320, 0, 0, 0, 0, 0, 0, 0, 1, 1.6),
    ("N", "TURBOFAN", K_JET, 150, 900, 0, 0, 0, 0, 0, 0, 0, 1, 1.6),
    ("L", "BIG TANK", K_TANK, 24, 150, 0, 0, 0, 0, 0, 0, 0, 1, 2),
    ("Q", "PUSH PROP", K_PROP, 70, 160, 0, 0, 0, 0, 0, 0, 1, 1),
    ("e", "MINI PROP", K_PROP, 32, 70, 0, 0, 0, 0, 0, 0, 0, 1, 0.5),
    ("j", "MINI JET", K_JET, 45, 220, 0, 0, 0, 0, 0, 0, 0, 1, 0.4),
    ("r", "BIG ROCKET", K_ROCKET, 110, 450, 0, 0, 0, 0, 0, 0, 0, 1, 2),
    ("n", "FOLD WHEEL", K_WHEEL, 14, 60, 0, 0, 0, 0, 0, 0, 1, 1),
    ("O", "BIG WHEEL", K_WHEEL, 18, 45, 0, 0, 0, 0, 0, 0, 3, 1),
    ("h", "WHEEL FLOAT", K_FLOAT, 30, 110, 0, 0, 0, 0, 0, 0, 1, 1),
    ("Z", "STUNT WING", K_WING, 13, 60, 1.5, 0, 17, 5, 0.011, 15000, 0, 1),
    ("t", "BIG TAIL", K_TAIL, 16, 75, 2.0, 0, 22, 6, 0.010, 12000, 0, 1),
    ("v", "NOSE CONE", K_BODY, 12, 45, 0, 0, 0, 0, 0, 0, 1, 1),
    ("c", "SMOKE POT", K_SMOKE, 8, 90, 0, 0, 0, 0, 0, 0, 0, 1),
    ("a", "AUTO COCKPIT", K_COCKPIT, 78, 400, 0, 0, 0, 0, 0, 0, 1, 1),
]
PARTS = [None] + [p if len(p) == 14 else p + (1,) for p in PARTS[1:]]
N_PARTS = len(PARTS)
LETTER = {PARTS[i][0]: i for i in range(1, N_PARTS)}


def kind_of(t): return PARTS[t][2]
def is_under(t): return PARTS[t][2] in (K_WHEEL, K_FLOAT, K_BAY, K_CARGO)


FUEL_COCKPIT, FUEL_TANK = 12.0, 45.0     # kg of fuel a cockpit and a tank hold
BAY_BOMBS, BOMB_KG = 2, 20.0              # a catomb bay holds two catombs
ROLL_RUNWAY, ROLL_GRASS = 0.02, 0.07      # how hard wheels roll on a runway and on grass
WHEEL_BRAKE = 0.45
PROP_PUSH, PROP_VMAX, PROP_BURN = 1500.0, 78.0, 0.05
JET_PUSH, JET_BURN = 2600.0, 0.32
ROCKET_PUSH, ROCKET_TIME = 4500.0, 5.0
FLOAT_LIFT, FLOAT_PLANE = 4500.0, 20.0    # what one end of a float carries when it is under, and what speed adds
FLOAT_FRONT, FLOAT_BACK = 1.7, 0.3        # where a float carries: far in front of its square, and just behind it (its step)
PROP_WASH = 0.4                           # how much of a propeller's wind reaches the parts behind it
PROP_TWIST = 0.012                        # a propeller turns the plane the other way a little
DIHEDRAL = 0.14                           # the wings point up a little (8 degrees): this keeps a plane level
INCIDENCE = 0.052                         # and are set at 3 degrees to the body
WASHOUT = 0.012                           # less for every square out from the middle
TRIM_SPEED = 1.3                          # the mechanic sets the tail plane so that a plane flies level by itself
                                          # at this many times its slowest speed
ELEVATOR = 0.20                           # how far the tail plane turns (radians)
TRIM_RATE = 0.05                          # holding the stick slowly moves the trim: let go and the plane keeps its new speed
TRIM_LO, TRIM_HI = -0.15, 0.30            # how far the trim can set the tail plane
WING_E = 0.8
BIPLANE = 0.10                            # wings on one more floor work like a span this much longer
ROLL_BIG = 0.03                           # a BIG WHEEL on grass
BIG_BREAK = 1.4                           # and how much harder it may hit the ground
GEAR_H, GEAR_RATE, GEAR_IN = 60.0, 0.5, 0.2  # folding wheels: an autopilot has them out over land below this height;
                                          # how fast they move; their drag when in
FLOAT_WHEEL_Y = -1.4                      # the wheels of a WHEEL FLOAT
# how hard a part may hit the ground (m/s) before it breaks, by kind
BREAK = [7.0, 6.0, 4.5, 4.5, 4.5, 5.0, 5.0, 5.0, 6.0, 8.5, 5.0, 6.0, 5.0, 5.0, 6.0, 5.0]


def clamp(v, lo, hi): return lo if v < lo else hi if v > hi else v


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def parse(design):
    """'main rows / ... + under rows + floor 1 + floor 2' -> four grids of part numbers (what is missing is empty)"""
    halves = design.split("+")
    out = []
    for h in range(LAYERS):
        rows = [r.strip() for r in halves[h].split("/")] if h < len(halves) and halves[h].strip() else []
        g = [[0] * GW for _ in range(GH)]
        for r, row in enumerate(rows[:GH]):
            for c, ch in enumerate(row[:GW]):
                if ch != ".":
                    g[r][c] = LETTER[ch]
        out.append(g)
    return out


# ---------------------------------------------------------------------------- the world
class World:
    def __init__(self):
        self.islands = []   # (cx, cz, rx, rz, h): a flat island, with a beach round it
        self.hills = []     # (cx, cz, r, h, topR, base): a cone; topR > 0 gives it a flat top
        self.runways = []   # (cx, cz, heading, length, width)
        self.thermals = []  # (cx, cz, r, m/s up, top)
        self.windX = self.windZ = 0.0
        self.gust = 0.0

    def ground(self, x, z):
        h = 0.0
        for (cx, cz, rx, rz, ih) in self.islands:
            dx, dz = (x - cx) / rx, (z - cz) / rz
            e2 = dx * dx + dz * dz
            if e2 < 1:
                hh = ih * min(1.0, (1 - math.sqrt(e2)) * 10)
                if hh > h: h = hh
        for (cx, cz, r, hh0, top, base) in self.hills:
            dx, dz = x - cx, z - cz
            d2 = dx * dx + dz * dz
            if d2 < r * r:
                hh = base + hh0 * min(1.0, (r - math.sqrt(d2)) / (r - top))
                if hh > h: h = hh
        return h

    def onRunway(self, x, z):
        for (cx, cz, hdg, ln, wd) in self.runways:
            dx, dz = x - cx, z - cz
            s = dx * math.cos(hdg) + dz * math.sin(hdg)
            y = -dx * math.sin(hdg) + dz * math.cos(hdg)
            if abs(s) < ln / 2 + 5 and abs(y) < wd / 2 + 3: return True
        return False

    def wind(self, x, y, z, t):
        k = 1 + self.gust * (0.6 * math.sin(0.7 * t) + 0.4 * math.sin(1.9 * t + 1))
        wy = 0.0
        for (cx, cz, r, up, top) in self.thermals:
            dx, dz = x - cx, z - cz
            d2 = dx * dx + dz * dz
            if d2 < r * r and y < top: wy += up * (1 - d2 / (r * r))
        return (self.windX * k, wy, self.windZ * k)


class Controls:
    def __init__(self):
        self.pitch = 0.0   # + = nose up
        self.roll = 0.0    # + = to the right
        self.yaw = 0.0     # + = nose to the right
        self.thr = 0.0
        self.brake = False  # wheel brakes and air brakes
        self.flaps = False
        self.rocket = False
        self.gear = True    # folding wheels out (an AUTO COCKPIT does not ask)


# ---------------------------------------------------------------------------- the plane
class Plane:
    def __init__(self, design, world):
        self.world = world
        self.typ, self.row, self.col, self.alive, self.flr = [], [], [], [], []
        for l, layer in enumerate(parse(design)):
            for r in range(GH):
                for c in range(GW):
                    if layer[r][c] and not (l >= 2 and is_under(layer[r][c])):
                        self.flr.append(l - 1 if l >= 2 else 0)
                        self.typ.append(layer[r][c]); self.row.append(r); self.col.append(c); self.alive.append(True)
        self.n = len(self.typ)
        self.px = [4.0 - r for r in self.row]
        self.pz = [c - 3.0 for c in self.col]
        self.py = [0.0] * self.n
        for i in range(self.n):
            k = kind_of(self.typ[i])
            self.py[i] = {K_WHEEL: -0.8, K_FLOAT: -0.9, K_BAY: -0.5, K_CARGO: -0.7, K_FIN: 0.6}.get(k, 0.0) + self.flr[i] * FLOOR_H
        self.gear = 1.0        # folding wheels: 1 = out
        self.flooded = [False] * self.n
        self.rocketT = [ROCKET_TIME] * self.n
        self.touch = [False] * (self.n * 3)   # was this contact point on the ground a step ago?
        self.p = [0.0, 0.0, 0.0]
        self.v = [0.0, 0.0, 0.0]
        self.q = [1.0, 0.0, 0.0, 0.0]
        self.w = [0.0, 0.0, 0.0]
        self.R = [[1, 0, 0], [0, 1, 0], [0, 0, 1]]
        self.t = 0.0
        self.pw = self.spool = 0.0
        self.de = self.da = self.dr = self.flap = self.trim = self.brk = 0.0
        self.rocketOn = False
        self.bombs = 0
        self.crashed = False
        self.wetT = 0.0
        self.onGround = self.onWater = False
        self.stall = 0.0
        self.gload = 1.0
        self.airspeed = 0.0
        self.lost = []          # parts that broke off in the last step (for the picture and the log)
        self.dirty = False
        self.fuelMax = 0.0
        self.tailSet = 0.0
        self.area = 0.0
        self.liftMax = 0.0
        self.structure()
        self.fuel = self.fuelMax
        self.bombs = self.nBays * BAY_BOMBS
        self.massProps()

    # which parts are still joined to the cockpit, and everything that depends on the shape
    def structure(self):
        n = self.n
        grid = [[[-1] * GW for _ in range(GH)] for _ in range(FLOORS)]
        cock = -1
        for i in range(n):
            if self.alive[i] and not is_under(self.typ[i]):
                grid[self.flr[i]][self.row[i]][self.col[i]] = i
                if kind_of(self.typ[i]) == K_COCKPIT and cock < 0: cock = i
        seen = [False] * n
        if cock >= 0:
            stack = [cock]
            seen[cock] = True
            while stack:
                i = stack.pop()
                for df, dr, dc in ((0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1), (1, 0, 0), (-1, 0, 0)):
                    f, r, c = self.flr[i] + df, self.row[i] + dr, self.col[i] + dc
                    if 0 <= f < FLOORS and 0 <= r < GH and 0 <= c < GW and grid[f][r][c] >= 0 and not seen[grid[f][r][c]]:
                        seen[grid[f][r][c]] = True
                        stack.append(grid[f][r][c])
        for i in range(n):
            if not self.alive[i]: continue
            if is_under(self.typ[i]):
                j = grid[0][self.row[i]][self.col[i]]
                ok = j >= 0 and seen[j]
            else:
                ok = seen[i]
            if not ok:
                self.alive[i] = False
                self.lost.append(i)
                g = grid[self.flr[i]]
                if g[self.row[i]][self.col[i]] == i: g[self.row[i]][self.col[i]] = -1
        self.cock = cock if cock >= 0 and self.alive[cock] else -1
        self.autoGear = self.cock >= 0 and PARTS[self.typ[cock]][11] == 1
        if self.cock < 0: self.crashed = True
        self.grid = grid

        def free(f, r, c): return not (0 <= f < FLOORS and 0 <= r < GH and 0 <= c < GW) or grid[f][r][c] < 0

        # drag of every part: only the faces that are in the wind count
        self.dx, self.dy, self.dz = [0.0] * n, [0.0] * n, [0.0] * n
        self.clear = [1.0] * n     # engines: 1 = breathes freely, 0.25 = blocked
        zmin, zmax, area = 9, -9, 0.0
        self.nWheels = self.nFloats = self.nBays = self.nEngines = self.nCargo = 0
        self.hasGyro = False
        self.fuelMax = 0.0
        self.propRow = [[99] * GW for _ in range(FLOORS)]   # the propeller furthest forward in every column: its wash blows on what is behind
        wingFloor = [False] * FLOORS
        self.nSmoke = 0
        steer, far = -1, -1.0
        for i in range(n):
            if not self.alive[i]: continue
            t = self.typ[i]; k = kind_of(t); r, c, f = self.row[i], self.col[i], self.flr[i]; ctrl = PARTS[t][11]
            front, back = free(f, r - 1, c), free(f, r + 1, c)
            sides = (1 if free(f, r, c - 1) else 0) + (1 if free(f, r, c + 1) else 0)
            if k == K_COCKPIT: a = (0.10, 0.06, 0.9, 0.25); self.fuelMax += FUEL_COCKPIT
            elif k == K_BODY: a = (0.05, 0.10, 0.6, 0.15) if ctrl == 1 else (0.22, 0.10, 1.0, 0.25) if t == LETTER["B"] else (0.08, 0.03, 0.3, 0.08)
            elif k == K_TANK: a = (0.22, 0.10, 1.0, 0.25); self.fuelMax += FUEL_TANK * PARTS[t][13]
            elif k == K_GYRO: a = (0.15, 0.08, 0.8, 0.2); self.hasGyro = True
            elif k == K_BRAKE: a = (0.03, 0.02, 0.3, 0.05)
            elif k == K_SMOKE: a = (0.03, 0.02, 0.2, 0.05); self.nSmoke += 1
            elif k == K_PROP: a = (0.06, 0.08, 0.6, 0.12); self.clear[i] = 1.0 if (back if ctrl == 1 else front) else 0.25
            elif k == K_JET: a = (0.10, 0.05, 0.6, 0.12); self.clear[i] = 1.0 if back else 0.25
            elif k == K_ROCKET: a = (0.06, 0.04, 0.5, 0.12); self.clear[i] = 1.0 if back else 0.25
            else: a = (0, 0, 0, 0.01)
            if is_under(t):
                if k == K_WHEEL: self.dx[i], self.dy[i], self.dz[i] = (0.11 if ctrl == 3 else 0.07), 0.1, 0.1; self.nWheels += 1
                elif k == K_FLOAT:
                    self.dx[i], self.dy[i], self.dz[i] = (0.12 if ctrl == 1 else 0.10), 0.5, 0.3; self.nFloats += 1
                    if ctrl == 1: self.nWheels += 2
                elif k == K_BAY: self.dx[i], self.dy[i], self.dz[i] = 0.05, 0.0, 0.05; self.nBays += 1
                else: self.dx[i], self.dy[i], self.dz[i] = 0.20, 0.0, 0.3; self.nCargo += 1
            else:
                self.dx[i] = (a[0] if front else 0) + (a[1] if back else 0)
                self.dy[i] = a[2] if free(f - 1, r, c) and free(f + 1, r, c) else 0.5 * a[2]   # a part on top of another shares its face
                self.dz[i] = a[3] * sides
            if k in (K_PROP, K_JET, K_ROCKET): self.nEngines += 1
            if k == K_PROP and ctrl == 0 and r < self.propRow[f][c]: self.propRow[f][c] = r
            if k == K_WING:
                zmin = min(zmin, c - 3); zmax = max(zmax, c - 3); area += PARTS[t][5]
                wingFloor[f] = True
            if k == K_WHEEL:
                d = abs(self.px[i] - 1.5)
                if d > far: far, steer = d, i
        self.steer = steer
        self.area = area
        self.span = (zmax - zmin + 1) if area > 0 else 1.0
        sa = self.span * (1 + BIPLANE * max(0, sum(wingFloor) - 1))
        ar = clamp(sa * sa / area, 1.5, 10.0) if area > 0 else 1.5
        self.slope = 2 * math.pi * ar / (ar + 2)
        self.kInd = 1 / (math.pi * WING_E * ar)
        self.bombs = min(self.bombs, self.nBays * BAY_BOMBS)
        # the most lift the wings can give (as wing area times lift number): try every angle, but stop
        # when the ailerons stall, because a plane that cannot be held level is not flying any more
        best, a, stop = 0.0, 0.05, False
        while a < 0.6 and not stop:
            tot = 0.0
            for i in range(n):
                if not self.alive[i]: continue
                part = PARTS[self.typ[i]]
                if part[2] != K_WING: continue
                ae = a + INCIDENCE - WASHOUT * abs(self.pz[i])
                lin = part[6] + self.slope * part[12] * ae
                tt = clamp((ae - part[7] * 0.0174533) / (part[8] * 0.0174533), 0.0, 1.0)
                sig = 1 - tt * tt * (3 - 2 * tt)
                tot += part[5] * (sig * lin + (1 - sig) * 1.1 * math.sin(2 * ae))
                if part[11] == 1 and tt > 0.25: stop = True
            if tot > best: best = tot
            a += 0.01
        self.liftMax = best

    def massProps(self):
        n = self.n
        m = 0.0; cx = cy = cz = 0.0
        mass = [0.0] * n
        bombs = self.bombs
        for i in range(n):
            if not self.alive[i]: continue
            k = kind_of(self.typ[i])
            mi = PARTS[self.typ[i]][3]
            if self.fuelMax > 0:
                if k == K_COCKPIT: mi += self.fuel * FUEL_COCKPIT / self.fuelMax
                if k == K_TANK: mi += self.fuel * FUEL_TANK * PARTS[self.typ[i]][13] / self.fuelMax
            if k == K_BAY and bombs > 0:
                nb = min(bombs, BAY_BOMBS)
                mi += BOMB_KG * nb; bombs -= nb
            mass[i] = mi
            m += mi; cx += mi * self.px[i]; cy += mi * self.py[i]; cz += mi * self.pz[i]
        if m <= 0: m = 1.0
        cx /= m; cy /= m; cz /= m
        self.mass = m
        self.com = (cx, cy, cz)
        ixx = iyy = izz = ixy = ixz = iyz = 0.0
        for i in range(n):
            if not self.alive[i]: continue
            x, y, z, mi = self.px[i] - cx, self.py[i] - cy, self.pz[i] - cz, mass[i]
            own = mi / 6
            ixx += mi * (y * y + z * z) + own; iyy += mi * (x * x + z * z) + own; izz += mi * (x * x + y * y) + own
            ixy -= mi * x * y; ixz -= mi * x * z; iyz -= mi * y * z
        self.I = [[ixx, ixy, ixz], [ixy, iyy, iyz], [ixz, iyz, izz]]
        a, b, c, d, e, f = ixx, ixy, ixz, iyy, iyz, izz
        det = a * (d * f - e * e) - b * (b * f - e * c) + c * (b * e - d * c)
        self.Iinv = [[(d * f - e * e) / det, (c * e - b * f) / det, (b * e - c * d) / det],
                     [(c * e - b * f) / det, (a * f - c * c) / det, (b * c - a * e) / det],
                     [(b * e - c * d) / det, (b * c - a * e) / det, (a * d - b * b) / det]]
        self.fuelAt = self.fuel
        # The mechanic sets the tail plane for you: at TRIM_SPEED the lift of the wings and of the tail
        # balance about the centre of weight. (A plane with no tail plane cannot be set.)
        V = TRIM_SPEED * self.stallSpeed()
        need = m * G / (0.5 * RHO0 * V * V)
        Sa = S0 = St = 0.0
        for i in range(n):
            if not self.alive[i]: continue
            part = PARTS[self.typ[i]]
            if part[2] == K_WING:
                sl = self.slope * part[12]
                Sa += part[5] * sl
                S0 += part[5] * (part[6] + sl * (INCIDENCE - WASHOUT * abs(self.pz[i])))
            elif part[2] == K_TAIL: St += part[5] * 3.2
        al = (need - S0) / (Sa + St) if Sa + St > 0 else 0.0
        Mw = Mt = den = 0.0
        for i in range(n):
            if not self.alive[i]: continue
            part = PARTS[self.typ[i]]
            r = self.px[i] - cx
            if part[2] == K_WING:
                sl = self.slope * part[12]
                Mw += part[5] * (part[6] + sl * (al + INCIDENCE - WASHOUT * abs(self.pz[i]))) * r
            elif part[2] == K_TAIL:
                Mt += part[5] * 3.2 * al * r
                den += part[5] * 3.2 * abs(r)
        self.tailSet = clamp(-(Mw + Mt) / den, -0.1, 0.3) if den > 0.01 else 0.0
        nw = max(1, self.nWheels)
        self.kWheel = m * G / (0.12 * nw) * 1.5      # springs fit the weight, so every plane sits about as deep
        self.cWheel = 1.0 * math.sqrt(self.kWheel * m / nw)
        self.kHull = m * G / 0.04
        self.cHull = 0.5 * math.sqrt(self.kHull * m)

    def stallSpeed(self):
        if self.liftMax <= 0: return 999.0
        return math.sqrt(2 * self.mass * G / (RHO0 * self.liftMax))

    def lowest(self):
        y = -0.5
        for i in range(self.n):
            if not self.alive[i]: continue
            k = kind_of(self.typ[i])
            if k == K_WHEEL:
                if PARTS[self.typ[i]][11] != 1 or self.gear > 0.5: y = min(y, -1.2)
            elif k == K_FLOAT: y = min(y, FLOAT_WHEEL_Y if PARTS[self.typ[i]][11] == 1 and self.gear > 0.5 else -1.25)
            elif k in (K_BAY, K_CARGO): y = min(y, -1.0)
        return y

    def place(self, x, y, z, heading, speed=0.0):
        self.p = [x, y, z]
        self.q = [math.cos(-heading / 2), 0.0, math.sin(-heading / 2), 0.0]
        self.setR()
        self.v = [math.cos(heading) * speed, 0.0, math.sin(heading) * speed]
        self.w = [0.0, 0.0, 0.0]

    def placeOnGround(self, x, z, heading):
        g = self.world.ground(x, z)
        self.gear = 1.0 if g > 0 else 0.0
        self.place(x, g - self.lowest() + self.com[1] + 0.02, z, heading)

    def setR(self):
        w, x, y, z = self.q
        self.R = [[1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y)],
                  [2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x)],
                  [2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)]]

    def gearWanted(self, gnd):
        """should the folding wheels be out here? Low over land yes, over water and higher up no"""
        return gnd > 0 and self.p[1] - gnd < GEAR_H

    def pitch(self): return math.asin(clamp(self.R[1][0], -1, 1))
    def heading(self): return math.atan2(self.R[2][0], self.R[0][0])
    def bank(self): return math.atan2(-self.R[1][2], self.R[1][1])

    def breakPart(self, i):
        if not self.alive[i]: return
        self.alive[i] = False
        self.lost.append(i)
        self.dirty = True
        if i == self.cock: self.crashed = True

    def dropBomb(self):
        """lets one catomb go; returns its place and speed, or None"""
        if self.bombs <= 0: return None
        self.bombs -= 1
        self.massProps()
        R = self.R
        return ([self.p[0] - R[0][1], self.p[1] - R[1][1], self.p[2] - R[2][1]], list(self.v))

    # ---- one step of dt seconds
    def step(self, c, dt=DT):
        R = self.R; world = self.world
        com = self.com
        self.t += dt
        if abs(self.fuel - self.fuelAt) > 2.0: self.massProps()
        rho = RHO0 * math.exp(-self.p[1] / 8000.0)
        wind = world.wind(self.p[0], self.p[1], self.p[2], self.t)
        ax, ay, az = self.v[0] - wind[0], self.v[1] - wind[1], self.v[2] - wind[2]
        vb = (R[0][0] * ax + R[1][0] * ay + R[2][0] * az, R[0][1] * ax + R[1][1] * ay + R[2][1] * az,
              R[0][2] * ax + R[1][2] * ay + R[2][2] * az)
        speed = math.sqrt(vb[0] * vb[0] + vb[1] * vb[1] + vb[2] * vb[2])
        self.airspeed = speed
        wx, wy, wz = self.w

        # the stick: the surfaces follow it, and move less at speed so that the wings stay on
        pitch, roll = c.pitch, c.roll
        if self.hasGyro:  # the gyro steadies the plane, and levels the wings when the stick is let go
            pitch -= 0.3 * wz
            if abs(c.roll) < 0.05: roll = clamp(-1.5 * self.bank() - 0.5 * wx, -1, 1)
            else: roll -= 0.2 * wx
        yaw = clamp(c.yaw + roll * (1.0 if self.onGround else 0.3), -1, 1)
        rate = 5 * dt
        self.de += clamp(clamp(pitch, -1, 1) - self.de, -rate, rate)
        self.da += clamp(clamp(roll, -1, 1) - self.da, -rate, rate)
        self.dr += clamp(yaw - self.dr, -rate, rate)
        self.flap += clamp((1.0 if c.flaps else 0.0) - self.flap, -0.7 * dt, 0.7 * dt)
        self.brk += clamp((1.0 if c.brake else 0.0) - self.brk, -3 * dt, 3 * dt)
        feelE = clamp((38.0 / max(speed, 1.0)) ** 2, 0.12, 1.0)
        feelA = clamp(45.0 / max(speed, 1.0), 0.2, 1.0)
        self.trim = clamp(self.trim + c.pitch * TRIM_RATE * max(feelE, 0.3) * dt, TRIM_LO - self.tailSet, TRIM_HI - self.tailSet)

        F = [0.0, 0.0, 0.0]   # in body axes
        T = [0.0, 0.0, 0.0]

        # engines
        want = c.thr if self.fuel > 0 else 0.0
        self.pw += clamp(want - self.pw, -1.2 * dt, 1.2 * dt)
        self.spool += clamp(want - self.spool, -0.45 * dt, 0.45 * dt)
        if c.rocket: self.rocketOn = True
        wash = [[0.0] * GW for _ in range(FLOORS)]
        burn = 0.0
        self.thrust = 0.0
        for i in range(self.n):
            if not self.alive[i] or self.flooded[i]: continue
            k = kind_of(self.typ[i])
            if k == K_PROP:
                push = self.pw * PROP_PUSH * PARTS[self.typ[i]][13] * clamp(1 - vb[0] / PROP_VMAX, 0.0, 1.15) * rho / RHO0 * self.clear[i]
                burn += self.pw * PROP_BURN * PARTS[self.typ[i]][13] * rho / RHO0
                T[0] += -(1.0 if self.col[i] >= 3 else -1.0) * PROP_TWIST * push   # the engine twists the plane the other way
                if self.row[i] == self.propRow[self.flr[i]][self.col[i]] and PARTS[self.typ[i]][11] == 0:
                    wash[self.flr[i]][self.col[i]] = PROP_WASH * (math.sqrt(vb[0] * vb[0] + push / rho) - abs(vb[0]))
            elif k == K_JET:
                push = self.spool * JET_PUSH * PARTS[self.typ[i]][13] * rho / RHO0 * self.clear[i]
                burn += self.spool * JET_BURN * PARTS[self.typ[i]][13] * rho / RHO0
            elif k == K_ROCKET:
                if not self.rocketOn or self.rocketT[i] <= 0: continue
                self.rocketT[i] -= dt
                push = ROCKET_PUSH * PARTS[self.typ[i]][13] * self.clear[i]
            else: continue
            self.thrust += push
            F[0] += push
            T[1] += (self.pz[i] - com[2]) * push
            T[2] -= (self.py[i] - com[1]) * push
        self.fuel = max(0.0, self.fuel - burn * dt)

        # how high above the ground: near it the wings have less drag
        gnd = world.ground(self.p[0], self.p[2])
        hg = max(0.0, self.p[1] - gnd) / self.span
        ge = (16 * hg) ** 2
        ge = max(0.35, ge / (1 + ge))
        # the folding wheels move. On land they can only come out, when the plane stands
        out = self.gearWanted(gnd) if self.autoGear else c.gear
        if not self.onGround or (out and self.v[0] ** 2 + self.v[1] ** 2 + self.v[2] ** 2 < 4):
            self.gear += clamp((1.0 if out else 0.0) - self.gear, -GEAR_RATE * dt, GEAR_RATE * dt)

        cd_, sd_ = math.cos(DIHEDRAL), math.sin(DIHEDRAL)
        snapped = False
        nStall = nWing = 0
        lift = 0.0
        for i in range(self.n):
            if not self.alive[i]: continue
            t = self.typ[i]
            part = PARTS[t]
            k = part[2]
            rx, ry, rz = self.px[i] - com[0], self.py[i] - com[1], self.pz[i] - com[2]
            lx = vb[0] + wy * rz - wz * ry
            ly = vb[1] + wz * rx - wx * rz
            lz = vb[2] + wx * ry - wy * rx
            # plain drag of the part
            q = 0.5 * rho
            dxx = self.dx[i] + (1.3 * self.brk if k == K_BRAKE else 0.0)
            if k == K_WHEEL and part[11] == 1: dxx *= GEAR_IN + (1 - GEAR_IN) * self.gear
            fx = -q * dxx * abs(lx) * lx; fy = -q * self.dy[i] * abs(ly) * ly; fz = -q * self.dz[i] * abs(lz) * lz
            S = part[5]
            if S > 0:
                if self.row[i] > self.propRow[self.flr[i]][self.col[i]]: lx += wash[self.flr[i]][self.col[i]]
                cl0, stall, soft, cd0 = part[6], part[7] * 0.0174533, part[8] * 0.0174533, part[9]
                if k == K_WING:
                    sg = 1.0 if self.pz[i] > 0 else (-1.0 if self.pz[i] < 0 else 0.0)
                    ny, nz = (cd_, -sg * sd_) if sg else (1.0, 0.0)
                    vn = ly * ny + lz * nz
                    da = INCIDENCE - WASHOUT * abs(self.pz[i])   # the tips are twisted down: the middle stalls first
                    if part[11] == 1: da -= self.da * sg * 0.12 * feelA
                    if part[11] == 2: cl0 += 0.55 * self.flap; cd0 += 0.045 * self.flap
                    slope, ki = self.slope * part[12], self.kInd * ge
                elif k == K_TAIL:
                    ny, nz = 1.0, 0.0
                    vn = ly
                    da = -(self.de * ELEVATOR * feelE + self.tailSet + self.trim) * (1.0 if rx < 0 else -1.0)
                    slope, ki = 3.2, 0.10
                else:  # the fin stands upright
                    ny, nz = 0.0, 1.0
                    vn = lz
                    da = -self.dr * (1.0 if rx < 0 else -1.0) * 0.18 * feelA
                    slope, ki = 3.0, 0.10
                V2 = lx * lx + vn * vn
                if V2 > 0.01:
                    ae = math.atan2(-vn, lx) + da
                    lin = cl0 + slope * ae
                    tt = clamp((abs(ae) - stall) / soft, 0.0, 1.0)
                    sig = 1 - tt * tt * (3 - 2 * tt)
                    sa = math.sin(ae)
                    CL = sig * lin + (1 - sig) * 1.1 * math.sin(2 * ae)
                    CD = cd0 + sig * ki * lin * lin + (1 - sig) * 1.8 * sa * sa
                    qS = q * V2 * S
                    iv = 1 / math.sqrt(V2)
                    L, D = qS * CL, qS * CD
                    ax_ = (-L * vn - D * lx) * iv
                    an = (L * lx - D * vn) * iv
                    if ax_ * ax_ + an * an > part[10] * part[10]:
                        self.breakPart(i); snapped = True
                        continue
                    fx += ax_; fy += an * ny; fz += an * nz
                    if k == K_WING:
                        nWing += 1; lift += an
                        if tt > 0.5: nStall += 1
            F[0] += fx; F[1] += fy; F[2] += fz
            T[0] += ry * fz - rz * fy; T[1] += rz * fx - rx * fz; T[2] += rx * fy - ry * fx
        self.stall = nStall / nWing if nWing else 0.0
        self.gload = lift / (self.mass * G)

        # to world axes, add the weight
        Fw = [R[0][0] * F[0] + R[0][1] * F[1] + R[0][2] * F[2],
              R[1][0] * F[0] + R[1][1] * F[1] + R[1][2] * F[2] - self.mass * G,
              R[2][0] * F[0] + R[2][1] * F[1] + R[2][2] * F[2]]

        # ground and water
        self.onGround = self.onWater = False
        if self.p[1] - gnd < 14 or self.p[1] < 14:
            self.contacts(c, Fw, T, dt)
        if self.cock >= 0:
            i = self.cock
            cy_ = self.p[1] + R[1][0] * (self.px[i] - com[0]) + R[1][1] * (self.py[i] - com[1]) + R[1][2] * (self.pz[i] - com[2])
            # (a plane without floats that lies still in the sea is lost, also when its cockpit is high up and dry)
            lies = not self.onWater and not self.onGround and self.p[1] < 3 and self.v[0] ** 2 + self.v[1] ** 2 + self.v[2] ** 2 < 9
            if (cy_ < -0.3 or lies) and gnd <= 0: self.wetT += dt
            else: self.wetT = 0.0

        # move
        m = self.mass
        self.v[0] += Fw[0] / m * dt; self.v[1] += Fw[1] / m * dt; self.v[2] += Fw[2] / m * dt
        self.p[0] += self.v[0] * dt; self.p[1] += self.v[1] * dt; self.p[2] += self.v[2] * dt
        I = self.I
        Iw = (I[0][0] * wx + I[0][1] * wy + I[0][2] * wz, I[1][0] * wx + I[1][1] * wy + I[1][2] * wz,
              I[2][0] * wx + I[2][1] * wy + I[2][2] * wz)
        g0 = T[0] - (wy * Iw[2] - wz * Iw[1]); g1 = T[1] - (wz * Iw[0] - wx * Iw[2]); g2 = T[2] - (wx * Iw[1] - wy * Iw[0])
        J = self.Iinv
        wx += (J[0][0] * g0 + J[0][1] * g1 + J[0][2] * g2) * dt
        wy += (J[1][0] * g0 + J[1][1] * g1 + J[1][2] * g2) * dt
        wz += (J[2][0] * g0 + J[2][1] * g1 + J[2][2] * g2) * dt
        wl = wx * wx + wy * wy + wz * wz
        if wl > 400: s = 20 / math.sqrt(wl); wx *= s; wy *= s; wz *= s   # nothing spins faster than this
        self.w = [wx, wy, wz]
        qw, qx, qy, qz = self.q
        h = 0.5 * dt
        nw_ = qw + h * (-qx * wx - qy * wy - qz * wz)
        nx = qx + h * (qw * wx + qy * wz - qz * wy)
        ny_ = qy + h * (qw * wy + qz * wx - qx * wz)
        nz_ = qz + h * (qw * wz + qx * wy - qy * wx)
        l = 1 / math.sqrt(nw_ * nw_ + nx * nx + ny_ * ny_ + nz_ * nz_)
        self.q = [nw_ * l, nx * l, ny_ * l, nz_ * l]
        self.setR()
        if self.dirty:  # something broke off: what is left is a new, lighter plane
            self.dirty = False
            self.structure()
            if not self.crashed: self.massProps()

    # one contact point: at (x, y, z) of the body, belonging to part i
    def point(self, slot, i, bx, by, bz, kind, c, Fw, T, dt):
        R = self.R; com = self.com; world = self.world
        rx, ry, rz = bx - com[0], by - com[1], bz - com[2]
        X = self.p[0] + R[0][0] * rx + R[0][1] * ry + R[0][2] * rz
        Y = self.p[1] + R[1][0] * rx + R[1][1] * ry + R[1][2] * rz
        Z = self.p[2] + R[2][0] * rx + R[2][1] * ry + R[2][2] * rz
        g = world.ground(X, Z)
        was = self.touch[slot]
        if Y >= g: self.touch[slot] = False; return
        wx, wy, wz = self.w
        ux, uy, uz = wy * rz - wz * ry, wz * rx - wx * rz, wx * ry - wy * rx
        vx = self.v[0] + R[0][0] * ux + R[0][1] * uy + R[0][2] * uz
        vy = self.v[1] + R[1][0] * ux + R[1][1] * uy + R[1][2] * uz
        vz = self.v[2] + R[2][0] * ux + R[2][1] * uy + R[2][2] * uz
        k = kind_of(self.typ[i])
        self.touch[slot] = True
        fx = fy = fz = 0.0
        if g <= 0.0:  # ---- water
            sub = clamp(-Y / 0.6, 0.0, 1.0)
            sp = math.sqrt(vx * vx + vy * vy + vz * vz)
            if not was and -vy > BREAK[k] * (1.6 if k == K_FLOAT else 2.0): self.breakPart(i); return
            if kind == 2 or k == K_FLOAT:  # a float: it carries, and it slides well forwards but not sideways
                self.onWater = True
                fwx, fwz = R[0][0], R[2][0]
                l = math.sqrt(fwx * fwx + fwz * fwz) + 1e-6
                fwx /= l; fwz /= l
                vf = vx * fwx + vz * fwz
                vs = -vx * fwz + vz * fwx
                fy = sub * (FLOAT_LIFT + FLOAT_PLANE * vf * vf) - sub * 1500.0 * vy   # at speed it rides up on the water
                ff = -sub * (3.0 * abs(vf) + 60.0) * vf * (6.0 if kind == 1 else 1.0)   # wheels that are out plough the water
                fs = -sub * 3000.0 * vs
                if bx < com[0]: fs -= sub * self.dr * 300.0 * vf   # little rudders on the back of the floats
                fx = ff * fwx - fs * fwz; fz = ff * fwz + fs * fwx
            elif kind == 1:  # a wheel in the water
                fx, fy, fz = -sub * 40 * sp * vx, -sub * 40 * sp * vy, -sub * 40 * sp * vz
            else:  # anything else digs in
                if k in (K_PROP, K_JET, K_ROCKET) and sub > 0.5: self.flooded[i] = True
                dg = 150.0
                fx, fy, fz = -sub * dg * sp * vx, sub * 300.0 - sub * dg * sp * vy, -sub * dg * sp * vz
        else:  # ---- land
            nx, ny, nz = 0.0, 1.0, 0.0
            sx = world.ground(X + 1, Z) - world.ground(X - 1, Z)
            sz = world.ground(X, Z + 1) - world.ground(X, Z - 1)
            if sx or sz:
                nx, nz = -sx / 2, -sz / 2
                l = 1 / math.sqrt(nx * nx + 1 + nz * nz)
                nx *= l; ny = l; nz *= l
            vn = vx * nx + vy * ny + vz * nz
            tx, ty, tz = vx - vn * nx, vy - vn * ny, vz - vn * nz
            ts = math.sqrt(tx * tx + ty * ty + tz * tz)
            big = k == K_WHEEL and PARTS[self.typ[i]][11] == 3
            if not was and -vn > BREAK[k] * (0.3 if kind == 3 else BIG_BREAK if big else 1.0): self.breakPart(i); return
            if kind != 1 and ts > 45: self.breakPart(i); return   # dragged along the ground far too fast
            if kind == 3 and self.pw > 0.1: self.breakPart(i); return  # a turning propeller hit the ground
            d = (g - Y) * ny
            self.onGround = True
            if kind == 1:  # a wheel rolls forwards and grips sideways
                N = max(0.0, self.kWheel * d - self.cWheel * vn)
                s = 0.0
                if i == self.steer: s = self.dr * 0.35 * (1.0 if bx > com[0] else -1.0)
                elif self.steer < 0 and k == K_FLOAT and bx > com[0]: s = self.dr * 0.35   # only wheel floats: their front wheels steer
                cs, sn = math.cos(s), math.sin(s)
                ax, ay, az = R[0][0] * cs + R[0][2] * sn, R[1][0] * cs + R[1][2] * sn, R[2][0] * cs + R[2][2] * sn
                an = ax * nx + ay * ny + az * nz
                ax -= an * nx; ay -= an * ny; az -= an * nz
                l = 1 / (math.sqrt(ax * ax + ay * ay + az * az) + 1e-6)
                ax *= l; ay *= l; az *= l
                vl = tx * ax + ty * ay + tz * az
                sx_, sy_, sz_ = tx - vl * ax, ty - vl * ay, tz - vl * az
                vs = math.sqrt(sx_ * sx_ + sy_ * sy_ + sz_ * sz_)
                mu = (ROLL_RUNWAY if world.onRunway(X, Z) else ROLL_BIG if big else ROLL_GRASS) + WHEEL_BRAKE * self.brk
                fl = -mu * N * vl / (abs(vl) + 0.3)
                fs = -0.8 * N / (vs + 0.3)
                fx = N * nx + fl * ax + fs * sx_; fy = N * ny + fl * ay + fs * sy_; fz = N * nz + fl * az + fs * sz_
            else:
                N = max(0.0, self.kHull * d - self.cHull * vn)
                mu = 0.5
                fr = -mu * N / (ts + 0.5)
                fx = N * nx + fr * tx; fy = N * ny + fr * ty; fz = N * nz + fr * tz
        Fw[0] += fx; Fw[1] += fy; Fw[2] += fz
        bxf = R[0][0] * fx + R[1][0] * fy + R[2][0] * fz
        byf = R[0][1] * fx + R[1][1] * fy + R[2][1] * fz
        bzf = R[0][2] * fx + R[1][2] * fy + R[2][2] * fz
        T[0] += ry * bzf - rz * byf; T[1] += rz * bxf - rx * bzf; T[2] += rx * byf - ry * bxf

    def contacts(self, c, Fw, T, dt):
        down = clamp(2 * self.gear - 1, 0.0, 1.0)   # folding wheels slide out: they must not jump into the ground
        for i in range(self.n):
            if not self.alive[i]: continue
            k = kind_of(self.typ[i])
            x, z = self.px[i], self.pz[i]
            s = i * 3
            ctrl = PARTS[self.typ[i]][11]
            if k == K_WHEEL:
                if ctrl != 1 or self.gear > 0.5: self.point(s, i, x, -1.2 + 0.7 * (1 - down) if ctrl == 1 else -1.2, z, 1, c, Fw, T, dt)
            elif k == K_FLOAT and ctrl == 1 and self.gear > 0.5:   # on land a WHEEL FLOAT rolls
                wy = FLOAT_WHEEL_Y + (-1.25 - FLOAT_WHEEL_Y) * (1 - down)
                self.point(s, i, x + FLOAT_FRONT, wy, z, 1, c, Fw, T, dt)
                if self.alive[i]: self.point(s + 1, i, x - FLOAT_BACK, wy, z, 1, c, Fw, T, dt)
            elif k == K_FLOAT:
                self.point(s, i, x + FLOAT_FRONT, -1.25, z, 2, c, Fw, T, dt)
                if self.alive[i]: self.point(s + 1, i, x - FLOAT_BACK, -1.25, z, 2, c, Fw, T, dt)
            elif k in (K_BAY, K_CARGO): self.point(s, i, x, -1.0, z, 0, c, Fw, T, dt)
            else:
                f, r, cc = self.flr[i], self.row[i], self.col[i]
                h = f * FLOOR_H
                if f == 0 or self.grid[f - 1][r][cc] < 0: self.point(s, i, x, h - 0.5, z, 0, c, Fw, T, dt)
                if self.alive[i] and (f == FLOORS - 1 or self.grid[f + 1][r][cc] < 0):
                    self.point(s + 1, i, x, h + (1.5 if k == K_FIN else 0.5), z, 0, c, Fw, T, dt)
                if k == K_PROP and self.alive[i]: self.point(s + 2, i, x + (-0.5 if ctrl == 1 else 0.5), h - 0.85, z, 3, c, Fw, T, dt)


# ---------------------------------------------------------------------------- catombs
def bombStep(p, v, dt):
    sp = math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])
    k = 0.004 * sp
    v[0] -= v[0] * k * dt; v[1] -= (v[1] * k + G) * dt; v[2] -= v[2] * k * dt
    p[0] += v[0] * dt; p[1] += v[1] * dt; p[2] += v[2] * dt


def bombFall(world, p, v):
    """where and when a catomb let go now would land"""
    p, v = list(p), list(v)
    t = 0.0
    while p[1] > world.ground(p[0], p[2]) and t < 30:
        bombStep(p, v, 0.05)
        t += 0.05
    return p[0], p[2], t


def balance(pl):
    """centre of weight, centre of lift (where the plane is neither nose nor tail heavy), and the main wheels"""
    num = den = 0.0
    for i in range(pl.n):
        if not pl.alive[i]: continue
        part = PARTS[pl.typ[i]]
        if part[2] == K_WING: a = part[5] * pl.slope * part[12]
        elif part[2] == K_TAIL: a = part[5] * 3.2
        else: continue
        num += a * pl.px[i]; den += a
    lift = num / den if den else 0.0
    wheels = sorted(set(pl.px[i] for i in range(pl.n) if pl.alive[i] and kind_of(pl.typ[i]) == K_WHEEL))
    return pl.com[0], lift, wheels
