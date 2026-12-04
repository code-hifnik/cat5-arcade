# Writes the levels of jalopy_levels.py into src/sim.h (between the marker comments there).
#   python tools/jalopy_put_levels.py
import os, subprocess, sys

here = os.path.dirname(os.path.abspath(__file__))
gen = subprocess.run([sys.executable, os.path.join(here, "jalopy_levels.py"), "--c"], capture_output=True, text=True, cwd=here).stdout
if " 0 to fix" not in gen:
    sys.exit("some levels cannot be finished: run jalopy_levels.py and fix them first")
gen = gen[gen.index("static const int16_t H27"):].rstrip("\n")
arrays, levels = gen.split("\n\n")

path = os.path.join(here, "..", "src", "sim.h")
s = open(path, encoding="utf-8", newline="").read()
crlf = "\r\n" in s
s = s.replace("\r\n", "\n")


def between(text, start, end, new):
    a = text.index(start) + len(start)
    b = text.index(end, a)
    return text[:a] + new + text[b:]


s = between(s, "(change them there, not here)\n", "\n#define LV_N", arrays + "\n")
s = between(s, "  // 27 and up, from tools/jalopy_levels.py\n", "};\nconst int N_LEVELS", levels + "\n")
if crlf:
    s = s.replace("\n", "\r\n")
open(path, "w", encoding="utf-8", newline="").write(s)
print("src/sim.h updated")
