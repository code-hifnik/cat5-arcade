# A PC copy of the JUNK JALOPY physics (src/sim.h), for checking that a level can be finished.
# Keep it in step with Sim::step() when the physics changes.
import math

NAMES = ["NONE", "BLOCK", "WHEEL", "ENGINE", "SAIL", "FLOAT", "WING", "BALLOON", "ROCKET", "PROP", "MWHEEL",
         "ROTOR", "JET", "PADDLE", "GYRO", "SUB", "HOVER", "TRACK", "GOUP", "GODOWN", "GOLEFT", "GORIGHT",
         "TANK", "PUMP", "REACTOR", "COOLER", "ARMOR", "SHIELD", "TURRET", "FIXBOT", "SOLAR"]
for _i, _n in enumerate(NAMES):
    globals()["P_" + _n] = _i
N_PTYPES = len(NAMES)

# letters used to draw a vehicle in text
LETTER = {".": P_NONE, "B": P_BLOCK, "o": P_WHEEL, "E": P_ENGINE, "S": P_SAIL, "F": P_FLOAT, "W": P_WING,
          "Q": P_BALLOON, "R": P_ROCKET, "P": P_PROP, "M": P_MWHEEL, "T": P_ROTOR, "J": P_JET, "D": P_PADDLE,
          "G": P_GYRO, "U": P_SUB, "H": P_HOVER, "K": P_TRACK,
          "^": P_GOUP, "v": P_GODOWN, "<": P_GOLEFT, ">": P_GORIGHT,
          "f": P_TANK, "p": P_PUMP, "r": P_REACTOR, "c": P_COOLER, "a": P_ARMOR, "s": P_SHIELD,
          "t": P_TURRET, "b": P_FIXBOT, "u": P_SOLAR}

#            cost mass buoy
PARTS = [(0, 0.0, 0.0), (10, 1.0, 0.7), (15, 0.8, 0.5), (40, 2.0, 0.3), (25, 0.5, 0.2), (20, 0.6, 4.0),
         (30, 0.5, 0.3), (25, 0.2, 1.0), (35, 1.0, 0.4), (30, 0.8, 0.3), (30, 1.0, 0.5), (35, 0.8, 0.3),
         (60, 1.5, 0.3), (20, 0.9, 0.8), (30, 0.5, 0.3), (40, 1.1, 0.5), (38, 1.0, 0.5), (27, 1.5, 0.4),
         (25, 0.8, 0.3), (25, 0.8, 0.3), (25, 0.8, 0.3), (25, 0.8, 0.3),
         (15, 0.5, 0.3), (15, 0.4, 0.3), (30, 0.8, 0.3), (10, 0.3, 0.3), (20, 0.7, 0.3), (35, 0.6, 0.3),
         (30, 0.6, 0.3), (25, 0.5, 0.3), (20, 0.3, 0.3)]
COST = [p[0] for p in PARTS]
MASS = [p[1] for p in PARTS]
BUOY = [p[2] for p in PARTS]

GW, GH = 7, 5
CELL, SEG, GRAV = 16.0, 40.0, 300.0
ENGINE_F, VMAX = 1100.0, 170.0
WING_CL, WING_CN, WING_MAX, WING_DRAG, WING_STAB = 0.10, 0.02, 1500.0, 0.03, 8.0
SAIL_C, BALLOON_F, CEIL_Y = 0.03, 540.0, -330.0
PROP_F, PROP_VMAX, MOTOR_F, ROTOR_F = 600.0, 260.0, 500.0, 900.0
JET_F, JET_VMAX, PADDLE_K, GYRO_K, ROCKET_F, ROCKET_FUEL = 1200.0, 450.0, 0.6, 14.0, 1400.0, 3.0
WATER_Y, WATER_D, START_X, FALL_Y, SPACE_Y = 14.0, 1.5, 140.0, 700.0, -1500.0
# the new parts
SUB_F, SUB_DEPTH, SUB_DAMP, SUB_BUOY = 1500.0, 90.0, 6.0, 6.0
HOVER_F, HOVER_H, HOVER_DAMP = 1500.0, 30.0, 5.0
TRACK_GRIP = 2.5
ICE_TOP, ICE_BOT, ICE_GRIP = WATER_Y - 24, WATER_Y + 30, 0.3
# space (theme 3)
THRUST_F, THRUST_VMAX = 600.0, 190.0
LEVEL_K, LEVEL_D = 60.0, 14.0
HULL_BLOCK, HULL_PART, WALL_SLIP, WALL_DAMP = 170.0, 100.0, 0.3, 30.0
HOLE_CORE, LASER_W = 15.0, 3.0
HULL_ARMOR = 400.0
TANK_S, DRY_S, PUMP_FEED, POWER_FOR = 45.0, 5.0, 2.0, 3.0
HEAT_UP, HEAT_DOWN, COOLER_K, HOT_DOWN = 0.12, 0.03, 0.16, 0.15
SHIELD_S, SHIELD_UP, STORM_K = 1.8, 0.12, 0.25
TURRET_S, TURRET_R, SHOT_HEAT, FIX_K, SOLAR_FOR, MAX_SHOT = 0.35, 170.0, 0.02, 0.12, 2.0, 48
# what is in the way in space: see ThingKind in sim.h
T_GATE, T_ROCK, T_SLAB, T_LASER, T_HOLE, T_STORM = range(6)
THING_NAMES = ["T_GATE", "T_ROCK", "T_SLAB", "T_LASER", "T_HOLE", "T_STORM"]


class Thing:
    def __init__(self, kind, x, y, a, b=0, amp=0, per=0, phase=0):
        self.kind, self.x, self.y, self.a, self.b, self.amp, self.per, self.phase = kind, x, y, a, b, amp, per, phase

    def off(self, t):
        return self.amp * math.sin(6.2831853 * (t / (self.per * 0.1) + self.phase / 256.0)) if self.amp else 0.0

    def vel(self, t):
        if not self.amp: return 0.0
        return self.amp * 6.2831853 / (self.per * 0.1) * math.cos(6.2831853 * (t / (self.per * 0.1) + self.phase / 256.0))

    def laserAt(self, t):  # 0..1, under a half = the beam is on. b = 1: it never goes off
        if self.b: return 0.25
        f = t / (self.per * 0.1) + self.phase / 256.0
        return f - math.floor(f)


def is_thruster(p):
    return P_GOUP <= p <= P_GORIGHT


def is_wheel(p):
    return p in (P_WHEEL, P_MWHEEL, P_PADDLE, P_TRACK)


def clamp01(v):
    return 0.0 if v < 0 else (1.0 if v > 1 else v)


class Level:
    def __init__(self, name, h, flag, wind=0, lake=(-1, -1), budget=200, allowed=(), grav=0, theme=0, ice=(0, 0),
                 hints=("", ""), top=None, things=()):
        self.name, self.h, self.n, self.flag, self.wind = name, h, len(h), flag, wind
        self.lake0, self.lake1 = lake
        self.budget, self.allowed, self.grav, self.theme = budget, allowed, grav, theme
        self.ice0, self.ice1 = ice
        self.hints = hints
        self.top, self.things = top, list(things)  # space only
        self.neg = [-v for v in top] if top else None  # the rock above, upside down: then it is ground too


class Sim:
    def __init__(self, lv):
        self.lv = lv

    def groundY(self, px):
        h, f = self.lv.h, px / SEG
        i = math.floor(f)
        if i < 0:
            return h[0]
        if i >= self.lv.n - 1:
            return h[-1]
        return h[i] + (h[i + 1] - h[i]) * (f - i)

    def inLake(self, px):
        return self.lv.lake0 >= 0 and self.lv.lake0 * SEG < px < self.lv.lake1 * SEG

    def topY(self, px):
        h, f = self.lv.top, px / SEG
        i = math.floor(f)
        if i < 0: return h[0]
        if i >= self.lv.n - 1: return h[-1]
        return h[i] + (h[i + 1] - h[i]) * (f - i)

    def topContact(self, px, py, rad):
        pen, nx, ny = self.contact(px, -py, rad, self.lv.neg)
        return pen, nx, -ny

    def contact(self, px, py, rad, hh=None):
        lv = self.lv
        if hh is None: hh = lv.h
        i0 = math.floor(px / SEG)
        if i0 < 0 or i0 >= lv.n - 1:
            g = hh[0] if i0 < 0 else hh[-1]
            return rad - (g - py), 0.0, -1.0
        best, bx, by, bnx, bny = 1e9, 0.0, 0.0, 0.0, -1.0
        a = i0 - 1 if i0 > 0 else 0
        b = i0 + 1 if i0 + 1 < lv.n - 1 else lv.n - 2
        for i in range(a, b + 1):
            x0, y0 = i * SEG, hh[i]
            dy = hh[i + 1] - y0
            u = ((px - x0) * SEG + (py - y0) * dy) / (SEG * SEG + dy * dy)
            u = clamp01(u)
            cx, cy = x0 + u * SEG, y0 + u * dy
            d = math.hypot(px - cx, py - cy)
            if d < best:
                best, bx, by = d, cx, cy
                inv = 1.0 / math.sqrt(SEG * SEG + dy * dy)
                bnx, bny = dy * inv, -SEG * inv
        f = px / SEG - i0
        if py > hh[i0] + (hh[i0 + 1] - hh[i0]) * f:
            return rad + best, bnx, bny
        if best >= rad or best < 1e-4:
            return rad - best, bnx, bny
        return rad - best, (px - bx) / best, (py - by) / best

    # the ice sheet: a slab on the water that you can dive under (or land on)
    def iceContact(self, px, py, rad):
        lv = self.lv
        if lv.ice1 <= lv.ice0:
            return -1.0, 0.0, -1.0
        return self.boxContact(lv.ice0 * SEG, lv.ice1 * SEG, ICE_TOP, ICE_BOT, px, py, rad)

    @staticmethod
    def boxContact(x0, x1, y0, y1, px, py, rad):
        cx = min(max(px, x0), x1)
        cy = min(max(py, y0), y1)
        dx, dy = px - cx, py - cy
        d2 = dx * dx + dy * dy
        if d2 > rad * rad:
            return -1.0, 0.0, -1.0
        if d2 > 1e-6:
            d = math.sqrt(d2)
            return rad - d, dx / d, dy / d
        dl, dr, dt, db = px - x0, x1 - px, py - y0, y1 - py
        m = min(dl, dr, dt, db)
        if m == dt:
            return rad + dt, 0.0, -1.0
        if m == db:
            return rad + db, 0.0, 1.0
        if m == dl:
            return rad + dl, -1.0, 0.0
        return rad + dr, 1.0, 0.0

    def thingContact(self, g, px, py, rad):
        y = g.y + g.off(self.t)
        if g.kind == T_ROCK:
            dx, dy = px - g.x, py - y
            d = math.hypot(dx, dy)
            if d >= rad + g.a: return -1.0, 0.0, -1.0
            if d < 1e-3: return rad + g.a, -1.0, 0.0
            return rad + g.a - d, dx / d, dy / d
        if g.kind == T_SLAB:
            return self.boxContact(g.x, g.x + g.a, y, y + g.b, px, py, rad)
        if g.kind == T_GATE:
            x0, x1 = g.x - g.b * 0.5, g.x + g.b * 0.5
            if py < y: return self.boxContact(x0, x1, y - g.a - 2000, y - g.a, px, py, rad)
            return self.boxContact(x0, x1, y + g.a, y + g.a + 2000, px, py, rad)
        return -1.0, 0.0, -1.0

    def build(self, cells, refCx, yBase):
        """cells: list of (gx, gy, type)"""
        self.type, self.lx, self.ly = [], [], []
        # the building rules of the new vehicles:
        #   an engine with a part on all four sides is sealed: it never floods (a submarine's engine)
        #   a hover fan only blows with a part on top of it (its deck)
        #   a space engine only pushes when the square where its flame comes out is free
        #   a pump must touch a fuel tank, a cooler must touch a reactor
        full = {(gx, gy) for gx, gy, _ in cells}
        kind = {(gx, gy): p for gx, gy, p in cells}
        def touches(gx, gy, p): return any(kind.get(q) == p for q in ((gx - 1, gy), (gx + 1, gy), (gx, gy - 1), (gx, gy + 1)))
        self.special = []
        for gx, gy, p in cells:
            if p == P_ENGINE:
                self.special.append(all(q in full for q in ((gx - 1, gy), (gx + 1, gy), (gx, gy - 1), (gx, gy + 1))))
            elif p == P_HOVER: self.special.append((gx, gy - 1) in full)
            elif p == P_GOUP: self.special.append((gx, gy + 1) not in full)
            elif p == P_GODOWN: self.special.append((gx, gy - 1) not in full)
            elif p == P_GOLEFT: self.special.append((gx + 1, gy) not in full)
            elif p == P_PUMP: self.special.append(touches(gx, gy, P_TANK))
            elif p == P_COOLER: self.special.append(touches(gx, gy, P_REACTOR))
            elif p == P_TURRET: self.special.append((gx + 1, gy) not in full)  # its barrel looks to the front
            elif p == P_SOLAR: self.special.append((gx, gy - 1) not in full)   # nothing between it and the sun
            else: self.special.append(p == P_GORIGHT and (gx - 1, gy) not in full)
        # the first part of every row, seen from the front: that is where the stones of a storm hit
        self.front = [not any(y == gy and x > gx for x, y in full) for gx, gy, _ in cells]
        self.buildShip([p for _, _, p in cells])
        self.nSealed = sum(1 for (gx, gy, p), ok in zip(cells, self.special) if p == P_ENGINE and ok)
        self.mass = 0.0
        self.nWheels = self.nEngines = self.nRockets = self.nProps = self.nMotors = self.nSubs = 0
        cx = cy = 0.0
        for gx, gy, p in cells:
            self.type.append(p); self.lx.append(float(gx)); self.ly.append(float(gy))
            m = MASS[p]
            self.mass += m; cx += m * gx; cy += m * gy
            if is_wheel(p): self.nWheels += 1
            if p == P_MWHEEL: self.nMotors += 1
            if p in (P_PROP, P_ROTOR, P_JET): self.nProps += 1
            if p == P_ENGINE: self.nEngines += 1
            if p == P_ROCKET: self.nRockets += 1
            if p == P_SUB: self.nSubs += 1
        self.n = len(self.type)
        cx /= self.mass; cy /= self.mass
        self.inertia = 0.0
        for i in range(self.n):
            self.lx[i] = (self.lx[i] - cx) * CELL
            self.ly[i] = (self.ly[i] - cy) * CELL
            self.inertia += MASS[self.type[i]] * (self.lx[i] ** 2 + self.ly[i] ** 2 + CELL * CELL / 6)
        if self.inertia < self.mass * 40:
            self.inertia = self.mass * 40
        self.x = START_X + (cx - refCx) * CELL
        self.y = yBase + cy * CELL
        self.vx = self.vy = self.w = self.ang = 0.0
        self.fuel, self.t, self.wheelRot = ROCKET_FUEL, 0.0, 0.0
        self.firing = self.flooded = self.grounded = self.diving = self.melted = False
        self.lift, self.doom = 0.0, ""  # space: lift +1 = GO UP, -1 = GO DOWN

    def buildShip(self, types):
        """What keeps a space ship going. A level only asks for the parts it has in its list."""
        def count(p, only=False): return float(sum(1 for q, ok in zip(types, self.special) if q == p and (ok or not only)))
        has = self.lv.allowed if self.lv.theme == 3 else ""
        self.needTank, self.needPump, self.needReactor = "f" in has, "p" in has, "r" in has
        self.tankMax = self.tank = TANK_S * count(P_TANK)
        self.flow = PUMP_FEED * count(P_PUMP, True)      # so many engines get fuel at once
        self.cool = COOLER_K * count(P_COOLER, True)
        machines = count(P_PUMP) + count(P_SHIELD) + count(P_TURRET) + count(P_FIXBOT)  # what the reactors have to power
        power = POWER_FOR * count(P_REACTOR) + SOLAR_FOR * count(P_SOLAR, True) if count(P_REACTOR) else 0.0
        self.power = 1.0 if not self.needReactor or power >= machines else power / machines
        self.shieldMax = SHIELD_S * count(P_SHIELD) * self.power if power > 0 else 0.0
        self.gunRate = count(P_TURRET, True) * self.power / TURRET_S if power > 0 else 0.0
        self.fix = FIX_K * count(P_FIXBOT) * self.power if power > 0 else 0.0
        self.gun, self.hits = 0.0, (0,) * len(self.lv.things)  # how often every asteroid was hit
        self.heat, self.hot, self.shield, self.hull, self.dry = 0.0, False, 1.0, 1.0, 0.0
        self.peak = 0.0

    def rockGone(self, k):
        g = self.lv.things[k]
        return k < MAX_SHOT and g.kind == T_ROCK and self.hits[k] >= 1 + g.a // 12

    def shoot(self, h):
        """The turrets: they aim by themselves, at the nearest asteroid that is not behind the ship."""
        if self.gunRate <= 0 or self.hot: return
        self.gun = min(1.0, self.gun + self.gunRate * h)
        if self.gun < 1: return
        best, bd = -1, TURRET_R
        for k, g in enumerate(self.lv.things[:MAX_SHOT]):
            if g.kind != T_ROCK or g.x < self.x or self.rockGone(k): continue
            d = math.hypot(g.x - self.x, g.y + g.off(self.t) - self.y) - g.a
            if d < bd: bd, best = d, k
        if best < 0: return
        self.gun = 0.0
        self.hits = self.hits[:best] + (self.hits[best] + 1,) + self.hits[best + 1:]
        if self.needReactor: self.heat += SHOT_HEAT

    def feedEngines(self, h, thirst):
        """Fuel and heat for one step; thirst = how many engines burn. Returns how much of their push they get, 0..1."""
        feed = 1.0
        if self.needTank and self.tank <= 0: feed = 0.0
        if self.needPump:
            flow = 0.0 if self.hot else self.flow * self.power
            if thirst > flow: feed *= flow / thirst
        burn = thirst * feed
        if self.needTank:
            self.tank -= burn * h
            if self.tank <= 0:
                self.tank = 0.0
                self.dry += h
                if self.dry > DRY_S: self.doom = "DRY"
        if self.needReactor:
            self.heat += (HEAT_UP * burn - HEAT_DOWN - self.cool - (HOT_DOWN if self.hot else 0.0)) * h
            if self.heat < 0: self.heat = 0.0
            self.peak = max(self.peak, self.heat)  # (only here on the PC: for the level checks)
            if self.heat >= 1: self.hot = True
            elif self.heat < 0.5: self.hot = False
        return feed

    def step(self, h, gas):
        lv = self.lv
        c, s = math.cos(self.ang), math.sin(self.ang)
        fx, fy = c, s
        space = lv.theme == 3
        grav = float(lv.grav) if lv.grav or space else GRAV
        mass, inertia = self.mass, self.inertia
        vx, vy, w = self.vx, self.vy, self.w
        Fx = -vx * 0.02 * mass
        Fy = mass * grav - vy * 0.02 * mass
        T = -w * inertia * 0.6
        wind = lv.wind
        eng = self.nSealed if self.flooded else self.nEngines
        pump = self.diving and eng > 0  # the sub tanks' pump needs a running engine
        touch = False
        lava = lv.theme == 2
        near = []
        if space:
            T -= inertia * (LEVEL_K * math.remainder(self.ang, 6.2831853) + LEVEL_D * w)
            for k, g in enumerate(lv.things):
                if self.rockGone(k): continue
                if g.kind == T_HOLE:
                    dx, dy = g.x - self.x, g.y + g.off(self.t) - self.y
                    d = math.hypot(dx, dy)
                    if 1 < d < g.a:
                        f = mass * g.b * (1 - d / g.a) / d
                        Fx += dx * f; Fy += dy * f
                lo, hi = (g.x, g.x + g.a) if g.kind in (T_SLAB, T_STORM) else (g.x - 60, g.x + 60)
                if lo - 90 < self.x < hi + 90 and len(near) < 10: near.append(g)
            def burns(i):
                tp = self.type[i]
                return is_thruster(tp) and self.special[i] and (self.lift > 0 if tp == P_GOUP else self.lift < 0 if tp == P_GODOWN
                                                                else gas < 0 if tp == P_GOLEFT else gas > 0)
            feed = self.feedEngines(h, float(sum(1 for i in range(self.n) if burns(i))))
        beam, bare = False, 0
        for i in range(self.n):
            tp = self.type[i]
            rx = self.lx[i] * c - self.ly[i] * s
            ry = self.lx[i] * s + self.ly[i] * c
            px, py = self.x + rx, self.y + ry
            vpx, vpy = vx - w * ry, vy + w * rx
            wheel = is_wheel(tp)
            rad = 9.0 if wheel else 8.0
            for surface in range(2 + len(near)):
                if surface == 0:
                    pen, nx, ny = self.contact(px, py, rad)
                elif not space:
                    pen, nx, ny = self.iceContact(px, py, rad)
                elif surface == 1:
                    pen, nx, ny = self.topContact(px, py, rad)
                else:
                    pen, nx, ny = self.thingContact(near[surface - 2], px, py, rad)
                if pen <= 0:
                    continue
                slip = WALL_SLIP if space else ICE_GRIP if surface == 1 else 1.0
                ov = near[surface - 2].vel(self.t) if surface >= 2 else 0.0
                touch = True
                if pen > 12: pen = 12
                tx, ty = -ny, nx
                vn = vpx * nx + (vpy - ov) * ny
                vt = vpx * tx + (vpy - ov) * ty
                if space and vn < -(HULL_BLOCK if tp == P_BLOCK else HULL_ARMOR if tp == P_ARMOR else HULL_PART): self.doom = "HULL"
                fn = mass * (140 * pen - 12 * vn) if wheel else mass * (260 * pen - (WALL_DAMP if space else 18) * vn)
                if fn < 0: fn = 0
                if fn > mass * 4000: fn = mass * 4000
                ft = 0.0
                if wheel:
                    grip = TRACK_GRIP if tp == P_TRACK else 1.0
                    grip *= slip
                    if ny > 0.3: grip = 0  # a wheel under the ice has nothing to push on
                    if eng > 0 and gas != 0:
                        d = gas * eng * ENGINE_F / self.nWheels
                        fade = 1 - vt * gas / VMAX
                        d *= clamp01(fade)
                        lim = fn * 1.1 * grip
                        ft = lim if d > lim else (-lim if d < -lim else d)
                    if tp == P_MWHEEL and gas != 0:
                        fade = 1 - vt * gas / VMAX
                        d = ft + gas * MOTOR_F * clamp01(fade)
                        lim = fn * 1.1 * grip
                        ft = lim if d > lim else (-lim if d < -lim else d)
                    ft -= vt * mass * 0.02
                else:
                    lim, f = 0.6 * fn * slip, vt * mass * 10
                    ft = -(lim if f > lim else (-lim if f < -lim else f))
                ax, ay = nx * fn + tx * ft, ny * fn + ty * ft
                qx, qy = rx - nx * rad, ry - ny * rad
                Fx += ax; Fy += ay; T += qx * ay - qy * ax
            for g in near:  # beams and black holes do not push: they end it
                if g.kind == T_LASER and g.laserAt(self.t) < 0.5 and abs(px - g.x) < rad + LASER_W and g.y - rad < py < g.y + g.a + rad:
                    beam = True
                if g.kind == T_STORM and self.front[i] and tp != P_ARMOR and g.x < px < g.x + g.a and g.y < py < g.y + g.b: bare += 1
                if g.kind == T_HOLE and math.hypot(px - g.x, py - g.y - g.off(self.t)) < HOLE_CORE + rad:
                    self.doom = "HOLE"
            wet = False
            if self.inLake(px) and py + rad > WATER_Y:
                if lava and py + rad > WATER_Y + 3:
                    self.melted = True
                sub = (py + rad - WATER_Y) / (2 * rad)
                if sub > 1: sub = 1
                wet = py > WATER_Y
                if tp == P_PADDLE and eng > 0 and gas != 0:
                    fade = clamp01(1 - vx * gas / VMAX)
                    Fx += gas * eng * ENGINE_F * PADDLE_K / self.nWheels * sub * fade
                ax = -vpx * sub * WATER_D
                buoy = BUOY[tp]
                if tp == P_SUB and not pump: buoy = SUB_BUOY  # tanks full of air: it is a float
                ay = -buoy * grav * sub - vpy * sub * WATER_D * 2
                if tp == P_SUB and pump:  # tanks full of water: it goes down and holds its depth
                    k = (py - (WATER_Y + SUB_DEPTH)) * 0.08
                    k = -1.0 if k < -1 else (1.0 if k > 1 else k)
                    ay += -k * SUB_F * sub - vpy * SUB_DAMP * mass * sub
                    T -= inertia * (4.0 * math.remainder(self.ang, 6.2831853) + 2.0 * w) * sub
                Fx += ax; Fy += ay; T += rx * ay - ry * ax
                if tp == P_ENGINE and py > WATER_Y and not self.special[i]: self.flooded = True
            if tp >= P_GOUP:  # the space engines (the other parts of a ship do not push)
                if space and burns(i):
                    ux, uy = {P_GORIGHT: (c, s), P_GOLEFT: (-c, -s), P_GOUP: (s, -c), P_GODOWN: (-s, c)}[tp]
                    fade = clamp01(1 - (vx * ux + vy * uy) / THRUST_VMAX)
                    Fx += ux * THRUST_F * feed * fade; Fy += uy * THRUST_F * feed * fade
            elif tp == P_WING:
                sf = vx - wind
                fade = clamp01((py - CEIL_Y) / 80)
                lift = 0.0
                if sf > 0:
                    lift = min(WING_CL * sf * sf, WING_MAX) * fade
                Fy -= lift + WING_CN * vy * abs(vy)
                Fx -= WING_DRAG * lift
                a = math.remainder(self.ang, 6.2831853)
                k = min(abs(sf) / 80, 1)
                T -= inertia * (WING_STAB * a * k + 2.0 * w)
            elif tp == P_SAIL:
                rel = wind - vpx
                ax, ay = SAIL_C * abs(rel) * rel, -SAIL_C * 0.3 * abs(vpy) * vpy
                Fx += ax; Fy += ay; T += rx * ay - ry * ax
            elif tp == P_BALLOON:
                fade = clamp01((py - CEIL_Y) / 80)
                rel = wind - vpx
                Fx += SAIL_C * 0.3 * abs(rel) * rel
                ay = -BALLOON_F * fade - vpy * 3.0
                Fy += ay; T += rx * ay
            elif tp == P_PROP and gas != 0:
                fade = clamp01(1 - (vx * fx + vy * fy) * gas / PROP_VMAX)
                pf = PROP_F * gas * fade
                Fx += fx * pf; Fy += fy * pf
            elif tp == P_ROTOR:
                if gas != 0:
                    Fy -= ROTOR_F * clamp01((py - CEIL_Y) / 80)
                T -= inertia * (6.0 * math.remainder(self.ang, 6.2831853) + 2.0 * w)
            elif tp == P_GYRO:
                T -= inertia * (GYRO_K * math.remainder(self.ang, 6.2831853) + 4.0 * w)
            elif tp == P_JET and gas > 0 and not wet:
                fade = clamp01(1 - (vx * fx + vy * fy) / JET_VMAX)
                Fx += fx * JET_F * fade; Fy += fy * JET_F * fade
            elif tp == P_ROCKET and self.firing and self.fuel > 0:
                Fx += fx * ROCKET_F; Fy += fy * ROCKET_F
            elif tp == P_HOVER and self.special[i]:  # a cushion of air: the nearer the ground or the water, the harder it pushes
                surf = self.groundY(px)
                if self.inLake(px) and surf > WATER_Y: surf = WATER_Y
                if lv.ice1 > lv.ice0 and lv.ice0 * SEG < px < lv.ice1 * SEG and py < ICE_TOP: surf = ICE_TOP
                gap = surf - (py + rad)
                if gap < HOVER_H:
                    k = 1 - gap / HOVER_H
                    if k > 1.3: k = 1.3
                    ay = -HOVER_F * k - vpy * HOVER_DAMP * mass * 0.25
                    Fy += ay; T += rx * ay
        if space:
            if beam:  # a shield holds a beam off for a moment, then it has to fill up again
                if self.shieldMax > 0 and self.shield > 0 and not self.hot: self.shield -= h / self.shieldMax
                else: self.doom = "LASER"
            elif self.shield < 1: self.shield = min(1.0, self.shield + SHIELD_UP * h)
            if bare:  # stones hit every row that has no armor in front
                self.hull -= STORM_K * bare * h
                if self.hull <= 0: self.doom = "STORM"
            if self.fix > 0 and self.hull < 1 and not self.hot and not self.doom: self.hull = min(1.0, self.hull + self.fix * h)
            self.shoot(h)
        if self.firing and self.fuel > 0: self.fuel -= h
        self.grounded = touch
        vx += Fx / mass * h; vy += Fy / mass * h; w += T / inertia * h
        sp = math.hypot(vx, vy)
        if sp > 900: vx *= 900 / sp; vy *= 900 / sp
        w = max(-12.0, min(12.0, w))
        self.vx, self.vy, self.w = vx, vy, w
        self.x += vx * h; self.y += vy * h; self.ang += w * h
        self.t += h


def parse(rows):
    """rows: up to 5 strings of up to 7 letters, top row first; the bottom row is grid row 4"""
    rows = [r.ljust(GW, ".") for r in rows]
    rows = ["." * GW] * (GH - len(rows)) + rows
    cells = []
    for gy, r in enumerate(rows):
        for gx, ch in enumerate(r):
            if LETTER[ch]:
                cells.append((gx, gy, LETTER[ch]))
    return cells


def start(lv, rows):
    """The vehicle on its starting place, like startDrive() in jalopy.cpp. In space it floats in the middle of the way."""
    cells = parse(rows)
    sim = Sim(lv)
    m = sum(MASS[p] for _, _, p in cells)
    cx = sum(MASS[p] * gx for gx, _, p in cells) / m
    if lv.theme == 3:
        lo, hi = min(gy for _, gy, _ in cells), max(gy for _, gy, _ in cells)
        yBase = (sim.groundY(START_X) + sim.topY(START_X)) / 2 - (lo + hi) / 2 * CELL
    else:
        yBase = min(sim.groundY(START_X + (gx - cx) * CELL) - gy * CELL - (9.0 if is_wheel(p) else 8.0)
                    for gx, gy, p in cells) - 2
    sim.build(cells, cx, yBase)
    return sim


def cost(rows):
    return sum(COST[p] for _, _, p in parse(rows))


def run(lv, rows, plan=(), tmax=90.0, fps=30, trace=False):
    """Drives with the gas held down. plan = list of (what, x): 'fire', 'dive', 'up', 'coast', 'gas', 'back'
    happen when the vehicle passes x. Returns (result, time, x)."""
    sim = start(lv, rows)
    plan = sorted(plan, key=lambda a: a[1])
    gas, k, dt = 1.0, 0, 1.0 / fps
    last = 0
    while sim.t < tmax:
        while k < len(plan) and sim.x >= plan[k][1]:
            what = plan[k][0]
            if what == "fire": sim.firing = True
            elif what == "dive": sim.diving = True
            elif what == "up": sim.diving = False
            elif what == "coast": gas = 0.0
            elif what == "gas": gas = 1.0
            elif what == "back": gas = -1.0
            k += 1
        for _ in range(6):
            sim.step(dt / 6, gas)
        if trace and sim.t - last >= trace:
            last = sim.t
            print(f"  t={sim.t:5.1f} x={sim.x:7.1f} y={sim.y:7.1f} vx={sim.vx:6.1f} vy={sim.vy:6.1f} ang={math.degrees(sim.ang):6.1f}"
                  f"{' FLOODED' if sim.flooded else ''}")
        if sim.x > lv.flag * SEG:
            return "WIN", sim.t, sim.x
        if sim.melted:
            return "MELTED", sim.t, sim.x
        if sim.y > FALL_Y or sim.y < SPACE_Y or not math.isfinite(sim.x) or not math.isfinite(sim.y):
            return "CRASH", sim.t, sim.x
    return "TIMEOUT", sim.t, sim.x
