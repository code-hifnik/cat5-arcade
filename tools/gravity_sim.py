# A Python copy of tick() in src/gravity.cpp (GRAVITY CAT). It is used by gravity_levels.py to
# find a way through every level, and by gravity_test.py to compare with the real M5.
# Everything is whole numbers (1 pixel = 256 units, one step = 1/120 second), so this copy and
# the M5 give exactly the same result. If tick() changes, change this file the same way.

PX = 256
TILE = 16 * PX
HB = 10 * PX             # half the size of the cat
BH = 8 * PX               # half the size of a crate or magnet
RUN = 192
ACC_G, ACC_A = 24, 12
JUMP = 619
GRAV, VMAX = 16, 768
BRAKE = 48                # the engine underneath: it stops a fall
FASTG, VFAST = 32, 1216   # the engine on top
PUSH = 96
COY, BUF = 8, 10
GX = (0, 1, 0, -1)        # gravity 0 = down the screen, 1 = to the right, 2 = up, 3 = left
GY = (1, 0, -1, 0)
NONE, DIED, WIN, CHECK = 0, 1, 2, 3
STEP = 12                 # one letter of a tape is this many steps


class Sim:
    def __init__(self, rows):
        self.rows = [list(r) for r in rows]
        self.w, self.h = len(rows[0]), len(rows)
        self.blocks = []  # [x, y, speed, kind]
        self.ks = []
        sx = sy = 1
        for ty in range(self.h):
            for tx in range(self.w):
                c = self.rows[ty][tx]
                if c == 'P':
                    sx, sy = tx, ty
                    self.rows[ty][tx] = ' '
                elif c in 'BM':
                    self.blocks.append([tx * TILE + TILE // 2, ty * TILE + TILE // 2, 0, c])
                    self.rows[ty][tx] = ' '
                elif c == 'K':
                    self.ks.append((tx, ty))
        # 1 = solid, 2 = a door
        self.sol = [[1 if c in '#x' else 2 if c == 'D' else 0 for c in r] for r in self.rows]
        self.px, self.py = sx * TILE + TILE // 2, (sy + 1) * TILE - HB
        self.vx = self.vy = 0
        self.hs = HB
        self.g = 0
        self.grounded = self.prevU = self.door = False
        self.buf = self.coy = 0
        self.kmask = 0
        self.t = 0

    def clone(self):
        c = Sim.__new__(Sim)
        c.__dict__.update(self.__dict__)
        c.blocks = [b[:] for b in self.blocks]
        return c

    def set_grav(self, n):
        if n == self.g:
            return
        self.g = n
        self.grounded = False
        self.coy = 0
        for b in self.blocks:
            b[2] = 0

    def free(self, cx, cy, h):
        sol, door = self.sol, self.door
        for ty in range((cy - h) >> 12, ((cy + h - 1) >> 12) + 1):
            row = sol[ty]
            for tx in range((cx - h) >> 12, ((cx + h - 1) >> 12) + 1):
                v = row[tx]
                if v == 1 or (v == 2 and not door):
                    return False
        for b in self.blocks:
            if abs(cx - b[0]) < h + BH and abs(cy - b[1]) < h + BH:
                return False
        return True

    # Moves a box d along one axis and stops it at whatever is in the way.
    # Returns where it ends and what stopped it: -1 nothing, -2 a wall, -3 the cat, 0.. a block.
    def slide(self, cx, cy, h, axis, d, skip, cat):
        if axis == 0:
            cx += d
            lim = cx
        else:
            cy += d
            lim = cy
        hit = -1
        sol, door = self.sol, self.door
        for ty in range((cy - h) >> 12, ((cy + h - 1) >> 12) + 1):
            row = sol[ty]
            for tx in range((cx - h) >> 12, ((cx + h - 1) >> 12) + 1):
                v = row[tx]
                if v == 1 or (v == 2 and not door):
                    t = tx if axis == 0 else ty
                    if d > 0:
                        e = (t << 12) - h
                        if e < lim:
                            lim, hit = e, -2
                    else:
                        e = ((t + 1) << 12) + h
                        if e > lim:
                            lim, hit = e, -2
        for i, b in enumerate(self.blocks):
            if i != skip and abs(cx - b[0]) < h + BH and abs(cy - b[1]) < h + BH:
                if d > 0:
                    e = b[axis] - BH - h
                    if e < lim:
                        lim, hit = e, i
                else:
                    e = b[axis] + BH + h
                    if e > lim:
                        lim, hit = e, i
        if cat and abs(cx - self.px) < h + self.hs and abs(cy - self.py) < h + self.hs:
            c = self.px if axis == 0 else self.py
            if d > 0:
                e = c - self.hs - h
                if e < lim:
                    lim, hit = e, -3
            else:
                e = c + self.hs + h
                if e > lim:
                    lim, hit = e, -3
        return lim, hit

    def on_tile(self, cx, cy, hx, hy, ch):
        rows = self.rows
        for ty in range((cy - hy) >> 12, ((cy + hy - 1) >> 12) + 1):
            for tx in range((cx - hx) >> 12, ((cx + hx - 1) >> 12) + 1):
                if 0 <= ty < self.h and 0 <= tx < self.w and rows[ty][tx] == ch:
                    return True
        return False

    def any_on(self, ch):
        if self.on_tile(self.px, self.py, self.hs, self.hs, ch):
            return True
        for b in self.blocks:
            if self.on_tile(b[0], b[1], BH, BH, ch):
                return True
        return False

    # One step. L R U D are as the cat feels them: U is away from the ground.
    def tick(self, L, R, U, D):
        self.t += 1
        g = self.g
        gx, gy = GX[g], GY[g]
        rx, ry = gy, -gx
        va = self.vx * gx + self.vy * gy  # speed towards the ground
        vc = self.vx * rx + self.vy * ry  # speed along the ground

        want = ((1 if R else 0) - (1 if L else 0)) * RUN
        a = ACC_G if self.grounded else ACC_A
        if vc < want:
            vc = min(vc + a, want)
        elif vc > want:
            vc = max(vc - a, want)

        if U and not self.prevU:
            self.buf = BUF
        elif self.buf > 0:
            self.buf -= 1
        self.prevU = U
        if self.grounded:
            self.coy = COY
        elif self.coy > 0:
            self.coy -= 1
        if self.buf > 0 and self.coy > 0:
            va = -JUMP
            self.buf = self.coy = 0
            self.grounded = False

        if U and not self.grounded and va >= 0:  # the engine underneath: brakes, then hovers
            va = max(va - BRAKE, 0)
        elif D and not self.grounded:  # the engine on top
            va = min(va + FASTG, VFAST)
        elif va > VMAX:
            va = max(va - BRAKE, VMAX)
        else:
            va = min(va + GRAV, VMAX)

        # along the ground; a cat on its feet pushes blocks
        if vc != 0:
            axis = 0 if rx else 1
            dd = vc * (rx if rx else ry)
            n, hit = self.slide(self.px, self.py, self.hs, axis, dd, -1, False)
            if hit >= 0 and self.grounded:
                dd = max(-PUSH, min(PUSH, dd))
                b = self.blocks[hit]
                b[axis], _ = self.slide(b[0], b[1], BH, axis, dd, hit, False)
                n, hit = self.slide(self.px, self.py, self.hs, axis, dd, -1, False)
                vc = max(-PUSH, min(PUSH, vc))
            elif hit != -1:
                vc = 0
            if axis == 0:
                self.px = n
            else:
                self.py = n

        # towards the ground
        axis = 0 if gx else 1
        sg = gx if gx else gy
        self.grounded = False
        if va != 0:
            n, hit = self.slide(self.px, self.py, self.hs, axis, va * sg, -1, False)
            if axis == 0:
                self.px = n
            else:
                self.py = n
            if hit != -1:
                if va > 0:
                    self.grounded = True
                va = 0
        self.vx = va * gx + vc * rx
        self.vy = va * gy + vc * ry

        # crates fall; magnets stay where they are
        for i, b in enumerate(self.blocks):
            if b[3] != 'B':
                continue
            b[2] = min(b[2] + GRAV, VMAX)
            n, hit = self.slide(b[0], b[1], BH, axis, b[2] * sg, i, True)
            b[axis] = n
            if hit != -1:
                b[2] = 0

        # a button holds the doors open; a door also waits while something is in it
        if self.any_on('b'):
            self.door = True
        elif self.door:
            self.door = self.any_on('D')

        if self.on_tile(self.px, self.py, self.hs + PX, self.hs, 'x') or \
           self.on_tile(self.px, self.py, self.hs, self.hs + PX, 'x'):
            return DIED
        ev = NONE
        if self.grounded:
            for i, (tx, ty) in enumerate(self.ks):
                if not self.kmask & (1 << i) and \
                   abs(self.px - (tx * TILE + TILE // 2)) < self.hs + TILE // 2 and \
                   abs(self.py - (ty * TILE + TILE // 2)) < self.hs + TILE // 2:
                    self.kmask |= 1 << i
                    ev = CHECK
        if self.on_tile(self.px, self.py, self.hs, self.hs, 'G'):
            return WIN
        return ev

    # Plays a tape: 0-3 turn gravity, every other letter is STEP steps of
    # . nothing, L R U D, l = U+L, r = U+R, a = D+L, b = D+R.
    def play(self, tape):
        for ch in tape:
            if ch in '0123':
                self.set_grav(int(ch))
                continue
            L, R = ch in 'Lla', ch in 'Rrb'
            U, D = ch in 'Ulru', ch in 'Dabu'
            for _ in range(STEP):
                ev = self.tick(L, R, U, D)
                if ev in (DIED, WIN):
                    return ev
        return NONE
