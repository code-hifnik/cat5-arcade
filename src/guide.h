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
  "60 seconds of doing nothing, starts the standby light show; any button wakes it. "
  "The menu row GYROSCOPE switches steering by tilting the M5 off or on, for every game at once (Star Courier, Junk Jalopy 3D, "
  "Cat-Airlines, and the shaking and flicking in Pan Panic): pick it and press. Switched off, the gamepad steers. With no gamepad "
  "plugged in tilt keeps steering, because nothing else could. Gravity Cat always uses the sensor: turning the M5 is the whole "
  "game there. The rows LIGHTS (animated, still, off) and SOUND (how loud) work the same way.\n"
  "\n"
  "STAR COURIER: first-person space delivery. Fly a package through asteroids to a station. "
  "Steer left/right with A/C or the arrows; climb/dive by tilting the M5 (unless GYROSCOPE is off) or with up/down; throttle with "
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
  "With a Sub tank on the vehicle the same button (tap B, gamepad A) dives and comes back up. "
  "Every part type is made of pieces in the workshop. The Engine and the Jet must be built there before you can use "
  "them, the others come ready-made; more pieces make a part stronger but heavier. A rocket needs a fuel tank. "
  "Parts that touch form the vehicle; the heaviest group is the vehicle and loose parts fall off. "
  "Parts: Block $10 (body), Wheel $15 (needs an engine), Engine $40 (drives all wheels, dies under water), "
  "Sail $25 (pushed by wind), Float $20 (floats on water), Wing $30 (lifts when fast), Balloon $25 "
  "(lifts up), Rocket $35 (burns 3 seconds, fire once), Prop $30 (propeller, pushes in air and water), "
  "E-Wheel $30 (drives itself, no engine), Rotor $35 (lifts while gas is held), Jet $60 (very strong "
  "push, not under water), Paddle $20 (wheel that also drives in water), Gyro $30 (keeps it upright), "
  "Sub $40 (sub tank: a float until you dive, then it sinks to a fixed depth and holds it; its pump "
  "needs a running engine, and an engine only survives under water when it is sealed: a part on all "
  "four sides of it, left, right, above and below; push the submarine with a propeller), "
  "Hover $38 (hover fan: rides on a cushion of air over land, water and lava, but only blows with a "
  "part directly on top of it as its deck; it has no grip so it needs a propeller or a sail; put one "
  "at each end and keep the vehicle light), "
  "Track $27 (tank track: a wheel with 2.5 times the grip, needs an engine; climbs slopes where wheels "
  "spin, best with two engines and a gyro). The Sub, Hover and Track are each built from 5 or 6 "
  "different pieces in the workshop. Only for space: Go Up, Go Down, Go Left, Go Right $25 each (space engines), "
  "Fuel Tank $15, Pump $15, Reactor $30, Cooler $10, Armor $20, Shield $35, Turret $30, Fix Bot $25, Solar panel $20 (what they do: see SPACE SHIPS). "
  "200 levels on the ground, each unlocks the next, and 28 in space (see SPACE SHIPS below): 1 Test Track (engine, blocks, wheels), 2 Windy Road (no engines, "
  "use sails, wind is behind you), 3 The Lake (floats to cross, wheels for the beach), 4 Steep Hill (two "
  "engines or a stronger engine), 5 The Canyon (rockets and wings to jump), 6 Sky Cliff (balloons to "
  "rise, wind is against you so rockets push), 7 Playground (every part, $999), 8 Deep Lake (floats plus "
  "a propeller), 9 Island Hop (propeller plus wings = a plane), 10 Big Mountain (E-Wheels), 11 The Moon "
  "(low gravity, too much rocket and you are lost in space), 12 Grand Tour (hill, lake and canyon in one), "
  "13 Paddle Pond, 14 Chopper Cliffs (rotors), 15 Long Glide (wings), 16 Jet Runway, 17 Mad Mountain (gyro), "
  "18 Twin Lakes, 19 Moon Canyons, 20 Victory Lap, 21 Rocket Ramp, 22 Swamp Run (paddles or propeller plus "
  "floats), 23 Headwind Bay (wind against you: propeller, not sail), 24 Sky Islands (rotors or balloons), "
  "25 Moon Stairs, 26 Cat's Cradle (everything). Levels 27 to 60 use the new parts: tank levels with "
  "very steep slopes (27 Tank Hill, 31 Tank Peaks, 34 Moon Tank, 41 Sky Tank, 43 Frozen Bay, 53 Tank "
  "Mountain, 56 Glider Peak: tracks, two engines, a gyro), hover levels (28 Hover Pond, 38 Hover Hill, "
  "51 Windy Ponds), volcano levels where the lake is lava that melts anything touching it (29 Lava Lake, "
  "32 Fire Hills, 35 Lava Sailing: hover fans plus a sail, 36 Hot Jump, 39 Lava Hop, 42 Hot Headwind, "
  "46 Lava Steps, 47 Balloon Fire: balloons and a sail, 48 Jet Volcano: jet plane, 49 Chopper Fire: "
  "rotor, 57 Lava Canyon, 59 Triple Fire), submarine levels where a sheet of ice blocks the lake and you "
  "dive under it (30 Under the Ice, 33 Long Dive, 40 Deep Blue, 45 Sub Hill, 52 Polar Sea, 58 Sail Sub; "
  "engines flood under water so use propellers and E-Wheels), 37 Ice Road (drive over a frozen lake, "
  "slippery), 44 Moon Leap and 54 Moon Craters (rockets), 55 Storm Lake, 50 Half-Way Hero and 60 Junk "
  "King (every part). Levels 61 to 200 are more of every kind, mixed up and slowly getting harder: the name tells the kind. Tank, Iron, Steel, Rusty, Goat ... Ridge / Wall / Cliff: a tank. Moon, Lunar, Dusty ... Ridge / Rim: a Moon tank. Ponds, Marsh, Creek, Swamp: a hovercraft. Lava, Magma, Ember, Ash, Cinder: hover over lava. Sailing, Breeze, Gale, Regatta: hover fans plus a sail. Dive, Trench, Fjord, Gulf, Depths: a submarine under the ice. Hill, Shore, Beach, Coast, Landing: a submarine with E-Wheels. Ice, Frozen, Snowy ... Road / Rink / Slide: an ordinary car on ice. Frost, Glacier, Blizzard ... Wall / Bay / Fort: ice, then a tank wall. Hops, Holes, Leaps, Bounce: Moon craters with a rocket. Leap, Gap, Rift, Launch: lava then a canyon (hover, rocket, wing). Sky, Cloud, Eagle, High: a tank that jumps a canyon with a rocket. Glider, Hawk, Kite, Condor: climb then glide. Balloon, Floating, Drifting, Lazy: balloons and a sail over lava. Jet, Turbo, Sonic, Rapid: a jet plane. Storm, Gale, Squall ... Lake / Sea / Bay: floats and a propeller against the wind. Bumpy, Rolling, Hilly ... Road / Lane: a plain car. Every tenth level (70, 80 ... 200, the last one is Junk Emperor) allows every part. In the garage the parts list shows 8 parts and scrolls by itself to the part under the cursor when a level allows more (press A or B to go through them). Holding gamepad B for a second, twice, clears the whole vehicle of that level. In the level list gamepad left / right jump 10 levels. "
  "Crashes: fell off the world, sank, melted in the lava, or lost in space.\n"
  "SPACE SHIPS (in Junk Jalopy, not in the 3D game): 25 more levels, S1 to S25. S1 is open from the start, each opens the next. In "
  "the level list press gamepad SELECT, or pick the row BUILD SPACE SHIPS near the end (above POWER OFF; from the top press up "
  "twice). SELECT or BACK TO THE GROUND goes back. Space has no gravity and no air, so nothing slows a ship down: every "
  "direction needs its own engine, and to stop you need the engine that pushes the other way. Go Left can be left out where "
  "you never brake or go back. The flame comes out on the side opposite to the push, and the square there must be free, or "
  "the engine does not push (red frame and ! in the garage). So Go Up goes at the bottom of the ship, Go Down on top, Go "
  "Right at the back (left), Go Left at the front (right). S1 only needs engines: a Block in the middle and the four engines round "
  "it, $110. After that a ship also needs machines, and the line under the garage grid shows in green or red what is there: "
  "from S2 a FUEL TANK (one is enough for 45 seconds of one engine, and it gets empty: drifting costs nothing), from S3 a PUMP that touches a "
  "tank (one pump feeds two engines at a time, with more burning they all get weaker), from S4 a REACTOR anywhere in the ship (it runs three "
  "pumps and shields), from S6 COOLERS that touch the reactor (it gets hot while engines burn; too hot and everything stops "
  "until it is half cold). ARMOR takes very hard bumps, and in a storm of stones (S13, S21, S25) it must be the first part of "
  "every row, at the front (right). A SHIELD needs the reactor and holds any laser off for almost two seconds, then it loads again: needed "
  "for the purple beams that never go off (S22, S25). Leave the square in front of Go Left free: its flame goes there. A good ship from S6 on, $170: top row Go Right, "
  "Go Down, Go Left; middle row Fuel Tank, Pump, Reactor; bottom row empty, Go Up, Cooler. S14 needs more Go Ups and a second pump, S23 three tanks, "
  "S24 more coolers. From S11 on there are three more parts, and all need the reactor: a TURRET shoots asteroids by itself (leave the square in front of it, on the "
  "right, free; big asteroids need more hits; more turrets shoot faster), a FIX BOT slowly mends the hull, and a SOLAR panel (leave the square above it free) "
  "gives the reactor power for two machines more: turrets and fix bots count like pumps and shields. S26 Turret Time is open from the start: asteroids block the way, "
  "stop in front and let the turret shoot. S27 Fix It, Bot! has little storms and no armor, S28 Battle Cat needs turrets and a shield. All these parts come ready-made; more pieces in the workshop make them stronger. "
  "Flying: the gamepad arrows fire the engines, B brakes with the engines you have, SELECT = try again, START = garage. Without "
  "the gamepad: C = right, A = left, tip the M5 towards you = up, away from you = down, hold B = garage. In the way: steel "
  "walls with a gap (some move up and down), asteroids, narrow rock tunnels, steel blocks, lasers that blink (lamp green = off, "
  "yellow = about to come back: brake and wait for green) and black holes that pull (keep away from the middle). Hitting "
  "something faster than the white mark on the SPEED bar breaks the ship; Blocks and Armor take harder bumps than other parts, so put one "
  "in front. The solar wind pushes Sails. Crashes: Bumped too hard! The hull broke. Zapped by a laser! Eaten by a black hole! Out of fuel! And stones of a storm that hit a part without armor.\n"
  "\n"
  "JUNK JALOPY 3D: the same game seen in 3D, without the space ships. The vehicle is built in three lanes side by side (tilt the M5 "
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
  "(day 3); Grilled Fish $20 (day 4); Stir Fry $24 (day 5).\n"
  "\n"
  "Nine small games, each with a best score that is kept. On the title or game-over screen B (gamepad A or START) plays.\n"
  "CAT DASH: the cat runs through the night city by itself, faster and faster. B (gamepad A or up) jumps, and holding it "
  "longer jumps higher; C (gamepad down) ducks, and in the air drops the cat down fast. Jump single crates and "
  "stacks of two (needs a high jump), duck under bats. One bump ends the run. Score = distance + 25 per fish grabbed in the air.\n"
  "BRICK BOPPER: A/C (gamepad left/right) move the bat, B (gamepad A) lets the ball go. Knock out all 60 or so bricks "
  "to reach the next level (+100). 10 points per hit; silver bricks need two hits (top row from level 3). Where the "
  "ball lands on the bat decides its direction. Falling gifts: W = wide bat for 12 seconds, 3 = three balls, heart = "
  "extra life (max 5). 3 lives; a life is lost when every ball has fallen past the bat. Six brick patterns repeat, faster each level.\n"
  "MOON MAIL: A/C (gamepad left/right) tilt the mail rocket, B (gamepad A or up) fires the engine, which pushes the way "
  "the nose points. Land on the yellow pad with SIDE speed under 14, DOWN speed under 26 and nearly upright: the three "
  "words at the top are green when safe. Pay = $50 x level + $2 per fuel point left. Fuel is 100 per try. Anything else "
  "is a crash and costs one of 3 rockets. Each level: rougher ground, smaller pad, more gravity; wind from level 4.\n"
  "CAT CATCH: A/C (gamepad left/right) row the boat (slower with the line out), B (gamepad A) drops the hook, B again "
  "reels in; at the sea bed it reels in by itself. The first thing the hook touches is caught. Small orange fish $5 "
  "(near the top), striped fish $10 (middle), gold fish $25 (deep, fast), boot $0, jellyfish: stings, 5 seconds lost. "
  "A day is 60 seconds with a goal: $50 on day 1, $15 more each day. Reach it for the next day, miss it and the game "
  "ends. More jellyfish every day.\n"
  "WIGGLE WORM: A turns the worm left and C right, as the worm sees it; the gamepad arrows steer directly. An apple is 10 "
  "points, makes the worm one longer and a bit faster. Every 5th apple drops a rock on the lawn. Every 7th apple a "
  "golden apple appears for 7 seconds: 50 points and no growing. Hitting the wall, a rock or yourself ends the game.\n"
  "COPY CAT: three cats (pink left, green middle, blue right) sing a tune; repeat it with A, B, C (gamepad left, A, "
  "right). Each round adds one note and gets quicker. A wrong note or waiting 6 seconds ends the game. Score = the "
  "longest tune sung back.\n"
  "TROLL TOWN: a very hard jump-and-run game that cheats on purpose. A/C (gamepad left/right) walk, B (gamepad A, B "
  "or up) jumps, and holding it jumps higher. Five stages: A NICE WALK, TRUST ISSUES, SLIPPERY, LIGHTS OUT (dark, "
  "only a small light round the cat) and THE END. Reach the door. Tries are endless; the LIVES number just goes "
  "below zero. Each stage has one checkpoint flag in the middle. After every fall the whole stage is set up again "
  "exactly the same, so the way through is learned by heart. The tricks: ground that is not there, blocks that "
  "crumble 1/4 second after you step on them (keep running), hidden blocks that only appear when your head hits "
  "them (some stop a jump, some are the stairs you need: if a wall is too high, jump around in front of it), "
  "spikes that pop out of the floor, blocks in the ceiling that drop when you walk under (step towards one, step "
  "back, then hop over it), springs (red top) that throw you into spikes or up a cliff, fish that bite (red eye), "
  "a checkpoint that bites, slimes (land on top of one to squash it; the frowning ones leap when you jump near "
  "them), ice, purple dizzy air where left and right are swapped, signs that lie, a first door that opens the "
  "floor (jump over where it stood, the real door is further on), a pretend crash and a pretend YOU WIN screen. "
  "The meaner ones: a block hangs over the start of stage 1 and over the last checkpoint, so move at once; floor "
  "blocks that shoot up when you come near (step close, let it fly off, then hop the hole); spikes in a low tunnel "
  "in stage 2 that are only painted on, so just walk through; a wrong door in stages 3 and 5 that sends you back to "
  "the very start and takes the checkpoint away (jump over it); fog in stage 3 where the cat cannot be seen; a part "
  "of stage 5 where the whole screen is upside down; and after the last checkpoint a wall of spikes that comes "
  "after you. The silly ones: the red buttons (DO NOT PRESS opens the floor, EASY MODE wakes the spike wall: jump "
  "over both), free fish to the left of the start of stage 2 over ground that is not there, the sign that offers a "
  "gift (the gift is a block), a spring right in front of the door of stage 1 (jump over it), one sign in stage 4 "
  "that tells the truth, and in the last stage a real door just behind the start.\n"
  "Finished stages stay unlocked: on the title screen A/C pick the stage to start at.\n"
  "GRAVITY CAT: a puzzle game. A robot cat (a cube with ears) must reach the green charging station. Down is where "
  "the M5 says: turn the M5 a quarter turn and a wall becomes the floor; the cat and the crates fall the new way. "
  "Gravity can be turned at any time, also in the air, but only by turning the M5: hold it upright, not lying "
  "flat. The arrow keys keep their place on the screen: the one pointing away from the ground jumps (2 squares "
  "high), the other two "
  "drive. In the air the up key fires the engine underneath: it stops the fall and the cat hovers, to steer into a hole in the side of a "
  "shaft) and the down key the engine on top (a fast fall). Falling never hurts. Red sparking zappers kill at a "
  "touch; the cat goes back to the last checkpoint, a small blue charger that turns green (it counts when the cat stands next to it), and so do the "
  "blocks. SELECT goes back to the checkpoint too. After that a blinking arrow shows how to hold the M5. Brown "
  "crates fall with gravity and a cat on its feet can push them; red and blue magnets never fall but can be "
  "pushed. A block or the cat on a yellow button opens the striped doors. Every level is a labyrinth: many side ways are dead ends or empty halls, and whoever goes in has to come back out the same way. M5 buttons: A / C drive, B jumps. "
  "Level 1, WAKE UP: turn the M5 upside down under the shaft in the ceiling; walk through the low "
  "tunnel; in the room with zappers reach the window half way up the far wall (jump and turn the M5 right, or walk "
  "up the near wall and turn right round); in the big room the crate must get into the hole with the button: turn "
  "left (it stops at the bump), upside down (it stops under the magnet), left again; keep the cat away from the "
  "zappers in the ceiling. Then drop through the open door and hover (up key) and steer right into the side passage. "
  "Level 2, THE LID: turn upside down right under the narrow shaft in the ceiling; get the crate into the "
  "pit with the button at the right wall (turn right, then back), then push the magnet over the pit as a lid, so the "
  "crate stays when you turn upside down under the door in the ceiling. In the hall of zappers fall to the right "
  "then hover with the up key, turn upside down before the far wall and fly up into the hole. The charger stands on "
  "an island in the air: walk along the ceiling above it and turn back, to drop onto it. "
  "On the title screen left / right pick a level you have reached.\n"
  "BREAD CAT SIMULATOR: you are a cat with a slice of bread round your face, and you bake. Every loaf has two steps. KNEAD: press A and C in turn (gamepad left and right), like a cat's paws; the same side twice does not count; the first loaf needs 12 presses in 9 seconds, later loaves need more (up to 24) in less time (down to 6 seconds); too slow and the dough dries out. BAKE: the loaf goes from pale to golden to burnt and a red needle runs along a bar; press B (gamepad A) to take the loaf out. In the green zone: PURRFECT, 3 stars, 30 points + 2 per loaf baked so far. In the white frame: a good loaf, 2 stars, 20 points + 1 per loaf. A bit outside: a bit pale or a bit dark, 1 star, 10 points. Far outside, or not taken out at all: raw or burnt. Every loaf bakes faster and has a smaller zone, the zone sits in a new place each time, and from the fourth loaf the oven heat comes in waves, so the needle speeds up and slows down. A raw, burnt or dried-out loaf costs one of 3 hearts; no hearts left ends the game.\n"
  "\n"
  "CAT-AIRLINES (it used to be called CATLANE): a big game. Build your own plane out of parts in a hangar, then fly it in 3D over four islands, with real "
  "flight physics: every wing, tail plane, engine, wheel and float pushes on the plane at the place where it was built on. "
  "First screen: FLY (the missions), HANGAR, SHOP, HOW TO FLY. You start with $300 and the KITTEN, a small propeller plane. "
  "HANGAR: you build in 3D or in 2D, on squares 7 wide and 9 long and on three floors, one above the other. Arrows move the cursor, "
  "A puts the part in your hand there or takes it off, holding A empties the square, SELECT goes to the next floor, B takes "
  "the next part, holding B shows all parts, START opens a list: TEST FLIGHT, MISSIONS, NEXT PLANE, BOTH SIDES (a part goes on the left and the right at "
  "once), LOOK AT IT, EMPTY THIS PLANE, BUILD IN (3D or 2D). Without the gamepad: A walks over the squares, C picks the part, B puts, hold B "
  "is the list. A new game starts in 3D. Hold SELECT, or pick BUILD IN in the list, to change between 3D and 2D: only the "
  "picture changes, not the plane or the keys, and the game remembers it. 2D shows one floor as flat squares from straight "
  "above, the nose at the top. Parts on the floors below are pale; a small white corner at the top right of a square means a part on "
  "a floor above. With a part in your hand that hangs under the plane, floor 1 is pale and what hangs there is bright. "
  "Wheels, floats, catomb bays and cargo boxes hang under another part. Twelve planes fit in the hangar, and "
  "every plane may use as many of a part as you own. Wings on two or three floors make a biplane or a triplane: more "
  "lift on a small plane, but more drag. The 37 parts: COCKPIT (one per plane, holds a little fuel), BODY "
  "$20, STRUT $10 (light), WING $40, GLIDER WING $70 (light, much lift, breaks first), DELTA WING $90 (for fast planes, "
  "hard to stall, strong), AILERON $50 (a wing that rolls the plane: one far out on each side), FLAP $60 (a wing that "
  "gives more lift for slow take-offs and landings), TAIL PLANE $40, FIN $40, PROPELLER $150 (strong when slow, needs "
  "free air in front of it), JET $500 (strong when fast, thirsty, needs free air behind it), ROCKET $250 (5 seconds of "
  "huge push, once a flight), FUEL TANK $80, WHEEL $25, FLOAT $60 (to land on water), AIR BRAKE $70, CATOMB BAY $120 "
  "(two catombs, cat bombs), CARGO BOX $50 (weighs 90 kg), GYRO $200 (steadies the plane), SWEPT WING $110 (little drag, stalls late, for fast planes), JUMBO WING $85 (big and strong, lifts heavy planes, draggy), TURBO PROP $320 (a propeller with 1.6 times the push and the thirst), TURBOFAN $900 (a jet with 1.6 times the push and the thirst), BIG TANK $150 (twice a fuel tank), PUSH PROP $160 (a propeller for the back: needs free air behind it), MINI PROP $70 (half a propeller, light), MINI JET $220 (a small jet), BIG ROCKET $450 (twice a rocket), FOLD WHEEL $60 (folds in: much less drag), BIG WHEEL $45 (strong, rolls well on grass), WHEEL FLOAT $110 (a float with folding wheels: water and runways), STUNT WING $60 (as good upside down, very strong), BIG TAIL $75, NOSE CONE $45 (less drag in front), SMOKE POT $90 (draws a smoke line), AUTO COCKPIT $400 (its autopilot works the folding wheels). The newer parts have an orange mark, and every kind of wing has its own colour. The hangar shows the weight, "
  "the slowest speed the plane can fly, how fast it climbs, and what is wrong with it in words. The red dot (the weight) "
  "must be a little in front of the blue arrow (the lift): behind it the plane is TAIL HEAVY and cannot be flown. Parts "
  "that are not joined to the cockpit blink red in 3D; in 2D a red cross blinks on them (a red corner when they are on another floor). "
  "SHOP: three pages, PARTS, PLANES and SELL. SELL gives half the price back for a part that no plane in the hangar needs; "
  "the parts of the first KITTEN cannot be sold. There are 25 ready planes: CLOUD NAPPER $520 (a glider, no engine), KITTEN $530, PUDDLE JUMPER $560 "
  "(floats, water only), ZOOMIES $1080 (a jet), YARN BOMBER $1140 (two propellers, two catomb bays), FAT CAT $1190 (three "
  "propellers, flaps, a cargo box), ROCKET PAWS $1470 (a jet with two rockets), SEA BISCUIT $760 (a flying boat with jumbo wings), SWALLOW $940 (swept wings and a turbo prop), TURBO TOM $1520 (a turbofan jet, very fast), JUMBO PAWS $1540 (jumbo wings, two turbo props, a big tank and a cargo box), FLEA $530 (tiny), LUCKY DUCK $570 (tail in front, engine at the back), LOOPY $580 (stunt wings), SKY PAINTER $620 (smoke), SEA KITTEN $640 (water and runways), POCKET ROCKET $650 (a tiny jet with folding wheels), BARON PURR $690 (a biplane), MUD PAWS $810 (high wing, big wheels), TWIN TABBY $970 (two engines under a high wing), TRIPLE TROUBLE $1000 (a triplane), PELICAT $1080 (big, water and runways), CHEETAH $1160 (fast, folding wheels), CAT LINER $1490 (two mini jets, flaps), COMET CAT $1770 (two mini jets and a big rocket). A bought plane goes into an empty place "
  "in the hangar and all its parts are yours to build with. "
  "FLYING: the arrows are the stick: UP climbs, DOWN dives, LEFT and RIGHT turn; or tilt the M5 like a stick. A more gas, "
  "B less gas, B with the gas off is the brakes, A+B fires the rockets, START drops a catomb, SELECT is the flaps, hold "
  "SELECT for the pause list. Without the gamepad: tilt steers, C and A are more and less gas, B drops a catomb (or the "
  "flaps), hold B pauses. "
  "FOLDING WHEELS (FOLD WHEEL, WHEEL FLOAT): you must put them out yourself before you land. START moves them; on a plane "
  "with a catomb bay a press drops a catomb and holding START moves the wheels. Without the gamepad B does it when no "
  "catombs are left, and the pause list has a WHEELS line. A horn and WHEELS ARE IN! warn you near the ground. For a landing on water the wheels "
  "of a wheel float must be in. Only an AUTO COCKPIT from the part shop does all this by itself. "
  "A co-pilot cat holds the plane steady and keeps it from stalling: when it gets slow it lowers the nose, banks less and "
  "folds the air brakes in. The pause list can send it home "
  "(then loops and rolls work, and so do stalls and spins), switch tilt off (TILT TO STEER: the same switch as GYROSCOPE in "
  "the main menu, so it counts for every game), change the view (from behind or out of the "
  "cockpit), start again, or go back to the last landing. Gas makes a plane climb: with too little gas it sinks. "
  "TAKE OFF: full gas, then hold UP. LAND: come from far out, in line with the runway, low and slow with a third of the "
  "gas; over the start of the runway take the gas off, let it sink, hold B to brake. A hard landing breaks parts off, and "
  "pulling hard at high speed can break wings. Stopping on a runway (float planes: on the water between the buoys) gives "
  "new fuel and catombs. A landing that the mission asks for is also a checkpoint when the mission goes on after it. With "
  "an empty tank the engines stop and the plane is a glider: keep the nose a little down and look for a place to land. "
  "A plane upside down, in the sea without floats, or without its cockpit has crashed. "
  "FREE FLIGHT has no goal. 25 missions, two open at the start, each finished one opens one more: FIRST HOP, ROUND AND "
  "DOWN, TUNA RUN, CATOMB SCHOOL (needs a catomb bay), SPLASHDOWN (needs floats), SPECIAL DELIVERY (needs a cargo box), "
  "RING RACE (in 3:50), MOUNT MEOW (land on the table mountain, 350 m up), GLIDE HOME (no engine allowed; three big rings, then the home runway), RAFT RAID, "
  "WINDY DAY, THE FANGS (between two peaks), PIRATE SHIP (it sails in a circle: aim ahead of it), SEA MAIL, SPEED CAT "
  "(over 250 km/h), HIGH CAT (above 1500 m), HEAVY AND SHORT, ROCKET CAT (over 350 km/h), THE GRAND TOUR, SWALLOW SPRINT (six rings and a landing, in 5:00), BIG HAUL (a cargo box to Tuna Atoll, then up to Mount Meow), ISLAND HOPPER (water to water to water, needs floats), TURBO DASH (over 400 km/h), STRATOCAT (above 3000 m, then land at Tuna Atoll), FANG SLALOM (the Fangs, then over Mount Meow, home). For a catomb a "
  "round sight shows where it would land: press when the target is in the middle. Stars: 1 for doing it, 2 with nothing "
  "broken and no checkpoint used, 3 when also inside the star time. Pay is full the first time, a fifth after that. In "
  "the briefing WATCH A ROBOT CAT shows a robot flying the mission. Runways: WHISKER ISLAND (home, long), TUNA ATOLL "
  "(short), MOUNT MEOW (on the mountain). Gliders find rising air under the two big clouds between home and Mount Meow.\n"
  "\n"
  "SNEAKY PAWS: a brick-breaking game for two players on one M5, one sits on the left (orange cat), one on the right (blue cat). "
  "The bats are cat paws and are NOT on the screen: only the five lights in the base on your own side show where your paw is, so the "
  "other player cannot see it. One light = the paw is there, two lights = between them. The paw can be seen for a moment when it "
  "hits a ball. Keys: left cat gamepad UP / DOWN, right cat A = up / B = down, START = pause. Without the gamepad: hold A (left) or "
  "C (right) and the paw goes up, let go and it comes down, B = pause. Balls of yarn fly through a wall of bricks in the middle; two "
  "are always in play. Where the ball hits the paw decides which way it flies. Each cat has nine lives, a ball past your paw costs "
  "one, and the cat that has none left loses. Each broken brick is a fish for the cat that hit the ball last; ten fish give a life back. Tins need two "
  "hits. Milk bottles throw a gift to that cat, to be caught with the paw: a paw = BIG PAW for 10 seconds, Zz = the other "
  "cat's lights go out for 3.5 seconds, yarn = one more ball, a heart = one more life. When the wall is gone a new one comes and the "
  "balls get faster; there are five walls, then they come again. The title screen switches on the top left and the bottom right light: if "
  "other ones are on, press SELECT (without the gamepad A) until it looks like the picture. It stays saved.\n";

enum { G_ARCADE, G_COURIER, G_JALOPY, G_PANIC, G_DASH, G_BRICKS, G_LANDER, G_FISHING, G_WORM, G_COPYCAT, G_TROLL, G_GRAV, G_BREAD, G_CATLANE, G_PAWS, N_GAMEWORDS };

// words that tell which game a question is about
static const char* const GAME_WORDS[N_GAMEWORDS] = {
  "arcade menu m5 m5stack",
  "courier star space ship spaceship package delivery deliver station asteroid rock fly flying",
  "jalopy junk vehicle car garage build drive driving 3d level flag",
  "pan panic cook cooking kitchen food order dish recipe chef customer",
  "dash run runner running jump duck crate bat city",
  "brick bricks bopper ball bat paddle bounce gift",
  "moon mail rocket land landing lander pad engine tilt gravity",
  "catch fishing fish hook boat jellyfish jelly boot sea",
  "wiggle worm apple apples rock lawn snake",
  "copy copycat tune sing song note notes memory",
  "troll town trap traps trick tricks cheat cheats unfair spikes door slime checkpoint hidden lives",
  "gravity robot cube charger charging station turn rotate crate magnet zapper hover puzzle",
  "bread simulator bake baking bakery loaf dough knead oven burnt raw golden slice",
  "catlane cat-airlines airlines airline plane planes airplane aeroplane aircraft hangar pilot runway wing aileron propeller jet catomb bomb glider takeoff mission stall 2d",
  "sneaky paws paw yarn players player friend arkanoid",
};

struct Fact {
  uint8_t game;
  const char* keys;    // words that point at this answer
  const char* answer;
};

static const Fact FACTS[] = {
  // ---------------- the arcade ----------------
  {G_ARCADE, "games which list have many all",
   "There are fifteen games. Five big ones: STAR COURIER (fly packages through space), JUNK JALOPY (build a "
   "vehicle and drive it to the flag), JUNK JALOPY 3D (the same, in 3D), PAN PANIC (cook the orders in "
   "time) and CAT-AIRLINES (build a plane and really fly it). Nine small ones: CAT DASH, BRICK BOPPER, MOON MAIL, CAT CATCH, WIGGLE WORM, COPY CAT, GRAVITY CAT, BREAD CAT SIMULATOR and "
   "TROLL TOWN, which is very hard and cheats. And one for two players: SNEAKY PAWS."},
  {G_ARCADE, "unlock unlocks unlocked levelup feature features perk perks bonus cat5 medal",
   "Playing earns XP: 1 for every 20 seconds, and more for deliveries, finished levels, cooked orders "
   "and questions to me. XP raises your CAT5 level, up to 40, and every level unlocks something: menu colours, ranks, and more money or "
   "time in Star Courier, Junk Jalopy, Pan Panic and Cat-Airlines. Open "
   "MY CAT5 in the menu to see the list. Ask WHAT LEVEL AM I to hear where you are."},
  {G_ARCADE, "back menu exit quit leave return stop",
   "In any game hold A + B + C together for one second. With the gamepad hold SELECT + START. "
   "You come back to the menu and the game is saved."},
  {G_ARCADE, "standby sleep screensaver select show",
   "Press SELECT in the menu, or just leave the M5 alone for one minute. The screen switches off like an "
   "old TV and the light show starts. Any button wakes it up exactly where you were."},
  {G_ARCADE, "light lights led leds rgb colour color",
   "The ten lights in the base follow the game: blue space stars in Star Courier, amber warning lights "
   "in Junk Jalopy, green and yellow in the 3D one, a flame in Pan Panic, and a running light in each "
   "small game's own colour. Every level turns the colours "
   "a step round the rainbow. Red flash = crash, green = win. In SNEAKY PAWS the lights show where your paw is."},
  {G_ARCADE, "gamepad controller button buttons control controls arrow arrows dpad",
   "Arrows move, A means yes or action, B is the second action, START means go, SELECT means back or "
   "menu. The three M5 buttons A, B and C still work too. Ask me about one game for its own controls."},
  {G_ARCADE, "power off switch turn shutdown",
   "Pick POWER OFF at the bottom of the menu. On USB power the M5 only sleeps; press the red side button "
   "to wake it."},
  {G_ARCADE, "who you ai robot helper claude name cat called meow",
   "Meow! I am CAT AI, the arcade cat. Offline I know the rules of all the games by heart. If a "
   "grown-up sets up WiFi and a Claude key, I get the real Claude AI as my brain and can explain much more."},
  {G_ARCADE, "hello hi hey thanks thank",
   "Meow, hello! I am CAT AI. Ask me anything about the games, like HOW DO I DOCK or WHAT DOES A "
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
  {G_COURIER, "ship ships best buy which price cost shop upgrade",
   "Ships: Pack Mule $600 (2 packages), Tanker $800 (big tank), Bulwark $1000 (armour), Comet $1300 "
   "(fast), Leviathan $2600 (3 packages), Nova Prime $5000 (best at everything). Pack Mule is a good "
   "first buy: double pay."},
  {G_COURIER, "asteroid asteroids rock rocks hit damage hull crash repair die dead ship",
   "Asteroids hurt the hull, more the faster you fly, and they halve your speed. Dodge them or slow "
   "down. Repair at the station: $2.5 per hull point, free for the Rusty Hauler. The Bulwark is toughest."},
  {G_COURIER, "cheat code secret machine meow trick",
   "Psst. In the station shop pick the CODE MACHINE and type MEOW. That is ten million dollars."},
  {G_COURIER, "new game restart reset start again over",
   "On the title screen hold button A (or SELECT on the gamepad) for two seconds to start a new game. "
   "A short press of B continues your saved game."},

  // ---------------- Junk Jalopy ----------------
  // "2d" is only a key word here, not one of the game's words: HOW DO I BUILD IN 2D must find Cat-Airlines.
  {G_JALOPY, "play goal rule rules about start begin explain game 2d",
   "JUNK JALOPY: put parts on the grid in the garage, without spending more than the level's money, then "
   "drive your vehicle to the flag. Every level needs a different idea. There are space ships too: press "
   "SELECT in the level list."},
  {G_JALOPY, "control controls button buttons garage cursor move",
   "Garage: A = right, C = down, B = change part, hold B = drive, hold A = levels, hold C = workshop. "
   "Gamepad: arrows move, A = next part, B = part before, hold A = remove it, START = drive, "
   "SELECT = workshop, hold SELECT = levels."},
  {G_JALOPY, "drive driving gas reverse go forward backward brake lean retry again",
   "Driving: C = gas, A = reverse, tap B = rockets, hold B = back to the garage. Gamepad: right = gas, "
   "left = reverse, up and down = lean in the air, B = brake, A = rockets, SELECT = try again, "
   "START = garage."},
  {G_JALOPY, "workshop first piece pieces make bench build engine cannot place",
   "The Engine and the Jet must be built once in the workshop before you can use them: hold C (gamepad "
   "SELECT). The other parts come ready-made. More pieces make a part stronger, but heavier and dearer."},
  {G_JALOPY, "part parts list all price cost what",
   "Block $10, Wheel $15, Engine $40, Sail $25, Float $20, Wing $30, Balloon $25, Rocket $35, Prop $30, "
   "E-Wheel $30, Rotor $35, Jet $60, Paddle $20, Gyro $30, Sub $40, Hover $38, Track $27. For "
   "space: Go Up, Go Down, Go Left and Go Right, $25 each, Fuel Tank $15, Pump $15, Reactor $30, Cooler $10, Armor $20, Shield $35, Turret $30, "
   "Fix Bot $25, Solar panel $20. "
   "Each level only allows some of them."},
  {G_JALOPY, "sub submarine dive diving ice under underwater periscope ballast frozen",
   "A submarine needs a Sub tank, an Engine wrapped in parts on all four sides (left, right, above, "
   "below: then it is sealed, with a blue frame, and stays dry) and a Propeller to push. Tap B (gamepad "
   "A) to dive under the ice, tap again to come up before the beach. Floats stop it from diving."},
  {G_JALOPY, "hover hovercraft fan lava volcano melt melted cushion fire hot",
   "A Hover fan rides on air over land, water and lava, but only with a part on top of it as a deck. "
   "Put a fan at each end, a block on each, a Propeller or a Sail between them, and keep it light. Lava "
   "melts anything that touches it, so nothing may hang below the fans."},
  {G_JALOPY, "track tracks tank tread steep spin spinning grip wall",
   "Tracks are wheels with much more grip. On the very steep tank levels normal wheels just spin. Build a "
   "tank: two engines, a Track at each end and a Gyro in the middle so it does not flip over backwards."},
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
   "There are 200 levels on the ground and 25 in space; finishing one unlocks the next. In the level list gamepad left and right jump ten levels. Read the two hint lines in the garage: they tell "
   "you which new part the level is about. From level 27 on there are tanks, hovercraft, lava and "
   "submarines."},
  {G_JALOPY, "hill steep mountain climb slow up",
   "For hills you need more push: two engines, a stronger engine from the workshop (more pistons), or "
   "E-Wheels. Keep it light: every extra block slows you down."},
  {G_JALOPY, "canyon gap jump island hop",
   "Jump the canyon with speed and lift: rockets plus wings. On Island Hop there are no rockets, so use a "
   "propeller with wings to make a plane."},
  // Space ships. SPACE SHIP alone is Star Courier's: these need one more word, or the name of the game.
  {G_JALOPY, "space level levels world open unlock go ground",
   "The space levels are in JUNK JALOPY (not in the 3D one). In the level list press gamepad SELECT, or go to "
   "the row BUILD SPACE SHIPS near the end: from the top press up twice. S1 and S26 (turrets) are open from the start and each "
   "level opens the next, up to S28. SELECT or BACK TO THE GROUND goes back."},
  {G_JALOPY, "space ship ships spaceship build engine engines thruster flame go goes up down left right",
   "Space ships in Junk Jalopy: every direction needs its own engine. The flame comes out on the other side and "
   "that square must be free. So Go Up goes at the bottom, Go Down on top, Go Right at the back (left), Go Left "
   "at the front (right). In S1 a Block with the four engines round it is enough: $110. Later "
   "a ship also needs a FUEL TANK, a PUMP, a REACTOR and a COOLER. To stop you need the engine that pushes the other way."},
  {G_JALOPY, "space ship spaceship fly flying stop brake drift break breaks broke hull crash laser lasers black asteroid asteroids gap wall zapped eaten",
   "Flying in space in Junk Jalopy: the arrows fire the engines. Nothing slows you down, so brake early: hold B, "
   "or fire the engine that pushes the other way. Faster than the white mark on the SPEED bar a bump breaks the "
   "ship; a Block in front helps. Stop before gaps and lasers and go when the lamp is green. Keep away from "
   "the middle of a black hole. Without the gamepad: C and A = right and left, tip the M5 = up and down."},
  {G_JALOPY, "space fuel tank tanks pump pumps reactor cooler coolers cool hot heat empty machine machines need needs weak red",
   "Machines of a space ship in Junk Jalopy: the engines burn fuel from a FUEL TANK. A PUMP must touch the tank and "
   "feeds two engines at a time. The pump needs a REACTOR, anywhere in the ship. The reactor gets hot: put COOLERS "
   "next to it. Too hot and everything stops until it is half cold. The line under the grid shows in red what is "
   "missing. Drifting costs no fuel."},
  {G_JALOPY, "space armor armour shield shields storm stone stones beam purple laser protect",
   "ARMOR stops the stones of a storm in space: it must be the first part, at the front (right), of every row of "
   "your ship. It also takes very hard bumps. A SHIELD needs a reactor and holds a laser off for almost two "
   "seconds, so fly through fast; then it loads again. The purple beams never go off: there you need it."},
  {G_JALOPY, "space turret turrets gun shoot shooting fix bot bots repair mend solar panel panels power",
   "A TURRET in Junk Jalopy's space shoots asteroids by itself: keep the square in front of it (right) free, stop before the "
   "rocks and wait. A FIX BOT slowly mends the hull. A SOLAR panel, with nothing above it, gives the reactor power for two "
   "machines more. All three need a reactor. You get them from S11 on, and S26 Turret Time is open from the start."},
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

  // ---------------- the small games ----------------
  {G_DASH, "dash play rule rules goal jump duck crate stack bat fish score fast",
   "CAT DASH: the cat runs by itself. B (gamepad A or up) jumps, and holding it jumps higher. C (gamepad "
   "down) ducks. Jump the crates, duck under the bats, grab fish for 25 points. A stack of two crates "
   "needs a high jump. One bump and the run is over."},
  {G_BRICKS, "bopper play rule rules goal brick bricks ball bat gift gifts wide heart life lives silver score",
   "BRICK BOPPER: A and C (gamepad left and right) move the bat, B (gamepad A) lets the ball go. Knock out "
   "every brick for the next level. Silver bricks need two hits. Catch the gifts: W is a wide bat, 3 is "
   "three balls, a heart is one more life. You lose a life when all the balls fall past the bat."},
  {G_LANDER, "mail play rule rules goal rocket land landing pad crash fuel engine tilt wind speed green score",
   "MOON MAIL: A and C (gamepad left and right) tilt the rocket, B (gamepad A or up) fires the engine. "
   "Land on the yellow pad slowly and upright: SIDE, DOWN and TILT at the top must all be green. Pay is "
   "$50 x level plus $2 for each bit of fuel left. A crash costs one of your 3 rockets. From level 4 the "
   "wind pushes you sideways."},
  {G_FISHING, "catch play rule rules goal fish fishing hook boat reel gold boot jellyfish jelly sting day time score",
   "CAT CATCH: A and C (gamepad left and right) row the boat, B (gamepad A) drops the hook and B again "
   "reels it in. Small fish $5, striped $10, gold $25 (deep down and fast). A boot is worth nothing and a "
   "jellyfish costs 5 seconds. Each day is 60 seconds: reach the goal for the next day. Day 1 needs $50, "
   "and each day $15 more."},
  {G_WORM, "worm play rule rules goal apple apples golden gold rock rocks turn steer grow wall score",
   "WIGGLE WORM: A turns the worm left, C turns it right, as the worm sees it. The gamepad arrows steer "
   "directly. Every apple is 10 points and makes the worm longer and faster. Every 5th apple drops a "
   "rock. A golden apple is 50 points but only stays 7 seconds. Do not hit the wall, a rock or yourself."},
  {G_COPYCAT, "copy play rule rules goal tune sing song note notes cat cats pink green blue wrong memory score",
   "COPY CAT: watch and listen, then sing the tune back. A is the pink cat, B the green one, C the blue "
   "one (gamepad left, A, right). Every round the tune is one note longer and quicker. A wrong note, or "
   "waiting 6 seconds, ends the game."},
  {G_TROLL, "troll town play rule rules goal hard unfair cheat cheats trick tricks lives stage stages door",
   "TROLL TOWN is hard on purpose and it cheats. A and C (gamepad left and right) walk, B (gamepad A) "
   "jumps, hold it to jump higher. Reach the door in five stages. You can try as often as you like; the "
   "lives just go below zero. Every trap is always in the same place, so remember where it got you."},
  {G_TROLL, "troll town stuck help tip tips hint floor fall fell fake crumble hidden block wall high stairs spikes",
   "Some ground is not really there, and some crumbles a moment after you step on it, so keep running. "
   "Spikes can pop out of the floor: jump over the spot. If a wall is too high, jump around in front of "
   "it: a hidden block appears when your head hits it, and that is your step up."},
  {G_TROLL, "troll town drop dropping ceiling block spring slime fish flag checkpoint dizzy purple ice dark door win crash sign signs",
   "A block in the ceiling drops when you walk under it: step towards it, step back, then hop over it. "
   "A spring has a red top. A fish with a red eye bites. Land on a slime to squash it. In purple air "
   "left and right are swapped. The signs lie. The first door opens the floor: jump over the place and "
   "go on to the real door. The crash and the first YOU WIN screen are jokes."},
  {G_TROLL, "troll town button press easy mode wall chase chasing wrong door back start fog invisible upside down gift painted tunnel behind secret",
   "Never press a red button: one opens the floor, the EASY MODE one wakes a wall of spikes. Jump over "
   "them. The wrong door sends you back to the start, so jump over it too. Spikes in the low tunnel of "
   "stage 2 are only painted on. In fog you cannot see the cat, and in one place the screen is upside "
   "down: keep calm and count your steps. And in the last stage... have you looked behind you?"},
  {G_GRAV, "gravity cat play rule rules goal robot charger charging station turn rotate tilt controls keys",
   "GRAVITY CAT: get the robot cat to the green charger. Turn the M5 a quarter turn and down turns with "
   "it: walls become floors. Hold the M5 upright, not flat. The arrow that points away from the "
   "ground jumps, the other two drive. In the air it stops the fall: the cat hovers."},
  {G_GRAV, "gravity cat engine slow fast fall falling air hover stop fly steer hole shaft hurt damage",
   "Falling never hurts the robot. In the air hold the up arrow: the engine underneath stops the fall and "
   "the cat hovers, so you can steer into a hole in the side of a shaft. The down arrow makes it fall "
   "faster. Up and down are as the cat feels them: up is away from the ground."},
  {G_GRAV, "gravity cat crate box block magnet push button door zapper red spark die checkpoint select stuck",
   "Brown crates fall the way gravity points. Red and blue magnets never fall. The cat can push both. "
   "Put a block on the yellow button to open the striped door. Many side ways are dead ends. Red zappers kill: you go back to the "
   "last checkpoint (a small charger), and the blocks too. Stuck? SELECT goes back to the checkpoint."},
  {G_GRAV, "gravity cat level first wake up stuck help tip hint window shaft crate hole bump",
   "Level 1: under the shaft, turn the M5 upside down. Walk through the low tunnel. For the window "
   "between the zappers: jump and turn right. In the big room turn left, then upside down, then left "
   "again: the crate slides to the bump, flies up under the magnet, then into the hole with the button."},
  {G_GRAV, "gravity cat level second two lid magnet pit crack island zapper hall fly stuck help tip hint",
   "Level 2: turn upside down under the narrow shaft. Drop the crate into the pit at the right wall, then push "
   "the magnet over the pit: it is a lid, so the crate stays when you turn upside down under the door. "
   "In the zapper hall fall right, hover (hold the up arrow) and turn upside down in time. The charger is on an "
   "island in the air: drop onto it from the ceiling."},
  {G_JALOPY, "clear reset empty delete wipe vehicle start over scroll list parts see many",
   "In the garage hold gamepad B for a second: it asks, hold B once more and the whole vehicle of that "
   "level is cleared. Hold A takes away just the part under the cursor. The parts list shows 8 parts and "
   "scrolls by itself when you go through the parts with A or B."},
  {G_BREAD, "bread cat simulator play rule rules goal knead dough paw paws left right bake oven controls keys",
   "BREAD CAT SIMULATOR: first knead the dough by pressing left and right in turn (A and C on the M5). "
   "The same side twice does not count. Then the loaf bakes: press A (B on the M5) to take it out while "
   "the red needle is in the green zone."},
  {G_BREAD, "bread score points stars heart hearts burnt raw pale dark dried golden green zone fast wave needle lose",
   "Green zone = PURRFECT, 3 stars and the most points. White frame = a good loaf. A bit outside = pale or "
   "dark, 10 points. Raw, burnt or dried-out dough costs a heart, and you have 3. Every loaf bakes faster "
   "with a smaller zone; from the fourth loaf the heat comes in waves, so watch the needle, not the clock."},
  // ---------------- Cat-Airlines (catlane.cpp) ----------------
  {G_CATLANE, "catlane airlines airline play rule rules goal about plane planes airplane what game",
   "CAT-AIRLINES: build a plane out of parts in the HANGAR, then really fly it in 3D over four islands. Missions pay "
   "money: rings, landings, catombs, water landings, deliveries, races. The SHOP sells parts and whole planes. "
   "FREE FLIGHT has no goal at all. You start with $300 and a small plane, the KITTEN."},
  {G_CATLANE, "catlane fly flying steer steering control controls keys stick tilt gas throttle arrows button buttons",
   "The arrows are the stick: UP climbs, DOWN dives, LEFT and RIGHT turn. Or tilt the M5 like a stick (TILT on "
   "Cat-Airlines' first screen switches that off). A is more gas, B less gas, and B with the gas off is the brakes. "
   "START drops a catomb or moves folding wheels, SELECT is the flaps, A and B together fire rockets. Hold SELECT to pause. Without the "
   "gamepad: C and A are the gas, B drops, hold B pauses."},
  {G_CATLANE, "catlane takeoff take off start lift runway leave ground roll wont will not",
   "Take off: hold A until the gas is full, then hold UP. The plane lifts off by itself when it is fast enough. "
   "If it never lifts off it is too heavy, has too little wing, or the weight is too far forward: look at "
   "what the hangar says. Float planes take off from the water the same way."},
  {G_CATLANE, "catlane land landing touch down runway slow brake brakes crash hard break broke approach",
   "Landing: come from far out, in line with the runway, low and slow, with about a third of the gas. Over the "
   "start of the runway take the gas off (hold B) and let the plane sink. Keep B held: now it brakes. Too fast "
   "or too steep and parts break off. Flaps help you fly slower. Stopping on a runway gives new fuel and catombs."},
  {G_CATLANE, "catlane copilot co-pilot pilot help easy hard stall spin loop roll fall falls drop nose pause",
   "A co-pilot cat holds the plane steady and keeps it from stalling. Gas makes it climb: with too little gas it "
   "sinks. Hold SELECT for the pause list: there you can send the co-pilot home and fly it all yourself, with "
   "loops, rolls, stalls and spins. A stall is when the plane is too slow for its wings: nose down, full gas."},
  {G_CATLANE, "catlane hangar build building design square squares put take part mirror both sides empty clear cockpit",
   "In the hangar you build in 3D or 2D on three floors. Arrows move the cursor, A puts the part on or takes it off, "
   "hold A empties the square, SELECT is the next floor, B the next part, hold B shows all parts, START opens the list "
   "with TEST FLIGHT. Wheels, floats, catomb bays and cargo boxes hang under another part. Every part must be joined to the cockpit."},
  // No "change" or "switch" in these key words: CHANGE THE VIEW IN JALOPY must find Junk Jalopy 3D.
  {G_CATLANE, "catlane hangar build building 2d 3d flat view",
   "In the Cat-Airlines hangar hold SELECT to change between 3D and 2D. Or open the list (START, without the gamepad "
   "hold B) and pick BUILD IN. 2D shows one floor from above, the nose at the top. Floors below are pale, a white "
   "corner means a part on a floor above. The plane and the keys stay the same. In flight, VIEW is in the pause list."},
  {G_CATLANE, "catlane need needs must every plane fly wing wings aileron tail fin wheel wheels balance weight heavy red dot blue arrow lift",
   "A plane needs a cockpit, wings, an aileron far out on each side, a tail plane and a fin at the back, and "
   "wheels or floats under it. The red dot (the weight) must be a little in front of the blue arrow (the "
   "lift). Behind it the plane is TAIL HEAVY and cannot be flown. The hangar tells you what is wrong."},
  {G_CATLANE, "catlane part parts list which kinds glider delta swept jumbo flap strut body gyro tank big fuel cargo box air new",
   "37 parts: cockpit, body, strut, wing, glider wing (light, breaks first), delta wing (fast planes), "
   "swept wing (fast, little drag), jumbo wing (big, for heavy planes), aileron, flap, tail plane, fin, "
   "propeller, turbo prop, jet, turbofan, rocket, fuel tank, big tank, wheel, float, air brake, catomb bay, "
   "cargo box, gyro, push prop, mini prop, mini jet, big rocket, fold wheel, big wheel, wheel float, stunt wing, "
   "big tail, nose cone, smoke pot, auto cockpit. Each plane may use as many of a part as you own. More come from the shop."},
  {G_CATLANE, "catlane engine engines propeller prop jet turbo turbofan rocket rockets push power fast faster speed thirsty fuel blocked free air",
   "A propeller pushes hard when slow and needs free air in front of it. A jet is strong when fast, drinks "
   "fuel, and needs free air behind it. A rocket gives 5 seconds of huge push, once a flight: A and B "
   "together. A TURBO PROP and a TURBOFAN push 1.6 times as hard and drink 1.6 times as much: bring a BIG "
   "TANK. More engines need more fuel. A plane without any engine is a glider."},
  {G_CATLANE, "catlane shop buy bought money price cost dollars ready kitten zoomies bomber napper jumper paws fat swallow jumbo turbo tom sea biscuit",
   "The shop sells single parts and 25 planes, from $520 (CLOUD NAPPER) to $1770 (COMET CAT). Cheap ones: KITTEN "
   "and FLEA $530, PUDDLE JUMPER $560, LUCKY DUCK $570, LOOPY $580. Fast ones: POCKET ROCKET $650, ZOOMIES $1080, "
   "CHEETAH $1160, TURBO TOM $1520. A bought plane stands in the hangar and all its "
   "parts are yours to build with. Money comes from missions: full pay the first time, a fifth after that."},
  {G_CATLANE, "catlane sell selling sold part parts money back half price shop",
   "You can sell parts: open the SHOP and go to the page SELL. You get half the price back. A part that a plane in "
   "the hangar needs cannot be sold: take it off that plane first. The parts of the first KITTEN always stay yours."},
  {G_CATLANE, "catlane landing gear wheels wheel fold folding out in deploy autopilot auto cockpit horn",
   "Folding wheels: press START to put them out before you land and in after take-off. With a catomb bay, hold "
   "START. A horn and WHEELS ARE IN! warn you. With wheel floats: wheels in on water, out on a runway. The "
   "AUTO COCKPIT ($400 in the part shop) does it all by itself. Normal wheels are always out."},
  {G_CATLANE, "catlane floor floors level up biplane triplane high wing above storey 3d top",
   "The hangar has three floors: SELECT goes to the next one. Parts must touch, also up and down. Wings on two "
   "floors make a biplane: more lift on a small plane, but more drag. BARON PURR and TRIPLE TROUBLE in the shop show how."},
  {G_CATLANE, "catlane catomb catombs bomb bombs drop target sight raft ship pirate pirates rings grass aim hit miss bay",
   "Catombs are cat bombs. A plane needs a CATOMB BAY, which holds two. Near the target a round sight "
   "appears: it shows where a catomb would land. Fly level and press START when the target is in the "
   "middle. The pirate ship sails in a circle, so aim a little ahead of it. A runway gives new catombs."},
  {G_CATLANE, "catlane water float floats sea lagoon bay buoy buoys splash sink sank wet puddle",
   "Only floats can land on water. Land between the buoys, slow and flat, and stop there. A plane with "
   "wheels sinks. Float planes take off from the water too: full gas, then hold UP. The PUDDLE JUMPER from "
   "the shop has floats, and so has the SEA BISCUIT. SEA KITTEN and PELICAT can use runways too."},
  {G_CATLANE, "catlane mission missions star stars locked unlock open time pay reward robot watch list many checkpoint",
   "There are 25 missions and FREE FLIGHT. Two are open at the start and every finished one opens one more. "
   "1 star for doing it, 2 with nothing broken and no checkpoint used, 3 when also inside the star time. In the "
   "briefing, WATCH A ROBOT CAT shows a robot flying the mission. A landing the mission asks for is a "
   "checkpoint when the mission goes on after it: the pause list can go back to it."},
  {G_CATLANE, "catlane glider glide home no engine cloud napper rising air thermal mount meow high climb wind fangs empty tank fuel out",
   "A glider has no engine. It trades height for way: keep the nose a little down and fly at a steady speed. "
   "Under the two big clouds between home and Mount Meow the air rises and lifts a glider. In GLIDE HOME no "
   "engine is allowed: fly straight from ring to ring and leave the air brakes alone until the runway. A plane with an empty tank is a glider too: look for a place to land. In WINDY DAY the "
   "wind blows across the runway: point the nose a little into the wind."},
  // ---------------- Sneaky Paws (paws.cpp) ----------------
  {G_PAWS, "sneaky paws two players player friend play rule rules goal about game light lights secret hidden see where screen",
   "SNEAKY PAWS is for two players, one on each side of the M5. Your paw is the bat, but it is not on the screen: only "
   "the five lights on your side show where it is, so the other cat does not know. One light = your paw is there, two "
   "lights = between them. Hit the yarn back. A ball that gets past your paw costs one of your nine lives. The last "
   "cat with lives wins."},
  {G_PAWS, "sneaky paws control controls key keys button buttons move wrong side upside swap select wiring",
   "SNEAKY PAWS: the orange cat (left) has UP and DOWN, the blue cat (right) has A = up and B = down. START = pause. "
   "Without the gamepad hold A or C: the paw goes up, let go and it comes down. If the lights are on the wrong side "
   "or upside down, press SELECT on the title screen until they look like the picture."},
  {G_PAWS, "sneaky paws brick bricks fish tin tins milk gift gifts life lives heart big nap zzz yarn ball win",
   "SNEAKY PAWS bricks: every brick you break is a fish, and ten fish give one life back. A tin needs two hits. Milk "
   "throws a gift to the cat that broke it, catch it with your paw: paw = BIG PAW, Zz = the other cat's lights go "
   "out for a moment, yarn = one more ball, heart = one more life."},
  // Near the end on purpose: FLY A GLIDER and the like must find their own game first.
  {G_COURIER, "fly flying ship",
   "STAR COURIER: steer left and right with A and C or the arrows. Climb and dive by tilting the M5 or with up "
   "and down. Speed: turn the knob, or gamepad A = faster, B = slower. Arrive at the station slow and lined up."},
  // The GYROSCOPE switch. Last on purpose: of two answers with the same score the first one wins, and a
  // plain HOW DO I STEER or WHAT DOES THE GYRO DO must find its game or the Gyro part, not this.
  {G_ARCADE, "gyroscope gyro tilt sensor motion steering off disable switch turn stop shake lean",
   "Pick GYROSCOPE in the main menu and press: tilt steering is OFF. Press again: ON. It counts for every "
   "game: Star Courier, Junk Jalopy 3D, Cat-Airlines, and the shaking in Pan Panic. Switched off, you steer with "
   "the gamepad. Without a gamepad tilt keeps steering, because nothing else could. Gravity Cat always needs "
   "it. Cat-Airlines has the same switch on its first screen (TILT) and in its pause list (TILT TO STEER)."},
};
static const int N_FACTS = sizeof(FACTS) / sizeof(FACTS[0]);
