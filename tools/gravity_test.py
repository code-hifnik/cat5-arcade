# Plays the ways through GRAVITY CAT that gravity_levels.py found (tools/gravity_tapes.txt) on
# the real M5, and compares every piece with gravity_sim.py: the place of the cat must be the
# same to the last unit. Needs a debug build (-DARCADE_DEBUG) with GRAVITY CAT open.
#
#   python tools/gravity_test.py COM5
import os
import sys
import time
import serial

here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
from gravity_sim import Sim, DIED, WIN  # noqa: E402
from gravity_levels import LEVELS  # noqa: E402

port = serial.Serial()
port.port = sys.argv[1]
port.baudrate = 115200
port.timeout = 0.2
port.dtr = False  # so that the board does not restart
port.rts = False
port.open()


def send(line):
    port.reset_input_buffer()
    data = ("g" + line + "\n").encode()
    for i in range(0, len(data), 60):  # in small bites: the M5 only keeps 256 letters at a time
        port.write(data[i:i + 60])
        time.sleep(0.12 if i == 0 else 0.03)
    end = time.time() + 8
    buf = b""
    while time.time() < end:
        buf += port.read(256)
        for l in buf.split(b"\n")[:-1]:
            if l.startswith(b"GRAV"):
                return l.decode().strip()
    return None


bad = 0
for line in open(os.path.join(here, "gravity_tapes.txt")).read().split("\n"):
    if not line:
        continue
    n, tape = line.split(" ", 1)
    sim = Sim(LEVELS[int(n) - 1]()[1])
    said, ev = None, 0
    for i in range(0, len(tape), 40):
        piece = tape[i:i + 40]
        said = send((n + " " if i == 0 else "+") + piece)
        ev = sim.play(piece)
        mine = "x=%d y=%d g=%d" % (sim.px, sim.py, sim.g)
        same = said is not None and mine in said
        print("  %-3s %-40s %s  %s" % (n, piece, said or "no answer", "same" if same else "PYTHON SAYS " + mine))
        if not same:
            bad += 1
    if not said or "WIN" not in said or ev != WIN:
        bad += 1
        print("level %s: NOT WON" % n)
    else:
        print("level %s: WIN" % n)
    time.sleep(0.5)
port.close()
print("all good" if not bad else "%d things went wrong" % bad)
