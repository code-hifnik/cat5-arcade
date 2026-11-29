# The stages of TROLL TOWN. Run this after changing a stage:
#
#   python tools/troll_levels.py          checks every stage, then writes src/troll_levels.h
#   python tools/troll_levels.py 3        only looks at stage 3 (and writes nothing)
#
# Every stage is searched for a way through (troll_sim.py), from the start and from each
# checkpoint, so a stage can be mean but never impossible. The ways found are saved in
# tools/troll_tapes.txt; tools/troll_test.py plays them on the real M5.
#
# A stage is built from pieces, left to right. The last line of a piece is the ground.
#   #  ground          =  looks like ground, is not       c  crumbles under your feet
#   h  hidden block    ^  spikes   v  spikes on the ceiling   s  spikes hiding in the floor
#   T  block that drops on you     J  spring              i  ice
#   o  fish            x  fish that bites                 ~  dizzy air: left and right swap
#   e  slime           E  slime that leaps at jumpers
#   K  checkpoint      k  checkpoint that bites
#   G  the door        g  a door that opens the floor     w  a door that only says YOU WIN
#   Z  the pretend crash     1-4  a sign     P  the cat
#   U  floor block that shoots up at you          f  spikes that are only painted on
#   b  the wrong door: back to the very start     W  wakes the spike wall that chases you
#   B  the button you must not press: opens the floor      M  the EASY MODE button: wakes the wall
#   d  a second real door, where nobody looks (the search does not use it)
# seg(..., top="?") makes the cat invisible over that piece (fog), top="%" turns the
# screen upside down there. Both are only for the eyes; the search does not care.
import os
import sys
import time
from troll_sim import solve, run, ROWS

UNDER = {"#": "#", "i": "i", "J": "#", "=": "=", "U": "#"}  # what lies below the ground line


def seg(text, up=0, top=" "):
    """A piece. up = how many squares its ground is above the normal ground."""
    lines = text.strip("\n").split("\n")
    w = max(len(l) for l in lines)
    lines = [l.ljust(w) for l in lines]
    under = "".join(UNDER.get(c, " ") for c in lines[-1])
    rows = [" " * w] * (ROWS - len(lines) - 1 - up) + lines + [under] * (1 + up)
    assert len(rows) == ROWS and rows[0].strip() == ""
    return [top * w] + rows[1:]


def join(*segs):
    return ["".join(s[r] for s in segs) for r in range(ROWS)]


STAGES = []


def stage(name, signs, *segs, dark=False, sky=(90, 170, 240)):
    STAGES.append({"name": name, "signs": signs, "rows": join(*segs), "dark": dark, "sky": sky})


# ------------------------------------------------------------------ 1
stage("A NICE WALK", ["THIS GAME IS FAIR.", "FREE FISH!", "JUMP NOW!", "ALMOST THERE!"],
      seg("""
  T






  P   1
############"""),
      seg("""
      o

 2
#####==#####"""),
      seg("""
     #s
############"""),
      seg("""
#####   cc###"""),
      seg("""
 ###T###T##



############"""),
      seg("""
   K
########"""),
      seg("""
      h

    3 ^^
############"""),
      seg("""
    ###=###=###
    ^^^^^^^^^^^^
####################"""),
      seg("""
 4     g           G
#################J##       """))

# ------------------------------------------------------------------ 2
stage("TRUST ISSUES", ["SPRINGS ARE FUN!", "CHECKPOINT AHEAD :)", "DO NOT JUMP.", "LOOK UP."],
      seg("""
ooo     P       e     #
==#####################"""),
      seg("""
  vvvvv






  1
####J######"""),
      seg("""
           s
           #########
           #########
           #########
           #########
#######J############"""),
      seg("""
   o o x o

            E
##################""", 4),
      seg("""
 2    k      K
##################""", 4),
      seg("""
 ss      e   #
##############"""),
      seg("""
####cccc  cccc####"""),
      seg("""
    #####
    #####
    #####
     fff
#############"""),
      seg("""
           T


 3
#######==#########"""),
      seg("""
          G  #
        ######

     h
 4 g
##############"""),
      sky=(250, 170, 110))

# ------------------------------------------------------------------ 3
stage("SLIPPERY", ["FEELING DIZZY?", "BRAKES ARE FOR CATS WHO PLAN.", "DANGER AHEAD! TURN BACK!",
                   "SEE? NOTHING. RELAX."],
      seg("""
  P
######iiiiii   iii   iii   iii   iiiii###"""),
      seg("""
 ~~~~~~~~~~~~~~~~
 ~~~~~~~~~~~~~~~~
 ~~~~~~~~~~~~~~~~
 ~~~~~~~~~~~~~~~~
 ~~~~~~~~~~~~~~~~
 1~~~~~~~~~~~~~~~
####  ##  ##  ####"""),
      seg("""
   K
########"""),
      seg("""
  3        4
############=###"""),
      seg("""
       ^^     ^^     e
###iiiiiiiiiiiiiiiiiiiii##""", top="?"),
      seg("""
 ~~~~~~~~~~~~
 ~~~~~~~~~~~~
 ~~~~~~~~~~~~
 ~~~~~~~~~~~~
###ccc  ccc###"""),
      seg("""
 ###T###T###



##iiiiiiiiiii"""),
      seg("""
 2       g      b   G
iiiiiiiiiiiiiii#######"""),
      sky=(150, 220, 250))

# ------------------------------------------------------------------ 4
stage("LIGHTS OUT", ["WHO TURNED OFF THE LIGHT?", "THE FLOOR AHEAD IS FAKE. JUMP!", "DO NOT PRESS THE BUTTON."],
      seg("""
  P  1
###############"""),
      seg("""
  3   B
###########"""),
      seg("""
#####=###  ###==####"""),
      seg("""
    s    #   s
################U##"""),
      seg("""
        ####
        ####
     h  ####
        ####
############"""),
      seg("""
       E        E
######################""", 4),
      seg("""
  K    s  s
################""", 4),
      seg("""
   x  o  x


###############"""),
      seg("""
      T    T


 2
###=#####U#####=###"""),
      seg("""
    g      G
##############"""),
      dark=True, sky=(16, 16, 40))

# ------------------------------------------------------------------ 5
stage("THE END (HONEST)", ["THE LAST STAGE. NO TRICKS.", "THE EXIT IS THE DOOR. HONEST.",
                           "STAND HERE. A GIFT IS COMING.", "BUTTON = EASY MODE. REALLY."],
      seg("""
d    P    Z       1  4  M
###########################"""),
      seg("""
       T


            s
####=##############"""),
      seg("""
     s
    #####
     ^^^
#############"""),
      seg("""
   T









   3
#########"""),
      seg("""
        ~~
        ~~
        ~~
        ~~
        ~~
        ~~ #########
        ~~ #########
        ~~ #########
        ~~ #########
######J#############"""),
      seg("""
     o x o

        e       E      w
###########################""", 4, top="%"),
      seg("""
###cccc   cccc###""", 4),
      seg("""
   T




   K
########""", 4),
      seg("""
  W    ^^    ^^
iiiiiiiiiiiiiiiiiii##"""),
      seg("""
   #T##T#


            s
#########==######"""),
      seg("""
                 b   G
               #########
               #########
            h  #########
  2  g         #########
########################"""),
      sky=(120, 60, 130))


def starts(rows):
    """The start and every checkpoint, as (name, square)."""
    out = [("", None)]
    for ty, r in enumerate(rows):
        for tx, c in enumerate(r):
            if c == "K":
                out.append(("k", (tx, ty)))
    return out


def main():
    only = int(sys.argv[1]) if len(sys.argv) > 1 else 0
    ok = True
    tapes = []
    for n, st in enumerate(STAGES, 1):
        rows = st["rows"]
        assert len(set(len(r) for r in rows)) == 1 and len(rows[0]) <= 205, "stage %d: bad width" % n
        assert sum(r.count("P") for r in rows) == 1 and sum(r.count("G") for r in rows) == 1
        if only and n != only:
            continue
        print("STAGE %d  %s  (%d wide)" % (n, st["name"], len(rows[0])))
        if only:
            print("\n".join(rows))
        for tag, start in starts(rows):
            t0 = time.time()
            tape = solve(rows, start)
            if not tape:
                print("  NO WAY from", start or "the start")
                ok = False
                continue
            res, _ = run(rows, tape, start)  # and once more with nothing made bigger
            print("  %-10s %5.1f s to play, found in %.0f s, plain replay: %s" %
                  ("checkpoint" if tag else "start", len(tape) * 0.1, time.time() - t0, res))
            tapes.append("%d%s %s" % (n, tag, tape))
    if only or not ok:
        return
    here = os.path.dirname(os.path.abspath(__file__))
    open(os.path.join(here, "troll_tapes.txt"), "w").write("\n".join(tapes) + "\n")
    out = ["// The stages of TROLL TOWN. Written by tools/troll_levels.py: change them there, not here.",
           "#pragma once", "#include <stdint.h>", "",
           "struct TrollLevel {", "  const char* name;", "  bool dark;", "  uint8_t sky[3];",
           "  const char* signs[4];", "  const char* rows[%d];" % ROWS, "};", "",
           "static const TrollLevel TROLL_LEVELS[] = {"]
    for st in STAGES:
        signs = ", ".join('"%s"' % s for s in st["signs"] + [""] * (4 - len(st["signs"])))
        out.append('  {"%s", %s, {%d, %d, %d}, {%s}, {' % (st["name"], "true" if st["dark"] else "false",
                                                        *st["sky"], signs))
        out += ['    "%s",' % r for r in st["rows"]]
        out.append("  }},")
    out += ["};", "static const int N_TROLL = %d;" % len(STAGES), ""]
    open(os.path.join(here, "..", "src", "troll_levels.h"), "w", newline="\n").write("\n".join(out))
    print("wrote src/troll_levels.h and tools/troll_tapes.txt")


main()
