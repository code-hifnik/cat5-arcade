# Tests restore/ without an M5, on an emulated ESP32 (QEMU from Espressif) with empty memory.
# From the project folder:
#
#   python tools/restore_test.py QEMU write              the command from restore/README.md writes everything
#   python tools/restore_test.py QEMU start              the arcade starts and finds the saves
#   python tools/restore_test.py QEMU look FIRMWARE.BIN  the same saves with a test build: pictures of the games
#
# QEMU = path to qemu-system-xtensa. It does not start on the user's PC (Smart App Control), so
# .github/workflows/restore-test.yml runs this on a computer of GitHub.
# The emulator has no M5 screen, keypad, speaker, motion sensor or lights. The normal build waits for ever
# for the lights, right after it has opened the saves. The test build for "look" needs -DBUZZ_NO_LEDS.
import base64
import os
import re
import socket
import struct
import subprocess
import sys
import tempfile
import time
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import nvs_clean

QEMU, MODE = sys.argv[1:3]
PORT = 5555
NVS, NVS_SIZE, FILES = 0x9000, 0x5000, 0x310000
W, H = 320, 240
flash = os.path.join(tempfile.mkdtemp(), "flash.bin")
results = []
bad = 0

readme = open("restore/README.md", encoding="utf-8").read()
words = re.search(r"esptool .*write_flash (.*)", readme).group(1).split()
PARTS = [(int(at, 0), name) for at, name in zip(words[0::2], words[1::2])]


def note(kind, title, text):
    # GitHub shows these on the page of the run, also without signing in
    if not title.startswith("picture"):
        print(text)
    if os.environ.get("GITHUB_ACTIONS"):
        text = text.replace("%", "%25").replace("\r", "").replace("\n", "%0A")
        title = title.replace(":", "%3A").replace(",", "%2C")
        print("::%s title=%s::%s" % (kind, title, text), flush=True)


def check(ok, text):
    global bad
    bad += not ok
    results.append(("OK    " if ok else "WRONG ") + text)


def empty(megabytes):
    with open(flash, "wb") as f:
        f.write(b"\xff" * (megabytes << 20))


def fill(megabytes, firmware=None):
    # the files at their addresses, the way the "write" test proves esptool leaves them
    empty(megabytes)
    with open(flash, "r+b") as f:
        for at, name in PARTS:
            f.seek(at)
            f.write(open(firmware if firmware and name.endswith("firmware.bin") else name, "rb").read())


def saves(image):
    items, names = nvs_clean.read(bytearray(image[NVS:NVS + NVS_SIZE]))
    return {(names.get(space), key, kind): value for _, _, _, space, kind, key, value in items if space}


class Chip:
    def __init__(self, download=False):
        more = ["-global", "driver=esp32.gpio,property=strap_mode,value=0x0f"] if download else []
        self.q = subprocess.Popen([QEMU, "-nographic", "-machine", "esp32", "-monitor", "none",
                                   "-drive", "file=%s,if=mtd,format=raw" % flash,
                                   "-global", "driver=timer.esp32.timg,property=wdt_disable,value=true",
                                   "-serial", "tcp:127.0.0.1:%d,server=on,wait=%s" % (PORT, "off" if download else "on"),
                                   *more])
        time.sleep(3)
        if self.q.poll() is not None:
            sys.exit("the emulator did not start")
        self.heard = b""
        if not download:
            self.s = socket.create_connection(("127.0.0.1", PORT))
            self.s.settimeout(0.3)

    def listen(self, seconds, word=None, since=0):
        end = time.time() + seconds
        while time.time() < end and not (word and word in self.heard[since:]):
            try:
                self.heard += self.s.recv(65536)
            except socket.timeout:
                pass
        return word is None or word in self.heard[since:]

    def send(self, text, seconds=1.0, word=None):
        at = len(self.heard)
        self.s.sendall(text)
        self.listen(seconds, word, at)
        return self.heard[at:]

    def picture(self, title):
        at = len(self.heard)
        self.s.sendall(b"s")
        if not self.listen(20, b"\nSHOT\n", at):
            return False
        start = self.heard.index(b"\nSHOT\n", at) + 6
        end = time.time() + 40
        while time.time() < end and len(self.heard) < start + W * H:
            self.listen(0.5)
        data = self.heard[start:start + W * H]
        if len(data) < W * H:
            return False
        note("notice", "picture " + title, base64.b64encode(zlib.compress(data, 9)).decode())
        self.heard = self.heard[:at] + self.heard[start + W * H:]
        return True

    def text(self):
        return self.heard.decode("utf-8", "replace").replace("\r", "")

    def stop(self):
        self.q.terminate()
        try:
            self.q.wait(20)
        except subprocess.TimeoutExpired:
            self.q.kill()
            self.q.wait()


def boot_line(text):
    return re.search(r"L (\d+)\.\d+ boot reason=\d+ disk=(\d) stored=(\d+)", text)


def test_write():
    empty(4)
    chip = Chip(download=True)  # waits for a program, like the M5 does for esptool
    # --no-stub: esptool's own little helper program hangs in the emulator. On the real M5 it works.
    cmd = [sys.executable, "-u", "-m", "esptool", "--chip", "esp32", "--port", "socket://127.0.0.1:%d" % PORT,
           "--before", "no_reset", "--after", "no_reset", "--no-stub", "write_flash"] + words
    with open(flash + ".txt", "wb") as out:
        tool = subprocess.Popen(cmd, stdout=out, stderr=subprocess.STDOUT)
        try:
            code = tool.wait(900)
        except subprocess.TimeoutExpired:
            tool.kill()
            code = "too slow"
    chip.stop()
    said = open(flash + ".txt", encoding="utf-8", errors="replace").read().replace("\r", "\n")
    said = "\n".join(x for x in said.split("\n") if x.strip() and not x.startswith("Writing at"))
    note("notice", "esptool said", said[-3000:])
    check(code == 0, "the restore command ran (%s)" % code)
    image = open(flash, "rb").read()
    for at, name in PARTS:
        want = open(name, "rb").read()
        check(image[at:at + len(want)] == want, "%s is in the memory at 0x%x" % (name, at))


def test_start(megabytes):
    fill(megabytes)
    before = saves(open(flash, "rb").read())
    boots = struct.unpack("<H", before[("log", "boots", 2)][:2])[0]
    chip = Chip()
    chip.listen(90, b" boot reason=")
    chip.listen(15)
    chip.stop()
    text = chip.text()
    note("notice", "What the arcade said (%d MB)" % megabytes, text[-3000:])
    m = boot_line(text)
    check("CAT5 ARCADE boot" in text, "the arcade starts")
    check(bool(m) and int(m.group(1)) == boots + 1, "it counts on from the saved start number %d" % boots)
    check(bool(m) and m.group(2) == "1", "it opens the file system, with %s bytes of old log" % (m.group(3) if m else "?"))
    check(not re.search(r"Guru Meditation|abort\(\)|Backtrace", text), "no crash")
    image = open(flash, "rb").read()
    root = image[FILES:FILES + 0x2000]  # a file system that cannot be opened is made new and empty by the arcade
    for name in (b"jalopy.grd", b"jalopy3d.grd", b"catlane.pln"):
        check(name in root, "the file %s is still there after the start" % name.decode())
    after = saves(image)
    lost = sorted("%s/%s" % k[:2] for k in before if k not in after)
    changed = sorted("%s/%s" % k[:2] for k in before if k in after and after[k] != before[k])
    check(not lost, "all %d saved values are still there after the start %s" % (len(before), lost or ""))
    check(changed == ["log/boots"], "only the start number changed %s" % changed)


def test_control(what):
    # is the emulator itself to be trusted? Start twice: the second start must find what the first one saved
    fill(4)
    with open(flash, "r+b") as f:
        if what == "empty":  # no saves at all: the arcade makes its own
            f.seek(NVS)
            f.write(bytes([255]) * NVS_SIZE)
            f.seek(FILES)
            f.write(bytes([255]) * 0xE0000)
        else:  # the real saves, but the header asks for another memory speed or way of reading
            f.seek(0x1002)
            mode, speed = f.read(2)
            f.seek(0x1002)
            f.write(bytes([3 if what == "dout" else mode, speed & 0xF0 if what == "40m" else speed]))
    for n in (1, 2):
        chip = Chip()
        chip.listen(60, b" boot reason=")
        chip.listen(4)
        chip.stop()
        m = boot_line(chip.text())
        results.append("%s, start %d: %s" % (what, n, m.group(0) if m else "no answer"))
        note("notice", "%s start %d" % (what, n), chip.text()[-900:])


def test_look(firmware):
    for game in (b"MY CAT5", b"JUNK JALOPY", b"CAT-AIRLINES"):
        name = game.decode()
        fill(4, firmware)
        chip = Chip()
        chip.listen(90, b" boot reason=")
        chip.listen(8)
        if game == b"MY CAT5":
            check(b"LOGHELLO" in chip.send(b"?", 20, b"LOGHELLO"), "the menu runs and answers")
            dump = chip.send(b"!", 60, b"LOGDUMP END").decode("utf-8", "replace")
            check(len(re.findall(r"^L 2\d\d\.", dump, re.M)) > 20, "it sends the log that was saved on the real M5")
            check(chip.picture("menu"), "picture of the menu")
        at = False
        for _ in range(45):
            if re.search(rb"menu move \d+>\d+ " + game + rb"\r?\n", chip.send(b"D", 1.0)):
                at = True
                break
        check(at, "%s is in the menu" % name)
        chip.send(b"A", 6)
        check(chip.picture(name), "picture of %s" % name)
        chip.stop()
        text = chip.text()
        check(not re.search(r"Guru Meditation|abort\(\)|Backtrace", text), "%s: no crash" % name)
        note("notice", "log " + name, text[-1500:])


if MODE == "write":
    test_write()
elif MODE == "control":
    test_control(sys.argv[3])
elif MODE == "start":
    test_start(int(sys.argv[3]) if len(sys.argv) > 3 else 4)
else:
    test_look(sys.argv[3])
note("error" if bad else "notice", "Restore test " + MODE, "\n".join(results))
sys.exit(1 if bad else 0)
