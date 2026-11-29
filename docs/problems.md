# Problems and how they were solved

Newest at the top. See [README.md](README.md) for the shape of an entry.

## OPEN: gamepad answers but no key press arrives
- **Date:** 2026-11-28
- **Seen:** after the buzz fix the user said the Faces keys did not work. The boot text said
  `faces: gamepad=1`, and the keypad gave a valid "nothing pressed" answer twice a second,
  but in a 40 second recording no press showed up.
- **Cause:** not known. It was never confirmed that the user pressed keys during the recording.
- **Fix:** open. Later test runs used the test hook, which presses keys in software, so they
  prove nothing about the real keypad.
- **Next step:** ask the user whether the keys work now. If not: flash a debug build, run
  `tools/readserial.py COM5 30` and watch the `pad:` lines while the user holds a key. If
  nothing changes, have the keypad panel pulled out of the base and pushed back in.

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
