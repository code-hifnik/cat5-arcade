// Everything the helper knows about the games.
//
// GUIDE is handed to Claude (the real AI, over WiFi) so it knows the rules.
// FACTS is the offline helper: it picks the entry whose key words fit the question best.
// When a game changes, change both.
#pragma once

static const char GUIDE[] =
  "CAT5 ARCADE is a home-made game collection on an M5Stack game console called CAT5 (320x240 screen, three buttons A B C under "
  "the screen, a tilt sensor, and an optional Faces GameBoy gamepad with arrows, A, B, SELECT, START, "
  "plus 10 coloured lights in the base, themed per game, changing colour with each level). Menu: A/C or arrows move, B or gamepad A/START plays. "
  "In a game hold A+B+C (or SELECT+START) for one second to return to the menu. SELECT in the menu, or "
  "60 seconds of doing nothing, starts the standby light show; any button wakes it.\n"
  "\n"
  "STAR COURIER: first-person space delivery. Fly a package through asteroids to a station. "
  "Steer left/right with A/C or the arrows; climb/dive by tilting the M5 or with up/down; throttle with "
  "the Angle knob on Port C, or gamepad A = more, B = less. To dock you must arrive slower than speed 120 "
  "and lined up with the station; when slow and close a tractor beam pulls you into line. Too fast or "
  "off-line and you miss. Pay = (100 x level + 5 x seconds left + hull) x cargo. Above 60% throttle the "
  "engines heat up; overheated engines switch off until they cool. Fuel burns with throttle; an empty tank "
  "means dead engines. Asteroids damage the hull (more when fast) and halve your speed. A failed delivery "
  "is tried again. Station shop: launch, fuel +25, fill tank, repair, buy ships, code machine, power off. "
  "Fuel costs $1.5 per unit, repairs $2.5 per hull point; both are free for the Rusty Hauler. Ships: "
  "Rusty Hauler (free starter), Pack Mule $600 (2 packages = double pay), Tanker $800 (big fuel tank), "
  "Bulwark $1000 (tough armour), Comet $1300 (fast, cool engines), Leviathan $2600 (3 packages, tough), "
  "Nova Prime $5000 (best at everything). Secret code for the code machine: MEOW gives $10,000,000. "
  "On the title screen hold A (or SELECT) for 2 seconds to start a new game.\n"
  "\n"
  "JUNK JALOPY: build a vehicle from parts on a 7x5 grid inside a money budget, then drive it to the flag. "
  "Garage: A = cursor right, C = cursor down, B = change part, hold B = drive, hold A = level list, "
  "hold C = workshop. Gamepad: arrows move, A = next part, B = part before, hold A = remove the part, "
  "START = drive, SELECT = workshop, hold SELECT = levels. "
  "Driving: C = gas, A = reverse, tap B = fire rockets, hold B = back to garage. Gamepad: right = gas, "
  "left = reverse, up/down = lean in the air, B = brake, A = rockets, SELECT = try again, START = garage. "
  "Every part type must first be built in the workshop "
  "out of pieces (the engine first); more pieces make it stronger but heavier. A rocket needs a fuel tank. "
  "Parts that touch form the vehicle; the heaviest group is the vehicle and loose parts fall off. "
  "Parts: Block $10 (body), Wheel $15 (needs an engine), Engine $40 (drives all wheels, dies under water), "
  "Sail $25 (pushed by wind), Float $20 (floats on water), Wing $30 (lifts when fast), Balloon $25 "
  "(lifts up), Rocket $35 (burns 3 seconds, fire once), Prop $30 (propeller, pushes in air and water), "
  "E-Wheel $30 (drives itself, no engine), Rotor $35 (lifts while gas is held), Jet $60 (very strong "
  "push, not under water), Paddle $20 (wheel that also drives in water), Gyro $30 (keeps it upright). "
  "26 levels, each unlocks the next: 1 Test Track (engine, blocks, wheels), 2 Windy Road (no engines, "
  "use sails, wind is behind you), 3 The Lake (floats to cross, wheels for the beach), 4 Steep Hill (two "
  "engines or a stronger engine), 5 The Canyon (rockets and wings to jump), 6 Sky Cliff (balloons to "
  "rise, wind is against you so rockets push), 7 Playground (every part, $999), 8 Deep Lake (floats plus "
  "a propeller), 9 Island Hop (propeller plus wings = a plane), 10 Big Mountain (E-Wheels), 11 The Moon "
  "(low gravity, too much rocket and you are lost in space), 12 Grand Tour (hill, lake and canyon in one), "
  "13 Paddle Pond, 14 Chopper Cliffs (rotors), 15 Long Glide (wings), 16 Jet Runway, 17 Mad Mountain (gyro), "
  "18 Twin Lakes, 19 Moon Canyons, 20 Victory Lap, 21 Rocket Ramp, 22 Swamp Run (paddles or propeller plus "
  "floats), 23 Headwind Bay (wind against you: propeller, not sail), 24 Sky Islands (rotors or balloons), "
  "25 Moon Stairs, 26 Cat's Cradle (everything). "
  "Crashes: fell off the world, sank, or lost in space.\n"
  "\n"
  "JUNK JALOPY 3D: the same game seen in 3D. The vehicle is built in three lanes side by side (tilt the M5 "
  "forward/back in the garage, or hold gamepad B and press up/down, to pick the lane) and gets double money. Steer by tilting the M5 left/right "
  "or with the gamepad arrows; up = gas, down = reverse. Steer round rocks. Collect up to 3 stars per "
  "level and coins; coins go to the bank (max $300) as extra money for parts. B changes the camera view.\n"
  "\n"
  "PAN PANIC: cook orders before the customer walks out. Each dish is a row of steps. CHOP: tap A and C "
  "in turn (gamepad left/right or B/A); the same button twice does not count. FRY: set the heat with the "
  "knob or A/C (gamepad arrows), keep the pan in the right band, flip with B (gamepad A, or flick the M5 "
  "up) after the high beep at 80% done; a low beep means it is done, and leaving it longer burns it. "
  "BOIL: keep the temperature inside the moving simmer band; too hot makes foam and it boils over. "
  "SEASON: shake the M5 or tap A/C (gamepad B) to add salt, then press B (gamepad A) when the salt is in "
  "the marked zone; too little is bland, too much is too salty. Quality gives 0 to 3 stars and pay = "
  "price x stars / 3. Running out of time gives nothing and costs a heart. You have 3 hearts; a finished "
  "day gives one back; no hearts = game over. Day N has 3+N orders (max 8). Recipes: Fried Egg $8, Garden "
  "Salad $10, Pancakes $10 (day 1); Veggie Soup $14, Burger $16 (day 2); Steak $18, Tomato Pasta $18 "
  "(day 3); Grilled Fish $20 (day 4); Stir Fry $24 (day 5).\n";

enum { G_ARCADE, G_COURIER, G_JALOPY, G_PANIC, N_GAMEWORDS };

// words that tell which game a question is about
static const char* const GAME_WORDS[N_GAMEWORDS] = {
  "arcade menu m5 m5stack",
  "courier star space ship spaceship package delivery deliver station asteroid rock fly flying",
  "jalopy junk vehicle car garage build drive driving 3d level flag",
  "pan panic cook cooking kitchen food order dish recipe chef customer",
};

struct Fact {
  uint8_t game;
  const char* keys;    // words that point at this answer
  const char* answer;
};

static const Fact FACTS[] = {
  // ---------------- the arcade ----------------
  {G_ARCADE, "games which list have many all",
   "There are four games: STAR COURIER (fly packages through space), JUNK JALOPY (build a vehicle and "
   "drive it to the flag), JUNK JALOPY 3D (the same, in 3D) and PAN PANIC (cook the orders in time)."},
  {G_ARCADE, "unlock unlocks unlocked levelup feature features perk perks bonus cat5 medal",
   "Playing earns XP: 1 for every 20 seconds, and more for deliveries, finished levels, cooked orders "
   "and questions to me. XP raises your CAT5 level, up to 25, and every level unlocks something. Open "
   "MY CAT5 in the menu to see the list. Ask WHAT LEVEL AM I to hear where you are."},
  {G_ARCADE, "back menu exit quit leave return stop",
   "In any game hold A + B + C together for one second. With the gamepad hold SELECT + START. "
   "You come back to the menu and the game is saved."},
  {G_ARCADE, "standby sleep screensaver select show",
   "Press SELECT in the menu, or just leave the M5 alone for one minute. The screen switches off like an "
   "old TV and the light show starts. Any button wakes it up exactly where you were."},
  {G_ARCADE, "light lights led leds rgb colour color",
   "The ten lights in the base follow the game: blue space stars in Star Courier, amber warning lights "
   "in Junk Jalopy, green and yellow in the 3D one, a flame in Pan Panic. Every level turns the colours "
   "a step round the rainbow. Red flash = crash, green = win."},
  {G_ARCADE, "gamepad controller button buttons control controls arrow arrows dpad",
   "Arrows move, A means yes or action, B is the second action, START means go, SELECT means back or "
   "menu. The three M5 buttons A, B and C still work too. Ask me about one game for its own controls."},
  {G_ARCADE, "power off switch turn shutdown",
   "Pick POWER OFF at the bottom of the menu. On USB power the M5 only sleeps; press the red side button "
   "to wake it."},
  {G_ARCADE, "who you ai robot helper claude name cat called meow",
   "Meow! I am CAT AI, the arcade cat. Offline I know the rules of the four games by heart. If a "
   "grown-up sets up WiFi and a Claude key, I get the real Claude AI as my brain and can explain much more."},
  {G_ARCADE, "hello hi hey thanks thank",
   "Meow, hello! I am CAT AI. Ask me anything about the four games, like HOW DO I DOCK or WHAT DOES A "
   "WING DO."},

  // ---------------- Star Courier ----------------
  {G_COURIER, "play goal rule rules about start begin explain game",
   "STAR COURIER: fly your package through the asteroids to the station. Steer with A and C (or the "
   "arrows), tilt the M5 to climb and dive, set the speed with the knob (gamepad A and B). Arrive slow "
   "and lined up to dock and get paid."},
  {G_COURIER, "control controls steer steering button buttons throttle speed knob tilt",
   "Steer left and right with A and C or the arrows. Climb and dive by tilting the M5 or with up and "
   "down. Speed: turn the knob, or gamepad A = faster, B = slower."},
  {G_COURIER, "dock docking land landing miss missed station arrive stop park",
   "To dock you must be slower than speed 120 and lined up with the station when you arrive. Slow down "
   "early: once you are slow and close, the tractor beam pulls you into line by itself."},
  {G_COURIER, "money credit credits pay paid earn rich cash",
   "Pay = (100 x level + 5 x seconds left + hull) x packages. So be quick, do not get hit, and buy a ship "
   "that carries more packages: the Pack Mule carries 2, the Leviathan and Nova Prime carry 3."},
  {G_COURIER, "heat hot overheat overheated engine engines cool red",
   "Above 60 percent throttle the engines heat up. If they overheat they switch off until they cool down. "
   "Fly at 60 percent or less to cool. The Comet and Nova Prime stay much cooler."},
  {G_COURIER, "fuel tank empty gas refuel out",
   "Fuel burns faster the more throttle you use. An empty tank means dead engines. Buy fuel at the "
   "station: $1.5 per unit, free for the Rusty Hauler. The Tanker has the biggest tank."},
  {G_COURIER, "asteroid asteroids rock rocks hit damage hull crash repair die dead",
   "Asteroids hurt the hull, more the faster you fly, and they halve your speed. Dodge them or slow "
   "down. Repair at the station: $2.5 per hull point, free for the Rusty Hauler. The Bulwark is toughest."},
  {G_COURIER, "ship ships best buy which price cost shop upgrade",
   "Ships: Pack Mule $600 (2 packages), Tanker $800 (big tank), Bulwark $1000 (armour), Comet $1300 "
   "(fast), Leviathan $2600 (3 packages), Nova Prime $5000 (best at everything). Pack Mule is a good "
   "first buy: double pay."},
  {G_COURIER, "cheat code secret machine meow trick",
   "Psst. In the station shop pick the CODE MACHINE and type MEOW. That is ten million dollars."},
  {G_COURIER, "new game restart reset start again over",
   "On the title screen hold button A (or SELECT on the gamepad) for two seconds to start a new game. "
   "A short press of B continues your saved game."},

  // ---------------- Junk Jalopy ----------------
  {G_JALOPY, "play goal rule rules about start begin explain game",
   "JUNK JALOPY: put parts on the grid in the garage, without spending more than the level's money, then "
   "drive your vehicle to the flag. Every level needs a different idea."},
  {G_JALOPY, "control controls button buttons garage cursor move",
   "Garage: A = right, C = down, B = change part, hold B = drive, hold A = levels, hold C = workshop. "
   "Gamepad: arrows move, A = next part, B = part before, hold A = remove it, START = drive, "
   "SELECT = workshop, hold SELECT = levels."},
  {G_JALOPY, "drive driving gas reverse go forward backward brake lean retry again",
   "Driving: C = gas, A = reverse, tap B = rockets, hold B = back to the garage. Gamepad: right = gas, "
   "left = reverse, up and down = lean in the air, B = brake, A = rockets, SELECT = try again, "
   "START = garage."},
  {G_JALOPY, "workshop first piece pieces make bench build engine cannot place",
   "Every kind of part must be built once in the workshop before you can use it: hold C (gamepad SELECT). "
   "Start with the engine. More pieces make a part stronger, but heavier and dearer."},
  {G_JALOPY, "part parts list all price cost what",
   "Block $10, Wheel $15, Engine $40, Sail $25, Float $20, Wing $30, Balloon $25, Rocket $35, Prop $30, "
   "E-Wheel $30, Rotor $35, Jet $60, Paddle $20, Gyro $30. Each level only allows some of them."},
  {G_JALOPY, "wheel wheels engine motor move moving stuck power",
   "Normal wheels do nothing without an engine: one engine drives all the wheels. Two engines give more "
   "push. E-Wheels drive themselves and need no engine."},
  {G_JALOPY, "wing wings fly flying plane lift air",
   "Wings lift you when you are fast, so you need speed first: rockets, a jet or a propeller. "
   "Propeller + wings = a plane. Put wings near the middle so it does not flip."},
  {G_JALOPY, "rocket rockets fire jet boost fuel",
   "Tap B (gamepad A) to fire all rockets once; they burn about 3 seconds. A rocket needs a fuel tank in "
   "the workshop or it will not burn. The Jet pushes for as long as you hold the gas."},
  {G_JALOPY, "water lake float floats sink sank swim boat flooded propeller paddle",
   "Engines die under water, so stay on top: add Floats. To move on water use a Sail (if there is wind), "
   "a Propeller or Paddle wheels. Keep wheels on it for the beach on the other side."},
  {G_JALOPY, "balloon balloons rotor up rise high cliff sky gyro flip upright",
   "Balloons lift all the time; a Rotor lifts while you hold the gas. You still need something to push "
   "you forward. A Gyro keeps the vehicle upright so it does not flip over."},
  {G_JALOPY, "sail wind windy blow",
   "A Sail is pushed by the wind. It is great when the wind is behind you (Windy Road) and bad when the "
   "wind is against you (Sky Cliff)."},
  {G_JALOPY, "money budget expensive cheap afford cost",
   "Every level has a budget. If it says TOO EXPENSIVE, swap a dear part for a cheaper one or build a "
   "lighter version in the workshop. Playground gives you $999 and every part."},
  {G_JALOPY, "fall fell apart loose piece break off pieces",
   "Only parts that touch each other belong to the vehicle. The heaviest group is your vehicle; anything "
   "not touching it is a loose piece and falls off."},
  {G_JALOPY, "level levels unlock next many stuck hard hint help",
   "There are 26 levels; finishing one unlocks the next. Read the two hint lines in the garage: they tell "
   "you which new part the level is about."},
  {G_JALOPY, "hill steep mountain climb slow",
   "For hills you need more push: two engines, a stronger engine from the workshop (more pistons), or "
   "E-Wheels. Keep it light: every extra block slows you down."},
  {G_JALOPY, "canyon gap jump island hop",
   "Jump the canyon with speed and lift: rockets plus wings. On Island Hop there are no rockets, so use a "
   "propeller with wings to make a plane."},
  {G_JALOPY, "moon gravity space lost",
   "On the Moon gravity is low and there is no air, so wings and sails do nothing. Go easy on rockets: "
   "too much and you fly away and are lost in space."},
  {G_JALOPY, "3d lane lanes star stars coin coins bank tilt camera view three",
   "JUNK JALOPY 3D: build in three lanes (tilt the M5, or hold B and press up or down, to pick the lane) and "
   "steer by tilting or with the arrows. Collect stars and coins; coins go to the bank, up to $300 of "
   "extra money. Up = gas, down = reverse. B changes the camera."},

  // ---------------- Pan Panic ----------------
  {G_PANIC, "play goal rule rules about start begin explain game",
   "PAN PANIC: a customer orders a dish and you cook it step by step before the time runs out: chop, "
   "fry, boil and season. Good cooking gives up to 3 stars and more coins."},
  {G_PANIC, "control controls button buttons heat knob",
   "Heat: the knob, or A = cooler and C = hotter (gamepad arrows). B is the action button: start, flip, "
   "done (gamepad A or START). Salt: shake the M5, or tap A and C (gamepad B)."},
  {G_PANIC, "chop chopping cut cutting knife slice",
   "Chop by tapping A and C in turn: A, C, A, C. Pressing the same one twice does not count. On the "
   "gamepad use left and right, or B and A."},
  {G_PANIC, "fry frying flip burn burnt burned pan egg steak pancake scorch",
   "Keep the pan heat inside the band. A high beep means nearly done: flip with B (gamepad A, or flick "
   "the M5 up). A low beep means done right now. Leave it longer and it burns. Too hot scorches it."},
  {G_PANIC, "boil boiling soup pasta foam spill over simmer water pot",
   "Keep the temperature inside the simmer band. The band moves, so keep chasing it with the heat. Too "
   "hot makes foam, and when the foam is full it boils over."},
  {G_PANIC, "salt season seasoning salty bland shake spice",
   "Shake the M5 or tap A and C (gamepad B) to add salt. Press B (gamepad A) when the salt is inside the "
   "marked zone. Too little is BLAND, too much is TOO SALTY and the step is ruined."},
  {G_PANIC, "star stars coin coins money pay score points earn quality",
   "Each step is scored. 85 percent or better is 3 stars, 60 is 2, 35 is 1. Pay = price x stars / 3, so "
   "a perfect Stir Fry pays $24 and a sloppy one only $8."},
  {G_PANIC, "heart hearts life lives lose game over time timer late slow",
   "You have 3 hearts. If the time runs out the customer leaves, you get nothing and lose a heart. "
   "Finishing a day gives one heart back. No hearts left = game over."},
  {G_PANIC, "recipe recipes dish dishes unlock day days new menu food",
   "Day 1: Fried Egg, Garden Salad, Pancakes. Day 2: Veggie Soup, Burger. Day 3: Steak, Tomato Pasta. "
   "Day 4: Grilled Fish. Day 5: Stir Fry, with four steps. Each day has one more order, up to 8."},
};
static const int N_FACTS = sizeof(FACTS) / sizeof(FACTS[0]);
