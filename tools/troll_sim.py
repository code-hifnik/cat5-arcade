# A Python copy of tick() in src/troll.cpp (TROLL TOWN), and a search that looks for a way
# through a stage. If the physics in troll.cpp changes, change this the same way.
import heapq
from math import floor

T, ROWS, PW, PH = 16, 14, 10, 14
DT = 1 / 120
RUN, ACC_G, ACC_A, ACC_ICE = 95.0, 1400.0, 700.0, 110.0
JUMP, CUT, GRAV, VMAX, SPRING = -345.0, -130.0, 1150.0, 420.0, -520.0
COY, BUF, CRUMBLE = 10, 12, 30
CHASE = 62.0  # how fast the spike wall comes
SOLID = set(b"#cCTiJU")
SP = 32  # a space


def fl(v):
    return int(floor(v / T))


class Sim:
    __slots__ = ("g", "W", "x", "y", "vx", "vy", "gr", "pj", "cc", "buf", "coy", "foes", "blocks",
                 "crumbs", "mh", "t", "margin", "chase")

    def __init__(s, rows, start=None, margin=0.0):
        s.g = [bytearray(r.encode()) for r in rows]
        s.W = len(rows[0])
        s.foes, s.blocks, s.crumbs = [], [], []
        first = None
        for ty, row in enumerate(s.g):
            for tx, ch in enumerate(row):
                c = chr(ch)
                if c == "P":
                    first = (tx, ty)
                    row[tx] = SP
                elif c in "eE":  # kind, x, y, dir, vy, in the air, resting y
                    s.foes.append([c, tx * T + 2.0, ty * T + 6.0, -1, 0.0, False, ty * T + 6.0])
                    row[tx] = SP
        tx, ty = start or first
        s.x, s.y = tx * T + 3.0, ty * T + 2.0
        s.vx = s.vy = 0.0
        s.gr = s.pj = s.cc = False
        s.buf = s.coy = 0
        s.mh = 0
        s.t = 0
        s.chase = None  # where the spike wall is, once it is awake
        s.margin = margin  # the search makes every deadly thing this much bigger, to stay clear of them

    def copy(s):
        n = Sim.__new__(Sim)
        n.g = [bytearray(r) for r in s.g]
        n.W = s.W
        n.x, n.y, n.vx, n.vy, n.gr, n.pj, n.cc, n.buf, n.coy = s.x, s.y, s.vx, s.vy, s.gr, s.pj, s.cc, s.buf, s.coy
        n.foes = [f[:] for f in s.foes]
        n.blocks = [b[:] for b in s.blocks]
        n.crumbs = [c[:] for c in s.crumbs]
        n.mh, n.t, n.margin, n.chase = s.mh, s.t, s.margin, s.chase
        return n

    def tile(s, tx, ty):
        if tx < 0 or tx >= s.W:
            return 35  # '#': a wall at both ends
        if ty < 0 or ty >= ROWS:
            return SP
        return s.g[ty][tx]

    def put(s, tx, ty, ch):
        if 0 <= tx < s.W and 0 <= ty < ROWS:
            s.mh ^= hash((tx, ty, s.g[ty][tx])) ^ hash((tx, ty, ch))
            s.g[ty][tx] = ch

    def hit(s, rx, ry, rw, rh):
        m = s.margin
        return s.x < rx + rw + m and s.x + PW > rx - m and s.y < ry + rh + m and s.y + PH > ry - m

    # one step of 1/120 second. Returns None, "dead" or "win".
    def tick(s, L, R, J):
        s.t += 1
        if s.tile(fl(s.x + PW / 2), fl(s.y + PH / 2)) == ord("~"):
            L, R = R, L
        want = (R - L) * RUN
        if s.gr:
            a = ACC_ICE if s.tile(fl(s.x + PW / 2), fl(s.y + PH + 1)) == ord("i") else ACC_G
        else:
            a = ACC_A
        if s.vx < want:
            s.vx = min(s.vx + a * DT, want)
        elif s.vx > want:
            s.vx = max(s.vx - a * DT, want)

        if J and not s.pj:
            s.buf = BUF
        elif s.buf > 0:
            s.buf -= 1
        s.pj = J
        if s.gr:
            s.coy = COY
        elif s.coy > 0:
            s.coy -= 1
        if s.buf > 0 and s.coy > 0:
            s.vy = JUMP
            s.buf = s.coy = 0
            s.cc = True
            s.gr = False
        if not J and s.cc and s.vy < CUT:
            s.vy = CUT
            s.cc = False
        s.vy = min(s.vy + GRAV * DT, VMAX)

        # sideways
        dx = s.vx * DT
        s.x += dx
        if dx != 0:
            for ty in range(fl(s.y), fl(s.y + PH - 0.001) + 1):
                for tx in range(fl(s.x), fl(s.x + PW - 0.001) + 1):
                    if s.tile(tx, ty) in SOLID:
                        s.x = tx * T - PW if dx > 0 else (tx + 1) * T
                        s.vx = 0.0
        # up and down
        oldy = s.y
        s.y += s.vy * DT
        s.gr = False
        if s.vy < 0:
            for ty in range(fl(s.y), fl(s.y + PH - 0.001) + 1):
                for tx in range(fl(s.x), fl(s.x + PW - 0.001) + 1):
                    t = s.tile(tx, ty)
                    if t == ord("h") and oldy >= (ty + 1) * T - 0.01:
                        s.put(tx, ty, 35)
                        t = 35
                    if t in SOLID:
                        s.y = (ty + 1) * T
                        s.vy = 0.0
        else:
            for ty in range(fl(s.y), fl(s.y + PH - 0.001) + 1):
                for tx in range(fl(s.x), fl(s.x + PW - 0.001) + 1):
                    if s.tile(tx, ty) in SOLID:
                        s.y = ty * T - PH
                        s.vy = 0.0
                        s.gr = True
        tx0, tx1 = fl(s.x), fl(s.x + PW - 0.001)
        # what the cat stands on
        if s.gr:
            fy = fl(s.y + PH + 1)
            for tx in range(tx0, tx1 + 1):
                t = s.tile(tx, fy)
                if t == ord("J"):
                    s.vy = SPRING
                    s.cc = False
                    s.gr = False
                    s.coy = 0
                elif t == ord("c"):
                    s.put(tx, fy, ord("C"))
                    s.crumbs.append([tx, fy, CRUMBLE])
        for c in s.crumbs:
            c[2] -= 1
            if c[2] <= 0:
                s.put(c[0], c[1], SP)
        if s.crumbs:
            s.crumbs = [c for c in s.crumbs if c[2] > 0]

        # traps that wait for the cat
        cx, cy = s.x + PW / 2, s.y + PH / 2
        for tx in range(fl(s.x - 2), fl(s.x + PW + 2 - 0.001) + 1):  # spikes hiding in the floor
            for ty in range(fl(s.y + PH - 1), fl(s.y + PH - 1) + 4):
                if s.tile(tx, ty) == ord("s"):
                    s.put(tx, ty, ord("^"))
        for tx in range(fl(cx - 22), fl(cx + 22) + 1):  # a door that is not a door
            for ty in range(fl(cy - 40), fl(cy + 40) + 1):
                if s.tile(tx, ty) == ord("g") and abs(cx - (tx * T + 8)) < 22:
                    s.put(tx, ty, SP)
                    for yy in range(ty + 1, ROWS):
                        s.put(tx - 1, yy, SP)
                        s.put(tx, yy, SP)
        for tx in range(fl(s.x - 6), fl(s.x + PW + 6 - 0.001) + 1):  # a block that drops
            ty = fl(s.y) - 1
            while ty >= 0:
                t = s.tile(tx, ty)
                if t == ord("T"):
                    s.put(tx, ty, SP)
                    s.blocks.append([tx, ty * T * 1.0, 0.0, 1])
                    break
                if t in SOLID:
                    break
                ty -= 1
        for tx in range(fl(s.x - 14), fl(s.x + PW + 14 - 0.001) + 1):  # a floor block that shoots up
            ty = fl(s.y + PH - 0.001) + 1
            while ty < ROWS:
                t = s.tile(tx, ty)
                if t == ord("U"):
                    s.put(tx, ty, SP)
                    s.blocks.append([tx, ty * T * 1.0, 0.0, -1])
                    break
                if t in SOLID:
                    break
                ty += 1

        # what the cat touches
        res = None
        for ty in range(fl(s.y), fl(s.y + PH - 0.001) + 1):
            for tx in range(tx0, tx1 + 1):
                t = s.tile(tx, ty)
                if t == SP:
                    continue
                c = chr(t)
                X, Y = tx * T, ty * T
                if c == "=":
                    s.put(tx, ty, SP)
                elif c == "^":
                    if s.hit(X + 3, Y + 7, 10, 9):
                        res = "dead"
                elif c == "v":
                    if s.hit(X + 3, Y, 10, 9):
                        res = "dead"
                elif c in "xkb":
                    if s.hit(X + 3, Y + 3, 10, 10):
                        res = "dead"
                elif c in "owZ":
                    s.put(tx, ty, SP)
                elif c == "W":
                    s.put(tx, ty, SP)
                    s.chase = tx * T - 100.0
                elif c == "K":
                    s.put(tx, ty, ord("Q"))
                elif c in "BM":  # a button: the search simply never steps on one
                    if s.hit(X + 2, Y + 10, 12, 6):
                        res = "dead"
                elif c == "G":
                    res = res or "win"

        for b in s.blocks:
            if b[3] < 0:  # on its way up: it goes through everything and is gone
                b[2] = max(b[2] - 1200 * DT, -500.0)
                b[1] += b[2] * DT
                if s.hit(b[0] * T + 1, b[1], 14, 16):
                    res = "dead"
                if b[1] < -32:
                    b[3] = 0
                continue
            b[2] = min(b[2] + 2600 * DT, 600.0)
            b[1] += b[2] * DT
            if s.hit(b[0] * T + 1, b[1], 14, 16):
                res = "dead"
            r = fl(b[1] + 16)
            if r >= ROWS + 2:
                b[3] = 0
            elif s.tile(b[0], r) in SOLID:
                s.put(b[0], r - 1, 35)
                b[3] = 0
        if s.blocks:
            s.blocks = [b for b in s.blocks if b[3]]
        if s.chase is not None:  # the spike wall
            s.chase += CHASE * DT
            if s.x < s.chase + 8 + s.margin:
                res = "dead"

        for f in s.foes:
            if f[0] == "e":
                nx = f[1] + f[3] * 30 * DT
                ftx = fl(nx + (12 if f[3] > 0 else 0))
                if s.tile(ftx, fl(f[2] + 5)) in SOLID or s.tile(ftx, fl(f[2] + 11)) not in SOLID:
                    f[3] = -f[3]
                else:
                    f[1] = nx
            else:
                if not f[5]:
                    if abs(cx - (f[1] + 6)) < 40 and not s.gr and s.y + PH <= f[2]:
                        f[4] = -300.0
                        f[5] = True
                else:
                    f[4] += GRAV * DT
                    f[2] += f[4] * DT
                    if f[2] >= f[6]:
                        f[2] = f[6]
                        f[4] = 0.0
                        f[5] = False
            if s.hit(f[1] + 1, f[2] + 1, 10, 9):
                if s.vy > 0 and s.y + PH - f[2] < 8:
                    f[0] = "-"
                    s.vy = JUMP if J else -220.0
                    s.cc = False
                else:
                    res = "dead"
        if any(f[0] == "-" for f in s.foes):
            s.foes = [f for f in s.foes if f[0] != "-"]

        if s.y > ROWS * T + 16:
            res = "dead"
        return res

    def key(s):
        return (int(s.x // 2), int(s.y // 2), int(s.vy // 40), int(s.vx // 32), s.gr, s.pj, s.cc, s.buf > 0, s.mh,
                tuple((f[0], int(f[1] // 4), int(f[2] // 4), f[3]) for f in s.foes),
                tuple((b[0], int(b[1] // 8), b[3]) for b in s.blocks),
                None if s.chase is None else int(s.chase // 6),
                tuple((c[0], c[1], c[2] // 12) for c in s.crumbs))


# one letter = what is held for STEP ticks: . nothing, L, R, J jump, l left + jump, r right + jump
ACTIONS = {"R": (0, 1, 0), "r": (0, 1, 1), ".": (0, 0, 0), "J": (0, 0, 1), "L": (1, 0, 0), "l": (1, 0, 1)}
STEP = 12


def run(rows, tape, start=None, margin=0.0):
    """Plays a tape. Returns (result, sim)."""
    s = Sim(rows, start, margin)
    for ch in tape:
        L, R, J = ACTIONS[ch]
        for _ in range(STEP):
            res = s.tick(L, R, J)
            if res:
                return res, s
    return None, s


def solve(rows, start=None, margin=1.0, limit=400000, weight=1.4):
    """Looks for a way to the door, holding each choice for a tenth of a second. Returns the tape or None."""
    goal = max(r.find("G") for r in rows) * T
    s0 = Sim(rows, start, margin)
    nodes = [(-1, "")]
    heap = [(0.0, 0, s0)]
    seen = {s0.key()}
    n = 0
    while heap and n < limit:
        _, idx, s = heapq.heappop(heap)
        n += 1
        for a, (L, R, J) in ACTIONS.items():
            c = s.copy()
            res = None
            for _ in range(STEP):
                res = c.tick(L, R, J)
                if res:
                    break
            if res == "dead":
                continue
            nodes.append((idx, a))
            if res == "win":
                tape, i = [], len(nodes) - 1
                while i > 0:
                    tape.append(nodes[i][1])
                    i = nodes[i][0]
                return "".join(reversed(tape))
            k = c.key()
            if k in seen:
                nodes.pop()
                continue
            seen.add(k)
            h = abs(goal - c.x) / RUN * 120
            heapq.heappush(heap, (c.t + weight * h, len(nodes) - 1, c))
    return None
