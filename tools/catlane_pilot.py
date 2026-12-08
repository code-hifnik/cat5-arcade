# CATLANE: the rules of a mission and a robot pilot that flies one. tools/catlane_levels.py uses it
# to check that every mission can be done with a plane from the shop. The same robot pilot is in
# the test build of the firmware (src/catlane.cpp, "the robot pilot"): change both together.
import math
from catlane_sim import *

FRAME = 8   # physics steps for every step of the pilot (25 a second)


def wrap(a):
    while a > math.pi: a -= 2 * math.pi
    while a < -math.pi: a += 2 * math.pi
    return a


class Flight:
    """one try at a mission: the plane, the goals, the catombs in the air"""

    def __init__(self, world, mission, design):
        self.world, self.m = world, mission
        world.windX, world.windZ, world.gust = mission.get("wind", (0, 0, 0))
        self.pl = pl = Plane(design, world)
        st = mission["start"]
        if st[0] == "rw":
            cx, cz, hdg, ln, wd = world.runways[st[1]]
            pl.placeOnGround(cx - math.cos(hdg) * (ln / 2 - 15), cz - math.sin(hdg) * (ln / 2 - 15), hdg)
        elif st[0] == "water": pl.placeOnGround(st[1], st[2], st[3])
        else: pl.place(st[1], st[2], st[3], st[4], st[5])
        self.goals = mission["goals"]
        self.gi = 0
        self.t = 0.0
        self.bombs = []
        self.result = None   # "WIN", or why it went wrong
        self.c = Controls()
        self.topSpeed = self.topAlt = 0.0

    def targetPos(self, tg, t):
        cx, cz, r, orbit, speed = tg[:5]
        if orbit <= 0: return cx, cz
        a = speed * t / orbit
        return cx + orbit * math.cos(a), cz + orbit * math.sin(a)

    def onRunway(self, rw):
        cx, cz, hdg, ln, wd = self.world.runways[rw]
        dx, dz = self.pl.p[0] - cx, self.pl.p[2] - cz
        s = dx * math.cos(hdg) + dz * math.sin(hdg)
        y = -dx * math.sin(hdg) + dz * math.cos(hdg)
        return abs(s) < ln / 2 + 5 and abs(y) < wd / 2 + 3

    def frame(self):
        pl = self.pl
        for _ in range(FRAME):
            pl.step(self.c)
            if pl.crashed: break
        dt = DT * FRAME
        self.t += dt
        for b in self.bombs[:]:
            bombStep(b[0], b[1], dt)
            if b[0][1] <= self.world.ground(b[0][0], b[0][2]):
                self.bombs.remove(b)
                g = self.goals[self.gi] if self.gi < len(self.goals) else None
                if g and g[0] == "bomb":
                    tx, tz = self.targetPos(self.m["targets"][g[1]], self.t)
                    if math.hypot(b[0][0] - tx, b[0][2] - tz) < self.m["targets"][g[1]][2]: self.gi += 1
        sp = math.sqrt(pl.v[0] ** 2 + pl.v[1] ** 2 + pl.v[2] ** 2)
        self.topSpeed = max(self.topSpeed, pl.airspeed); self.topAlt = max(self.topAlt, pl.p[1])
        if pl.crashed: self.result = "CRASH"; return
        if pl.wetT > 2: self.result = "SPLASH"; return
        if pl.onGround and pl.R[1][1] < 0 and sp < 3: self.result = "FLIPPED"; return
        if self.m.get("time") and self.t > self.m["time"]: self.result = "TIME"; return
        if self.gi < len(self.goals):
            g = self.goals[self.gi]
            up = pl.R[1][1] > 0.7
            was = self.gi
            if g[0] == "ring":
                if math.dist(pl.p, g[1:4]) < g[4]: self.gi += 1
            elif g[0] == "land":
                if pl.onGround and sp < 1.5 and up and self.onRunway(g[1]): self.gi += 1
            elif g[0] == "water":
                if pl.onWater and sp < 2.0 and up and math.hypot(pl.p[0] - g[1], pl.p[2] - g[2]) < g[3]: self.gi += 1
            if self.gi != was and g[0] in ("land", "water"):   # landed where it should: new fuel and new catombs
                pl.fuel = pl.fuelMax
                pl.bombs = pl.nBays * BAY_BOMBS
                pl.massProps()
            if g[0] == "alt":
                if pl.p[1] > g[1]: self.gi += 1
            elif g[0] == "speed":
                if pl.airspeed > g[1]: self.gi += 1
            elif g[0] == "bomb":
                if pl.bombs == 0 and not self.bombs: self.result = "NO CATOMBS"
        if self.gi >= len(self.goals): self.result = "WIN"

    def drop(self):
        b = self.pl.dropBomb()
        if b: self.bombs.append(b)


class Pilot:
    def __init__(self, fl):
        self.fl = fl
        self.pint = 0.0
        self.mode = "takeoff" if fl.m["start"][0] != "air" else "fly"
        self.hdg0 = fl.pl.heading()
        self.phase = 0
        self.goalWas = -1
        self.ext = False     # flying away from a point that is too close to turn onto
        self.hold = False    # circling to get up or down to a ring
        self.line = None
        self.far = 650.0
        self.speeds()

    def speeds(self):
        """what this plane can do: its slowest speed, and the speed at which it climbs and glides best"""
        pl = self.fl.pl
        f = 0.0
        for i in range(pl.n):
            if not pl.alive[i]: continue
            part = PARTS[pl.typ[i]]
            f += pl.dx[i] * (GEAR_IN + (1 - GEAR_IN) * pl.gear if part[2] == K_WHEEL and part[11] == 1 else 1.0) + part[5] * part[9]
        self.f = max(f, 0.05)                  # the drag of the whole plane, as a flat plate (m2)
        self.vs = pl.stallSpeed()
        W = pl.mass * G
        vmd = 30.0
        if pl.area > 0: vmd = math.sqrt(2 * W * math.sqrt(pl.kInd / (pl.area * self.f)) / RHO0)
        self.vy = max(1.25 * self.vs, vmd)
        self.cruise = max(1.55 * self.vs, self.vy + 4.0)
        self.power = self.push(self.vy) > 0    # False: it can only glide
        # gas for rolling slowly on the ground or the water: less with stronger engines (turbo props)
        self.taxi = 0.4 / max([PARTS[pl.typ[i]][13] for i in range(pl.n) if pl.alive[i] and kind_of(pl.typ[i]) == K_PROP] + [1.0])

    def push(self, sp):
        """what the engines can give at this speed"""
        pl = self.fl.pl
        if pl.fuel <= 0: return 0.0
        T = 0.0
        for i in range(pl.n):
            if not pl.alive[i] or pl.flooded[i]: continue
            k = kind_of(pl.typ[i])
            if k == K_PROP: T += PROP_PUSH * PARTS[pl.typ[i]][13] * clamp(1 - sp / PROP_VMAX, 0.0, 1.15) * pl.clear[i]
            elif k == K_JET: T += JET_PUSH * PARTS[pl.typ[i]][13] * pl.clear[i]
        return T * math.exp(-pl.p[1] / 8000.0)

    def climbs(self, v):
        """how steeply it can climb at this speed (less than 0: it can only glide)"""
        pl = self.fl.pl
        W = pl.mass * G
        q = 0.5 * RHO0 * v * v
        drag = q * self.f + (pl.kInd * W * W / (q * pl.area) if pl.area > 0 else W)
        return (self.push(v) - drag) / W

    def fly(self, c, hdgT, altT, spdT, dt, maxbank=0.6, hills=True, steep=False):
        pl = self.fl.pl
        gr = self.fl.world.ground
        sp = max(pl.airspeed, 5.0)
        h = pl.heading()
        agl = pl.p[1] - gr(pl.p[0], pl.p[2])
        if hills:  # where will the plane be in the next seconds? never fly into a mountain
            rate = G * math.tan(maxbank) / sp * 1.5
            x, z, hh = pl.p[0], pl.p[2], h
            top = near = 0.0
            for k in range(12):
                hh += clamp(wrap(hdgT - hh), -rate, rate)
                x += math.cos(hh) * sp * 1.5; z += math.sin(hh) * sp * 1.5
                g = gr(x, z)
                if g > top: top = g
                if k < 6 and g > near: near = g
            altT = max(altT, top + 50)
            if near + 15 > pl.p[1]:  # too close to climb over: turn to the side where the ground is lower
                left = max(gr(pl.p[0] + math.cos(h - 0.9) * d, pl.p[2] + math.sin(h - 0.9) * d) for d in (150, 300, 450))
                right = max(gr(pl.p[0] + math.cos(h + 0.9) * d, pl.p[2] + math.sin(h + 0.9) * d) for d in (150, 300, 450))
                hdgT = h + (1.2 if right <= left else -1.2)
        bankT = clamp(1.3 * wrap(hdgT - h), -maxbank, maxbank)
        c.roll = clamp(2.0 * (bankT - pl.bank()) - 0.5 * pl.w[0], -1, 1)
        err = altT - pl.p[1]
        lo = -0.22 if not self.power else -0.25 if err < -250 else -0.12
        vsT = clamp(0.6 * err, lo * sp, (0.6 if steep else 0.14) * sp)
        gam, gamW = pl.v[1] / sp, vsT / sp
        # speed first, then height: a plane that is too slow does not climb, it sinks
        vref = clamp(spdT, 1.15 * self.vs, self.vy)
        gmax = 0.85 * self.climbs(vref) + 0.05 * (sp - vref)
        if agl < 15: gmax = max(gmax, 0.0)
        gamT = min(gamW, max(gmax, -0.15))
        self.pint = clamp(self.pint + (gamT - gam) * 1.5 * dt, -0.6, 0.6)
        c.pitch = clamp(5 * (gamT - gam) + self.pint - 0.4 * pl.w[2], -1, 1)
        if abs(pl.bank()) > 0.8: c.pitch = min(c.pitch, 0.1)                      # far over on one wing: roll level before pulling
        if pl.stall > 0.3 or sp < 1.08 * self.vs: c.pitch = min(c.pitch, -0.25)   # never fly it into a stall
        e = 0.55 + 0.15 * (spdT - sp) + 3 * gamW
        c.thr = clamp(e, 0, 1)
        c.brake = e < -0.3
        c.yaw = 0.0

    def reach(self, x, z, bank, slack):
        """the way to a point, over the ground. A point inside the turning circle cannot be reached:
        then the plane flies straight on until there is room to turn onto it."""
        pl = self.fl.pl
        sp = max(pl.airspeed, 10.0)
        h = pl.heading()
        trk = math.atan2(pl.v[2], pl.v[0]) if math.hypot(pl.v[0], pl.v[2]) > 8 else h
        d = math.hypot(x - pl.p[0], z - pl.p[2])
        brg = math.atan2(z - pl.p[2], x - pl.p[0])
        R = 1.15 * sp * sp / (G * math.tan(bank))
        rel = wrap(brg - trk)
        miss = R - math.hypot(d * math.cos(rel), abs(d * math.sin(rel)) - R)
        if self.ext: self.ext = miss > -0.3 * R
        else: self.ext = miss > slack
        if self.ext: return h
        return h + rel

    def update(self, dt):
        fl = self.fl; pl = fl.pl; c = fl.c; world = fl.world
        if fl.gi >= len(fl.goals): return
        g = fl.goals[fl.gi]
        self.speeds()
        vs, cruise = self.vs, self.cruise
        c.flaps = False; c.brake = False; c.rocket = False; c.yaw = 0.0
        down = pl.onGround or pl.onWater
        gsp = math.hypot(pl.v[0], pl.v[2])
        here = world.ground(pl.p[0], pl.p[2])
        agl = pl.p[1] - here
        c.gear = pl.gearWanted(here)   # the robot works the folding wheels like an autopilot
        if fl.gi != self.goalWas:
            self.goalWas = fl.gi
            self.phase = 0
            self.line = None
            self.ext = self.hold = False
            if down and gsp < 8 and not (g[0] == "land" and fl.onRunway(g[1])):
                self.mode = "takeoff"
                h = pl.heading()
                if here > 0:   # on land: if there is more room behind than in front, turn round first
                    def room(hh):
                        d = 0
                        while d < 600 and abs(world.ground(pl.p[0] + math.cos(hh) * (d + 20), pl.p[2] + math.sin(hh) * (d + 20)) - here) < 0.5: d += 20
                        return d
                    a, b = room(h), room(h + math.pi)
                    if a < 400 and b > a + 50: h += math.pi
                self.hdg0 = wrap(h)
        if self.mode == "takeoff":
            err = wrap(self.hdg0 - pl.heading())
            c.roll = clamp(-2 * pl.bank() - 0.5 * pl.w[0], -1, 1)
            if self.phase == 0 and abs(err) > 0.3 and down:   # turn round on the spot
                c.thr = self.taxi if gsp < 3 else 0.0
                c.yaw = 1.0 if err > 0 else -1.0
                c.brake = gsp > 5
                c.pitch = 0.0
                return
            self.phase = 1
            c.thr = 1.0
            c.yaw = clamp(3 * err + 1.0 * pl.w[1], -1, 1)
            if pl.airspeed < 1.05 * vs: c.pitch = 0.1
            else: c.pitch = clamp(4 * (0.14 - pl.pitch()) - 0.4 * pl.w[2], -1, 1)
            c.flaps = True
            # (a plane with parts on the upper floors has its middle higher up while it still stands)
            if not down and agl > 1.5 + max(0.0, pl.com[1] - pl.lowest() - 1.35): self.mode = "climbout"; self.pint = 0.0; self.alt0 = pl.p[1]
            return
        if self.mode == "climbout":   # straight on, low, until it is fast enough to climb
            self.fly(c, self.hdg0, pl.p[1] + 60, cruise, dt, 0.25)
            c.thr = 1.0
            c.flaps = pl.airspeed < 1.25 * vs
            if pl.p[1] > self.alt0 + 30: self.mode = "fly"
            return
        if g[0] == "ring":
            d = math.hypot(g[1] - pl.p[0], g[3] - pl.p[2])
            dy = g[2] - pl.p[1]
            up = max(0.03, 0.7 * self.climbs(self.vy))
            dn = 0.12 if self.power else 0.2
            if self.hold: self.hold = dy > 0.5 * up * d + 8 or dy < -(0.7 * dn * d + 15)
            else: self.hold = dy > up * d + 15 or dy < -(dn * d + 30)
            if self.hold and not self.power and dy > 0: self.hold = False   # a glider cannot get up by circling
            alt = g[2]
            if not self.power:   # a glider cannot hold its height: it aims straight down the line to the ring
                alt = pl.p[1] + clamp(dy / max(d, 60.0), -0.25, 0.0) * max(pl.airspeed, 5.0) / 0.6
            if self.hold: self.fly(c, pl.heading() + 0.5, g[2], cruise, dt, 0.4)   # circle up (or down) to it first
            else: self.fly(c, self.reach(g[1], g[3], 0.6, 0.5 * g[4]), alt, cruise, dt)
        elif g[0] == "alt":
            self.fly(c, pl.heading() + 0.15, g[1] + 60, cruise, dt, 0.3, True, True)
            c.thr = 1.0
        elif g[0] == "speed":
            self.fly(c, pl.heading(), max(pl.p[1], 150), 999, dt)
            c.thr = 1.0
            c.rocket = pl.airspeed > 0.65 * g[1]
        elif g[0] == "bomb":
            tg = fl.m["targets"][g[1]]
            ix, iz, tf = bombFall(world, (pl.p[0], pl.p[1] - 1, pl.p[2]), pl.v)
            tx, tz = fl.targetPos(tg, fl.t + tf)
            elev = world.ground(tx, tz)
            if fl.bombs:   # one is on its way down: straight on, and see where it lands
                self.fly(c, pl.heading(), elev + 110, cruise, dt)
                return
            self.fly(c, self.reach(tx, tz, 0.6, 0.3 * tg[2]), elev + 110, cruise, dt)
            if math.hypot(ix - tx, iz - tz) < 0.4 * tg[2] and abs(pl.bank()) < 0.3: fl.drop()
        elif g[0] in ("land", "water"):
            power = self.power
            slope = 0.085 if power else 0.14     # with no engine: come down steeply, the air brake sets the speed
            far = 1100 if power else 650
            if g[0] == "land":
                cx, cz, hdg, ln, wd = world.runways[g[1]]
                aim = ln / 2 - 35
                flareH = 5.0
            else:
                if self.line is None:  # come down into the wind, or the way we are going
                    if abs(world.windX) + abs(world.windZ) > 1: h = math.atan2(-world.windZ, -world.windX)
                    else: h = math.atan2(g[2] - pl.p[2], g[1] - pl.p[0])
                    self.line = h
                cx, cz, hdg, ln, wd = g[1], g[2], self.line, g[3] * 2, g[3]
                aim = g[3] * 0.7
                flareH = 4.0
            e = world.ground(cx, cz)
            dx, dz = pl.p[0] - cx, pl.p[2] - cz
            s = dx * math.cos(hdg) + dz * math.sin(hdg) + aim       # along the runway, 0 at the aiming point
            y = -dx * math.sin(hdg) + dz * math.cos(hdg)            # to the right of the middle line
            rest = -pl.lowest() + pl.com[1]
            app = max(1.3 * vs, 20.0)
            crab = wrap(pl.heading() - math.atan2(pl.v[2], pl.v[0])) if gsp > 8 else 0.0
            if self.phase == 0:   # to a point far out on the middle line
                if not power:  # a glider has only its height: the higher it is, the further out it turns in
                    H = pl.p[1] - e - 15
                    for _ in range(4):
                        d = math.hypot(cx - math.cos(hdg) * (aim + far) - pl.p[0], cz - math.sin(hdg) * (aim + far) - pl.p[2])
                        far = clamp((H - 0.125 * d) / 0.14, 300.0, 2500.0)
                    self.far = far
                ix, iz = cx - math.cos(hdg) * (aim + far), cz - math.sin(hdg) * (aim + far)
                if abs(wrap(math.atan2(iz - pl.p[2], ix - pl.p[0]) - hdg)) > 1.75:
                    # coming from the wrong side: fly past beside the runway, then turn round onto the middle line
                    off = clamp(2.3 * pl.airspeed * pl.airspeed / (G * 0.55), 250.0, 600.0) * (1 if y >= 0 else -1)
                    ix -= math.sin(hdg) * off; iz += math.cos(hdg) * off
                near = math.hypot(ix - pl.p[0], iz - pl.p[2]) < 220
                if near and power and pl.p[1] > e + 150: self.hold = True      # far too high: circle down here
                if self.hold:
                    self.fly(c, pl.heading() + 0.5, e + 100, app + 4, dt, 0.5)
                    if pl.p[1] < e + 125: self.hold = False
                else:
                    alt = e + 100
                    if not power:  # a glider: straight down the line to that point, and no lower
                        d = math.hypot(ix - pl.p[0], iz - pl.p[2])
                        alt = pl.p[1] + clamp((e + far * 0.14 + 10 - pl.p[1]) / max(d, 60.0), -0.25, 0.0) * max(pl.airspeed, 5.0) / 0.6
                    self.fly(c, self.reach(ix, iz, 0.6, 150), alt, cruise, dt)
                    if near: self.phase = 1
            elif self.phase == 1:  # down the slope
                if not power: far = self.far
                want = e + rest + clamp(-s, 0, far + 200) * slope + 1.0
                self.fly(c, hdg - clamp(y / 120, -0.9, 0.9) + crab, min(want, e + 100) if power else want, app, dt, 0.45, False)
                c.flaps = s > -700
                if s > -500 and abs(y) > 160: self.phase = 0
                if s > 200: self.phase = 0      # missed it: round again
                if pl.p[1] - e - rest < flareH and s > -150: self.phase = 2
            else:  # hold the nose up and let it sink onto the ground
                c.flaps = True
                c.thr = 0.0
                c.roll = clamp(-2 * pl.bank() - 0.5 * pl.w[0] - clamp(y / 60, -0.2, 0.2), -1, 1)
                c.pitch = clamp(5 * ((0.02 if down else 0.09) - pl.pitch()) - 0.5 * pl.w[2], -1, 1)
                c.yaw = clamp(3 * wrap(hdg - clamp(y / 40, -0.3, 0.3) - pl.heading()) + 1.0 * pl.w[1], -1, 1)
                c.brake = down
                if g[0] == "water" and down and gsp < 6:   # stopped outside the buoys: taxi in
                    d = math.hypot(g[1] - pl.p[0], g[2] - pl.p[2])
                    if d > g[3] * 0.8:
                        c.thr = self.taxi; c.brake = False
                        c.yaw = clamp(2 * wrap(math.atan2(g[2] - pl.p[2], g[1] - pl.p[0]) - pl.heading()), -1, 1)
                if not down and agl > 25: self.phase = 0


def run(world, mission, design, limit=600, trace=None):
    fl = Flight(world, mission, design)
    ap = Pilot(fl)
    dt = DT * FRAME
    n = 0
    while fl.result is None and fl.t < limit:
        ap.update(dt)
        fl.frame()
        n += 1
        if trace and n % trace == 0:
            pl = fl.pl
            print("t=%5.1f goal=%d %-8s x=%7.0f y=%6.1f z=%7.0f v=%5.1f pitch=%5.1f bank=%5.1f thr=%.2f fuel=%4.1f %s%s%s" % (
                fl.t, fl.gi, ap.mode[:6] + str(ap.phase), pl.p[0], pl.p[1], pl.p[2], pl.airspeed, math.degrees(pl.pitch()),
                math.degrees(pl.bank()), fl.c.thr, pl.fuel, "G" if pl.onGround else "W" if pl.onWater else "",
                " ext" if ap.ext else "", " hold" if ap.hold else ""))
    if fl.result is None: fl.result = "TOO LONG"
    return fl
