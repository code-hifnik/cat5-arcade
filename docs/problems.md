# Problems and how they were solved

Newest at the top. See [README.md](README.md) for the shape of an entry.

## The ESP32 emulator (QEMU) will not start on this PC
- **Date:** 2026-12-08
- **Seen:** the user asked to test `restore/` without wiping the M5. `qemu-system-xtensa.exe` from github.com/espressif/qemu: "An
  Application Control policy has blocked this file", and a pop-up for the user.
- **Cause:** Windows Smart App Control, the file is not signed (like `pio.exe`). Do not change the security setting.
- **Fix:** open. WSL and Docker are not installed. It could run on another computer, for example a GitHub Actions job (not tried).
- **Checked:** instead, the files from a fresh clone were read in Python by the games' own rules: all values the same as on the M5
  except the WiFi ones, and every vehicle and plane file reads to its exact end. **The restore command itself was never run.**

## The save backups had the WiFi password in them
- **Date:** 2026-12-08
- **Seen:** before the first commit of the saves: every `backups/nvs_*.bin` held a WiFi name and password as plain text.
- **Cause:** UIFlow was on the M5 before and keeps them in the same save memory. The arcade never wiped that part.
- **Fix:** `tools/nvs_clean.py` makes copies without them; only those are in git (`restore/`).
- **Checked:** the password is in none of the files in `restore/`, and all other values are the same as in the raw copy.

## jalopy_space_test.py: "no answer to gs", the 3D game was open
- **Date:** 2026-12-08
- **Seen:** all space tapes said BAD, no answer to gs.
- **Cause:** the test had opened JUNK JALOPY 3D, which has no space levels: a `k:` sent right after `m5test.py` opened the port seemed to get lost.
- **Fix:** start with `w:1`, then the keys, and look at a screenshot before the tapes. Hold `h:E h:T w:2 u:-` to get back to the menu.
- **Checked:** S26, S27 and S28 then said `same`.

## Junk Jalopy: the ship's checklist was almost empty on an empty grid
- **Date:** 2026-12-08
- **Seen:** S11 with nothing built yet only said COOL under the grid, not TANK PUMP REACTOR.
- **Cause:** `drawShipList()` asked `sim.needTank` and the others, which are only set once there is a ship.
- **Fix:** it asks the level's part list (`L().allowed`) now (`space.h`).
- **Checked:** screenshot from the M5.

## Region dram0_0_seg overflowed
- **Date:** 2026-12-08
- **Seen:** the linker stopped the debug build: overflowed by 3120 bytes. The sizes had shown only about 37 % RAM before.
- **Cause:** fixed variables may only use a part of the memory, and the six new Jalopy parts made the arrays per part longer.
- **Fix:** the lane of a part (`lz` in `sim.h`) is an `int8_t`, and the debug tape in `space.h` has 1200 letters (was 4000).
- **Checked:** both builds link; all 25 space tapes `same`, one ground level won in 2D and one in 3D on the M5.

## jalopy_space_test.py: "no answer to gs" for the last levels
- **Date:** 2026-12-08
- **Seen:** S1 to S22 flew, S23 to S25 gave no answer.
- **Cause:** most likely standby: a long test presses no key, and after a minute the M5 goes to standby.
- **Fix:** `dbgGo()` in `jalopy.cpp` calls `arcadeAwake()`.
- **Checked:** all 25 in one run afterwards.

## Junk Jalopy: the "!" on a blocked space engine could not be seen
- **Date:** 2026-12-07
- **Seen:** on a screenshot of the garage a blocked GO UP looked like a good one.
- **Cause:** a red "!" on the red arrow, and a frame of one pixel that the cursor covers.
- **Fix:** a thicker frame and a white "!" on a red badge with a black edge (`jalopy.cpp`). The flight also says "GO UP is blocked!".
- **Checked:** screenshots from the M5.

## Junk Jalopy: space levels could be won by bouncing
- **Date:** 2026-12-07
- **Seen:** in the level search: a bump tipped the ship about 45 degrees and threw it back, so it got round corners
  without the engine the level was made for.
- **Cause:** the ship turned itself level too softly and the walls were too springy.
- **Fix:** in space only: `LEVEL_K` / `LEVEL_D` 60 / 14 (was 6 / 4) and `WALL_DAMP` 30 (was 18), in `sim.h` and `jalopy_sim.py`.
- **Checked:** 20 of 20 levels win in Python and on the M5; the ground levels drive exactly as before in Python.
  Bouncing still helps in many levels, but it is slow.

## Cat-Airlines in 2D: the marks could not be seen
- **Date:** 2026-12-07
- **Seen:** found by a review: the red cross on unjoined parts vanished on plane 1, the white "part above" corner on wings.
- **Cause:** plane 1 is painted nearly the same red, wings are pure white, and the canvas has only 8 bits of colour.
- **Fix:** both marks have a black edge (`drawFlat()` in `catlane_hangar.h`). Give every mark drawn over parts one.
- **Checked:** screenshots from the M5 (with the blue plane 2).

## The test tool stopped again when the M5 restarted
- **Date:** 2026-12-07
- **Seen:** `m5test.py` ended with `UnicodeEncodeError: 'charmap' codec can't encode` after SELECT + START.
- **Cause:** reading the boot text was fixed before, printing it on a Windows console was not.
- **Fix:** `sys.stdout.reconfigure(errors="replace")` at the top of `m5test.py`.
- **Checked:** used for the tests after it.

## Cat-Airlines: stalls although the co-pilot is on, and DOWN did nothing
- **Date:** 2026-12-06
- **Seen:** the user: "stall happens too much", "when stall begins I put my nose down but it stays". Their plane was
  a home-made glider with two air brakes, B held.
- **Cause:** `apHold()` did not let a person's plane go down more steeply than 17 degrees. With the brakes open it sank
  more steeply, so the co-pilot pulled the nose up against that until the wings stalled. DOWN asked for less than
  that limit, so it changed nothing. In climbing turns it also did not count that a banked wing needs more speed.
- **Fix:** for a person only: high up it may go down to 35 to 45 degrees, DOWN always lowers the nose when slow, more
  speed in a bank, less bank when slow, and the co-pilot folds the air brakes in below 1.3 times the slowest speed.
- **Checked:** in a Python copy of the co-pilot, all shop planes and the user's two, 11 stick patterns: the time with
  the stall warning fell to a fifteenth, 0 for the user's planes. Not flown on the M5 by a test.

## "My M5 keeps crashing": it was the backup
- **Date:** 2026-12-06
- **Seen:** the user was playing: black screen, reset helped for 10 seconds.
- **Cause:** an agent ran `esptool read_flash` with retries while the user played. Each try restarts the M5.
- **Fix:** stopped it. Ask before every use of `esptool`.
- **Checked:** the log: boot 155 ran for 18 minutes until the first try; every stored `boot reason` after it was 1
  (a plain reset), no crash.

## Cat-Airlines: planes with only wheel floats could not steer on land
- **Date:** 2026-12-06
- **Seen:** found by a review: SEA KITTEN turned 8 degrees in 15 seconds, the KITTEN hundreds.
- **Cause:** only a `K_WHEEL` part could be the steering wheel.
- **Fix:** without one, the front wheels of the wheel floats steer (`point()` in `catlane_sim.h` and `.py`).
- **Checked:** in Python: SEA KITTEN and PELICAT turn more than 500 degrees in 15 seconds; all missions still win.

## Cat-Airlines: the robot could not taxi with turbo props
- **Date:** 2026-12-04
- **Seen:** in `catlane_levels.py`, ISLAND HOPPER (SEA BISCUIT with a turbo prop) landed in the atoll bay
  and then drove away out of it at 6 m/s for ever (TOO LONG). BIG HAUL (JUMBO PAWS) stopped on Tuna Atoll,
  could not turn round to take off again, crept along and fell into the sea (SPLASH).
- **Cause:** the robot rolls with a fixed 0.4 gas; a turbo prop pushes 1.6 times as hard, so it went too
  fast to turn. JUMBO PAWS also had its weight right over its main wheels, so the nose wheel had no grip.
- **Fix:** `taxi` gas = 0.4 / the strongest propeller's power, in `catlane_pilot.py` and `catlane_pilot.h`
  (the same for the old planes, so their missions did not change). JUMBO PAWS' main wheels moved one row
  back. SEA BISCUIT got a plain propeller.
- **Checked:** all 25 missions WIN in Python, the 19 old ones with the same times as before.

## The M5 went deaf in the middle of a test
- **Date:** 2026-12-03
- **Seen:** debug build. After `m5test.py ... h:E w:0.9 u:E` the M5 answered nothing any more:
  no screenshot ("screenshot failed 0"), no `LOGHELLO` for `?`, no log lines. The chip itself
  was fine (`esptool ... chip_id` answered). Only a restart helped.
- **Cause:** the standby show was running. A held test key (`h`) ends it, and then
  `releaseAll()` in `src/faces.cpp` waits until every key is let go. That loop did not read
  the USB line, so the `u` that lets go never arrived: the M5 waited for ever. A real finger
  cannot do this; only the test hook can.
- **Fix:** in a debug build `releaseAll()` now calls `debugKey()` inside its loop.
- **Checked:** on the M5: `z` (standby), `hE`, `?` is answered while the key is held, `uE`, and
  the game goes on.

## A test switched tilt steering off and nobody noticed
- **Date:** 2026-12-03
- **Seen:** the log said `tilt steering=0` although no test had picked it, and the switch
  stayed off over restarts. It was found only because Catlane's `g:t` line said `tilt=0`.
- **Cause:** a scratch test helper could not see which game was open (the standby show had
  swallowed its question), pressed DOWN 24 times looking for the menu, and then left with
  SELECT + START. Catlane's pause list was open with the bar on TILT TO STEER. START counts
  as "yes" in every list (`okPressed()`), so the first half of "back to the menu" flipped the
  switch, and that switch is saved at once for the whole arcade.
- **Fix:** Catlane's saved switches (CO-PILOT, TILT TO STEER, VIEW in the pause list, TILT on
  the first screen) only take the gamepad's A, or the M5's B on its own (`surePick()` in
  `src/catlane.cpp`). The helper now asks `g:t` again after waking the M5 before it presses
  anything. Not changed: in every other list START still picks a line on the way out.
- **Checked:** on the M5: on the TILT line `k:T` changes nothing, `k:A` switches it. After a
  test, read the switch back (`g:t` in Catlane, or the row in the menu) and say what was left.

## The M5 was flashed while the user was playing
- **Date:** 2026-12-02
- **Seen:** after a test build was flashed, the first screenshot showed Troll Town stage 4 and the
  log showed real key presses: the user was playing, and the flash had restarted the M5 under them.
- **Cause:** nobody looked first. A flash and the test keys both take the M5 away from the player.
- **Fix:** before flashing or sending keys, take a screenshot and read a second of log; if a game
  is running, ask the user. No test keys were sent that time.
- **Checked:** -

## Junk Jalopy: more than 64 levels did not fit the save
- **Date:** 2026-12-02
- **Seen:** nothing went wrong; this was changed before it could. Finished levels were one 64 bit
  number (`done64`), and 200 levels of packed vehicle designs can reach 4 to 12 KB per game, in a
  save memory of 16 KB that also needs room to write the new copy before the old one goes.
- **Fix:** finished levels are a row of bytes (`doneB`); `done64` is still read. The designs moved
  to files on the flash file system (`/jalopy.grd`, `/jalopy3d.grd`), written to a temporary file
  first and then renamed. The old `gridsP` key is read once and removed after the first good save.
- **Checked:** on the M5, with a save that had 60 levels done: level 61 was open, the best times
  were there, the vehicle of level 60 was still there after a restart, and no `NOT saved` line
  in the log. Levels 61 and 200 were won on the M5 with their test vehicles (`g:`). The 3D game's
  save was not opened in that test. A backup of the save memory from before is in `backups/`.

## Gravity Cat: is down the right way when the M5 is turned?
- **Date:** 2026-11-29
- **Seen:** nothing yet. The game was only tested with the M5 lying flat (the sensor read
  0, 0, 1), where tilt does nothing and gravity was turned through the test hook.
- **Cause (a guess from Star Courier's tilt code, not measured):** the sensor reads y = +1 with
  the top of the screen up and x = +1 with the right side up, so `TILT_X = -1`, `TILT_Y = 1`
  in `src/gravity.cpp`.
- **Fix:** none needed: the user turned the M5 and said it works. If it ever is wrong on
  another board: left and right swapped = flip `TILT_X`, up and down swapped = flip `TILT_Y`.
  `python tools/m5log.py COM5` shows `grav tilt dir=.. x=.. y=..` on every turn (dir 0 = bottom
  of the screen is down, 1 = right side, 2 = top, 3 = left side).
- **Checked:** the user played it on the M5.

## A long Python script inside a Bash command did not start
- **Date:** 2026-11-29
- **Seen:** `bash: unexpected EOF while looking for matching '` for a `python - <<'EOF'` block
  with many quotes in it.
- **Cause:** not found; the quoting of a big here-document went wrong. A here-document also
  turned `\\n` inside a Python string into a real line break, so a text to replace was not found.
- **Fix:** write the script to a file (with the editor's own file tool) and run that.
- **Checked:** the same script ran from a file.

## NOT CONFIRMED: after the first key press the next one is lost, later all is fine
- **Date:** 2026-11-29
- **Seen:** the user: the first press of a Faces key works, the next one does not, after
  that the keys work as they should. (On 2026-11-28 the user said the keys "did not work".)
- **Cause (from reading the code, not measured):** the keypad was only asked for its keys
  when its "something changed" wire (pin 5) went low, plus a slow check every 0.4 s. If the
  wire does not announce a key being let go, the key looks held for up to 0.4 s more, and a
  second quick press shows no new "down". After three changes that the wire had not
  announced, the code gave up on the wire and asked on every frame, which is the "later all
  is fine". Going back to the menu restarts the M5, so it started again in every game.
- **Fix:** `readPad()` in `src/faces.cpp` asks on every frame, always. This is what the code
  already did after those three misses, and the speaker did not buzz then.
- **Checked:** only that it builds and that keys from the test hook still arrive. The real
  keypad cannot be pressed from the PC. **The user has to try it.**
- **If it still happens:** run `python tools/m5log.py COM5`, have the user press the key that
  fails, and read the log. A press with no `pad raw` line: the keypad never reported it
  (hardware, or the press was shorter than a frame). A `pad raw` and `key X+` line but no
  action line after it: the bug is in the game or menu code. The `wire=` value on the
  `pad raw` lines also shows whether the wire announces every change.

## A test overwrote the user's saved vehicle
- **Date:** 2026-11-25 (and again with small best scores on 2026-11-29)
- **Seen:** the user's Junk Jalopy design on level 1 was replaced by a test car; test runs
  of the small games left tiny best scores and some XP.
- **Cause:** test key presses play the real game, and the game saves.
- **Fix:** `g:` in `tools/m5test.py` switches saving off until restart. Where there is no
  such command, back up the save memory first (command in `AGENTS.md`) and tell the user
  what was left behind.
- **Checked:** `g:` runs on 2026-11-29 left the Junk Jalopy save untouched.

## The test tool stopped when a game went back to the menu
- **Date:** 2026-11-29
- **Seen:** `tools/m5test.py` crashed while printing what the M5 said.
- **Cause:** going back to the menu restarts the M5, and the boot text has bytes that are
  not valid text.
- **Fix:** the tool now decodes with `"replace"`.
- **Checked:** all six small games ran through after that.

## Speaker buzzes between sounds
- **Date:** 2026-11-28
- **Seen:** a steady buzz from the speaker when no sound was playing.
- **Tried first, did not help:** dimmer and slower lights, lights OFF, asking the gamepad
  less often. What found it: the firmware from before the Faces work was quiet, and a build
  with lights, keypad and tilt all switched off still buzzed.
- **Cause:** M5Unified leaves the speaker pin (GPIO25) unconnected about 1 s after a sound,
  and the amplifier picks up noise.
- **Fix:** `restSpeaker()` in `src/faces.cpp` calls `M5.Speaker.end()` 1.5 s after the last
  sound, which ties the pin to ground. The next sound switches the speaker on again by itself.
- **Checked:** the user confirmed by ear.
- **If it comes back:** first check that `restSpeaker()` still runs, before blaming the
  lights or the keypad.

## Speaker buzzes when the lights are bright or change fast
- **Date:** 2026-11-28
- **Seen:** buzz that follows the lights.
- **Cause:** electrical: the lights and the amplifier share power.
- **Fix:** the light brightness is kept low in `src/faces.cpp`. Do not raise it.
- **Checked:** the user confirmed by ear.

## Sound crackles while it plays
- **Date:** 2026-11-27
- **Seen:** beeps came out glitchy once the lights were added.
- **Cause:** sending new colours to the lights while a sound plays.
- **Fix:** the lights hold still while a sound plays and for a moment after (`src/faces.cpp`).
  During long sounds, like rockets, the lights mostly freeze.
- **Checked:** the user said the sound was clean.

## Gamepad and lights both dead
- **Date:** 2026-11-28
- **Seen:** no keys, no lights, and the boot text says `faces: gamepad=0`.
- **Cause:** a test build made with `-DBUZZ_NO_PAD` or `-DBUZZ_NO_LEDS` was left on the device.
- **Fix:** flash the normal build again.
- **Checked:** worked after the reflash.

## The program does not fit
- **Date:** 2026-11
- **Seen:** the build is too big for the program slot once WiFi and the Claude code are in.
- **Cause:** the standard slot is 1.3 MB.
- **Fix:** `board_build.partitions = huge_app.csv` in `platformio.ini` (one 3 MB slot).
  The saved games are kept.
- **Checked:** the firmware builds and runs.

## The knob (Angle unit) reads nothing
- **Date:** 2026-11-23
- **Seen:** the throttle did not move.
- **Cause:** two things. The knob was in Port C, which is digital only on the Core Basic.
  And the first code picked a noisy unused pin (G26) instead of the knob pin.
- **Fix:** plug the knob into Port B (black), read G36. A reading of 0 can also just mean
  the knob is turned all the way down: have the user turn it while you record.
- **Checked:** G36 swept from 0 to about 3790 while the user turned the knob.

## Picture sideways, upside down or cut off
- **Date:** 2026-11-23
- **Seen:** after a forced screen rotation the picture was wrong every way it was tried.
- **Cause:** the board's default orientation was already right.
- **Fix:** do not set a rotation.
- **Checked:** the user saw a full, upright picture.

## `pio.exe` will not start
- **Date:** 2026-11-23
- **Seen:** `.venv/Scripts/pio.exe` is blocked by Windows Smart App Control (the user gets a
  pop-up).
- **Cause:** it is an unsigned launcher. Do not change the security setting.
- **Fix:** run PlatformIO through Python, from Git Bash:
  `.venv/Scripts/python.exe -m platformio run` (add `-t upload` to flash).
- **Checked:** used for every build since.

## The board restarts when a tool opens the serial port
- **Date:** 2026-11
- **Seen:** the M5 reboots as soon as a script connects, and the test starts in the menu.
- **Cause:** opening the port toggles DTR / RTS, which are wired to reset.
- **Fix:** set `dtr = False` and `rts = False` before `open()`, as the tools in `tools/` do.
- **Checked:** `tools/m5test.py` runs without a restart.

## Vehicle saves filled the save memory
- **Date:** 2026-11
- **Seen:** the save memory is only about 16 KB, and a fixed array per level did not fit
  once there were 60 levels and three lanes.
- **Cause:** big fixed arrays per level.
- **Fix:** the key `gridsP` is packed: per level a count, then square / part pairs.
  Loading still reads the older keys.
- **Checked:** old saves load.
