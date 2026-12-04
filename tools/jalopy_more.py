# The JUNK JALOPY levels from 61 on. They are not written one by one: each comes out of a
# "recipe" (a kind of level: tank hill, lava pools, a dive under the ice ...) and some dice.
# The dice always fall the same way, so the levels are the same on every run.
#
# Every level is driven by the recipe's test vehicle in jalopy_sim.py. If that vehicle cannot
# finish, the dice are thrown again (a little easier each time), until a level comes out that
# can be won. jalopy_levels.py calls add_more(); run that file, not this one.
#
# To get more levels: raise LAST. Only ever add at the end, the saved games count on it.
import random
from jalopy_sim import cost

LAST = 200       # the number of the last level
FIRST_MORE = 61
ALL = "BoESFWQRPMTJDGUHK"

SUB_PLAN = [("dive", "w1", 145), ("up", "i1", 20)]

# name words and hint lines for every recipe
WORDS = {
    "tank": (["Tank", "Iron", "Steel", "Rusty", "Grim", "Goat", "Bold", "Crazy", "Gear", "Rocky"],
             ["Ridge", "Wall", "Cliff", "Crag", "Bluff", "Summit", "Tower", "Slope", "Steps", "Climb"]),
    "moontank": (["Moon", "Lunar", "Dusty", "Grey", "Silent", "Comet"],
                 ["Ridge", "Wall", "Crag", "Summit", "Tower", "Slope", "Peak", "Rim"]),
    "hover": (["Hover", "Breezy", "Misty", "Foggy", "Lily", "Duck", "Frog", "Reed"],
              ["Ponds", "Marsh", "Pools", "Creek", "Lagoon", "Swamp", "Puddles", "Bog"]),
    "lava": (["Lava", "Magma", "Ember", "Ash", "Cinder", "Scorch", "Molten", "Fiery", "Red Hot", "Smoky"],
             ["Pools", "Pits", "Lake", "Hop", "Skip", "Dash", "Bay", "Field", "Flats", "Run"]),
    "lavasail": (["Hot", "Ember", "Ash", "Blaze", "Cinder"], ["Sailing", "Breeze", "Regatta", "Gale", "Kite", "Wind"]),
    "sub": (["Deep", "Polar", "Arctic", "Icy", "Frosty", "Cold", "Seal", "Whale", "Squid", "Dark"],
            ["Dive", "Trench", "Sea", "Abyss", "Fjord", "Depths", "Bay", "Gulf", "Sound", "Waters"]),
    "subhill": (["Otter", "Walrus", "Narwhal", "Orca", "Shark", "Crab"], ["Hill", "Shore", "Beach", "Coast", "Landing", "Rock"]),
    "ice": (["Ice", "Frozen", "Glassy", "Slick", "Snowy", "Penguin", "Chilly"],
            ["Road", "Rink", "Slide", "Drift", "Crossing", "Glide", "Mile"]),
    "icewall": (["Frost", "Glacier", "Snow", "Yeti", "Blizzard"], ["Wall", "Bay", "Cliff", "Fort", "Castle", "Gate"]),
    "craters": (["Moon", "Crater", "Lunar", "Apollo", "Star"], ["Hops", "Holes", "Jumps", "Leaps", "Bounce", "Gaps", "Pits"]),
    "hotjump": (["Hot", "Fire", "Blaze", "Lava", "Flame"], ["Leap", "Gap", "Jump", "Flight", "Launch", "Rift"]),
    "skytank": (["Sky", "Cloud", "Eagle", "High", "Airy"], ["Tank", "Leap", "Ledge", "Drop", "Dive", "Jump"]),
    "glider": (["Glider", "Hawk", "Kite", "Condor", "Swift"], ["Peak", "Cliff", "Point", "Rock", "Ridge"]),
    "balloon": (["Balloon", "Drifting", "Floating", "Lazy"], ["Fire", "Embers", "Smoke", "Heat", "Glow"]),
    "jet": (["Jet", "Turbo", "Sonic", "Rapid"], ["Volcano", "Blaze", "Inferno", "Furnace", "Crater"]),
    "storm": (["Storm", "Gale", "Squall", "Windy", "Wild", "Rough"], ["Lake", "Sea", "Bay", "Loch", "Water", "Strait"]),
    "hills": (["Bumpy", "Rolling", "Hilly", "Wobbly", "Lumpy", "Happy", "Sunny", "Green"],
              ["Road", "Lane", "Track", "Hills", "Trail", "Path", "Way", "Drive"]),
}
KINGS = ["Junk Duke", "Scrap Lord", "Bolt Baron", "Gear Wizard", "Rust Champion", "Junk Legend", "Scrap Titan",
         "Nut Genius", "Bolt Hero", "Gear Giant", "Rust Royal", "Junk Master", "Scrap Star", "Junk Emperor"]

HINTS = {
    "tank": [("A wall of a hill. Tracks,", "two engines and a gyro!"), ("Wheels spin on this one.", "Build a tank."),
             ("Steep, steeper, steepest.", "Keep the tank light and low."), ("Grip is everything here.", "Tracks have 2.5 times more.")],
    "moontank": [("A Moon mountain. Low gravity", "does not make it less steep."), ("Grey rock, straight up.", "A Moon tank with a gyro!"),
                 ("No air up here. Tracks and", "engines work just the same.")],
    "hover": [("Ponds and bumps. A hovercraft", "does not care which is which."), ("Fans need a block on top.", "And a propeller to push."),
              ("No grip on air: a hill or a", "headwind pushes you back."), ("Keep it light: two fans,", "one prop, two blocks.")],
    "lava": [("Lava melts anything it touches.", "Hover high and keep moving."), ("Hot pools ahead. One fan at", "each end keeps you level."),
             ("Do not stop over the lava!", "A second prop makes you faster."), ("The rock between the pools is", "safe. The pools are not.")],
    "lavasail": [("No propeller in the box today.", "The wind is with you: sail!"), ("A hot wind blows to the flag.", "Fans below, a sail on top."),
                 ("Lava below, wind behind.", "A hover sailing boat!")],
    "sub": [("Ice blocks the way. Dive under!", "Seal the engine on 4 sides."), ("Dive before the ice and come", "up after it. A is the button."),
            ("A long, cold dive. More props", "make a faster submarine."), ("The pump needs a dry engine:", "a part on all four sides.")],
    "subhill": [("Under the ice, then up a hill.", "E-Wheels still work when wet."), ("Dive, come up, drive on.", "A submarine with wheels!"),
                ("After the ice comes dry land.", "Do not forget the wheels.")],
    "ice": [("The whole lake is frozen.", "Drive across. Easy on the gas!"), ("Ice has very little grip.", "E-Wheels help a lot."),
            ("A long, slippery road.", "Light cars slide less.")],
    "icewall": [("First the ice, then a wall.", "Slippery, then very steep."), ("Tracks slip on ice too.", "But they climb the wall after."),
                ("Across the frozen lake and up", "the cliff. Tank time!")],
    "craters": [("Craters on the Moon. One rocket", "has to carry you over all."), ("Fire early and stay level.", "A gyro helps a lot."),
                ("Low gravity: a little push", "is a very long jump.")],
    "hotjump": [("Lava first, then a canyon.", "Hover, then fire the rocket!"), ("Fans do not fly over a hole.", "A rocket and a wing do."),
                ("Fire the rocket just before", "the edge. Not after!")],
    "skytank": [("Climb the wall, then jump.", "The far side is lower."), ("A tank with a rocket on top.", "Why not?"),
                ("Up like a tank, off like a", "plane. Fire before the edge.")],
    "glider": [("Climb, then jump off and", "glide. Wings need speed."), ("A very wide gap. Fire the", "rocket and stay level."),
               ("The peak is high. The land", "after the gap is far below.")],
    "balloon": [("No fans! Balloons lift you", "and the wind does the rest."), ("Drift high over the lava.", "A sail catches more wind."),
                ("Too few balloons and you", "sink. Into lava. Ouch.")],
    "jet": [("A runway, then a sea of lava.", "Wings up, full power!"), ("Only a jet plane is fast", "enough for this one."),
            ("Take off before the lava.", "Wings lift when you are fast.")],
    "storm": [("A storm blows in your face.", "Stay low. No sails!"), ("Deep water and a headwind.", "A propeller wins this."),
              ("Floats, a prop and patience.", "The wind wants you back.")],
    "hills": [("Just a bumpy road. A plain", "car will do, for once."), ("Hills and dips. An engine,", "wheels, and off you go."),
              ("An easy one to relax. Can", "you beat your best time?")],
    "king": [("A bit of everything, and", "every part. Show what you can!"), ("Ice, a wall, a canyon...", "One machine for all of it."),
             ("Every part and lots of money.", "Build your masterpiece!")],
}


def tank(r, d, G):
    per = 44 + round(d * 11) + r.randint(0, 3)
    shape = r.randint(0, 2)
    g = G()
    if shape == 0:
        g.climb(per, r.randint(5, 8))
    elif shape == 1:
        g.climb(per, r.randint(3, 5)).flat(r.randint(3, 5)).climb(per + 2, r.randint(3, 5))
    else:
        g.climb(per, r.randint(4, 5)).flat(4).ramp(30, r.randint(3, 5)).flat(4).climb(per, r.randint(3, 5))
    return dict(g=g.end(8), parts="BoEKG" + r.choice(["", "M"]), car=["EGE", "K.K"])


def moontank(r, d, G):
    per = 44 + round(d * 12) + r.randint(0, 3)
    g = G().climb(per, r.randint(3, 5)).flat(r.randint(4, 6)).climb(per + 4, r.randint(3, 5))
    return dict(g=g.end(8), parts="BoEKGM", car=["EGE", "K.K"], grav=80, theme=1)


def hover(r, d, G):
    g = G()
    for k in range(r.randint(1, 3)):
        if k:
            g.hill(r.randint(16, 22 + round(10 * d)), 3)
        g.pond(r.randint(3, 5 + round(4 * d)))
    if r.random() < 0.35:
        g.flat(2).climb(14 + r.randint(0, 6), r.randint(4, 6)).end(8)
    else:
        g.end()
    return dict(g=g, parts="BHP", car=["BPB", "H.H"], wind=r.choice([0, 0, -60, -80, -100]))


def lava(r, d, G):
    g = G()
    for k in range(r.randint(2, 4)):
        if k:
            g.flat(2)
            if r.random() < 0.5:
                g.hill(r.randint(16, 20 + round(14 * d)), 3).flat(2)
        g.lava(r.randint(3, 6 + round(5 * d)))
    wind = r.choice([0, 0, 0, -80, -120])
    return dict(g=g.end(), parts="BHP" + r.choice(["", "G", "R"]) + ("S" if wind else ""), car=["BPB", "H.H"], wind=wind, theme=2)


def lavasail(r, d, G):
    return dict(g=G().lava(r.randint(10, 14 + round(10 * d))).end(), parts="BHS", car=["BSB", "H.H"],
                wind=r.choice([130, 150, 170]), theme=2)


def sub(r, d, G):
    n = r.randint(18, 26 + round(20 * d))
    a = r.randint(4, 6)
    return dict(g=G().deep(n, ice=(a, n - r.randint(3, 5))).end(), parts="BoEPU" + r.choice(["", "F", "D"]),
                car=[".U.", "PEB", "oBo"], plan=SUB_PLAN)


def subhill(r, d, G):
    n = r.randint(16, 20 + round(10 * d))
    g = G().deep(n, ice=(r.randint(4, 5), n - r.randint(3, 5))).flat(r.randint(2, 3))
    if r.random() < 0.5:
        g.hill(r.randint(30, 44), 4).end()
    else:
        g.climb(r.randint(20, 26), r.randint(4, 6)).end(8)
    return dict(g=g, parts="BEMPUG", car=[".U.", "PEB", "MBM"], plan=SUB_PLAN)


def ice(r, d, G):
    return dict(g=G(y=-10).frozen(r.randint(14, 20 + round(14 * d))).end(), parts="BoEM", car=["BEB", "o.o"])


def icewall(r, d, G):
    g = G(y=-10).frozen(r.randint(10, 14 + round(8 * d))).flat(4).climb(46 + round(8 * d), r.randint(4, 6))
    return dict(g=g.end(8), parts="BoEMKG", car=["EGE", "K.K"])


def craters(r, d, G):
    g = G().canyon(r.randint(3, 4))
    for k in range(r.randint(1, 3)):
        g.island(r.randint(4, 5), r.choice([0, 0, -20, 20]))
        g.canyon(r.randint(3, 4))
    return dict(g=g.end(8), parts="BoEMRG", car=["RG", "MM"], plan=[("fire", "c1", -60)], grav=80, theme=1)


def hotjump(r, d, G):
    g = G().lava(r.randint(4, 6 + round(4 * d))).flat(6).canyon(r.randint(4, 5 + round(2 * d)))
    if r.random() < 0.5:
        g.flat(4).lava(r.randint(3, 5))
    return dict(g=g.end(8), parts="BHPRW" + r.choice(["", "G"]), car=[".W..", "RBPB", "H..H"], plan=[("fire", "c1", -120)], theme=2)


def skytank(r, d, G):
    g = G().climb(44 + round(6 * d), r.randint(3, 5)).flat(8).canyon(r.randint(3, 4)).drop(r.randint(60, 110))
    return dict(g=g.end(8), parts="BEKGRW", car=["RW", "EGE", "K.K"], plan=[("fire", "c1", -170)])


def glider(r, d, G):
    g = G().climb(46 + round(4 * d), r.randint(4, 6)).flat(6).canyon(r.randint(8, 10 + round(4 * d))).island(8, 0)
    return dict(g=g.end(4), parts="BEKGWR", car=["RW", "EGE", "K.K"], plan=[("fire", "c1", -150)])


def balloon(r, d, G):
    return dict(g=G().lava(r.randint(14, 18 + round(10 * d))).end(), parts="BoQS", car=["QSQ", "oBo"],
                wind=r.choice([100, 120, 150]), theme=2)


def jet(r, d, G):
    return dict(g=G(lead=16).lava(r.randint(18, 22 + round(12 * d))).end(10), parts="BoEWJ", car=["JWB", "o.o"], theme=2)


def storm(r, d, G):
    return dict(g=G().deep(r.randint(16, 20 + round(12 * d))).end(), parts="BoEFPD", car=["FPF", "o.o"],
                wind=-r.choice([100, 130, 150, 170]))


def hills(r, d, G):
    g = G()
    for k in range(r.randint(3, 6)):
        g.hill(r.randint(14, 30 + round(20 * d)), r.randint(3, 5)).flat(r.randint(1, 3))
    return dict(g=g.end(), parts="BoE" + r.choice(["", "M", "G"]), car=["BEB", "o.o"])


def king(r, d, G):
    n = r.randint(12, 18)
    g = G().deep(n, ice=(r.randint(3, 4), n - r.randint(3, 4))).flat(3).climb(34 + r.randint(0, 8), r.randint(3, 4))
    g.flat(8).canyon(r.randint(4, 5)).flat(4)
    if r.random() < 0.6:
        g.hill(r.randint(20, 34), 3)
    return dict(g=g.end(8), parts=ALL, car=["WJW", "UGU", "M.M"], plan=SUB_PLAN, tmax=120)


RECIPES = [tank, hover, lava, sub, ice, hills, craters, lavasail, moontank, storm, hotjump, subhill, skytank,
           balloon, icewall, jet, glider, lava, tank, sub, hover]


def add_more(levels, make, Ground, wins):
    used = {lv.name for lv in levels}
    used |= {"Test Track", "Windy Road", "The Lake", "Steep Hill", "The Canyon", "Sky Cliff", "Playground", "Deep Lake",
             "Island Hop", "Big Mountain", "The Moon", "Grand Tour", "Paddle Pond", "Chopper Cliffs", "Long Glide",
             "Jet Runway", "Mad Mountain", "Twin Lakes", "Moon Canyons", "Victory Lap", "Rocket Ramp", "Swamp Run",
             "Headwind Bay", "Sky Islands", "Moon Stairs", "Cat's Cradle"}
    order = random.Random(5)
    bag, last, kings = [], None, 0
    total = LAST - FIRST_MORE + 1
    for i in range(total):
        num = FIRST_MORE + i
        d = 0.15 + 0.85 * i / max(1, total - 1)  # how hard: 0 = gentle, 1 = as hard as it gets
        if num % 10 == 0:
            rec = king
        else:
            if not bag:
                bag = RECIPES[:]
                order.shuffle(bag)
            k = next((j for j, f in enumerate(bag) if f is not last), 0)  # never the same kind twice in a row
            rec = bag.pop(k)
        last = rec
        kind = rec.__name__
        # the name
        r = random.Random(num * 7919)
        if rec is king:
            name = KINGS[min(kings, len(KINGS) - 1)] if num != LAST else KINGS[-1]
            kings += 1
        else:
            a, b = WORDS[kind]
            pairs = [x + " " + y for x in a for y in b if len(x + " " + y) <= 14 and x + " " + y not in used]
            name = r.choice(pairs)
        used.add(name)
        hint = r.choice(HINTS[kind])
        for attempt in range(60):
            r = random.Random(num * 1000 + attempt)
            spec = rec(r, d * (1 - attempt / 80), Ground)
            g = spec.pop("g")
            c = cost(spec["car"])
            budget = ALL == spec["parts"] and 500 + 10 * (i // 10) or max(c + 40, int(c * 1.35 / 10 + 1) * 10)
            lv = make(name, hint[0], hint[1], g, spec.pop("parts"), budget, spec.pop("car"), **spec)
            if lv.n <= 250 and wins(lv):
                break
        else:
            raise SystemExit("level %d (%s): no way found" % (num, kind))
        levels.append(lv)
