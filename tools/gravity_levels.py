# The levels of GRAVITY CAT. Run this after every change:
#
#   python tools/gravity_levels.py
#
# It builds every level, looks for a way through it with gravity_sim.py (a Python copy of
# tick() in src/gravity.cpp), and only then writes src/gravity_levels.h and
# tools/gravity_tapes.txt. gravity_test.py plays those tapes on the real M5.
#
# Tiles:  #  wall            x  zapper: deadly to touch, but a block may lie on it
#         P  the cat starts here (standing on the tile below)
#         G  the charging station (the goal)
#         K  checkpoint: counts when the cat stands on something next to it
#         B  crate: falls the way gravity points       M  magnet: never falls
#         b  button: a block or the cat on it opens every door       D  door
#
# A level is made the way the game was planned: first the route of the cat (the "legs"
# below, each one a place or a thing that must become true), then the walls around it.
# The search has to find every leg in turn, starting where the leg before ended.
import heapq
import os
import random
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gravity_sim import Sim, PX, TILE, DIED, WIN, STEP  # noqa: E402

ACTS = '.LRUDlrab0123'


def tile_of(v):
    return v >> 12


def dist(x, y, tx, ty, speed=40.0):  # in letters of tape; speed = pixels in one letter
    return (abs(x - (tx * TILE + TILE // 2)) + abs(y - (ty * TILE + TILE // 2))) / (speed * PX)


def key(s):
    return (s.px >> 10, s.py >> 10, s.vx >> 7, s.vy >> 7, s.g, s.hs, s.grounded, s.door, s.prevU, s.kmask,
            tuple((b[0] >> 10, b[1] >> 10) for b in s.blocks))


# Looks for a tape that makes done(sim) true. guess(sim) says roughly how far it still is.
def search(start, done, guess, last, limit=400000):
    seen = {key(start)}
    heap = [(guess(start) * 2, 0, 0, start, '')]
    n = 0
    while heap and n < limit:
        _, _, depth, s, tape = heapq.heappop(heap)
        for a in ACTS:
            if a in '0123' and int(a) == s.g:
                continue
            c = s.clone()
            step = a + '.' if a in '0123' else a
            ev = c.play(step)
            if ev == DIED or (ev == WIN and not last):
                continue
            if (ev == WIN) if last else done(c):
                return c, tape + step
            k = key(c)
            if k in seen:
                continue
            seen.add(k)
            n += 1
            heapq.heappush(heap, (depth + 1 + guess(c) * 2, n, depth + 1, c, tape + step))
    return None, ''


def blank(w, h):
    return [['#'] * w for _ in range(h)]


def carve(g, x0, y0, x1, y1, c=' '):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            g[y][x] = c


# Turns the solid rock round the rooms into a labyrinth: ways two squares wide with walls one
# square thick, full of dead ends and empty halls. Every piece of labyrinth hangs on the level
# by one single door, and two pieces never meet, so it is never a way round a puzzle: whoever
# goes in has to come back out the same way. Doors are only cut into the rooms in "allowed"
# (x0, y0, x1, y1), so that no crate finds a new hole to slide into.
def maze(g, allowed, seed, size=(6, 70)):
    rnd = random.Random(seed)
    w, h = len(g[0]), len(g)
    ni, nj = (w - 1) // 3, (h - 1) // 3
    owner = {}

    def avail(i, j):  # a cell is 2 x 2 squares, with a wall of its own all round
        if not (0 <= i < ni and 0 <= j < nj) or (i, j) in owner:
            return False
        return all(g[y][x] == '#' for y in range(3 * j, 3 * j + 4) for x in range(3 * i, 3 * i + 4))

    def room(x, y):
        return 0 <= x < w and 0 <= y < h and g[y][x] == ' ' and \
            any(x0 <= x <= x1 and y0 <= y <= y1 for x0, y0, x1, y1 in allowed)

    def rock(x, y):
        return 0 < x < w - 1 and 0 < y < h - 1 and g[y][x] == '#'

    def door(i, j):  # the squares to cut from this cell to a room next to it
        ways = [(1, 0), (-1, 0), (0, 1), (0, -1)]
        rnd.shuffle(ways)
        for dx, dy in ways:
            cut = []
            for d in range(1, 5):
                if dx:
                    x = 3 * i + (2 + d if dx > 0 else 1 - d)
                    pair, side = [(x, 3 * j + 1), (x, 3 * j + 2)], [(x, 3 * j), (x, 3 * j + 3)]
                else:
                    y = 3 * j + (2 + d if dy > 0 else 1 - d)
                    pair, side = [(3 * i + 1, y), (3 * i + 2, y)], [(3 * i, y), (3 * i + 3, y)]
                if d > 1 and all(room(x, y) for x, y in pair):
                    return cut
                if not all(rock(x, y) for x, y in pair) or not all(0 <= x < w and 0 <= y < h and g[y][x] == '#' for x, y in side):
                    break
                cut += pair
        return None

    def open_cell(i, j):
        for y in (3 * j + 1, 3 * j + 2):
            for x in (3 * i + 1, 3 * i + 2):
                g[y][x] = ' '

    def join(a, b):  # the two squares of wall between two cells next to each other
        (i, j), (k, l) = min(a, b), max(a, b)
        if k > i:
            g[3 * j + 1][3 * k] = g[3 * j + 2][3 * k] = ' '
        else:
            g[3 * l][3 * i + 1] = g[3 * l][3 * i + 2] = ' '

    cells = [(i, j) for i in range(ni) for j in range(nj)]
    rnd.shuffle(cells)
    tree = 0
    for c in cells:
        if not avail(*c):
            continue
        cut = door(*c)
        if cut is None:
            continue
        tree += 1
        for x, y in cut:
            g[y][x] = ' '
        open_cell(*c)
        owner[c] = tree
        tips, want, n = [c], rnd.randint(*size), 1
        while tips and n < want:
            t = tips[-1] if rnd.random() < 0.7 else rnd.choice(tips)
            near = [(t[0] + dx, t[1] + dy) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)) if avail(t[0] + dx, t[1] + dy)]
            if not near:
                tips.remove(t)
                continue
            nx = rnd.choice(near)
            open_cell(*nx)
            join(t, nx)
            owner[nx] = tree
            tips.append(nx)
            n += 1
    # here and there four cells become one hall, sometimes with a pillar left in the middle
    for (i, j), t in sorted(owner.items()):
        four = [(i, j), (i + 1, j), (i, j + 1), (i + 1, j + 1)]
        if all(owner.get(c) == t for c in four) and rnd.random() < 0.4:
            join(four[0], four[1]); join(four[2], four[3]); join(four[0], four[2]); join(four[1], four[3])
            if rnd.random() < 0.5:
                g[3 * j + 3][3 * i + 3] = ' '
    return tree


# ---------- level 1: WAKE UP ----------
# Room A (start): the way out is a shaft in the ceiling, too high to jump: turn gravity.
# Room B: a low tunnel.
# Room C: zappers all round a window half way up the far wall: jump and turn, or walk up
#         the near wall and turn right round.
# Room D: a crate, a magnet hanging in the air and a button in a hole in the wall. The crate
#         gets into the hole by gravity alone: left (it stops at the bump in the floor), up (it
#         stops under the magnet), left again. That opens the door in the floor.
# Then a long drop with a way out in its side: stop the fall to catch it. No harm if you miss.
def level1():
    g = blank(46, 30)
    carve(g, 1, 22, 10, 28)        # room A
    carve(g, 8, 16, 9, 21)         # the shaft up
    carve(g, 1, 10, 14, 15)        # room B
    carve(g, 15, 14, 19, 15)       # the tunnel
    carve(g, 20, 9, 29, 15)        # room C
    carve(g, 20, 8, 29, 8, 'x')
    carve(g, 30, 9, 30, 10, 'x')
    carve(g, 30, 14, 30, 15, 'x')
    carve(g, 30, 11, 31, 13)       # the window
    carve(g, 32, 4, 43, 15)        # room D
    carve(g, 38, 3, 43, 3, 'x')
    g[9][31] = 'b'                 # the button in its hole
    g[15][35] = '#'                # the bump
    carve(g, 40, 16, 41, 16, 'D')
    carve(g, 40, 17, 41, 27)       # the drop
    carve(g, 42, 21, 44, 22)       # the way out of it
    g[22][44] = 'G'
    g[28][3] = 'P'
    g[15][21] = 'K'
    g[12][43] = 'K'
    g[15][38] = 'B'
    g[8][36] = 'M'
    maze(g, [(1, 22, 10, 28), (1, 10, 14, 15), (20, 9, 29, 15), (40, 17, 41, 27)], 11)
    rows = [''.join(r) for r in g]

    def k_at(tx, ty):
        ks = [(x, y) for y, r in enumerate(rows) for x, c in enumerate(r) if c == 'K']
        return 1 << ks.index((tx, ty))

    def crate_at(tx, ty):
        return lambda s: tile_of(s.blocks[1][0]) == tx and tile_of(s.blocks[1][1]) == ty and s.blocks[1][2] == 0 \
            and s.blocks[1][0] % TILE == TILE // 2 and s.blocks[1][1] % TILE == TILE // 2

    legs = [  # (what for, is it done?, how far is it?)
        ('up the shaft, on the floor of room B',
         lambda s: s.g == 0 and s.grounded and tile_of(s.py) == 15 and 11 <= tile_of(s.px) <= 14,
         lambda s: dist(s.px, s.py, 12, 15)),
        ('through the tunnel', lambda s: s.kmask & k_at(21, 15), lambda s: dist(s.px, s.py, 21, 15)),
        ('through the window', lambda s: s.kmask & k_at(43, 12), lambda s: dist(s.px, s.py, 43, 12)),
        ('crate at the bump', lambda s: crate_at(36, 15)(s) and s.grounded,
         lambda s: dist(s.blocks[1][0], s.blocks[1][1], 36, 15)),
        ('crate under the magnet', lambda s: crate_at(36, 9)(s) and s.grounded,
         lambda s: dist(s.blocks[1][0], s.blocks[1][1], 36, 9)),
        ('crate on the button', lambda s: s.door and crate_at(31, 9)(s) and s.grounded,
         lambda s: dist(s.blocks[1][0], s.blocks[1][1], 31, 9)),
        ('through the door', lambda s: 40 <= tile_of(s.px) <= 41 and tile_of(s.py) >= 17,
         lambda s: dist(s.px, s.py, 40, 17)),
        ('to the charger', None, lambda s: dist(s.px, s.py, 44, 22)),
    ]
    return 'WAKE UP', rows, legs


# ---------- level 2: THE LID ----------
# Room 1: the way out is a narrow shaft in the ceiling: turn upside down right under it.
# Room 2: the crate belongs in the pit with the button (slide it to the right wall, let it drop).
#         The door is in the ceiling, and turning upside down would lift the crate out again:
#         push the magnet over the pit first. A magnet never falls, so it is a lid.
# Room 3 and a tunnel with the checkpoint.
# The zapper hall: every wall is deadly. Fall to the right, stop with the engine underneath,
#         turn upside down and fly up into the hole in the ceiling.
# The last hall: the charger stands on an island in the air. Nobody can walk there: the cat
#         has to fall onto it, from the ceiling or from a wall.
def level2():
    g = blank(52, 38)
    carve(g, 1, 31, 10, 36)        # room 1
    carve(g, 3, 28, 4, 30)         # the narrow shaft
    carve(g, 1, 20, 16, 27)        # room 2
    g[28][16] = 'b'                # the pit with the button
    carve(g, 12, 19, 13, 19, 'D')
    carve(g, 1, 10, 20, 18)        # room 3
    carve(g, 27, 11, 44, 23, 'x')  # the zapper hall
    carve(g, 28, 12, 43, 22)
    carve(g, 27, 15, 27, 19, '#')  # a safe frame round the way in...
    carve(g, 21, 16, 27, 18)       # the tunnel
    carve(g, 39, 11, 43, 11, '#')  # ...and round the way out
    carve(g, 40, 9, 42, 11)        # the shaft up
    carve(g, 32, 1, 50, 8)         # the last hall
    carve(g, 44, 5, 46, 5, '#')    # an island in the air, with the charger on it
    g[4][45] = 'G'
    g[36][6] = 'P'
    g[18][25] = 'K'
    g[27][6] = 'M'
    g[27][10] = 'B'
    maze(g, [(1, 31, 10, 36), (1, 10, 20, 18), (32, 1, 50, 8)], 22)
    rows = [''.join(r) for r in g]
    mid = TILE // 2

    def crate_in(s):
        b = s.blocks[1]
        return s.door and tile_of(b[0]) == 16 and tile_of(b[1]) == 28 and b[2] == 0

    legs = [
        ('up the narrow shaft into room 2',
         lambda s: s.grounded and 20 <= tile_of(s.py) <= 27 and tile_of(s.px) <= 16,
         lambda s: dist(s.px, s.py, 3, 26)),
        ('crate in the pit', lambda s: crate_in(s) and s.grounded,
         lambda s: dist(s.blocks[1][0], s.blocks[1][1], 16, 28)),
        ('behind the magnet',
         lambda s: crate_in(s) and s.grounded and s.g == 0 and tile_of(s.py) == 27 and
         s.px < s.blocks[0][0] and tile_of(s.blocks[0][1]) == 27,
         lambda s: dist(s.px, s.py, 4, 27)),
        ('magnet over the pit', lambda s: crate_in(s) and s.blocks[0][0] == 16 * TILE + mid and tile_of(s.blocks[0][1]) == 27,
         lambda s: dist(s.blocks[0][0], s.blocks[0][1], 16, 27, 4.5)),  # pushing is slow
        ('up through the door',
         lambda s: s.door and s.grounded and 10 <= tile_of(s.py) <= 18 and tile_of(s.px) <= 20,
         lambda s: dist(s.px, s.py, 12, 12)),
        ('to the checkpoint', lambda s: s.kmask, lambda s: dist(s.px, s.py, 25, 18)),
        ('across the zapper hall', lambda s: tile_of(s.py) <= 8 and tile_of(s.px) >= 32,
         lambda s: dist(s.px, s.py, 41, 6)),
        ('to the charger', None, lambda s: dist(s.px, s.py, 45, 4)),
    ]
    return 'THE LID', rows, legs


LEVELS = [level1, level2]


def solve(name, rows, legs):
    for r in rows:
        assert len(r) == len(rows[0])
    assert all(c == '#' for c in rows[0] + rows[-1]) and all(r[0] == '#' and r[-1] == '#' for r in rows), 'needs a wall all round'
    s = Sim(rows)
    tape = ''
    for i, (what, done, guess) in enumerate(legs):
        t0 = time.time()
        s2, part = search(s, done, guess, i == len(legs) - 1)
        if not part:
            print('  NO WAY: ' + what)
            return None
        print('  %-40s %3d letters  %.1f s' % (what, len(part), time.time() - t0))
        s, tape = s2, tape + part
    check = Sim(rows)
    assert check.play(tape) == WIN
    return tape


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    out = ['// Written by tools/gravity_levels.py. Do not edit by hand: edit that file and run it.',
           '#pragma once', '',
           'struct GravLevel {', '  const char* name;', '  uint8_t w, h;', '  const char* const* rows;', '};', '']
    tapes = []
    table = []
    for n, make in enumerate(LEVELS):
        name, rows, legs = make()
        print('level %d: %s  (%d x %d)' % (n + 1, name, len(rows[0]), len(rows)))
        for r in rows:
            print('    ' + r)
        tape = solve(name, rows, legs)
        if tape is None:
            print('nothing written')
            return 1
        print('  a way through: %d letters, %.0f seconds' % (len(tape), len(tape) * STEP / 120.0))
        tapes.append('%d %s' % (n + 1, tape))
        out.append('static const char* const GRAV_ROWS_%d[] = {' % (n + 1))
        out += ['  "%s",' % r for r in rows]
        out += ['};', '']
        table.append('  {"%s", %d, %d, GRAV_ROWS_%d},' % (name, len(rows[0]), len(rows), n + 1))
    out += ['static const GravLevel GRAV_LEVELS[] = {'] + table + ['};',
            'const int N_GRAV = sizeof(GRAV_LEVELS) / sizeof(GRAV_LEVELS[0]);', '']
    open(os.path.join(here, '..', 'src', 'gravity_levels.h'), 'w', newline='\n').write('\n'.join(out))
    open(os.path.join(here, 'gravity_tapes.txt'), 'w', newline='\n').write('\n'.join(tapes) + '\n')
    print('written: src/gravity_levels.h, tools/gravity_tapes.txt')
    return 0


if __name__ == '__main__':
    sys.exit(main())
