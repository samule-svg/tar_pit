# Single source of truth for TAR PIT presets.
# Generates Source/Presets.h (plugin) and presets.js (browser preview).
# Engine fields, in order:
#   size, decay(s), shimmer, mod, dark, mud, raum, pre(ms), damping, lowcut(Hz), highcut(Hz), width, level, shape
#   shape: index into the shape list (0 Box, 1 Hall, 2 Dome, 3 Tunnel ... 28 Twin Primes); SH['name'] looks one up
import json, sys

BOX, HALL, DOME, TUNNEL = 0, 1, 2, 3
import importlib.util as _u, os as _os
_sp = _u.spec_from_file_location("shapes", _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "shapes.py"))
_sm = _u.module_from_spec(_sp); _sp.loader.exec_module(_sm)
SH = {x[0]: i for i, x in enumerate(_sm.SHAPES)}   # shape name -> index (any of the 29 shapes)
F = ['size','decay','shimmer','mod','dark','mud','raum','pre','damping','lowcut','highcut','width','level','shape']

ANGELIC = [
 ("Choir Loft",      [.60,  6, .40, .35, .00, 0, .25,  25, .20, 150, 15000, 1.0, .80, DOME]),
 ("Halo",            [.70,  9, .65, .45, .00, 0, .10,  40, .15, 200, 16000, 1.0, .80, DOME]),
 ("Seraph",          [.80, 12, .85, .50, .00, 0, .05,  60, .10, 250, 18000, 1.0, .75, HALL]),
 ("Cathedral Light", [.90, 10, .30, .30, .05, 0, .35,  50, .25, 120, 14000, 1.0, .80, HALL]),
 ("Glass Wings",     [.55,  7, .70, .60, .00, 0, .15,  20, .05, 300, 19000, 1.0, .75, DOME]),
 ("Heaven's Gate",   [1.0, 16, .50, .40, .00, 0, .20,  80, .20, 180, 16000, 1.0, .80, HALL]),
 ("Ascension",       [.75, 14, 1.0, .55, .00, 0, .10,  45, .10, 220, 18000, 1.0, .70, DOME]),
 ("Ether Pad",       [.85, 18, .60, .70, .10, 0, .05,  30, .30, 150, 12000, 1.0, .80, HALL]),
 ("Crystal Nave",    [.65,  8, .45, .25, .00, 0, .40,  35, .15, 160, 17000, 0.9, .80, BOX]),
 ("Gilded Air",      [.50,  5, .35, .40, .00, 0, .30,  15, .20, 200, 16000, 1.0, .85, BOX]),
 ("Psalm",           [.70,  7, .25, .30, .10, 0, .45,  40, .30, 100, 12000, 0.9, .80, DOME]),
 ("Morning Star",    [.60,  6, .55, .50, .00, 0, .20,  10, .10, 250, 20000, 1.0, .80, DOME]),
 ("Celestial Hall",  [.95, 11, .40, .35, .05, 0, .30,  70, .20, 120, 15000, 1.0, .80, HALL]),
 ("Feather Fall",    [.45,  4, .30, .65, .00, 0, .25,  20, .25, 180, 15000, 1.0, .85, BOX]),
 ("Harp Bloom",      [.55,  6, .75, .45, .00, 0, .15,  50, .10, 280, 18000, 1.0, .75, DOME]),
 ("Holy Tunnel",     [.70,  8, .45, .30, .00, 0, .55,  30, .15, 150, 16000, 0.8, .80, TUNNEL]),
 ("Lumen",           [.65,  9, .50, .40, .00, 0, .10,  25, .05, 300, 20000, 1.0, .80, HALL]),
 ("Choral Wash",     [.85, 13, .35, .75, .10, 0, .15,  55, .30, 120, 13000, 1.0, .80, HALL]),
 ("Prism Rise",      [.60, 10, .90, .35, .00, 0, .20,  35, .15, 350, 19000, 1.0, .70, DOME]),
 ("Eternal Hymn",    [1.0, 20, .55, .45, .05, 0, .10, 100, .20, 150, 15000, 1.0, .75, HALL]),
]

HAZY = [
 ("Tar Pit",         [.55,  6, .05, .60, .70, .70, .20, 15, .70,  30, 5000, 0.8, .85, BOX]),
 ("Smoke Room",      [.40,3.5, .00, .70, .50, .40, .35, 10, .60,  60, 7000, 0.9, .85, BOX]),
 ("Wet Basement",    [.35,2.5, .00, .40, .55, .60, .55,  5, .65,  40, 6000, 0.7, .90, BOX]),
 ("Velvet Fog",      [.60,  7, .10, .80, .45, .45, .15, 25, .55,  50, 8000, 1.0, .80, HALL]),
 ("Lo-Fi Haze",      [.45,  4, .05, .90, .60, .50, .25, 20, .60, 120, 4500, 0.6, .85, BOX]),
 ("Molasses",        [.70, 10, .00, .55, .75, .80, .10, 40, .75,  25, 4000, 0.9, .80, HALL]),
 ("Ember Glow",      [.50,  5, .20, .60, .40, .55, .25, 15, .50,  60, 9000, 1.0, .85, DOME]),
 ("Murk",            [.65,  8, .00, .65, .85, .70, .15, 30, .80,  20, 3500, 0.8, .80, BOX]),
 ("Opium Den",       [.55,  7, .15, .85, .55, .50, .30, 35, .60,  70, 6500, 1.0, .80, DOME]),
 ("Dusty Tape",      [.40,  3, .00, 1.0, .50, .40, .30, 10, .55, 150, 5000, 0.5, .85, BOX]),
 ("Swamp",           [.60,  6, .00, .75, .65, .85, .35, 20, .70,  30, 4500, 0.9, .80, TUNNEL]),
 ("Brown Note",      [.50,  5, .00, .50, .80, 1.0, .20, 10, .75,  20, 3000, 0.7, .80, BOX]),
 ("Late Night",      [.55,5.5, .10, .70, .45, .35, .25, 30, .55,  80, 8000, 1.0, .85, HALL]),
 ("Cellar Door",     [.30,  2, .00, .45, .60, .60, .70,  5, .65,  50, 6000, 0.6, .90, TUNNEL]),
 ("Warm Ash",        [.50,4.5, .15, .55, .50, .65, .20, 20, .60,  40, 7000, 0.9, .85, DOME]),
 ("Sludge Hall",     [.85, 12, .00, .60, .70, .75, .10, 50, .70,  30, 5000, 1.0, .75, HALL]),
 ("Bayou",           [.65,  8, .05, .80, .60, .70, .30, 25, .65,  35, 5500, 1.0, .80, TUNNEL]),
 ("Nicotine",        [.45,  4, .00, .65, .65, .45, .40, 15, .70,  90, 5000, 0.7, .85, BOX]),
 ("Faded Polaroid",  [.50,  6, .25, .95, .55, .40, .20, 30, .55, 100, 6000, 0.8, .80, DOME]),
 ("Deep Tar",        [.75, 15, .05, .70, .90, .90, .10, 45, .85,  20, 3000, 0.9, .75, HALL]),
]

CLOUDY = [
 ("Cumulus",         [.90, 10, .15, .35, .25, .20, .05,  60, .40,  80, 10000, 1.0, .80, HALL]),
 ("Stratosphere",    [1.0, 18, .30, .30, .20, .10, .00, 100, .30, 120, 12000, 1.0, .75, HALL]),
 ("Nimbus",          [.85,  9, .10, .45, .40, .35, .10,  50, .50,  60,  8000, 1.0, .80, DOME]),
 ("Sky Dome",        [.95, 12, .25, .30, .25, .15, .15,  70, .35, 100, 11000, 1.0, .80, DOME]),
 ("Endless Plain",   [1.0, 20, .20, .40, .30, .20, .00, 120, .40,  90,  9000, 1.0, .70, HALL]),
 ("Fog Bank",        [.80, 11, .00, .50, .45, .40, .05,  40, .55,  50,  7000, 1.0, .80, BOX]),
 ("Cloud Nine",      [.90, 14, .45, .35, .15, .10, .05,  80, .30, 150, 13000, 1.0, .75, DOME]),
 ("Thunderhead",     [1.0, 16, .05, .30, .50, .55, .10,  90, .55,  30,  6000, 1.0, .75, HALL]),
 ("Jet Stream",      [.85, 10, .20, .60, .25, .15, .05, 150, .35, 200, 12000, 1.0, .80, TUNNEL]),
 ("Overcast",        [.80,  8, .05, .30, .35, .30, .10,  45, .45,  70,  8500, 1.0, .85, BOX]),
 ("Drift",           [.90, 13, .25, .55, .30, .20, .00,  75, .40, 100, 10000, 1.0, .80, HALL]),
 ("Horizon",         [1.0, 17, .15, .25, .20, .15, .05, 130, .30, 120, 12000, 1.0, .75, HALL]),
 ("Altitude",        [.95, 15, .40, .40, .15, .05, .00, 110, .25, 180, 14000, 1.0, .75, DOME]),
 ("Mist Valley",     [.85, 12, .10, .45, .35, .30, .15,  60, .45,  60,  8000, 1.0, .80, BOX]),
 ("Weather Front",   [.90,  9, .05, .65, .40, .35, .10,  55, .50,  50,  7500, 1.0, .80, TUNNEL]),
 ("Monsoon",         [1.0, 14, .00, .50, .45, .50, .20,  40, .55,  40,  7000, 1.0, .75, HALL]),
 ("Vapor Trail",     [.80, 11, .35, .50, .20, .10, .05, 140, .30, 220, 13000, 1.0, .75, TUNNEL]),
 ("Sea of Clouds",   [1.0, 19, .20, .35, .25, .20, .00,  90, .35,  90, 10000, 1.0, .70, DOME]),
 ("Silver Lining",   [.85, 10, .55, .35, .10, .05, .05,  65, .25, 160, 15000, 1.0, .80, DOME]),
 ("Infinite Sky",    [1.0, 20, .35, .30, .20, .10, .00, 150, .30, 110, 12000, 1.0, .70, HALL]),
]

# Wonders of the World: monumental stone. Strong early reflections (Raum), long distances
# (pre-delay), little movement in the tail.
WONDERS = [
 ("Great Pyramid",      [.55,  6, .00, .05, .35, .45, .80,  15, .35,  40,  9000, 0.8, .80, BOX]),
 ("Taj Mahal",          [1.0, 20, .15, .10, .10, .10, .40,  60, .20,  80, 14000, 1.0, .75, DOME]),
 ("Hagia Sophia",       [.95, 11, .20, .15, .20, .15, .45,  50, .30,  60, 12000, 1.0, .80, DOME]),
 ("Colosseum",          [.90,2.5, .00, .10, .15, .10, .90,  30, .40, 100, 14000, 1.0, .85, HALL]),
 ("Great Wall",         [1.0,  7, .05, .15, .25, .10, .85, 180, .35, 120, 11000, 1.0, .80, TUNNEL]),
 ("Petra Siq",          [.70,  5, .00, .10, .30, .25, 1.0,  40, .40,  80, 10000, 0.9, .80, TUNNEL]),
 ("Chichen Itza",       [.35,  3, .20, .00, .00, .00, 1.0,  20, .10, 400, 18000, 0.9, .80, TUNNEL]),
 ("Machu Picchu",       [.80,  4, .10, .20, .10, .00, .60,  90, .25, 200, 15000, 1.0, .80, HALL]),
 ("Stonehenge",         [.60,1.8, .00, .10, .10, .00, .95,  10, .30, 150, 16000, 1.0, .85, BOX]),
 ("Angkor Wat",         [.90,  9, .10, .35, .35, .35, .50,  45, .45,  50,  9000, 1.0, .80, HALL]),
 ("Christ the Redeemer",[.85,  8, .50, .30, .00, .00, .20,  80, .15, 250, 18000, 1.0, .75, DOME]),
 ("Hanging Gardens",    [.70,  6, .25, .60, .20, .20, .30,  35, .35, 120, 13000, 1.0, .80, HALL]),
 ("Lighthouse of Alexandria", [.85, 8, .15, .20, .20, .20, .60, 70, .30, 90, 12000, 0.8, .80, TUNNEL]),
 ("Temple of Artemis",  [.80,  7, .30, .20, .05, .00, .55,  40, .20, 150, 16000, 1.0, .80, HALL]),
 ("Colossus of Rhodes", [.50,  5, .10, .00, .00, .00, .70,  25, .05, 300, 20000, 0.9, .75, BOX]),
 ("Mausoleum",          [.60,  7, .00, .10, .60, .50, .65,  20, .55,  40,  6000, 0.8, .80, BOX]),
 ("Grand Canyon",       [1.0, 12, .05, .15, .20, .15, .80, 220, .30,  60, 11000, 1.0, .75, HALL]),
 ("Victoria Falls",     [.95, 10, .10, .70, .30, .30, .20,  30, .40,  80,  9000, 1.0, .75, HALL]),
 ("Northern Lights",    [1.0, 18, .80, .50, .00, .00, .05, 100, .15, 300, 18000, 1.0, .70, DOME]),
 ("Mount Everest",      [1.0, 15, .30, .10, .05, .00, .40, 160, .20, 250, 17000, 1.0, .75, HALL]),
]

# Deepest Point of the Ocean: vast, crushing, almost no highs, slow currents
OCEAN = [
 ("Challenger Deep",    [1.0, 16, .00, .25, .85, .65, .10,  80, .60,  25, 2800, 1.0, .80, TUNNEL]),
 ("Mariana Trench",     [.95, 14, .00, .30, .80, .60, .25, 120, .55,  25, 3200, 1.0, .80, TUNNEL]),
 ("Hadal Zone",         [.90, 18, .00, .20, .90, .70, .05,  60, .65,  20, 2200, 1.0, .78, SH["Hyperbolic Space"]]),
 ("Abyssal Plain",      [1.0, 12, .00, .15, .75, .50, .15, 150, .50,  30, 3500, 1.0, .80, HALL]),
 ("Pressure",           [.60,  6, .00, .10, .85, .80, .40,  20, .70,  20, 2000, 0.7, .85, BOX]),
 ("Whale Song",         [.95, 15, .20, .45, .60, .40, .10,  90, .40,  40, 5000, 1.0, .75, SH["Whispering Gallery"]]),
 ("Sonar Ping",         [.80,  9, .00, .05, .55, .30, .70, 200, .35,  60, 6000, 1.0, .80, SH["Sphere"]]),
 ("Bioluminescence",    [.85, 13, .45, .50, .50, .20, .10,  70, .30,  50, 7000, 1.0, .75, SH["Dodecahedron"]]),
 ("Black Smoker",       [.70,  8, .00, .40, .85, .85, .30,  30, .70,  20, 2500, 0.9, .80, SH["Cylinder"]]),
 ("Anglerfish",         [.65,  7, .15, .35, .80, .55, .20,  40, .60,  30, 3000, 0.8, .80, SH["Klein Bottle"]]),
 ("Sunken Cathedral",   [1.0, 17, .10, .25, .65, .45, .35, 100, .45,  25, 4500, 1.0, .78, DOME]),
 ("Midnight Zone",      [.90, 11, .00, .30, .90, .60, .10,  60, .65,  20, 2400, 1.0, .80, HALL]),
 ("Kraken",             [.85, 10, .00, .60, .80, .90, .25,  50, .70,  20, 2600, 1.0, .80, SH["Torus"]]),
 ("Shipwreck",          [.70,  9, .00, .20, .70, .60, .55,  35, .60,  30, 3200, 0.9, .80, BOX]),
 ("Cold Seep",          [.75, 12, .05, .15, .75, .45, .15,  45, .55,  40, 3000, 1.0, .80, SH["Menger Sponge"]]),
 ("Bathyscaphe",        [.45,  4, .00, .10, .70, .55, .75,  10, .60,  50, 3500, 0.6, .85, SH["Sphere"]]),
 ("Marine Snow",        [.90, 14, .30, .40, .70, .30, .05, 110, .45,  60, 5500, 1.0, .75, SH["Koch Snowflake"]]),
 ("Tectonic",           [1.0, 20, .00, .10, .95, 1.0, .20, 250, .75,  20, 1500, 1.0, .75, TUNNEL]),
 ("Undertow",           [.80, 10, .00, .80, .80, .60, .15,  40, .60,  25, 2800, 1.0, .80, SH["Mobius Strip"]]),
 ("10,935 Metres",      [1.0, 20, .05, .25, 1.0, .80, .10, 180, .80,  20, 1800, 1.0, .75, SH["Hyperbolic Space"]]),
]

# Melancholic Night of January (M/N/O/J): cold, clear, wavering, sparse reflections off snow and empty streets
MNOJ = [
 ("Frost Window",       [.60,  6, .15, .35, .40, .10, .30,  40, .30, 150,  8000, 1.0, .80, SH["Sphere"]]),
 ("Empty Streetlight",  [.70,  8, .10, .40, .45, .15, .40,  60, .35, 120,  7000, 1.0, .80, HALL]),
 ("Snowfall",           [.85, 11, .25, .45, .35, .05, .10,  70, .25, 200,  9000, 1.0, .78, SH["Sphere"]]),
 ("Black Ice",          [.55,  5, .05, .20, .30, .00, .60,  20, .15, 250, 12000, 0.9, .80, SH["Tetrahedron"]]),
 ("3 AM",               [.65,  9, .00, .55, .55, .20, .25,  50, .45, 100,  6000, 1.0, .80, BOX]),
 ("Old Letters",        [.50,  6, .05, .60, .60, .25, .30,  35, .50,  90,  5500, 0.8, .82, BOX]),
 ("Frozen Lake",        [.95, 14, .20, .25, .35, .05, .15, 120, .20, 180, 10000, 1.0, .75, HALL]),
 ("Last Train",         [.80,  7, .05, .30, .45, .15, .55,  90, .35, 120,  8000, 1.0, .80, TUNNEL]),
 ("Breath Fog",         [.60,  7, .10, .70, .50, .10, .20,  30, .40, 140,  7000, 1.0, .80, DOME]),
 ("Cold Radiator",      [.40,3.5, .00, .40, .55, .35, .50,  10, .55,  80,  6000, 0.7, .85, SH["Cylinder"]]),
 ("Moon on Snow",       [.85, 12, .40, .35, .25, .00, .10,  80, .20, 220, 12000, 1.0, .75, DOME]),
 ("Lonely Piano",       [.70,  8, .10, .30, .40, .10, .35,  45, .35, 130,  8500, 0.9, .80, HALL]),
 ("Long Night",         [1.0, 18, .15, .40, .50, .15, .05, 150, .35, 120,  7000, 1.0, .75, HALL]),
 ("Window Seat",        [.45,  4, .05, .45, .50, .20, .45,  15, .45, 150,  7000, 0.8, .85, BOX]),
 ("Silent Avenue",      [.90, 10, .05, .30, .45, .10, .60, 180, .35, 150,  8000, 1.0, .78, TUNNEL]),
 ("Ice Crystals",       [.65,  9, .60, .40, .20, .00, .15,  40, .10, 300, 14000, 1.0, .75, SH["Koch Snowflake"]]),
 ("Blue Hour",          [.75,  9, .20, .50, .40, .10, .25,  55, .30, 160,  9000, 1.0, .80, SH["Whispering Gallery"]]),
 ("Insomnia",           [.60,  8, .10, .85, .55, .20, .20,  35, .45, 110,  6500, 1.0, .80, SH["Mobius Strip"]]),
 ("Unanswered",         [.80, 13, .25, .45, .50, .15, .10, 100, .40, 140,  7500, 1.0, .78, SH["Spiral Staircase"]]),
 ("Thaw",               [.70, 10, .30, .35, .30, .05, .20,  60, .25, 180, 10000, 1.0, .80, SH["Golden Spiral"]]),
]

MODES = [("Angelic", "angelic", ANGELIC), ("Hazy", "hazy", HAZY), ("Cloudy", "cloudy", CLOUDY),
         ("Wonders", "wonders", WONDERS), ("Deep Ocean", "ocean", OCEAN), ("M/N/O/J", "mnoj", MNOJ)]
CATEGORY_NAMES = ["ANGELIC", "HAZY", "CLOUDY", "WONDERS OF THE WORLD", "DEEPEST POINT OF THE OCEAN",
                  "MELANCHOLIC NIGHT OF JANUARY", "EXPERIMENTAL"]
NE = len(MODES)

def P(lst, name):  # copy of a mode preset's values
    return list(dict(lst)[name])

def mod(v, **kw):
    v = list(v)
    for k, x in kw.items():
        v[F.index(k)] = x
    return v

# Experimental: full state of all six reverbs.
# e  = [Angelic, Hazy, Cloudy, Wonders, Deep Ocean, M/N/O/J],  on = the six On switches,
# blend = (on, x, y) on the pad, where the reverbs sit on a hexagon's corners:
#   Angelic (.5, 0) top, Cloudy (.93, .25), Wonders (.93, .75), Deep Ocean (.5, 1) bottom, M/N/O/J (.07, .75), Hazy (.07, .25)
#   the centre (.5, .5) plays all six equally
EXPERIMENTAL = [
 ("Black Hole", dict(
    e=[mod(P(ANGELIC,"Eternal Hymn"), dark=.6, shimmer=.3), P(HAZY,"Deep Tar"), P(CLOUDY,"Infinite Sky"),
       mod(P(WONDERS,"Mausoleum"), decay=20, dark=.8), mod(P(OCEAN,"Challenger Deep"), decay=20), P(MNOJ,"Long Night")],
    on=[1,1,1,1,1,1], blend=(1, .5, .5), mix=.65)),
 ("Tar Angel", dict(
    e=[P(ANGELIC,"Seraph"), P(HAZY,"Tar Pit"), P(CLOUDY,"Cumulus"), P(WONDERS,"Great Pyramid"),
       P(OCEAN,"Pressure"), P(MNOJ,"3 AM")],
    on=[1,1,0,0,0,0], blend=(1, .283, .125), mix=.45)),   # halfway between Angelic and Hazy
 ("Metal Tunnel", dict(
    e=[mod(P(ANGELIC,"Holy Tunnel"), size=.25, decay=3, shimmer=0, mod=0, damping=0, raum=1, lowcut=200, highcut=20000),
       P(HAZY,"Cellar Door"), P(CLOUDY,"Overcast"), P(WONDERS,"Colossus of Rhodes"), P(OCEAN,"Shipwreck"), P(MNOJ,"Black Ice")],
    on=[1,0,0,0,0,0], blend=(0, .5, .5), mix=.40)),
 ("Underwater", dict(
    e=[P(ANGELIC,"Feather Fall"),
       mod(P(HAZY,"Swamp"), dark=1, mud=.8, mod=1, highcut=1500, damping=.9, decay=7, size=.7),
       P(CLOUDY,"Fog Bank"), P(WONDERS,"Victoria Falls"), mod(P(OCEAN,"Whale Song"), mod=.8), P(MNOJ,"Breath Fog")],
    on=[0,1,0,0,1,0], blend=(0, .5, .5), mix=.55)),
 ("Shimmer Storm", dict(
    e=[mod(P(ANGELIC,"Ascension"), mod=.8), mod(P(HAZY,"Ember Glow"), shimmer=1, mod=.8, dark=.2),
       mod(P(CLOUDY,"Cloud Nine"), shimmer=1, mod=.8), mod(P(WONDERS,"Northern Lights"), mod=.8),
       mod(P(OCEAN,"Bioluminescence"), shimmer=1, mod=.8), mod(P(MNOJ,"Ice Crystals"), shimmer=1, mod=.8)],
    on=[1,1,1,1,1,1], blend=(0, .5, .5), mix=.50)),
 ("Dream Collapse", dict(
    e=[P(ANGELIC,"Ether Pad"), mod(P(HAZY,"Smoke Room"), mod=1), mod(P(CLOUDY,"Drift"), mod=.9, decay=18),
       P(WONDERS,"Hanging Gardens"), P(OCEAN,"Undertow"), P(MNOJ,"Insomnia")],
    on=[1,1,1,1,1,1], blend=(1, .80, .38), mix=.50)),   # mostly Cloudy, leaning towards Wonders
 ("Ghost Hall", dict(
    e=[mod(P(ANGELIC,"Cathedral Light"), pre=250, lowcut=600, raum=.8), P(HAZY,"Velvet Fog"),
       mod(P(CLOUDY,"Horizon"), pre=250, lowcut=600, raum=.8), mod(P(WONDERS,"Hagia Sophia"), pre=250, lowcut=600),
       P(OCEAN,"Sunken Cathedral"), mod(P(MNOJ,"Silent Avenue"), pre=250, lowcut=600)],
    on=[1,0,1,0,0,1], blend=(0, .5, .5), mix=.40)),
 ("Binary Rain", dict(
    e=[mod(P(ANGELIC,"Holy Tunnel"), size=0, decay=1.5, raum=1, shimmer=.5, pre=0),
       mod(P(HAZY,"Cellar Door"), size=.1, decay=1.2, raum=1, pre=0),
       P(CLOUDY,"Jet Stream"), mod(P(WONDERS,"Chichen Itza"), size=0, decay=1.5), P(OCEAN,"Sonar Ping"), P(MNOJ,"Black Ice")],
    on=[1,1,0,1,0,0], blend=(0, .5, .5), mix=.35)),
 ("Event Horizon", dict(
    e=[mod(P(ANGELIC,"Heaven's Gate"), decay=20, dark=.4), mod(P(HAZY,"Sludge Hall"), decay=20, size=1),
       mod(P(CLOUDY,"Stratosphere"), decay=20, dark=.4), P(WONDERS,"Taj Mahal"),
       P(OCEAN,"Tectonic"), mod(P(MNOJ,"Long Night"), decay=20)],
    on=[1,1,1,1,1,1], blend=(1, .5, .5), mix=.70)),
 ("Glacier", dict(
    e=[P(ANGELIC,"Lumen"), P(HAZY,"Late Night"),
       mod(P(CLOUDY,"Sky Dome"), decay=20, mod=0, damping=0, shimmer=.6, dark=0, mud=0, highcut=20000),
       P(WONDERS,"Mount Everest"), P(OCEAN,"Cold Seep"), P(MNOJ,"Frozen Lake")],
    on=[0,0,1,0,0,1], blend=(0, .5, .5), mix=.50)),
]

RANGES = dict(size=(0,1), decay=(.2,20), shimmer=(0,1), mod=(0,1), dark=(0,1), mud=(0,1), raum=(0,1),
              pre=(0,250), damping=(0,1), lowcut=(20,1000), highcut=(1000,20000), width=(0,1), level=(0,1), shape=(0,len(_sm.SHAPES)-1))

def check():
    errs = []
    for mode, _, lst in MODES:
        if len(lst) != 20: errs.append(f"{mode} has {len(lst)} presets")
        names = [n for n, _ in lst]
        if len(set(names)) != len(names): errs.append(f"{mode} duplicate names")
        for n, v in lst:
            if len(v) != 14: errs.append(f"{mode}/{n} has {len(v)} values")
            for k, x in zip(F, v):
                lo, hi = RANGES[k]
                if not (lo <= x <= hi): errs.append(f"{mode}/{n}: {k}={x} outside {lo}..{hi}")
    if len(EXPERIMENTAL) != 10: errs.append(f"experimental has {len(EXPERIMENTAL)}")
    for n, d in EXPERIMENTAL:
        for v in d['e']:
            for k, x in zip(F, v):
                lo, hi = RANGES[k]
                if not (lo <= x <= hi): errs.append(f"Exp/{n}: {k}={x} outside {lo}..{hi}")
        if not (0 <= d['mix'] <= 1): errs.append(f"Exp/{n} mix")
        if len(d['e']) != NE or len(d['on']) != NE: errs.append(f"Exp/{n} needs {NE} reverbs")
        if not any(d['on']) and not d['blend'][0]: errs.append(f"Exp/{n} plays nothing")
        b = d['blend']
        if not (0 <= b[1] <= 1 and 0 <= b[2] <= 1): errs.append(f"Exp/{n} blend outside the pad")
    return errs

def fnum(x):
    s = repr(float(x))
    return s + "f"

def gen_cpp():
    L = []
    L.append("#pragma once")
    L.append("// TAR PIT presets: 20 per reverb (Angelic, Hazy, Cloudy, Wonders of the World, Deepest Point of the Ocean,"
         "\n// Melancholic Night of January) + 10 experimental.")
    L.append("// Generated from presets.py - edit there and regenerate so the plugin and the preview stay in sync.")
    L.append("#include <juce_audio_processors/juce_audio_processors.h>")
    L.append("")
    L.append("namespace TarPresets")
    L.append("{")
    L.append("    // size, decay(s), shimmer, modulation, darkness, mud, raum, predelay(ms), damping, lowcut(Hz), highcut(Hz), width, level, shape")
    L.append("    struct EngineValues { float v[13]; int shape; };")
    L.append("    struct ModePreset   { const char* name; EngineValues e; };")
    L.append(f"    constexpr int numEngines = {NE};")
    L.append("    struct FullPreset   { const char* name; EngineValues e[numEngines]; bool on[numEngines]; bool blendOn; float blendX, blendY, mix; };")
    L.append("")
    L.append("    // parameter id suffixes, in the same order as EngineValues::v")
    L.append('    inline const char* const paramKeys[13] = { "size", "decay", "shimmer", "modulation", "darkness", "mud", "raum",')
    L.append('                                               "predelay", "damping", "lowcut", "highcut", "width", "level" };')
    L.append('    inline const char* const prefixes[numEngines] = { "a", "h", "c", "w", "d", "m" };')
    L.append('    inline const char* const categoryNames[numEngines + 1] = { ' + ", ".join('"%s"' % c for c in CATEGORY_NAMES) + ' };')
    L.append("")
    def ev(v):
        nums = ", ".join(fnum(x) for x in v[:13])
        return "{ { " + nums + " }, " + str(int(v[13])) + " }"
    for _, cname, lst in MODES:
        L.append(f"    inline const ModePreset {cname}[20] =")
        L.append("    {")
        for i, (n, v) in enumerate(lst):
            nm = n.replace('"', '\\"')
            L.append(f'        {{ "{nm}", {ev(v)} }}' + ("," if i < 19 else ""))
        L.append("    };")
        L.append("")
    L.append("    inline const FullPreset experimental[10] =")
    L.append("    {")
    for i, (n, d) in enumerate(EXPERIMENTAL):
        nm = n.replace('"', '\\"')
        es = ", ".join(ev(v) for v in d['e'])
        on = ", ".join("true" if x else "false" for x in d['on'])
        b = d['blend']
        L.append(f'        {{ "{nm}", {{ {es} }},')
        L.append(f'          {{ {on} }}, {"true" if b[0] else "false"}, {fnum(b[1])}, {fnum(b[2])}, {fnum(d["mix"])} }}' + ("," if i < 9 else ""))
    L.append("    };")
    L.append("")
    L.append("    inline const ModePreset* const modeTables[numEngines] = { " + ", ".join(m[1] for m in MODES) + " };")
    L.append("")
    L.append("    constexpr int numPerMode = 20;")
    L.append("    constexpr int numExperimental = 10;")
    L.append(f"    constexpr int numPresets = numEngines * numPerMode + numExperimental;   // {NE * 20 + 10}")
    L.append("")
    L.append(f"    // index 0..{NE * 20 + 9} -> category 0..{NE} (" + ", ".join(m[0] for m in MODES) + ", Experimental)")
    L.append("    inline int categoryOf (int index) { return juce::jlimit (0, numEngines, index / numPerMode); }")
    L.append("")
    L.append("    inline juce::String nameOf (int index)")
    L.append("    {")
    L.append("        if (index < 0 || index >= numPresets) return {};")
    L.append("        const int cat = categoryOf (index), i = index - cat * numPerMode;")
    L.append("        if (cat < numEngines) return modeTables[cat][i].name;")
    L.append("        return experimental[i].name;")
    L.append("    }")
    L.append("")
    L.append("    namespace detail")
    L.append("    {")
    L.append("        inline void set (juce::AudioProcessorValueTreeState& s, const juce::String& id, float value)")
    L.append("        {")
    L.append("            if (auto* p = s.getParameter (id))")
    L.append("            {")
    L.append("                p->beginChangeGesture();")
    L.append("                p->setValueNotifyingHost (p->convertTo0to1 (value));")
    L.append("                p->endChangeGesture();")
    L.append("            }")
    L.append("        }")
    L.append("")
    L.append("        inline void setEngine (juce::AudioProcessorValueTreeState& s, int engine, const EngineValues& e)")
    L.append("        {")
    L.append("            const juce::String pre = juce::String (prefixes[engine]) + \"_\";")
    L.append("            for (int k = 0; k < 13; ++k)")
    L.append("                set (s, pre + paramKeys[k], e.v[k]);")
    L.append("            set (s, pre + \"shape\", (float) e.shape);")
    L.append("            set (s, pre + \"hold\", 0.0f);   // a preset never starts frozen")
    L.append("        }")
    L.append("    }")
    L.append("")
    L.append("    // Call on the message thread. A reverb preset sets that reverb and plays it on its own")
    L.append("    // (the others keep their settings but are switched off, Blend off);")
    L.append("    // experimental presets set all six reverbs, Blend and Mix.")
    L.append("    inline void apply (juce::AudioProcessorValueTreeState& s, int index)")
    L.append("    {")
    L.append("        if (index < 0 || index >= numPresets) return;")
    L.append("        const int cat = categoryOf (index), i = index - cat * numPerMode;")
    L.append("")
    L.append("        if (cat < numEngines)")
    L.append("        {")
    L.append("            const ModePreset& p = modeTables[cat][i];")
    L.append("            detail::setEngine (s, cat, p.e);")
    L.append("            for (int e = 0; e < numEngines; ++e)   // play this reverb on its own, as the preset was designed")
    L.append("                detail::set (s, juce::String (prefixes[e]) + \"_on\", e == cat ? 1.0f : 0.0f);")
    L.append("            detail::set (s, \"blend\", 0.0f);")
    L.append("        }")
    L.append("        else")
    L.append("        {")
    L.append("            const FullPreset& p = experimental[i];")
    L.append("            for (int e = 0; e < numEngines; ++e)")
    L.append("            {")
    L.append("                detail::setEngine (s, e, p.e[e]);")
    L.append("                detail::set (s, juce::String (prefixes[e]) + \"_on\", p.on[e] ? 1.0f : 0.0f);")
    L.append("            }")
    L.append("            detail::set (s, \"blend_x\", p.blendX);")
    L.append("            detail::set (s, \"blend_y\", p.blendY);")
    L.append("            detail::set (s, \"blend\", p.blendOn ? 1.0f : 0.0f);")
    L.append("            detail::set (s, \"mix\", p.mix);")
    L.append("        }")
    L.append("")
    L.append("        s.state.setProperty (\"presetIndex\", index, nullptr);   // remembered with the session")
    L.append("    }")
    L.append("}")
    return "\n".join(L) + "\n"

def gen_js():
    modes = []
    for _, _, lst in MODES:
        modes.append([[n, v] for n, v in lst])
    exp = [[n, d['e'], d['on'], list(d['blend']), d['mix']] for n, d in EXPERIMENTAL]
    return "const PRESETS=" + json.dumps({"modes": modes, "exp": exp}, separators=(',', ':')) + ";"

if __name__ == "__main__":
    errs = check()
    if errs:
        print("\n".join(errs)); sys.exit(1)
    open(sys.argv[1], "w").write(gen_cpp())
    open(sys.argv[2], "w").write(gen_js())
    print(f"ok: {NE * 20} mode presets + 10 experimental")
