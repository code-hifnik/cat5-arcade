# Flies the space levels of JUNK JALOPY on the real M5 with the flights that jalopy_space.py found
# (tools/jalopy_space_tapes.txt), to check that src/sim.h and jalopy_sim.py agree. Needs a debug build
# (-DARCADE_DEBUG) with JUNK JALOPY (2D) open.
#
#   python tools/jalopy_space_test.py COM5        all levels
#   python tools/jalopy_space_test.py COM5 7      one level
import os
import re
import sys
import time
import serial

if len(sys.argv) < 2:
    sys.exit("python tools/jalopy_space_test.py COM5 [number]")
here = os.path.dirname(os.path.abspath(__file__))
only = sys.argv[2] if len(sys.argv) > 2 else None

port = serial.Serial()
port.port = sys.argv[1]
port.baudrate = 115200
port.timeout = 0.2
port.dtr = False  # so that the board does not restart
port.rts = False
port.open()


def ask(line, answer, wait):
    """Sends a line and waits for a line that starts with `answer`. Other lines (the log) are skipped."""
    port.reset_input_buffer()
    data = (line + "\n").encode()
    for i in range(0, len(data), 60):  # in small bites: the M5 only keeps 256 letters at a time
        port.write(data[i:i + 60])
        time.sleep(0.12 if i == 0 else 0.03)
    end = time.time() + wait
    buf = b""
    while time.time() < end:
        buf += port.read(256)
        *lines, buf = buf.split(b"\n")
        for l in lines:
            l = l.decode(errors="replace").strip()
            if l.startswith(answer): return l
    return None


def play(num, ship, tape):
    """Returns what the M5 said about the flight, or what went wrong before it."""
    if not ask("gs%s %s" % (num, ship), "dbg: level", 8): return "no answer to gs"
    sent = 0
    for i in range(0, len(tape), 600):
        piece = tape[i:i + 600]
        sent += len(piece)
        said = ask("g=" + piece, "SPACE tape", 8)
        if said != "SPACE tape %d" % sent: return "the tape got lost: %s, not %d letters" % (said, sent)
    return ask("g!", ("SPACE WIN", "SPACE FAIL"), 90) or "no answer to g!"


bad = count = 0
for line in open(os.path.join(here, "jalopy_space_tapes.txt")):
    if not line.strip(): continue
    num, ship, t, x, y, tape = line.split()
    if only and num != only: continue
    count += 1
    said = play(num, ship, tape)
    m = re.match(r"SPACE WIN t=([\d.]+)", said)
    same = m is not None and abs(float(m.group(1)) - float(t)) <= 0.2
    print("%-3s %-4s %s   (PC: t=%s x=%s y=%s)" % (num, "same" if same else "BAD", said, t, x, y), flush=True)
    bad += not same
    time.sleep(0.5)
port.close()
print("no such level" if not count else "all good" if not bad else "%d of %d are not the same" % (bad, count))
sys.exit(1 if bad or not count else 0)
