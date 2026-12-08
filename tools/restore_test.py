# Tests restore/ without an M5: an emulated ESP32 (QEMU from Espressif) with empty memory gets the
# command from restore/README.md, then it is started and asked what it found.
#
#   python tools/restore_test.py path/to/qemu-system-xtensa      (from the project folder)
#
# QEMU does not start on the user's PC (Smart App Control), so .github/workflows/restore-test.yml runs
# this on a computer of GitHub. The emulator has no M5 screen, keypad, speaker or motion sensor.
import os
import re
import socket
import struct
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import nvs_clean

QEMU = sys.argv[1]
PORT = 5555
NVS, NVS_SIZE = 0x9000, 0x5000
flash = os.path.join(tempfile.mkdtemp(), "flash.bin")
bad = 0


def note(kind, title, text):
    # GitHub shows these on the page of the run, also without signing in
    print(text)
    if os.environ.get("GITHUB_ACTIONS"):
        text = text.replace("%", "%25").replace("\r", "").replace("\n", "%0A")
        print("::%s title=%s::%s" % (kind, title, text), flush=True)


def check(ok, text):
    global bad, results
    bad += not ok
    results.append(("OK    " if ok else "WRONG ") + text)


def saves(image):
    items, names = nvs_clean.read(bytearray(image))
    return {(names.get(space), key, kind): value for _, _, _, space, kind, key, value in items if space}


def start(*more):
    q = subprocess.Popen([QEMU, "-nographic", "-machine", "esp32", "-monitor", "none",
                          "-drive", "file=%s,if=mtd,format=raw" % flash,
                          "-global", "driver=timer.esp32.timg,property=wdt_disable,value=true",
                          "-serial", "tcp:127.0.0.1:%d,server=on,wait=%s" % (PORT, "off" if more else "on"), *more])
    time.sleep(3)
    if q.poll() is not None:
        sys.exit("the emulator did not start")
    return q


def stop(q):
    q.terminate()
    try:
        q.wait(20)
    except subprocess.TimeoutExpired:
        q.kill()
        q.wait()


results = []

# 1. an M5 with empty memory, and the command from the README
with open(flash, "wb") as f:
    f.write(b"\xff" * (16 << 20))  # 16 MB, like the real one
text = open("restore/README.md", encoding="utf-8").read()
parts = re.search(r"esptool .*write_flash (.*)", text).group(1).split()
wrote = False
for extra in ([], ["--no-stub"]):  # the second way is slower but asks less of the emulator
    q = start("-global", "driver=esp32.gpio,property=strap_mode,value=0x0f")  # waits for a program, like the M5 does for esptool
    cmd = [sys.executable, "-u", "-m", "esptool", "--chip", "esp32", "--port", "socket://127.0.0.1:%d" % PORT,
           "--before", "no_reset", "--after", "no_reset"] + extra + ["write_flash"] + parts
    t0 = time.time()
    with open(flash + ".txt", "wb") as out:
        tool = subprocess.Popen(cmd, stdout=out, stderr=subprocess.STDOUT)
        try:
            code = tool.wait(240)
        except subprocess.TimeoutExpired:
            tool.kill()
            code = "too slow"
    stop(q)
    said = open(flash + ".txt", encoding="utf-8", errors="replace").read()
    wrote = code == 0
    note("notice" if wrote else "warning", "esptool %s: %s after %d s" % (" ".join(extra), code, time.time() - t0), said[-2500:])
    if wrote:
        break
check(wrote, "the restore command ran")
if not wrote:  # go on with the files put in the right places by hand, to see at least whether they start
    with open(flash, "wb") as f:
        f.write(b"\xff" * (16 << 20))
        for at, name in zip(parts[0::2], parts[1::2]):
            f.seek(int(at, 0))
            f.write(open(name, "rb").read())
image = open(flash, "rb").read()
for at, name in zip(parts[0::2], parts[1::2]):
    want = open(name, "rb").read()
    check(image[int(at, 0):int(at, 0) + len(want)] == want,
          "%s is in the memory at %s%s" % (name, at, "" if wrote else " (put there by hand)"))

# 2. switch it on and listen
before = saves(image[NVS:NVS + NVS_SIZE])
boots = struct.unpack("<H", before[("log", "boots", 2)][:2])[0]
q = start()
s = socket.create_connection(("127.0.0.1", PORT))
s.settimeout(0.5)
heard = b""


def listen(seconds, word=None):
    global heard
    end = time.time() + seconds
    while time.time() < end and not (word and word in heard):
        try:
            heard += s.recv(4096)
        except socket.timeout:
            pass


listen(90, b"pad ")
listen(5)
s.sendall(b"?")
listen(20, b"LOGHELLO")
s.sendall(b"!")
listen(60, b"LOGDUMP END")
listen(3)
stop(q)
said = heard.decode("utf-8", "replace").replace("\r", "")
live, _, dump = said.partition("LOGDUMP BEGIN")

m = re.search(r"L (\d+)\.\d+ boot reason=\d+ disk=(\d) stored=(\d+)", live)
check("CAT5 ARCADE boot" in live, "the arcade starts")
check(bool(m) and int(m.group(1)) == boots + 1, "it counts on from the saved start number %d" % boots)
check(bool(m) and m.group(2) == "1", "it opens the file system")
check("LOGHELLO" in live, "it runs on and answers")
if m and int(m.group(3)):  # 0 = the log was empty when the backup was made
    old = [int(n) for n in re.findall(r"^L (\d+)\.", dump, re.M) if int(n) <= boots]
    check(bool(old) and "LOGDUMP END" in dump, "it reads %d log lines that were saved on the real M5" % len(old))
check(not re.search(r"Guru Meditation|abort\(\)|Backtrace", said), "no crash")

# 3. the saves must still be there after the program has used them
image = open(flash, "rb").read()
root = image[0x310000:0x312000]  # a file system that cannot be opened is made new and empty by the arcade
for name in (b"jalopy.grd", b"jalopy3d.grd", b"catlane.pln"):
    check(name in root, "the file %s is still there after the start" % name.decode())
after = saves(image[NVS:NVS + NVS_SIZE])
lost = sorted("%s/%s" % k[:2] for k in before if k not in after)
changed = sorted("%s/%s" % k[:2] for k in before if k in after and after[k] != before[k])
check(not lost, "all %d saved values are still there after the start %s" % (len(before), lost or ""))
check(set(changed) <= {"log/boots"}, "none of them changed, except the start number %s" % changed)

note("notice", "What the arcade said", live[-3500:])
note("error" if bad else "notice", "Restore test", "\n".join(results))
sys.exit(1 if bad else 0)
