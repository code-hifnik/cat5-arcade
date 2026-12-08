# Paints the textures of JUNK JALOPY's space ship parts: the four engines, the fuel tank, the pump, the reactor,
# the cooler, the armor, the shield, the turret, the fix bot, the solar panel, and the flame of an engine.
#
#   python tools/jalopy_textures.py                 writes src/space_tex.h
#   python tools/jalopy_textures.py preview.png     also saves a big picture of all of them
#
# A part is painted on a square from -0.5 to 0.5 (u to the right, v down), from many layers. The light comes from the
# top left. Every part is made in three sizes: 24 pixels (garage), 16 (flying) and 12 (parts list), because shrinking
# on the M5 would lose lines. The colours are the 256 the M5's picture has (RGB332).
import math
import os
import struct
import sys
import zlib

SIZES = (24, 16, 12)
SUB = 6          # every pixel is the average of SUB x SUB points
CLEAR = 0xE3     # this colour (pink) means: nothing here


# ---------- shapes: True where the point is inside ----------
def box(u, v, u0, v0, u1, v1, r=0.0):
    if not (u0 <= u <= u1 and v0 <= v <= v1): return False
    du, dv = max(u0 + r - u, u - (u1 - r), 0), max(v0 + r - v, v - (v1 - r), 0)
    return du * du + dv * dv <= r * r or r == 0


def disc(u, v, cu, cv, r):
    return (u - cu) ** 2 + (v - cv) ** 2 <= r * r


def tri(u, v, a, b, c):
    def side(p, q): return (u - q[0]) * (p[1] - q[1]) - (p[0] - q[0]) * (v - q[1])
    d = side(a, b), side(b, c), side(c, a)
    return not (min(d) < 0 < max(d))


# ---------- light ----------
def mul(c, k):
    return tuple(min(255.0, max(0.0, x * k)) for x in c)


def mix(a, b, t):
    t = min(1.0, max(0.0, t))
    return tuple(x + (y - x) * t for x, y in zip(a, b))


def tube(c, x):
    """The colour of a round pipe; x = -1 .. 1 across it. Bright where it looks at the light, dark at the edges."""
    k = 0.32 + 0.85 * max(0.0, math.cos((x + 0.4) * 1.45)) ** 1.2
    out = mul(c, k)
    return mix(out, (255, 255, 255), 0.75 * max(0.0, 1 - abs(x + 0.42) / 0.2))


def ball(c, du, dv):
    """The colour of a ball; du, dv = -1 .. 1 from its middle"""
    d = math.hypot(du + 0.35, dv + 0.35)
    out = mul(c, 1.15 - 0.6 * d)
    return mix(out, (255, 255, 255), 1 - d / 0.3)


def bevel(c, u, v, u0, v0, u1, v1, w=0.06):
    """A plate with a light edge at the top and left and a dark one at the bottom and right"""
    if min(u - u0, v - v0) < w and min(u - u0, v - v0) <= min(u1 - u, v1 - v): return mul(c, 1.35)
    if min(u1 - u, v1 - v) < w: return mul(c, 0.55)
    return mul(c, 1.05 - 0.25 * (u - u0 + v - v0) / (u1 - u0 + v1 - v0))


STEEL, DARK, PIT = (186, 194, 212), (70, 76, 96), (22, 24, 34)
GOLD, COPPER = (240, 190, 70), (214, 120, 60)


# ---------- the parts: colour of a point, or None ----------
def engine(colour):
    """A rocket engine that pushes to the right: the bell on the left, then the burning chamber, the turbo pump, the mount"""
    def paint(u, v):
        # the arrow is the most important thing: it lies on top of everything
        if tri(u, v, (0.43, 0), (0.15, -0.21), (0.15, 0.21)) or box(u, v, -0.08, -0.08, 0.16, 0.08):
            return mix(colour, (255, 255, 255), 0.45 * (v < -0.02))
        if tri(u, v, (0.5, 0), (0.11, -0.285), (0.11, 0.285)) or box(u, v, -0.12, -0.12, 0.14, 0.12):
            if box(u, v, -0.5, -0.5, 0.5, 0.5): return PIT
        if box(u, v, 0.42, -0.44, 0.5, 0.44):  # the mount, with warning stripes
            return (250, 205, 40) if (v * 5 + 10) % 1 < 0.5 else (40, 40, 48)
        if box(u, v, 0.1, -0.4, 0.43, 0.4, 0.05): return bevel((104, 112, 140), u, v, 0.1, -0.4, 0.43, 0.4)
        for s in (-1, 1):  # the fuel lines
            if abs(v - s * 0.31) < 0.045 and -0.16 < u < 0.12: return tube(COPPER, (v - s * 0.31) / 0.045)
            if abs(u + 0.16) < 0.045 and 0.16 < s * v < 0.35: return tube(COPPER, (u + 0.16) / 0.045)
        for a in (-0.13, 0.07):  # two golden rings round the chamber
            if box(u, v, a, -0.27, a + 0.06, 0.27): return tube(GOLD, v / 0.27)
        if box(u, v, -0.14, -0.23, 0.12, 0.23): return tube(STEEL, v / 0.23)
        if -0.5 <= u <= -0.12:  # the bell: blue and purple from the heat at its mouth
            t = (-0.12 - u) / 0.38
            h = 0.14 + 0.34 * t ** 0.8
            if abs(v) <= h:
                if u < -0.42: return mix((255, 240, 170), (235, 70, 20), abs(v) / h * 1.1)  # the glowing mouth
                c = mix(mix((225, 228, 240), (250, 190, 90), t * 2.2), (110, 130, 250), t * 2.4 - 1.2)
                if 0.3 < t < 0.4 or 0.62 < t < 0.7: c = mul(c, 0.5)  # cooling pipes
                return tube(c, v / h)
        return None
    return paint


def tank(u, v):
    if box(u, v, 0.05, -0.25, 0.21, 0.25, 0.03):  # the window of the fuel gauge (the M5 draws the fuel in it)
        return PIT if box(u, v, 0.08, -0.22, 0.18, 0.22) else (240, 240, 250)
    for s in (-1, 1):  # two steel straps
        if abs(v - s * 0.31) < 0.035 and abs(u) < 0.46: return tube(DARK, u / 0.46)
    if box(u, v, -0.42, -0.5, 0.42, 0.5, 0.24):
        c = (255, 130, 30) if abs(v) < 0.31 else (236, 238, 244)
        # a drop of fuel
        if disc(u, v, -0.17, 0.07, 0.115) or tri(u, v, (-0.17, -0.2), (-0.275, 0.03), (-0.065, 0.03)): return (255, 244, 210)
        return tube(c, u / 0.44)
    if abs(u) < 0.12: return tube(STEEL, u / 0.12)
    return None


def pump(u, v):
    r = math.hypot(u, v)
    if r < 0.1: return ball(GOLD, u / 0.1, v / 0.1)
    if r < 0.31:  # the wheel with its blades
        a = (math.atan2(v, u) + r * 3.5) / (2 * math.pi) * 6 % 1
        return mix((255, 236, 130), (226, 160, 30), r / 0.31) if a < 0.46 else PIT
    if r < 0.43: return mix(ball((70, 140, 235), u / 0.43, v / 0.43), (160, 205, 255), 0.6 * (r < 0.335))
    for p, q in ((u, v), (v, u)):  # pipes to all four sides, with flanges
        if abs(p) > 0.42 and abs(q) < 0.2: return tube(STEEL, q / 0.2)
        if abs(q) < 0.14: return tube(COPPER, q / 0.14)
    if box(u, v, -0.4, -0.4, 0.4, 0.4, 0.06): return bevel(DARK, u, v, -0.4, -0.4, 0.4, 0.4)
    return None


def reactor(u, v):
    r, a = math.hypot(u, v), math.atan2(v, u)
    if r < 0.3:  # the window: a glowing core with the sign for radiation
        if r < 0.065: return (20, 50, 20)
        if 0.1 < r < 0.26 and (a / (2 * math.pi) * 3 + 0.25) % 1 < 0.5: return (20, 50, 20)
        return mix((225, 255, 150), (60, 220, 60), r / 0.3)
    if r < 0.36: return ball(GOLD, u / 0.36, v / 0.36)
    if abs(u) + abs(v) > 0.8 or max(abs(u), abs(v)) > 0.5: return None
    for s in (-1, 1):
        for t in (-1, 1):
            if disc(u, v, s * 0.33, t * 0.33, 0.055): return ball((230, 234, 245), (u - s * 0.33) / 0.055, (v - t * 0.33) / 0.055)
    if max(abs(u), abs(v)) > 0.44 or abs(u) + abs(v) > 0.73: return mul((120, 128, 150), 1.4 if u + v < 0 else 0.5)
    return mul((112, 120, 144), 1.1 - 0.35 * (u + v))


def cooler(u, v):
    for s in (-1, 1):  # a blue pipe at the top and the bottom
        if abs(v - s * 0.4) < 0.085 and abs(u) < 0.5: return tube((60, 130, 240), (v - s * 0.4) / 0.085)
    if abs(v) < 0.34 and abs(u) < 0.47:
        k = (u + 0.47) / 0.94 * 5
        x = k % 1
        if x > 0.68: return (14, 34, 70)
        c = mix((245, 252, 255), (110, 195, 240), abs(v + 0.1) / 0.4)
        return mul(c, 1.1 if x < 0.3 else 0.8)
    return None


def armor(u, v):
    if not box(u, v, -0.5, -0.5, 0.5, 0.5, 0.07): return None
    for s in (-1, 1):
        for t in (-1, 1):
            if disc(u, v, s * 0.33, t * 0.33, 0.07): return ball((240, 244, 255), (u - s * 0.33) / 0.07, (v - t * 0.33) / 0.07)
    e = u - 0.13 + abs(v) * 0.75  # two thick plates that meet in a wedge, its point to the front
    if abs(v) < 0.4:
        if -0.06 < e < 0.0 or -0.3 < e < -0.24: return (36, 42, 60)
        if 0.0 <= e < 0.05 or -0.24 <= e < -0.2: return (214, 222, 240)
    if (u * 1.7 + v * 0.6 + 3.1) % 1 < 0.035 and v > 0.05: return (84, 92, 116)  # scratches
    return bevel((136, 148, 178), u, v, -0.5, -0.5, 0.5, 0.5, 0.08)


def shield(u, v):
    r = math.hypot(u, v + 0.06)
    if r < 0.21: return ball((70, 220, 255), u / 0.21, (v + 0.06) / 0.21)
    if 0.27 < r < 0.36 and v < 0.2: return mix((255, 170, 255), (170, 50, 235), (u + v + 0.5))  # the coil round the ball
    if r < 0.4 and v < 0.2: return PIT if r < 0.27 else mul((110, 40, 160), 0.8)
    if box(u, v, -0.46, 0.16, 0.46, 0.5, 0.06):
        if box(u, v, -0.34, 0.28, 0.34, 0.38): return (70, 220, 255) if (u * 9 + 10) % 1 < 0.6 else PIT
        return bevel((104, 100, 140), u, v, -0.46, 0.16, 0.46, 0.5)
    return None


def turret(u, v):
    """A gun tower with cat ears. The barrel looks to the right: to the front"""
    if box(u, v, 0.4, -0.16, 0.5, 0.1): return tube((255, 90, 40), (v + 0.03) / 0.13)  # the muzzle
    if disc(u, v, -0.1, -0.03, 0.1): return ball((255, 70, 50), (u + 0.1) / 0.1, (v + 0.03) / 0.1)  # the eye that aims
    if disc(u, v, -0.1, -0.03, 0.145): return PIT
    if box(u, v, 0.1, -0.11, 0.42, 0.05): return tube(STEEL, (v + 0.03) / 0.08)
    if disc(u, v, -0.1, 0.0, 0.3) and v < 0.2: return ball((250, 180, 50), (u + 0.1) / 0.32, v / 0.32)
    for s in (-1, 1):  # the ears
        if tri(u, v, (-0.1 + s * 0.26, -0.48), (-0.1 + s * 0.28, -0.1), (-0.1 + s * 0.06, -0.26)): return (226, 140, 30)
    if box(u, v, -0.46, 0.18, 0.46, 0.5, 0.05):
        if box(u, v, -0.36, 0.3, 0.36, 0.39): return (250, 205, 40) if (u * 6 + 10) % 1 < 0.5 else (40, 40, 48)
        return bevel((104, 112, 140), u, v, -0.46, 0.18, 0.46, 0.5)
    return None


def fixbot(u, v):
    """A round robot with a screen for a face and a wrench"""
    for s in (-1, 1):
        if disc(u, v, s * 0.11, -0.12, 0.055): return (120, 255, 150)  # the eyes
    if box(u, v, -0.23, -0.23, 0.23, 0.02, 0.06): return PIT
    if box(u, v, -0.06, 0.12, 0.06, 0.4) or box(u, v, -0.14, 0.2, 0.14, 0.32): return (255, 255, 255)  # the cross
    if box(u, v, -0.32, -0.34, 0.32, 0.46, 0.12): return bevel((50, 190, 110), u, v, -0.32, -0.34, 0.32, 0.46)
    if abs(u) < 0.03 and -0.46 < v < -0.3: return STEEL
    if disc(u, v, 0, -0.44, 0.06): return (255, 80, 60)
    if disc(u, v, 0.41, -0.14, 0.09) and not box(u, v, 0.38, -0.3, 0.44, -0.12): return STEEL
    for s in (-1, 1):
        if abs(u - s * 0.4) < 0.05 and -0.1 < v < 0.26: return tube(STEEL, (u - s * 0.4) / 0.05)
    return None


def solar(u, v):
    """Blue cells in a silver frame, on a foot"""
    if box(u, v, -0.5, -0.46, 0.5, 0.2, 0.03):
        a, b = (u + 0.45) / 0.9 * 4, (v + 0.41) / 0.56 * 2
        if not (0 < a < 4 and 0 < b < 2) or min(a % 1, 1 - a % 1) < 0.08 or min(b % 1, 1 - b % 1) < 0.07: return (205, 214, 232)
        c = mix((60, 130, 255), (16, 30, 130), (a % 1 + b % 1) / 1.6)
        return mix(c, (230, 245, 255), 0.75 * (abs(u + v * 0.8 + 0.12) < 0.06))
    if box(u, v, -0.08, 0.2, 0.08, 0.42): return tube(STEEL, u / 0.08)
    if box(u, v, -0.3, 0.38, 0.3, 0.5, 0.03): return bevel(DARK, u, v, -0.3, 0.38, 0.3, 0.5)
    return None


def flame(k):
    """The square behind an engine that pushes to the right: the fire starts at its right edge. k = 0, 1, 2: it flickers"""
    long = (0.82, 0.98, 0.68)[k]
    def paint(u, v):
        t = (0.5 - u) / long
        if t > 1: return None
        h = (0.3 + 0.08 * math.sin(t * 9 + k * 2.1)) * (1 - t) ** 0.75 + 0.02
        x = abs(v) / h
        if x > 1: return None
        shock = max(0.0, 1 - abs((t * 3.1 + k * 0.33) % 1 - 0.5) / 0.28 - x * 1.3)  # the bright diamonds in a rocket's fire
        c = mix((255, 255, 255), (90, 190, 255), x * 1.1 + t * 0.7)
        c = mix(c, (70, 70, 240), x * 1.2 + t * 0.9 - 0.9)
        c = mix(c, (150, 60, 220), t * 1.6 - 1.0)
        return mix(c, (255, 255, 230), shock)
    return paint


# ---------- painting ----------
def turned(paint, how):
    """The same part looking another way. Mirrored, not turned, where that keeps the light at the top left."""
    return {"right": paint, "left": lambda u, v: paint(-u, v), "up": lambda u, v: paint(-v, u), "down": lambda u, v: paint(v, u)}[how]


# up and down get the light from the left, right and left from the top. The colours tell the engines apart.
PARTS = [("TX_GOUP", turned(engine((70, 235, 90)), "up")), ("TX_GODOWN", turned(engine((60, 170, 255)), "down")),
         ("TX_GOLEFT", turned(engine((255, 225, 50)), "left")), ("TX_GORIGHT", turned(engine((255, 96, 30)), "right")),
         ("TX_TANK", tank), ("TX_PUMP", pump), ("TX_REACTOR", reactor), ("TX_COOLER", cooler), ("TX_ARMOR", armor), ("TX_SHIELD", shield),
         ("TX_TURRET", turret), ("TX_FIXBOT", fixbot), ("TX_SOLAR", solar),
         ("TX_FLAME", flame(0)), ("TX_FLAME2", flame(1)), ("TX_FLAME3", flame(2))]
BAYER = (0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5)


def quantize(c, x, y):
    """The nearest of the 256 colours. A little dithering hides the steps."""
    d = (BAYER[(y % 4) * 4 + x % 4] / 15.0 - 0.5) * 0.3
    r, g = (min(7, max(0, int(c[i] / 255 * 7 + 0.5 + d))) for i in (0, 1))
    b = min(3, max(0, int(c[2] / 255 * 3 + 0.5 + d)))
    q = r << 5 | g << 2 | b
    return q if q != CLEAR else q ^ 4


def render(paint, n):
    out = []
    for y in range(n):
        for x in range(n):
            s, hits = [0.0, 0.0, 0.0], 0
            for j in range(SUB):
                for i in range(SUB):
                    c = paint((x + (i + 0.5) / SUB) / n - 0.5, (y + (j + 0.5) / SUB) / n - 0.5)
                    if c is not None:
                        hits += 1
                        for k in range(3): s[k] += c[k]
            out.append(quantize([v / hits for v in s], x, y) if hits * 2 >= SUB * SUB else CLEAR)
    return out


def png(name, w, h, rgb):
    raw = b"".join(b"\0" + bytes(rgb[y * w * 3:(y + 1) * w * 3]) for y in range(h))
    def chunk(kind, body): return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    with open(name, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


def preview(name, made):
    """All of them, big: one row for every size"""
    z = {24: 6, 16: 6, 12: 6}
    cell = 24 * 6 + 8
    w, h = cell * len(PARTS), sum(n * z[n] + 8 for n in SIZES)
    rgb = bytearray(bytes((16, 12, 40)) * (w * h))
    top = 4
    for n in SIZES:
        for k in range(len(PARTS)):
            for y in range(n * z[n]):
                for x in range(n * z[n]):
                    q = made[k][n][y // z[n] * n + x // z[n]]
                    if q == CLEAR: continue
                    at = ((top + y) * w + k * cell + 4 + x) * 3
                    rgb[at:at + 3] = bytes(((q >> 5) * 255 // 7, (q >> 2 & 7) * 255 // 7, (q & 3) * 255 // 3))
        top += n * z[n] + 8
    png(name, w, h, rgb)


def main():
    made = [{n: render(paint, n) for n in SIZES} for _, paint in PARTS]
    out = ["// written by tools/jalopy_textures.py: do not edit by hand",
           "// The textures of the space ship parts, in the 256 colours of the picture (RGB332). TEX_CLEAR = nothing there.",
           "enum { %s, N_TEX };" % ", ".join(n for n, _ in PARTS), "const uint8_t TEX_CLEAR = 0x%02X;" % CLEAR]
    for n in SIZES:
        out.append("static const uint8_t TEX%d[N_TEX][%d] = {" % (n, n * n))
        for k in range(len(PARTS)):
            out.append("  {%s}," % ",".join(map(str, made[k][n])))
        out.append("};")
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "space_tex.h")
    with open(path, "w", newline="\n") as f: f.write("\n".join(out) + "\n")
    print("wrote src/space_tex.h, %d bytes of pictures" % (len(PARTS) * sum(n * n for n in SIZES)))
    if len(sys.argv) > 1: preview(sys.argv[1], made)


if __name__ == "__main__":
    main()
