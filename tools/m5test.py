# Drives the M5 over USB through the test hook of a debug build (-DARCADE_DEBUG, see src/faces.cpp).
#
#   python tools/m5test.py COM5 step step ...
#
# steps:  k:UDLRABET   press gamepad keys one after another (E = select, T = start)
#         h:R  u:R     hold a key down / let it go again (u:- lets go of everything)
#         g:30 PU/oo   Junk Jalopy: go to level 30 with this vehicle (nothing is saved afterwards)
#         s:name.png   save a screenshot
#         w:1.5        wait, printing what the M5 says
#         until:WIN|CRASH:60   wait for a word in what the M5 says, at most 60 seconds
#         at:480:A     Junk Jalopy, driving: press a key once the vehicle has passed x = 480
import struct, sys, time, zlib
import serial

sys.stdout.reconfigure(errors="replace")  # the boot text has letters the Windows console does not know
port = serial.Serial()
port.port = sys.argv[1]
port.baudrate = 115200
port.timeout = 0.2
port.dtr = False  # so that the board does not restart
port.rts = False
port.open()
W, H = 320, 240


def lines(seconds, stop=None, quiet=False):
    end = time.time() + seconds
    buf = b""
    while time.time() < end:
        buf += port.read(256)
        while b"\n" in buf:
            line, buf = buf.split(b"\n", 1)
            text = line.decode("utf-8", "replace").strip()
            if text and not text.startswith("pad:") and not quiet:
                print("  " + text)
            if stop and any(w in text for w in stop):
                return text
    return None


def shot(name):
    port.reset_input_buffer()
    port.write(b"s")
    data = b""
    end = time.time() + 6
    while time.time() < end and b"\nSHOT\n" not in data:
        data += port.read(4096)
    data = data.split(b"\nSHOT\n", 1)[1] if b"\nSHOT\n" in data else b""
    while time.time() < end and len(data) < W * H:
        data += port.read(W * H - len(data))
    if len(data) < W * H:
        print("screenshot failed", len(data))
        return
    raw = bytearray()
    for y in range(H):
        raw.append(0)
        for v in data[y * W:(y + 1) * W]:  # RGB332
            raw += bytes(((v >> 5) * 255 // 7, ((v >> 2) & 7) * 255 // 7, (v & 3) * 255 // 3))

    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))

    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0)) + \
        chunk(b"IDAT", zlib.compress(bytes(raw))) + chunk(b"IEND", b"")
    open(name, "wb").write(png)
    print("saved", name)


for step in sys.argv[2:]:
    what, _, arg = step.partition(":")
    if what == "k":
        for ch in arg:
            port.write(ch.encode())
            lines(0.35, quiet=True)
    elif what in ("h", "u"):
        port.write(what.encode() + arg.encode())
        lines(0.1, quiet=True)
    elif what == "g":
        port.write(b"g" + arg.encode() + b"\n")
        lines(0.5)
    elif what == "s":
        shot(arg)
    elif what == "w":
        lines(float(arg))
    elif what == "at":
        x, _, key = arg.partition(":")
        end = time.time() + 60
        while time.time() < end:
            text = lines(5, stop=["drv ", "state"], quiet=True)
            if not text or "state" in text:
                print("  ->", text)
                break
            if float(text.split("x=")[1].split()[0]) >= float(x):
                print("  " + text + "  press " + key)
                port.write(key.encode())
                break
    elif what == "until":
        words, _, secs = arg.partition(":")
        print("  ->", lines(float(secs or 60), stop=words.split("|"), quiet="-q" in sys.argv))
port.close()
