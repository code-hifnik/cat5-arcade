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
- The gamepad is not asked for its keys all the time: only when it signals a change, plus a
  slow check about twice a second. After three missed presses the code goes back to asking
  all the time by itself.
- A tiny "fan" hiss from the speaker is the amplifier and is normal.
- POWER OFF: on USB power the board cannot cut its own power and goes into deep sleep
  instead. The red side button wakes it.
- `-DBUZZ_NO_LEDS`, `-DBUZZ_NO_PAD` and `-DBUZZ_NO_TILT` (top of `src/faces.cpp`) build a
  firmware that leaves that piece of hardware alone. For noise hunting only.

## Build

- `platformio.ini` uses `huge_app.csv`: one 3 MB program slot. The WiFi and Claude code does
  not fit the standard 1.3 MB slot. The saved games are in a different part of the memory
  and survive a flash.
- `src/secrets.h` is made by copying `src/secrets.example.h`. Without keys the Cat AI still
  answers from `guide.h`.
- Libraries: M5Unified, Adafruit NeoPixel, ArduinoJson.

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
- A debug build prints the keypad state twice a second (lines starting with `pad:`).
  `m5test.py` hides them.
- Save screenshots outside the project, or delete them when done: they are not in `.gitignore`.
- Going back to the menu (hold A + B + C, or SELECT + START, for one second) saves and then
  **restarts** the M5. A test sees boot text at that moment, some of it not readable as text.
- A screenshot is the game's picture before it is sent to the screen. Effects done on the
  screen itself (the upside-down part of Troll Town stage 5) do not show in it.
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

## What only the user can check

- Sound and the lights. Ask the user to listen and look, and write down what they said.
- Tilt steering and the 3D garage lane choice (tipping the M5).

## Easy to get wrong

- Two Python files are copies of C++ code and must change together with it:
  `tools/jalopy_sim.py` with `Sim::step()` in `src/sim.h`, and `tools/troll_sim.py` with
  `tick()` in `src/troll.cpp`. If they drift apart, generated levels can become impossible
  on the real M5.
- `src/troll_levels.h` and levels 27-60 in `src/sim.h` are written by tools. Do not edit
  them by hand: edit the generator and run it.
- After testing, flash the normal build again. A test build left on the device looks like
  broken hardware later (see `problems.md`).
