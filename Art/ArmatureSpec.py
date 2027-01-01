"""Permanent visual ledger for the second and third banks of hand weapons.

Each row is a family. All twelve blueprints have their own silhouette,
including a different edge, span or part count within a finish group.
"""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'Source'/'Flux'
LIVE=ROOT if (ROOT/'Flux.uproject').is_file() else ROOT.parents[2]
if LIVE!=ROOT:sys.path.append(str(LIVE/'Art'))
MODELS=ROOT/'Content'/'Models'
CARDS=ROOT/'Content'/'Portraits'
CHECK=ROOT/'Saved'/'ArmatureChecks' if ROOT==LIVE else ROOT/'QA'/'Study'
FIRST=144
COUNT=216
FAMILIES=(
    ('Gale','Gale fan','Fan','Crosswind   /   +25% damage after the first foe in a swing.'),
    ('Shears','Seam shears','Shears','Pinch   /   +29% to the first foe on the second swing.'),
    ('Auger','Keel auger','Auger','Bore   /   +36% to armor or bosses beyond 2 m.'),
    ('Flail','Anchor flail','Flail','Ballast   /   Heavy strikes stagger for 0.38 s longer.'),
    ('Tonfa','Rift tonfa','Tonfa','Short turn   /   Heavy hits cut dodge recovery by 1.25 s.'),
    ('Coral','Coral saw','Saw','Back teeth   /   +28% damage to already staggered foes.'),
    ('Trident','Spire trident','Trident','Three points   /   Hit 3 foes to grant a 10% shield.'),
    ('Claw','Iron claw','Claw','Lock on   /   +31% inside 1.6 m on wounded foes below 60%.'),
    ('Chime','Bell staff','Bell','Overtone   /   Each extra foe restores 4 mana, up to 16.'),
    ('Starpick','Star pick','Pick','Flint   /   Heavy hits on armor or bosses gain 23 crit points.'),
    ('Vise','Pearl vise','Vise','Press   /   Hit a single foe to advance pet recovery by 1 s.'),
    ('Foil','Compass rapier','Rapier','Measure   /   Critical hits hasten reload by 0.8 s.'),
    ('Shunt', 'Impact shunt', 'Shunt', 'Full bore   /   First heavy hits deal +32% within 1.9 m.'),
    ('Harrow', 'Tide harrow', 'Harrow', 'Bycatch   /   Hitting three foes cuts Nova recovery by 1.8 s.'),
    ('Gaff', 'Signal gaff', 'Gaff', 'Landfall   /   First hit of a combo deals +28% beyond 2.7 m.'),
    ('Orrery', 'Tether orrery', 'Orrery', 'Gravity   /   A critical hit cuts both spell timers by 0.65 s.'),
    ('Rotor', 'Skate rotor', 'Rotor', 'Runout   /   Each foe past the first grants 0.45 s off dash.'),
    ('Reaper', 'Pocket scythe', 'Scythe', 'First frost   /   +23% damage to foes above 75% health.'))
# Power, attack interval (ms), reach (cm), half arc (degrees), targets, stagger (ms).
RATINGS=(
    (90,347,246,77,5,193), (129,437,281,38,2,276),
    (173,597,329,25,2,357), (197,717,348,66,4,426),
    (78,304,217,43,2,384), (122,461,243,61,3,307),
    (154,548,386,32,3,249), (86,291,209,47,2,198),
    (147,574,293,64,5,468), (197,661,278,42,2,573),
    (146,478,226,35,1,478), (102,354,324,19,2,204),
(207,672,223,32,2,530),
(141,553,301,73,5,285),
(126,438,378,26,2,244),
(152,577,272,58,4,326),
(83,316,205,62,3,187),
(171,624,317,76,4,332))
NAMES=(
    ('Paper Kestrel','Rice Wind','Willow Screen','Open Court','Feather Ink','Mica Breeze',
     'Noonday Veil','Seven Rivers','Cobalt Cyclone','Crown of Plumes','The Storm Unfolds','A Sky of Knives'),
    ('Canvas Snip','Cuff Cutter','Silk Seam','Seamstress','Reef Tailor','Calico Twins',
     'Torn Pennant','Dividing Line','Cutwater Pact','Parted Sea','Split Eternity','End of the Thread'),
    ('Borer Bee','Iron Flute','Spiral Root','Tunnel Rose','Deep Screw','Well Drinker',
     'Helix Wake','Slate Heart','Diver Below','Bedrock Bloom','Hollow Continent','Core of the Ocean'),
    ('Loose Link','Moored Star','Bow Chain','Round Shot','Black Mooring','Foundry Plum',
     'Prison Moon','Sunk Weight','Hill of Iron','Seaquake','Chain of Command','Last Orbit'),
    ('Cross Guard','Short Spoke','Pivot Bell','Jetty Watch','Hook Turn','Blue Return',
     'Midnight Patrol','Passing Gate','Red Disciple','Cyclone Handle','Axis of Mercy','Still at the Center'),
    ('Rust Tooth','Shell Knife','Ragged Bay','Fringe Reef','Salt Cutter','Copper Jaw',
     'Fossil Disc','Garnet Eel','Spiral Shark','Tide Thresher','Rose of Fangs','The Hungry Atoll'),
    ('Marsh Fork','Silt Crown','Pilchard','Three Folds','Breaker Crest','High Watermark',
     'Pearl of the North','Sky Tines','Harbor Regent','Towers of Salt','A Crown for Waves','The Sea Remembers'),
    ('Latchkey','Copper Talon','Pincer Cat','Palm Lynx','Silent Panther','Mountain Paw',
     'Smoke Tines','Hand of Ash','Brass Wyvern','Wingless Hawk','Starved for Steel','Grip of the Eclipse'),
    ('Signal Chime','Even Watch','Copper Matins','Beacon Bell','Gate Peal','Low Vespers',
     'Quiet Abbey','Thirteen Bells','Orb of Bronze','Vigil of Stars','Call the Horizon','One Last Morning'),
    ('Rock Finch','Shale Point','Frost Mine','Meteor Chip','Copper Quarry','Cinder Spire',
     'Gem Cutter','Boulder Beak','Orbit Splinter','Comet Spur','Iron Avalanche','Atlas in Pieces'),
    ('Tide Tongs','Oyster Tong','Clamp Shell','Dockside Grip','Pressure Test','Deep Pliers',
     'Bright Mandible','Giant Oyster','Tectonic Kiss','Crystal Custody','Bite the Moon','Sea Under Glass'),
    ('Map Needle','Sight Line','Cardinal Pin','Wander Light','East Passage','Compass Rose',
     'North by Silver','Longitude','Duel at Dusk','The Morning Star','Cut the Meridian','A Point Beyond'),
    ('Valve Seat', 'Primer Iron', 'Pressure Mate', 'Back Boiler', 'Iron Artery', 'Kettle Fist', 'Red Compressor', 'Driving Wheel', 'Fifty Bar', 'Column of Steam', 'Under the Hammer', 'Pulse of the Earth'),
    ('Oar Comb', 'Gravel Rasp', 'Old Furrow', 'Runnel Fork', 'Gull Collector', 'Three Men Adrift', 'Reef Planter', 'Silver Furrow', 'Empress of Kelp', 'Wheat of the Deep', 'Six Rows of Salt', 'A Field of Stars'),
    ('Lamp Lifter', 'Crooked Quay', 'Mail Catcher', 'String of Pearls', 'A Tall Order', 'Pick the Flag', 'Rescue Pole', 'Lighthouse Key', 'Royal Derrick', 'The Last Ferry', 'Lost and Landed', 'Heave the Horizon'),
    ('Paper Moon', 'Apogee Tin', 'Axial Tilt', 'Almanac Day', 'Copper Equinox', 'Dance of Two', 'Small Satellite', 'Venus at Dawn', 'Blue Perihelion', 'Eclipse Machine', 'Music of Spheres', 'Celestial Prison'),
    ('Skate Key', 'Slip Bearing', 'Low Turbine', 'Whisker Kite', 'Pinwheel Dance', 'Ice Dancer', 'Mercury Wings', 'Tiger Spinner', 'Wind Rose Red', 'Lacquer Hurricane', 'Rolling Paradise', 'Tempest in Amber'),
    ('Reed Keeper', 'Corn Moon', 'Cane Crook', 'Haymaker Green', 'Folded Solstice', 'Cut the Reeds', 'Barley Halo', 'Reaping Season', 'October Crown', 'Scarf of Winter', 'Midnight Harvest', 'The Longest Night'))
assert len(NAMES)==len(RATINGS)==len(FAMILIES)==18
assert all(len(row)==12 for row in NAMES)
assert len({name for row in NAMES for name in row})==COUNT
assert max(len(name) for row in NAMES for name in row)<=22
assert max(len(f[-1]) for f in FAMILIES)<=68
def title(i):return NAMES[i//12][i%12]
def owner(i):return FAMILIES[i//12][0]
def finished(i):return f'armature{i+FIRST}'
def frame(i):return f'armbody{i+FIRST}'
def link(i,j):return f'armjoint{i+FIRST}_{j}'
def card(i):return f'Tackle{i+FIRST}.png'
