# Receives the log of the M5 (src/log.cpp) over USB. Works with the normal build and the test build.
#
#   python tools/m5log.py COM5              fetch the stored log, wipe it on the M5, then show the live log
#   python tools/m5log.py COM5 --keep       the same, but leave the stored log on the M5
#   python tools/m5log.py COM5 --seconds 20 stop by itself after 20 seconds (else: Ctrl+C)
#   python tools/m5log.py COM5 --seconds 5 --send DDU   test build only: press these keys through the test hook
#
# Everything is also written to logs/m5-<date>-<time>.log. Stored lines come first, under
# "# stored on the M5"; live lines get the PC's clock in front.
# A line is "L <boot>.<ms> <text>": boot counts restarts, ms is the time since that restart.
#   pad raw 00>10 wire=1 gap=812   the keypad's answer changed (10 = key A), before anything acts on it
#   key A+                         what the games now see: A went down (A- = let go)
#   menu move 0>1 ...              what the M5 did with it
# While this tool runs the M5 keeps nothing on its flash: the lines only come here.
import datetime
import os
import sys
import time
import serial

args = sys.argv[1:]
keep = "--keep" in args
seconds = float(args[args.index("--seconds") + 1]) if "--seconds" in args else None
send = list(args[args.index("--send") + 1]) if "--send" in args else []

port = serial.Serial()
port.port = args[0]
port.baudrate = 115200
port.timeout = 0.2
port.dtr = False  # so that the board does not restart
port.rts = False
port.open()

here = os.path.dirname(os.path.abspath(__file__))
folder = os.path.join(here, "..", "logs")
os.makedirs(folder, exist_ok=True)
path = os.path.normpath(os.path.join(folder, datetime.datetime.now().strftime("m5-%Y%m%d-%H%M%S.log")))
out = open(path, "w", encoding="utf-8")
buf = b""
lastHello = 0.0


def hello():
    global lastHello
    if time.time() - lastHello > 1:
        lastHello = time.time()
        port.write(b"~")


def next_line(wait):
    # one line of text from the M5, or None after `wait` seconds of nothing
    global buf
    end = time.time() + wait
    while b"\n" not in buf:
        if time.time() > end:
            return None
        hello()
        buf += port.read(4096)
    line, buf = buf.split(b"\n", 1)
    return line.decode("utf-8", "replace").rstrip("\r")


def say(text):
    print(text, flush=True)
    out.write(text + "\n")
    out.flush()


# 1. is there a firmware with the log on the other end?
found = None
end = time.time() + 5
while time.time() < end and found is None:
    port.write(b"?")
    line = next_line(0.5)
    if line and line.startswith("LOGHELLO"):
        found = line
if found is None:
    print("The M5 does not answer. Is it on, on this port, and running a build with the log?")
    sys.exit(1)
print("M5 found:", found[9:])

# 2. the lines it stored while no PC was listening
port.write(b"!")
stored, began, done = [], False, None
end = time.time() + 30
while time.time() < end and done is None:
    line = next_line(1)
    if line is None:
        continue
    if line == "LOGDUMP BEGIN":
        began = True
    elif line.startswith("LOGDUMP END"):
        done = int(line.split()[2])
    elif began and line:
        stored.append(line)
if done is None:
    print("The stored log did not arrive completely. It stays on the M5.")
else:
    say("# stored on the M5: %d lines, %d bytes" % (len(stored), done))
    for line in stored:
        say(line)
    if stored and not keep:
        port.write(b"#")
        print("(stored log wiped on the M5)")

# 3. live
say("# live from %s" % datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S"))
stop = time.time() + seconds if seconds else None
sendT = time.time() + 0.5
try:
    while stop is None or time.time() < stop:
        if send and time.time() > sendT:
            sendT = time.time() + 0.4
            port.write(send.pop(0).encode())
        line = next_line(0.3)
        if line and line.startswith("L "):
            say(datetime.datetime.now().strftime("%H:%M:%S.%f")[:-3] + " " + line)
except KeyboardInterrupt:
    pass
out.close()
print("Saved to", path)
