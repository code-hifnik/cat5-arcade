# Plays the ways through TROLL TOWN that troll_levels.py found (tools/troll_tapes.txt) on the
# real M5, to check that the game on the M5 and troll_sim.py agree. Needs a debug build
# (-DARCADE_DEBUG) with TROLL TOWN open on its title screen.
#
#   python tools/troll_test.py COM5
import os
import sys
import time
import serial

port = serial.Serial()
port.port = sys.argv[1]
port.baudrate = 115200
port.timeout = 0.2
port.dtr = False  # so that the board does not restart
port.rts = False
port.open()

here = os.path.dirname(os.path.abspath(__file__))
bad = 0
for line in open(os.path.join(here, "troll_tapes.txt")).read().split("\n"):
    if not line:
        continue
    port.reset_input_buffer()
    data = ("g" + line + "\n").encode()
    for i in range(0, len(data), 60):  # in small bites: the M5 only keeps 256 letters at a time
        port.write(data[i:i + 60])
        time.sleep(0.12 if i == 0 else 0.03)
    end = time.time() + 8
    buf, said = b"", None
    while time.time() < end and not said:
        buf += port.read(256)
        for l in buf.split(b"\n")[:-1]:
            if l.startswith(b"TROLL"):
                said = l.decode().strip()
    print("%-4s %s" % (line.split(" ")[0], said or "no answer"))
    if not said or "WIN" not in said:
        bad += 1
    time.sleep(0.5)
port.close()
print("all good" if not bad else "%d did not reach the door" % bad)
