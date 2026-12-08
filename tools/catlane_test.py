# Lets the robot pilot fly the CATLANE missions on the real M5, as fast as the M5 can, and compares
# every flight with the one tools/catlane_levels.py got: the time must fit the "par" in
# src/catlane_data.h (the Python time rounded up to 5 seconds) and nothing may break off.
# Needs a debug build (-DARCADE_DEBUG) with CATLANE open. Nothing is saved on the M5 afterwards.
#
#   python tools/catlane_test.py COM5          every mission
#   python tools/catlane_test.py COM5 7        only mission 7, with the flight printed second by second
#   python tools/catlane_test.py COM5 7 py     the same, and then the Python flight to compare it with
#   python tools/catlane_test.py COM5 checks   the shop planes: every line of tools/catlane_checks.txt
import os
import re
import sys
import time
import serial

here = os.path.dirname(os.path.abspath(__file__))

# the names and the pars, out of the header the firmware was built with
missions = []
for line in open(os.path.join(here, "..", "src", "catlane_data.h")).read().split("\n"):
    m = re.match(r'\s*\{"([^"]*)", "[^"]*", (START_\w+.*), "[^"]*"\},', line)
    if m:
        f = [x.strip() for x in m.group(2).split(",")]
        missions.append((m.group(1), int(f[13])))

port = serial.Serial()
port.port = sys.argv[1]
port.baudrate = 115200
port.timeout = 0.2
port.dtr = False  # so that the board does not restart
port.rts = False
port.open()


def fly(what, show):
    """the last line the M5 says about this flight, or None"""
    port.reset_input_buffer()
    port.write((what + "\n").encode())
    end = time.time() + 240
    buf = b""
    while time.time() < end:
        buf += port.read(512)
        while b"\n" in buf:
            line, buf = buf.split(b"\n", 1)
            text = line.decode("utf-8", "replace").strip()
            if "CATLANE" not in text:
                continue
            text = text[text.index("CATLANE"):]
            if text.startswith("CATLANE WIN") or text.startswith("CATLANE FAIL"):
                return text
            if show:
                print("  " + text)
    return None


def catlane_open():
    """does the game answer? ("gt" asks it where it is)"""
    port.reset_input_buffer()
    port.write(b"gt\n")
    end = time.time() + 2.5
    buf = b""
    while time.time() < end:
        buf += port.read(512)
        if b"CATLANE state" in buf:
            return True
    return False


checks = sys.argv[2:3] == ["checks"]
only = int(sys.argv[2]) if len(sys.argv) > 2 and not checks else 0
port.write(b"hL")  # a held key ends the standby show and keeps it away
time.sleep(0.6)
if not catlane_open():
    port.write(b"u-")
    port.close()
    sys.exit("CATLANE does not answer. Open CATLANE on the M5 first, and flash a debug build (-DARCADE_DEBUG).")
bad = 0
if checks:
    for line in open(os.path.join(here, "catlane_checks.txt")):
        plane, n, took, name = line.strip().split(" ", 3)
        said = fly("gw%s %s" % (plane, n), False)
        ok = bool(said) and said.startswith("CATLANE WIN") and "lost=0" in said
        ok = ok and abs(float(said.split("t=")[1].split()[0]) - float(took)) < 2.5
        print("%-32s %-44s %s" % (name, said or "no answer", "same" if ok else "PYTHON TOOK %s s" % took), flush=True)
        bad += not ok
        time.sleep(0.3)
for n in range(1, 0 if checks else len(missions)):
    if only and n != only:
        continue
    name, par = missions[n]
    said = fly("g%d 50" % n, bool(only))
    ok = False
    if said and said.startswith("CATLANE WIN"):
        t = float(said.split("t=")[1].split()[0])
        ok = par - 5 < t <= par and "lost=0" in said
    print("%2d %-18s %-44s %s" % (n, name, said or "no answer", "same" if ok else "PYTHON TOOK %d s (the 5 before it)" % par), flush=True)
    if not ok:
        bad += 1
    time.sleep(0.3)
port.write(b"u-")
port.close()
print("all good" if not bad else "%d flights went wrong" % bad)

if only and len(sys.argv) > 3:
    sys.path.insert(0, here)
    from catlane_levels import fly_mission  # noqa: E402
    fl, took = fly_mission(only, 25)
    print(fl.result, "%.1f s" % fl.t)
