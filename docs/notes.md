# Useful facts

See [README.md](README.md) for how to add to this file. The rules of the project itself
(build commands, layout, Junk Jalopy rules, save format) are in `AGENTS.md` and are not
repeated here.

## Hardware

- M5Stack Core Basic with a motion sensor, so tilt works. It shows up on **COM5** (CH9102 chip).
- It sits on an M5 Faces base: GameBoy keypad on I2C address `0x08`, 10 RGB lights on GPIO15.
- The speaker is on the DAC pin GPIO25.
- The Angle unit (the knob) must be in **Port B, the black one** (pin G36). Measured: it
  reads 0 to about 3790. Port C (blue, G16 / G17) is digital only on this board and cannot
  read it. Star Courier uses the knob as throttle; Pan Panic and Junk Jalopy 3D read it too
  when it is there.
- The screen is used in the board's own orientation (320 x 240). Do not set a rotation:
  that was tried and gave a sideways, then upside-down picture.
- Tilt directions are single numbers: `TILT_SIGN` in `src/courier.cpp` (the user confirmed
  forward = dive) and `STEER_SIGN` in `src/jalopy3d.h`.
- The lights are kept dim on purpose (`setBrightness(22)` in `src/faces.cpp`): bright or
  fast-changing lights make the speaker buzz. That is electrical, not a code bug. The lights
  also hold still while a sound plays, because new colours sent during a sound made it crackle.
- The gamepad is asked for its keys on every frame. Its "something changed" wire (pin 5) is
  not used to decide when to ask any more (see `problems.md`); it is only written to the log.
- A tiny "fan" hiss from the speaker is the amplifier and is normal.
- POWER OFF: on USB power the board cannot cut its own power and goes into deep sleep
  instead. The red side button wakes it.
- `-DBUZZ_NO_LEDS` and `-DBUZZ_NO_PAD` (top of `src/faces.cpp`) build a firmware that leaves
  that piece of hardware alone. `-DBUZZ_NO_TILT` only stops the standby's look at the motion
  sensor: the games still read it. For noise hunting only.

## Build

- `platformio.ini` uses `huge_app.csv`: one 3 MB program slot. The WiFi and Claude code does
  not fit the standard 1.3 MB slot. The saved games are in a different part of the memory
  and survive a flash.
- `src/secrets.h` is made by copying `src/secrets.example.h`. Without keys the Cat AI still
  answers from `guide.h`.
- Libraries: M5Unified, Adafruit NeoPixel, ArduinoJson.

## The log (every build)

- `src/log.cpp`. A line is added with `lg::add("shop buy item=%d", i)`. It goes out over USB
  at once as `L <boot>.<ms> <text>`: boot counts restarts, ms is the time since that restart.
- `python tools/m5log.py COM5` fetches what the M5 stored, wipes it there, then shows the
  live log until Ctrl+C. All of it is saved in `logs/` (not in git). `--keep` leaves the
  stored log on the M5, `--seconds 20` stops by itself, `--send DDU` presses keys through
  the test hook (test build only).
- While the tool listens, nothing is written to the flash. With no PC listening the lines
  wait in memory (2 KB) and are written to the flash file system when no key is held, at
  most every 30 s, and before a restart or power off. There they are a ring of two files,
  `/log0.txt` and `/log1.txt`, 8 KB each (`FILE_MAX`): the log never takes more than 16 KB
  (about 500 lines, the last 150 key presses), and the
  oldest lines fall out. Pulling the plug can lose the last 30 s.
- The file system is LittleFS on the `spiffs` part of the flash (896 KB). Nothing else uses it.
- What is logged now: start-up, every change of the keypad's raw answer (`pad raw 00>10
  wire=1 gap=812`, before anything acts on it), every key the games see go down or up
  (`key A+`, `key BtnB-`; `(test)` = from the test hook), bad keypad reads, menu moves and
  choices, standby, back to menu, power off. Keypad bits: 01 Up, 02 Down, 04 Left, 08 Right,
  10 A, 20 B, 40 Select, 80 Start.
- **When you add or change something a player does, log it** (one short line when it
  happens, never every frame). To hunt a bug in a game, add `lg::add` lines at the action
  and compare them with the `key` lines before it.
- Writing to the flash stops the game for a moment. That is why it waits for a quiet moment.
- The serial bytes `?`, `~`, `!` and `#` belong to the log. Do not use them for test commands.

## Testing over serial (debug build only)

- Open the port with `dtr = False` and `rts = False`, or the board restarts. All tools in
  `tools/` already do this.
- Raw commands of the test hook (`debugKey()` in `src/faces.cpp`), 115200 baud:
  - `s` sends a screenshot: a `\nSHOT\n` line, then 76800 bytes (320 x 240, RGB332).
  - `z` starts or ends standby.
  - `U D L R A B E T` press a gamepad key (`E` = select, `T` = start). Leave about 0.3 s
    between keys.
- `tools/m5test.py COM5 step step ...` wraps all of that. Steps: `k:` keys, `h:` / `u:` hold
  and let go, `g:` jump to a level, `s:name.png` screenshot, `w:` wait, `until:WORD:60` wait
  for a word, `at:480:A` press a key once the Jalopy vehicle has passed x = 480. The full
  list is at the top of the file.
- `tools/readserial.py COM5 10` just prints what the M5 says for 10 seconds.
- `m5test.py` and `m5log.py` cannot have the port at the same time. `m5test.py` does not
  show the log lines of its `k:` steps; run `m5log.py` afterwards to fetch them from the M5.
- Save screenshots outside the project, or delete them when done: they are not in `.gitignore`.
- Going back to the menu (hold A + B + C, or SELECT + START, for one second) saves and then
  **restarts** the M5. A test sees boot text at that moment, some of it not readable as text.
- A screenshot is the game's picture before it is sent to the screen. Effects done on the
  screen itself (the upside-down part of Troll Town stage 5) do not show in it.
- A list takes START as "yes" (`okPressed()` in `common.h`), and START is half of SELECT + START
  (back to the menu). So leaving a game that way first picks the line the bar is on. Mostly
  harmless, because the restart follows. Catlane's saved switches therefore only take the
  gamepad's A (`surePick()` in `catlane.cpp`). A test that leaves a game it cannot see must
  not do it with the bar on something that matters.
- **Look before you press.** The user may be in the middle of a game on the M5: take a screenshot
  (`s:x.png`, it presses nothing) and read the log lines first. `pad raw` lines that you did not
  cause mean somebody is playing. Ask before flashing or sending keys then.
- **Tests play on the user's real save.** Keys pressed by a test change saved vehicles, best
  scores and XP. Use `g:` where it exists (nothing is saved after it), back up the save
  memory first, and tell the user what a test left behind.
- Junk Jalopy 3D runs at about 22 to 26 frames per second (measured).

## Git

- Work happens on the branch `m5-arcade`.
- Two remotes. `cat5` is `github.com/code-hifnik/cat5-arcade`, the home of this project:
  push `m5-arcade` there. `origin` is `github.com/code-hifnik/star-courier-game`, the old
  repository; its `main` only holds the first Star Courier commit. Do not push the arcade there.
- Commits use the name `code-hifnik` with GitHub's no-reply address, set for this folder
  only. Keep it: the user's real email must not get into the repository.
- Commit and push only when the user asks.

## Game facts that are not obvious from the code

- Junk Jalopy physics is side-on, also in 3D. Parts in the side lanes add weight, power and
  grip, but a vehicle cannot tip over sideways.
- Parts that are not attached become loose pieces. They pass through the vehicle and through
  each other.
- A wall-climbing wheel was tried and dropped: it flipped almost every design. The Gyro
  replaced it.
- The Moon levels are touchy: the same vehicle wins or flies off depending on when the
  rocket fires.
- Junk Jalopy levels 21 to 26 were written by hand and never driven, on the M5 or in
  `jalopy_sim.py`. One of them may be too hard or impossible.
- Cat AI only learns the player's progress when a game is left with SELECT + START.
- Cat AI through the real Claude service compiled, but as of 2026-11-27 had never been run
  with real keys. Treat it as untested until someone confirms.

- Gravity Cat: with free turning of gravity every open place can be reached, so walls alone make
  no puzzle. What makes one: zappers (a wrong turn drops the cat on them), islands in the air,
  holes one square wide (a block fits, the cat does not), and buttons that need a block. A crate moved
  by gravity alone only ever stops against something, so a level needs bumps and magnets as stops.
- Gravity Cat sizes: squares 16 pixels, cat 20, blocks 16. A jump is 2 squares high.
  A big cat needs ways 2 squares wide.
- Gravity Cat test hook (`m5test.py`): `"g:1 RRU2.."` starts level 1 and plays that tape (letters
  at the top of `gravity_sim.py`), `"g:+.."` plays on, `g:p` lets the keys play on (gravity then
  stays as the tape left it: only a real turn of the M5 changes it). After a tape
  the game stands still, good for screenshots. The answer line also shows the raw tilt sensor.
- `gravity_levels.py` takes about 10 seconds for both levels. If a leg takes minutes or says
  NO WAY, the level is usually fine and the search is lost: cut the leg in two (a place the cat
  must reach first), and for slow things give `dist()` the real speed (pushing: 4.5 pixels a letter).
- The user wants Gravity Cat levels to be labyrinths: no big solid rock, lots of dead ends and
  empty halls. `maze()` in `gravity_levels.py` does this after the rooms are carved: it only cuts
  doors into the rooms named in `allowed`, every piece hangs on one door, and two pieces never
  meet, so the labyrinth is never a way round a puzzle. Keep rooms with crates out of `allowed`.
  The number after `allowed` is the seed: another number gives another labyrinth.
- Gravity Cat checkpoints are drawn as small chargers (blue, green once used); the goal is the
  big green one. A level may have islands in the air: the cat can only fall onto them.
- Tried and taken out again after the user played it (2026-11-29): shrinking the cat with the
  down key, and turning gravity with the A / B keys. Gravity only turns with the M5.
- The up key in the air stops the fall completely (the cat hovers), and steering in the air is
  strong: the user found flying too hard with a weak engine. Do not make it weaker.

- Junk Jalopy has 200 levels. 61 to 200 are made by `tools/jalopy_more.py`: a list of recipes
  (`tank`, `hover`, `lava`, `sub` ...), each with a test vehicle that is known to work, and dice
  with a fixed seed. A level whose test vehicle cannot finish is thrown again, a little easier.
  Every tenth level is a `king` level with every part. Names come from two word lists per recipe.
- Junk Jalopy garage: the parts list shows 8 rows and scrolls to the part under the cursor
  (`listTop` in `drawBuild()`). Hold gamepad B (0.7 s) twice = clear the vehicle; with the M5's own
  three buttons there is no clear, every hold is already taken. Level list: left / right = 10 levels.
- Junk Jalopy designs are saved to `/jalopy.grd` and `/jalopy3d.grd` (LittleFS) only when something
  changed (`gridsDirty`). Once the file is written the old `gridsP` key is removed from the save
  memory. The file system is the `spiffs` part: `read_flash 0x310000 0xE0000 fs_backup.bin` backs
  it up (the log is in there too).
- **Junk Jalopy space ships** (2026-12-07, the user asked for them; 2D game only). Theme 3 in `sim.h`: no gravity, four engine
  parts (`P_GOUP` ... `P_GORIGHT`), six machine parts (`P_TANK` ... `P_SHIELD`, 2026-12-08), `Level.top` = the rock above, `Level.things` = gates, asteroids, slabs, lasers, black
  holes. Flying and drawing: `src/space.h`. Levels: `tools/jalopy_space.py` writes `src/space_levels.h`.
  - They are levels 201 and up in the save, shown as S1, S2 ... in a list of their own (`inSpace`, `worldFirst()`), and open from
    the start (`unlocked()`). **So ground levels can no longer be added at the end of `LEVELS`**: that would move every space
    level's number in the saves. Add space levels at the end of `SPACE_LEVELS`.
  - Engines push through the middle of the ship and the ship turns itself level: off-centre engines would spin it, and that is
    no fun to fly. What building decides: which directions, size (gaps), weight, free nozzles, blocks in front.
  - `python tools/jalopy_space_test.py COM5` (debug build, Junk Jalopy open) flies the robot's tapes on the M5.
    `m5test.py COM5 "g:s3 >v</fp./.^."` opens space level 3 with that ship. Letters: `^ v < >`, and `f` tank, `p` pump,
    `r` reactor, `c` cooler, `a` armor, `s` shield. Good ship for most levels: `>v</fpr/.^c` ($170).
  - **A level only asks for the machines in its own part list** (`Sim::buildShip()`): S1 none, S2 tank, S3 pump, S4 reactor, S6
    cooler. Rules: a pump must touch a tank and feeds 2 engines at once; a reactor runs 3 pumps and shields; a cooler must
    touch a reactor; a hot reactor stops until it is half cold; armor must be the first part of every row in a storm; a shield
    holds a laser for 1.8 s. The numbers are constants in `sim.h` **and** `jalopy_sim.py`.
  - **Turret, fix bot, solar panel** (2026-12-08, the user asked for more parts and turrets, and wants the narrow gaps kept). Letters
    `t`, `b`, `u`; allowed from S11 on (`MORE` in `jalopy_space.py`). A turret fires by itself (no key) at the nearest asteroid ahead
    within 170 pixels, an asteroid breaks after 1 + radius / 12 hits (`rockHits`, `Sim::shoot()`); only the first 48 things of a level.
    The square in front of a turret and above a solar panel must be free. A reactor must be there for all three. S26 is open
    from the start (`TURRET_LEVEL`), so `newestLevel()` stops at the first closed level. The robot waits in front of asteroids.
    Not made: a cannon, enemies that shoot back.
  - In `jalopy_space.py`, `s.wrong` is a ship without the level's new part: it must lose, or the level does not teach anything.
    The robot must also have 35 % of the fuel left (`FUEL_LEFT`), so that a person has some to waste.
  - The textures are pixel art written by `tools/jalopy_textures.py` in three sizes (24, 16, 12), one byte a pixel like the
    canvas. `python tools/jalopy_textures.py preview.png` also shows them big. The arrow colours mean the direction.
  - To see the reactor get hot: `"g:s24 >vf</fpr./p^^." k:T w:0.3 k:U w:4 h:U w:6 s:hot.png` (drifts to the ceiling and pushes).
  - Ships that players saved before 2026-12-08 have no tank, pump or reactor. They are kept, but GO says what is missing.
  - `python tools/jalopy_space.py` (30 seconds) flies every level and writes the files; `... needs` shows which engines a level
    can be won without. With bouncing off walls many levels can be won with one engine fewer, only slower.
  - Tested on the M5 2026-12-08: all 25 tapes `same`, about 42 ms a frame, the user's save of before loads (S1 to S10 done).
    **Not checked:** flying without the gamepad (tipping the M5), sound, lights, and how hard the levels are for a person.
  - Known and left: a long ship can be squeezed between a moving asteroid and the wall in S13, and a long flat ship can break
    a little below the white mark of the speed bar (one end swings down faster). A gamepad pulled out in flight: no up and
    down until the next start.
  - Level hints must not name an amount of money: the CAT5 level adds to the budget.
  - Cat AI: a question with the word MY always gets the progress summary (`helper.cpp`), so "my space ship does not stop"
    does not find the space answer. The `GUIDE` text is about 31 KB now; asking online with it was not tried on the M5.
  - Saves of before: `backups/nvs_20261207_before_space.bin` and `backups/fs_20261207_before_space.bin`; before the machine
    parts: `backups/nvs_20261208_before_shipparts.bin` and `backups/fs_20261208_before_shipparts.bin`.
- **Sneaky Paws** (`paws.cpp`, 2026-12-08). The user's idea: Arkanoid for two, "you can see your brick on the LED light and your
  opponent cant see it", in cat style. "Brick" = the bat. One player sits left of the M5, one right.
  - A paw has nine places: on one of the five lights, or between two (both are on). The marks at the screen's edges are as
    high as the lights are in the game, not exactly as high as on the base.
  - While the game paints the lights (`leds::own()`), the menu's LIGHTS setting does not count, and they only wait while a
    sound really plays, not 80 ms more. So keep the sounds during play very short (15 to 90 ms).
  - **Which light is where on the base is a guess** (0 = top right, down, then up on the left; `ledAt()` in `faces.cpp`). The
    title screen lights the top left and the bottom right one, and SELECT tries the next of eight ways (saved as `pawW`).
    When the user says which number is right, make that the normal one.
  - Test lines with a debug build and the game open: `g:a1` both paws play by themselves, `g:a0` stop that, `g:n` new game,
    `g:w` next wall, `g:l1` one life each, `g:k0` ... `g:k3` the gifts, `g:t` say how it stands, `g:z` forget the saved wins.
    Every answer also prints the lights: what was painted and what was really sent.
  - Tested on the M5 through the hook: all five walls, gifts, pause, game over, wins and wiring saved. About 37 ms a frame.
    **Not checked:** two people playing it, the real lights, sound, playing without the gamepad.
- Bread Cat Simulator through the test hook: `k:LRLRLRLRLRLR` kneads the first loaf (12 presses,
  the key gap of `m5test.py` is fast enough for the 9 seconds), then `k:A` takes the loaf out.

## MY CAT5 levels

- `src/profile.cpp`. 40 levels since 2026-12-04 (was 25). Level L needs 15 x L x (L - 1) XP: level 40 is
  23,400 XP. `UNLOCKS` has one line per level, `COLOURS` the menu colours (`anim` 1 = rainbow, 2 = disco), and
  the perks count levels with `steps(L, {...})`. Cat-Airlines pays +10 % per step at 27, 32, 36, 39
  (`perkAirPct()`, used by `missionPay()` in `catlane.cpp`, so the list, the briefing and the result agree).
- The user was at level 25 when the levels were added: the LEVEL UP screens for levels they already have the
  XP for show up in the menu one after another. Nothing is wrong when that happens.
- An unlock line must fit the MY CAT5 row (about 38 letters in Font2).

## The GYROSCOPE switch (tilt steering on or off)

- The main menu has the row GYROSCOPE (row 17 of 21, between MY CAT5 and LIGHTS). OK on it
  switches steering by tilt off or on **for every game**. It is saved at once: one byte, key
  `tilt` in the NVS namespace `arcade`; no key means on.
- The code is in `src/faces.cpp`, declared in `src/common.h`: `arcadeTiltWanted()` is the
  player's choice, `arcadeTiltSet(on)` changes and saves it, and `arcadeTilt()` is "does tilt
  steer now": the choice, **but always yes while no gamepad is plugged in**, so that no game
  loses its only way to steer.
- Who asks: Star Courier (`readTilt()`), Junk Jalopy 3D (`tiltSteers()` in `jalopy3d.h`: steering
  and the garage lane) and Catlane (`readStick()`) ask `arcadeTilt()` on every frame. When tilt
  comes on in the middle of a game, the way the M5 is held then is the new middle. Pan Panic
  asks `arcadeTiltWanted()` once when it starts: off means no salt by shaking and no flip by a
  flick, also without a gamepad, because its buttons can do everything.
- Who does not ask: Gravity Cat (turning the M5 is the whole game; its title says so when the
  switch is off) and the standby clock (`moved()` in `faces.cpp`: moving the M5 still counts as
  "somebody is here").
- Catlane shows the same switch twice more: TILT on its first screen and TILT TO STEER in the
  pause list (that line is hidden without a gamepad). Catlane's own old switch (value 2 of its
  `set` byte) is handed to the arcade once when an old save is loaded; the 2 stays free.
- In Junk Jalopy 3D `imuOk` must keep meaning "a sensor is there". Setting it to false to
  switch tilt off would wake the knob code on Port B.
- Every screen text that names tilt or shaking has a wording for "tilt off" and one for "no
  gamepad". A new game that reads the motion sensor must ask `arcadeTilt()` too, and say on its
  screen what steers instead.
- Menu rows: `I_TILT`, `I_LIGHTS`, `I_SOUND`, `I_OFF` in `main.cpp` are counted from the end, and
  `drawIcon()` knows the same rows by number (cases 16, 17, 18): keep them in step when a row
  is added. A row without a game must `return` in `startGame()`.
- Cat AI: the GYROSCOPE answer is the **last** entry of `FACTS` in `guide.h` on purpose. Of two
  answers with the same score the first wins, so further up it stole HOW DO I STEER.
- For tests: the switch is saved even after a Catlane `g` line (`noSave` is Catlane's own), so
  a test must put it back. Catlane's `g:t` line ends with `tilt=1` or `tilt=0` (does tilt steer
  now). Star Courier prints `imu=1 tilt=0.00` on the USB line every 30 frames in every build:
  good for checking together with the user. A build with `-DBUZZ_NO_PAD` should show the
  no-gamepad screens (not tried).
- Checked on the M5 on 2026-12-03, by screenshots and the log: the row and its picture, the
  choice surviving a restart, the "tilt off" texts of Star Courier, Junk Jalopy 3D (title,
  garage, drive), Pan Panic and Catlane, and the lane staying where the gamepad put it.
  **Not checked** (the PC cannot tip the M5): that tilting really does nothing when it is off,
  and the no-gamepad case.

## Cat-Airlines (was Catlane)

- Renamed 2026-12-04 at the user's wish. Only the screen texts, the menu, the Cat AI texts and the status
  name in `profile.cpp` say Cat-Airlines; everything else (files, namespace, save, log and test lines) is still
  `catlane`, on purpose, so that saves survive. The Cat AI also answers to "airlines".
- 37 parts, 25 shop planes, 25 missions, 12 places in the hangar (2026-12-06).
- **Floors:** a design is four layers of 63 squares: floor 1, under floor 1 (wheels, floats, bays, boxes), floor 2,
  floor 3 (`layerOf()`, `CELLS` = 252, so a square still fits a byte). Old saves load unchanged. In Python a
  design is `main+under+floor2+floor3`; empty upper floors are left out.
- **2D or 3D building** (2026-12-07, the user asked for it): hold SELECT in the hangar, or BUILD IN in its list. `flat` in
  `catlane.cpp`, saved as bit 16 of `set` (old saves: 3D). 3D is `drawTable()`, 2D is `drawFlat()`; keys and building are
  the same code. Checked on the M5: all floors, the list, unjoined parts, a wheel in the hand, START on the BUILD IN line and
  SELECT + START do not switch it. Not checked: that the choice survives a restart (tests save nothing).
- **Folding wheels** (FOLD WHEEL, WHEEL FLOAT): the player moves them (`toggleGear()` in `catlane_fly.h`); only
  an AUTO COCKPIT does it by itself (`gearWanted()`: over land, lower than 60 m). The user asked for exactly this. On
  land they can come out when the plane stands still, but never go in.
- `ctrl` in `PARTS` also marks variants of parts that are not wings (push prop, fold wheel, wheel float, nose cone,
  auto cockpit = 1, big wheel = 3). Never 2: that is a flap.
- **Selling** (shop, page SELL): half price. Parts that a plane in the hangar uses and the KITTEN's parts cannot
  be sold: `loadAll()` gives an empty hangar a free KITTEN, which would be a money trick.
- `python tools/catlane_levels.py checks` flies 50 shop plane / mission pairs and writes `tools/catlane_checks.txt`.
  `python tools/catlane_test.py COM5 checks` compares them with the M5 (written 2026-12-06, not run yet).
  New test lines: `gw<k> <m>` robot flies mission m with shop plane k, `gq<k> <m>` a person does, `gd<k>` shop
  plane k stands in the hangar.
- GLIDE HOME was made easier on 2026-12-06 at the user's wish. It must stay possible for a home-made glider that
  sinks 1 m for every 7 m: the CLOUD NAPPER, which the robot uses, glides much better and proves nothing about that.
- **Checked on the M5 on 2026-12-06:** the old save loads; screenshots of the hangar on all floors, the part
  picker, the list, the three shop pages, help page 4; buying a part. **Not checked on the M5:** `catlane_test.py`
  (missions and `checks`) after the physics changes, the new co-pilot, the folding wheels in flight, a sale. The user
  wanted to test these by hand. Backups from before: `backups/*_20261206_before_floors.bin`.
- New parts get a 14th number in `PARTS` of
  `catlane_sim.py`, "power" (`PartInfo.power` in C++): how many times the push and thirst of a plain
  propeller or jet, or the fuel of a plain tank. TURBO PROP and TURBOFAN have 1.6, BIG TANK 2. A new wing
  only needs its numbers. The hangar and the 3D view tell the wings apart by colour (`wingColour()` in
  `catlane_view.h`) and mark parts with power > 1 orange.
- The robot rolls on the ground and the water with `taxi` gas: 0.4 divided by the strongest propeller's power.
  With 0.4 a turbo prop rolled too fast to turn and went off the island or out of the bay.
- A heavy plane must not stand with its weight right over the main wheels: the nose wheel then has no grip
  and the plane cannot turn on the ground (JUMBO PAWS did that; its main wheels are now a row further back).
- `catlane_levels.py` takes about 2.5 minutes for all 25 missions now.
- Checked on the M5 on 2026-12-04: `catlane_test.py` says `same` for all 25 missions and `all good` (about
  12 minutes now, longer than the 10-minute limit of one tool call: run it in the background). Screenshots of
  the title, the shop (both lists), the mission list, a briefing, the new planes in 3D, and MY CAT5 up to 40.
  **Not checked:** buying the new parts and planes with real money, a person flying the new planes, the
  LEVEL UP screen for level 26 and up. Backups from before: `backups/*_before_cat_airlines.bin`.

- Files: `src/catlane.cpp` (screens, saving, the test lines), `catlane_sim.h` (the physics),
  `catlane_pilot.h` (the robot pilot and the co-pilot), `catlane_view.h` (the 3D picture),
  `catlane_hangar.h` (building and the shop), `catlane_fly.h` (a flight: keys, instruments, goals,
  result), `catlane_data.h` (parts, shop planes, missions, the islands: **written by
  `tools/catlane_levels.py`**, do not edit it by hand).
- The physics is a free body in 3D, 200 steps a second; every part has its own weight, lift and
  drag. One step takes about 157 microseconds on the M5. A flight shows 20 to 22 pictures a second.
- `tools/catlane_sim.py` and `tools/catlane_pilot.py` are Python copies of `catlane_sim.h` and of the
  robot in `catlane_pilot.h`. `catlane_levels.py` flies every mission with them and writes the time
  into the header (`par`). The M5 with floats flies the same as Python with doubles: the same times
  to 0.1 s for all 19 missions (checked 2026-12-02).
- `python tools/catlane_test.py COM5` (debug build, CATLANE open): the robot flies every mission on
  the M5 as fast as it can (about a minute for all). Every line must say `same`, the last one
  `all good`. `... COM5 7` flies one mission and prints it, `... COM5 7 py` adds the Python flight.
- The co-pilot (a person's helper) uses the robot's hands (`apHold`) with `person = true`. Changes
  for people must sit behind that flag, or the robot stops flying like the Python one.
- Test lines (`m5test.py COM5 g:<text>`): `g:7 50` robot flies mission 7 fast, `g:h7` a person
  flies it with the mission's test plane, `g:p3` numbers of shop plane 3, `g:so` / `sm` / `sh` /
  `ss` / `sb7` / `s?` jump to home / missions / hangar / shop / a briefing / help, `g:e0` co-pilot
  off, `g:v1` cockpit view, `g:m3000` money, `g:f0` empty the tank, `g:r5` print the flight 5 times
  a second, `g:t` say where the game is (screen, place, speed, pictures a second). **After any of
  them nothing is saved until the M5 restarts.** Every flight ends with `CATLANE WIN ...` or
  `CATLANE FAIL <why> ...`.
- A person's flight can be tested from the PC with key presses only: `g:r5` gives the place, speed,
  heading and climb 5 times a second, a script holds and lets go of keys (`hU`, `uU`). Flown this
  way on 2026-12-02 with the co-pilot on: missions 2, 4 (a catomb hit) and 5 (water take-off and
  landing), all won, touchdowns at 1.4 to 1.9 m/s down.
- Standby eats test keys: after 60 s without a key the first key only wakes the M5. Send `z` first
  (the log says `standby off`) or hold a key (`hL`). A `g` line sent during standby waits until the
  game runs again.
- Saved: NVS namespace `catlane` (`money`, `owned` parts, `stars`, `best` times, `slot`, `set`), and
  the 12 planes of the hangar in the file `/catlane.pln` (LittleFS), written only when one changed.
- A plane has one cockpit: putting a second one down moves it. Parts are limited by what the
  player owns; buying a shop plane adds its parts.
- Screenshot names for `m5test.py` from Git Bash must start with `C:/`, not `/c/`.
- **Not finished on 2026-12-02 (work stopped for the day, delete this list when done):**
  - The M5 was left with the **debug build**. Flash the normal build.
  - Flashed but never flown: the co-pilot's rules for an empty tank and for slow turns
    (`person` in `apHold`, `noPush` and `bankMax` in `coPilot`). The test flight was cut off.
  - Never tried on the M5: saving and loading with a real save, flying without the co-pilot,
    WATCH A ROBOT CAT, a crash result screen, FROM THE LAST LANDING, landing the jet by keys.
  - `catlane_test.py` was not run again after the last co-pilot change (the robot code did not change).

## Backup and restore

- The user also uses the M5 for other things and wipes it. `restore/` (in git) holds the built program and the saves,
  `restore/README.md` the commands to write them back and to copy newer saves.
- `backups/` holds raw copies and is not in git. The NVS ones contain the WiFi name and password that UIFlow stored in its
  namespace `uiflow`, and the GitHub repo is public. `tools/nvs_clean.py` makes a copy without them; it checks
  every checksum and that all other values are still the same.
- `mklittlefs -l` of PlatformIO says "Corrupted dir pair" about every copy of the file system. The copies are fine (their own
  checksums were checked by hand on 2026-12-08); most likely the tool is too old for them.
- A built `firmware.bin` has the Windows user name in it (paths of the framework). For `restore/` it was built with
  `PLATFORMIO_BUILD_FLAGS='"-fmacro-prefix-map=C:\\Users\\<name>\\.platformio=pio"'`. With a `src/secrets.h` the WiFi data and the
  Claude key are inside `firmware.bin` too: never commit such a build.

## Backups while somebody plays

- `esptool` (read or write) restarts the M5 and the screen is black meanwhile. Ask the user first, every time.
  `tools/m5log.py` does not restart it. If `read_flash` fails with "Packet content transfer stopped", the M5 is
  probably being held or moved: with the M5 lying still it worked at once at the normal speed (460800 failed too).

## What only the user can check

- Sound and the lights. Ask the user to listen and look, and write down what they said.
- Tilt steering and the 3D garage lane choice (tipping the M5).
- Sneaky Paws: are the two lights of the title screen where the picture shows them? If SELECT was needed, how often?
- The GYROSCOPE switch (2026-12-03, nobody has tried it by hand yet): with it off, tipping and
  shaking must do nothing in Star Courier, Junk Jalopy 3D, Pan Panic and Catlane; with the
  gamepad pulled off, tilt must steer again whatever the row says; Gravity Cat must still turn.
- Cat-Airlines: which way tilt steers, playing with the M5's own three buttons, engine sound, lights.
  Nobody has tried these yet (2026-12-02).

## Easy to get wrong

- **Fixed memory is nearly used up.** A build that shows "RAM: 120488 bytes" links; about 4 KB more (an estimate) and the linker says
  `region dram0_0_seg overflowed`, although the percentage looks harmless. Keep new `static` arrays small, or `const` (flash).
- `word(...)` is a macro of Arduino: do not name a function or lambda like that.
- `drawIcon()` in `main.cpp` knows every menu row by its number. A new game before CAT AI moves the numbers after it.
- Two Python files are copies of C++ code and must change together with it:
  `tools/jalopy_sim.py` with `Sim::step()` in `src/sim.h`, `tools/troll_sim.py` with
  `tick()` in `src/troll.cpp`, and `tools/gravity_sim.py` with `tick()` in `src/gravity.cpp`. If they drift apart, generated levels can become impossible
  on the real M5. The same goes for Catlane: `tools/catlane_sim.py` with `src/catlane_sim.h`, and
  `tools/catlane_pilot.py` with the robot in `src/catlane_pilot.h`.
- `src/troll_levels.h`, `src/gravity_levels.h`, `src/space_levels.h`, `src/space_tex.h` and levels 27-200 in `src/sim.h` are written by tools. Do not edit
  them by hand: edit the generator and run it.
- After testing, flash the normal build again. A test build left on the device looks like
  broken hardware later (see `problems.md`).
