# CAT5 ARCADE (M5Stack)

A home-made game collection for an M5Stack Core Basic sitting on an M5 Faces base
(GameBoy keypad, 10 RGB lights). Games: Star Courier, Junk Jalopy, Junk Jalopy 3D,
Pan Panic, seven small games (Cat Dash, Brick Bopper, Moon Mail, Cat Catch, Wiggle Worm, Copy Cat,
Troll Town),
plus the Cat AI helper and player levels ("MY CAT5").

## Notes for agents: `docs/`

- `docs/` is the shared notebook. **Read `docs/notes.md` and `docs/problems.md` before you
  start**, and search `problems.md` before you chase a bug.
- **Always write back before you finish a task:**
  - anything useful for the next agent (a command, a pin, a limit, a trick) goes into
    `docs/notes.md`;
  - every problem you hit goes into `docs/problems.md` with what was seen, the cause, the fix
    and how it was checked. Problems you could not solve go there too, with what you tried.
- `docs/README.md` has the entry shape and the writing rules. Fix or delete notes that are
  wrong or old. No WiFi names, passwords or keys in there.

## Build, flash, test

- `.venv/Scripts/pio.exe` is blocked on this PC. Use, from Git Bash:
  `.venv/Scripts/python.exe -m platformio run` and `... run -t upload`. The board is on **COM5**.
- No PC C++ compiler is installed: the firmware can only be run on the device.
- Test build: `PLATFORMIO_BUILD_FLAGS=-DARCADE_DEBUG .venv/Scripts/python.exe -m platformio run -t upload`.
  It adds a serial test hook (`src/faces.cpp`, `debugKey()`), driven by `tools/m5test.py`:
  screenshots, key presses, held keys, and for Junk Jalopy `g:30 .U./PEB/oBo` = jump to level 30
  with that vehicle. After a `g:` command nothing is saved until the M5 restarts, so tests do
  not touch the saved game. **Always flash the normal build again when done.**
- Sound and the lights cannot be checked from the PC.
- Before a change to a save format, back up the save memory:
  `.venv/Scripts/python.exe -m esptool --port COM5 read_flash 0x9000 0x5000 nvs_backup.bin`.

## Layout

- `src/` is the firmware. `main.cpp` menu, `faces.cpp` keypad / lights / standby / test hook,
  `courier.cpp`, `panic.cpp`, `profile.cpp` (player level and perks), `helper.cpp` + `guide.h` (Cat AI).
- The six small games: `dash.cpp`, `bricks.cpp`, `lander.cpp` (Moon Mail), `fishing.cpp` (Cat Catch),
  `worm.cpp`, `copycat.cpp`. They share `mini.h` / `mini.cpp` (colours, title and game-over panels,
  best scores in the NVS namespace `mini`, one int per game). All of them can be played with the
  gamepad alone, so the test hook can drive them. A new game needs: a `Game` in `common.h`, a menu
  entry and icon in `main.cpp`, a light colour in `faces.cpp`, a status slot name in `profile.cpp`,
  and its rules in `guide.h`.
- Junk Jalopy: `jalopy.cpp` (garage, driving, saving, 2D drawing), `sim.h` (parts, physics, all
  level data), `workshop.h` (every part is built from pieces), `jalopy3d.h` (the 3D view; the 3D
  game is the same code with `mode3d`).
- Troll Town (`troll.cpp`) is the seventh small game: a very hard jump-and-run that cheats on purpose.
  It also uses `mini.h`; its saves are `troll` (stages beaten) and `trolld` (times tricked, ever).
  **Its stages are generated:** edit `tools/troll_levels.py` (the tile letters are listed at the top)
  and run it. It searches every stage for a way through, from the start and from the checkpoint,
  with `tools/troll_sim.py` (a Python copy of `tick()` in `troll.cpp`: change both together), then
  writes `src/troll_levels.h` and `tools/troll_tapes.txt`. With a debug build and Troll Town open,
  `python tools/troll_test.py COM5` plays those ways on the real M5; every line must say WIN.
  `g:3` in `m5test.py` jumps to stage 3. Traps must stay learnable: always in the same place, nothing random.
- `builder/` and `cooking/` are old standalone copies. Leave them alone.
- `src/secrets.h` (WiFi and Claude key) is not in git.
- Code comments are written in short, plain English. Keep that style.

## Junk Jalopy rules worth knowing

- 18 part types (`PartType` in `sim.h`). `Level.allowed` is a bit mask (`PBIT`), now 32 bits.
- The three newest parts make new vehicles, each with a building rule:
  - **Sub** (submarine): a float until you dive (tap B / gamepad A). Its pump needs a running
    engine, and an engine only survives under water when it is *sealed*: a part on all four
    sides in its own lane. Levels with an ice sheet on the lake (`Level.ice0/ice1`) need it.
  - **Hover** (hovercraft): lifts over land, water and lava, but only with a part directly on
    top of it (its deck). No grip: needs a prop or a sail. Volcano levels (`theme == 2`) have
    lava instead of water, and lava melts anything that touches it.
  - **Track** (tank): a wheel with 2.5 times the grip. Slopes of about 46 or more per 40 pixels
    can only be climbed with tracks + two engines + a gyro.
  - In the workshop each of these three is made of 5 or 6 different pieces.
- 60 levels. Levels 1-26 are written by hand in `sim.h`. **Levels 27-60 are generated:** edit
  `tools/jalopy_levels.py`, run it (every level is driven by a test vehicle in
  `tools/jalopy_sim.py`, a Python copy of `Sim::step()`), then `python tools/jalopy_put_levels.py`
  writes them into `sim.h`. If the physics in `sim.h` changes, change `jalopy_sim.py` the same way.
- Lakes only work on ground at height 0 (the water surface is at y = 14), and a level has one
  lake range and one ice range.
- When a part, level or rule changes, update `guide.h` too (the `GUIDE` text and the `FACTS`).

## Saved games (NVS, only about 16 KB in all)

- Namespaces `jalopy` and `jalopy3d`. Keys: `done64` (finished levels, 64 bits), `best`, `stars`,
  `bank`, `gridsP` (vehicle designs, packed: per level a count, then square/part pairs),
  `designs2` (workshop benches).
- Loading still understands the older keys (`done32`, `grids3`, `grids`) and shorter arrays, so
  adding levels or parts must keep old saves working: only ever add at the end.
- Do not store big fixed arrays per level: that is why `gridsP` is packed.
