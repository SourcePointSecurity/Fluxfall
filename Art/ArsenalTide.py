"""Two expedition workshops. Each row is a permanent save identity.

The Ropewalk builds shot channels around a tensioned hauling drum. Icehouse
uses split crystalline escapements and short, bright, brittle mechanisms.
"""
DATA="""
# Ropewalk
Gantline    Rifle    0 Hitch 156 Weft   Chain   Cage    126 28 1 154d5a e3bd7a 76ffe7
Lanyard     Sidearm  1 Tack   34 Bore   Quick   Fin     226 12 1 82442e e6c9a1 ffd473
Hawser      Heavy    3 Haul   87 Weft   Blast   Piston  168 38 1 25385e cf8b49 91e9ff
Marline     Marksman 2 Reef   52 Weft   Pierce  Spire   623  7 1 77373a d1b37f ff9c86
Rigger      SMG      0 Tack   23 Braid  Chain   Talon    74 31 3 165c63 c98654 98ffc1
Bowline     Bow      2 Hitch 198 Vault  Needle  Wreath  693  6 1 433b63 fbd577 fcbdff
Splice      Shotgun  3 Reef   42 Weft   Stagger Crook   574  8 7 3c7060 d7ad5a c0ff7e
Ratline     Energy   0 Haul   71 Weft   Surge   Iris    176 19 1 245064 cccfc0 67f7ff
Halyard     Launcher 3 Hitch 224 Seed   Blast   Palm    756  6 1 6b2a31 c39876 ff904e
Carrick     Oddity   1 Haul   64 Hook   Return  Gong    312 11 3 203a57 d0a15b 85ceff
Bower       Sidearm  1 Reef   38 Bank   Scorch  Lyre    254 10 1 19725d d69b5f ffac67
Shackle     Shotgun  3 Tack   36 Skip   Freeze  Piston  482  9 5 473959 c4cde2 85d7ff
Deadeye     Marksman 2 Hitch 186 Bore   Execute Spire   706  6 1 1e4351 d3bf98 8ffff0
Clipper     SMG      0 Reef   26 Weft   Quick   Fin      69 35 1 a24c3b e2d6a5 fff679
Bobstay     Heavy    3 Haul   97 Bank   Pierce  Cage    156 44 1 3c464e b89458 ffae82
Flemish     Rifle    0 Tack   31 Weft   Needle  Wreath  145 24 1 265080 bfd4c1 8ffffb
Sailmaker   Bow      2 Hitch 214 Weft   Freeze  Lyre    667  5 3 625155 f7ebc4 dcfbff
# Icehouse
Rimeguard   Rifle    0 Glide  27 Facet  Freeze  Iris    131 24 1 375890 c6f1f4 88e9ff
Floe        Sidearm  1 Thaw   26 Facet  Needle  Gong    238 13 1 b7dbda 3e5f88 eafffa
Albedo      Energy   2 Scull   2 Facet  Surge   Globe   272 15 1 d5ddf2 6b6197 e9baff
Moraine     Heavy    3 Crack  38 Bore   Pierce  Piston  177 34 1 585277 b6cee2 89dfff
Niveus      SMG      0 Glide  19 Facet  Quick   Cage     71 42 1 375c76 f3e5d9 a7ffed
Icefall     Launcher 3 Crack  54 Meteor Blast   Palm    851  5 1 225985 9ad8d0 96fdff
Firn        Marksman 2 Thaw   47 Facet  Execute Spire   668  7 1 455788 e2e4e4 dfcdff
Nunatak     Bow      2 Scull   2 Vault  Needle  Crook   757  6 1 403252 aeefed c2e7ff
Glissade    Shotgun  3 Glide  21 Facet  Stagger Talon   523  7 7 5d769c d4eafa aeecff
Snowcap     Oddity   1 Crack  31 Hook   Freeze  Fin     297 13 3 695b96 f2d6b7 ccaaff
Vitrice     Energy   0 Thaw   35 Facet  Chain   Wreath  189 22 1 1b6d81 e9ebfa 6ffff9
Rookery     Launcher 3 Scull   2 Seed   Scorch  Palm    708  6 3 323a58 f0dfc3 ffc871
Facet       Sidearm  1 Glide  25 Facet  Pierce  Lyre    232 11 1 4a5e96 bddaf1 a1bcff
Driftglass  Heavy    3 Thaw   39 Sine   Return  Piston  149 41 1 317b84 99ccf5 73ffdc
Halite      Shotgun  3 Crack  41 Facet  Chain   Gong    551  8 9 ad766b f0ede8 ffdcbe
Skater      SMG      0 Scull   2 Facet  Quick   Talon    65 39 1 238284 ddf7ff 7afccd
Whiteout    Marksman 2 Glide  23 Facet  Blast   Spire   685  6 1 d3e9f4 505f83 c0e0ff
"""
INDEX="""
Gantline   Ladder  7  38  94  6.3 2.32 19 124
Lanyard    Cup     4 -30  92  2.1 2.14 16 182
Hawser     Ring    9  43 107  7.2 2.93 24 174
Marline    Rail    6  21  87  8.1 2.13 14 324
Rigger     Reef    4 -39  98  4.5 2.07 21  76
Bowline    Bow     7  44 105  7.1 2.28 23 381
Splice     Harp    6 -24 103  5.7 3.01 28 298
Ratline    Lace    8 -41  88  6.6 2.37 18 151
Halyard    Crest   5  32 106  7.6 3.15 29 368
Carrick    Kite    7 -22  95  2.6 2.36 25 216
Bower      Spur    4  33  88  1.8 2.08 14 196
Shackle    Cup     8  17 108  6.1 3.12 23 276
Deadeye    Rail    5 -37  83  8.1 2.11 17 374
Clipper    Vee     5  41  87  5.1 1.94 15  73
Bobstay    Ladder  8 -35 105  6.8 2.91 26 143
Flemish    Ring    6  46  89  6.4 2.39 16 108
Sailmaker  Harp    9 -21  99  7.7 2.28 31 396
Rimeguard  Vee     6 -35  98  6.7 2.13 15 117
Floe       Cup     5  18  90  2.7 2.21 21 183
Albedo     Lace    9 -47 104  6.8 2.43 25 217
Moraine    Crest   6  37 101  7.7 3.04 21 176
Niveus     Kite    4 -24  91  4.3 1.91 17  73
Icefall    Vee     8 -43 105  8.1 3.14 29 401
Firn       Rail    4  29  81  7.2 1.96 14 352
Nunatak    Bow     7  41  96  8.2 2.18 28 405
Glissade   Reef    7 -35 106  5.2 2.94 26 268
Snowcap    Kite    5  43  91  1.8 2.36 16 212
Vitrice    Harp    8 -21  97  6.1 2.21 22 185
Rookery    Spur    6  12 106  7.2 3.13 27 377
Facet      Lace    5  32  83  2.1 2.19 18 207
Driftglass Rail    8 -23 107  8.2 2.86 22 167
Halite     Ring    9  16 103  6.9 2.91 25 309
Skater     Vee     5 -38  88  4.7 1.98 19  70
Whiteout   Crest   7  39  95  7.8 2.13 19 358
"""
TEXT="""
# Ropewalk
/Hoist Away|Belaying Pin/Foot of the Mast|Dockrunner/Foremast Pull|Signal Loft/Red Pennant|Swivel Block/Tension Lift|Rigging Knife/Bitter End|Freeboard/Rising Hull|Anchor Detail/Paid Out|Skipper's Leave/Last Hoist
/Wrist Loop|Quay Token/Bosun's Whistle|Key Line/Split Eye|Pass Holder/Shore Leave|Messenger Knot/Delivery Run|Stern Lamp/Boat Signal|Silver Ferrule/Polished Clip|Ensign Ribbon/Flag Ceremony|Helm Ticket/Fleet Pass
/Tow Weight|Grey Barge/Long Tow|Pilothouse/Tandem Yoke|Shipbreaker/Parted Tow|Stone Wharf/Bollard Hold|Lock Basin/Swell of Foam|Tugmaster/Hauling Power|Deep Keel/Buried Steel|Great Mooring/Storm Tow
/Tarred Thread|Stitcher/Sail Patch|Palm Guard/Needle Work|Deck Chalk/Seam Guide|Canvas Fold/Tight Seam|Square Yard/Mariner's Cut|Loft Table/Bolt of Duck|Brass Thimble/Taut Cloth|Spoolmaster/Top Stitch
/Swing Out|Masthead/Morning Watch|Pitch Bucket/Sealed Deck|Rig Ladder/Tar Step|Yardarm/Canvas Roll|Forecastle/Portside Climb|Shroud Runner/Gust Catch|Crowsnest/Watch Aloft|Spar Chief/All Hands
/Rescue Eye|Loopmaker/Bight Turn|Sea Ladder/Man Overboard|Rescue Loop/Closing Loop|Sheet Bend/Joined Ends|Sheer Pole/Stay Tension|Mooring Ring/Double Wrap|Harbor Diver/Salvage Pull|Safe Return/Crew Recovered
/Rope Join|Fidmaker/Hemp Tuck|Short End/Plaited Join|Sennit/Flat Weave|Strand Cutter/Clean Ends|Whipping Twine/Bound Tight|Wire Rope/Steel Core|Hemp Crown/Triple Tuck|Joinery/Long Splice
/Foot Rope|Yard Step/Rung Skip|Ship's Boy/Barefoot Run|Topsail Hand/Mast Climb|Clove Hitch/Square Grip|Swaying Spar/Side Sway|Crossjack/Lower Sail|Lookout Post/Fog Sighting|Sky Trestle/Topgallant
/Flag Rise|Red Ensign/Salute at Sea|Pilot Jack/Port Entry|Long Pendant/Mast Signal|Storm Flag/Reef Warning|Yellow Pennon/Quarantine|Fleet Colors/Line Ahead|White Ensign/Ship Command
/Flat Bend|Old Mat/Interlocked|Coaster/Knot of Eight|Brass Clasp/Eye to Eye|Trawl Net/Haul Together|Dockhand/Bent Line|Midship Knot/Basket Tie|Round Mat/Anchor Weave
/Port Anchor|Fluke/Bottom Bite|Chain Locker/Chain Run|Hawsepipe/Iron Roar|Kedge/Bow Pull|Anchor Ball/Dropped Hook|Riding Light/Room to Swing|Sea Bed/Deep Holding
/Anchor Link|Screw Pin/Thread Lock|Steel Jaw/Pinched Loop|Forelock/Drop Pin|Clevis/U Turn|Joint Pin/Hinge Strike|Load Test/Proof Mark|Chain Keeper/Locked Oval
/Three Eyes|Lower Stay/Tar Eye|Staymaker/Standing Rig|Red Lacing/Brace Tension|Upper Block/Sheave Turn|Side Plate/Spreader Grip|Heart of Oak/Carved Eye|Shroudmaster/Dead Reckoning
/Fast Passage|Tea Chest/Canton Run|Wave Splitter/Foam Stripe|Mail Packet/Post Haste|Jib Boom/Outermost Sail|Sharp Prow/Fine Entry|Cape Race/Cape Rounding|China Run/Record Voyage
/Spar Support|Bowsprit/Forward Reach|Dolphin Striker/Underbow|Stem Band/Ring of Steel|Waterline/Low Wake|Forestay/Mast Brace|Bronze Chain/Downward Pull|Head Rig/Prow Balance
/Eye Splice|North Quay/Canal Turn|Linen Cord/Close Plait|Gable Roof/Stepped Eaves|Cloth Market/Weaver's Price|Bruges Bell/City Watch|Blue Delft/Glazed Edge|Guild Master/Fine Damask
/Sail Draft|Jib Cloth/Flying Jib|Cruising Main/Beam Reach|Sail Batten/Full Camber|Spinnaker/Run Free|Reef Point/Short Canvas|Windward Leg/Close Hauled|Full Suit/Every Sail
# Icehouse
/Frozen Watch|Salt Grit/Melt Line|Snow Fence/Drift Catch|Blue Sentry/Cold Patrol|Frost Beacon/Rim of Winter|Ice Curtain/Frozen Spray|Fort Sleet/Glaze Armor|Frost Depth/Frozen Ground
/Broken Shelf|Pancake Ice/Wave Crack|Cold Raft/Buoyant Sheet|Brash Ice/Packed Shards|Loose Pack/Current Ride|Tide Split/Grinding Plates|Ice Lead/Open Crossing|Polar Circle/Drifting North
/Snow Glare|Pale Rock/Day Reflection|Sunshield/Glint Stop|Ice Mirror/Split Sunshine|Blue Shadow/Sheltered Snow|Radiometer/Light Reading|Zero Shade/Full Reflection|Polar Noon/Blinding White
/Rock Train|Blue Till/Ground Debris|Erratic/Travelling Stone|Rock Flour/Glacial Milk|Terminal Ridge/Last Advance|Ice Bulldozer/Wall of Rubble|Striation/Bedrock Scar|Ancient Path/Glacier Trail
/Milk Snow|White Petrel/Frost Feather|Ivory Husk/Powder Coat|Chalk Peak/High Dust|Snow Lily/Winter Bloom|Arctic Hare/Buried Track|White Pine/Iced Needles|Field of Linen/Unbroken Snow
/Blue Collapse|Ice Ladder/Broken Serac|Crevice Line/Crampon Bite|Frost Chute/Sliding Block|Hanging Valley/Steep Drop|Upper Glacier/Thunder Below|Wall of Glass/Frozen Cascade|Serac Field/Tumbling Towers
/Granular Snow|Sinter/Grain Weld|Winter Layer/Snow Record|Test Pit/Crystal Bond|Corn Snow/Melt and Freeze|Old Snow/Pressed Grains|Deep Sample/Ancient Air|Glacier Seed/Buried Years
/Island Peak|Rock Tooth/Glacial Island|Black Pyramid/High Contrast|Sky Cairn/Ice Horizon|Alpine Refuge/Summit Camp|Summit Flag/Cold Ascent|Horn of Stone/Sharp Relief|Last Outcrop/Lone Survivor
/Sitting Slide|Boot Track/Heel Brake|Snow Ramp/Quick Descent|Axe Pick/Self Arrest|Back Bowl/Downhill Run|Wet Slab/Slick Surface|Guide Rope/Steady Slide|Valley Hut/Powder Landing
/Peak Cover|Powder Hood/Fresh Cover|Winter Dome/High Blanket|Crown Drift/Wind Loading|Summit Lace/Snow Embroidery|Cloud Mantle/Veiled Peak|Frozen Halo/Upper Cornice|Silent Alpine/Snow Diadem
/Vitreous Edge|Lensmaker/Cold Polish|Glass File/Fine Abrasion|Frozen Pane/Glaze Fracture|Light Sliver/Sharp Spectrum|Flint Lens/Color Split|Mirror Lab/Bent Image|Ice Pavilion/Glittering Roof
/Cliff Calls|Nest Shelf/Stone Cradle|Seabird/Sea Plumage|Grey Guillemot/Sudden Dive|Colony Guard/Flock Alarm|Little Auk/Wing Flurry|Arctic Tern/Long Migration|Penguin March/Cold Procession
/Plane of Light|Crystal Face/Flat Reflection|Stone Cutter/Girdle Cut|Pale Emerald/Step Facet|Rose Cut/Six Planes|Cleavage/Straight Split|Crown Angle/Broken Rainbow|Brilliant Cut/Many Fires
/Sea Polish|Bottle Green/Washed Shard|Tidal Jewel/Tumbled Edge|Surf Glass/Soft Fracture|Old Flask/Sanded Smooth|Beachcomber/Strand Find|Sea Mosaic/Glassy Tide|Worn Crystal/Long Abrasion
/Salt Cube|Rock Salt/Brine Pocket|Mine Shaft/Crystal Bed|Pink Vein/Mineral Tint|Evaporation/Dry Basin|Salt Pillar/Briny Column|Buried Sea/White Seam|Clear Mineral/Cubic Order
/Outside Edge|Speed Boot/Low Glide|Steel Runner/Long Stride|Frozen Pond/Figure Turn|Short Track/Banked Corner|Lap Counter/Sprint Finish|Ice Dance/Triple Spin|Dawn Rink/Clean Ice
/Lost Horizon|Blank Compass/Drift Bearing|Veil of Snow/Cold Curtain|Ski Patrol/Trail Rescue|Guide Stake/Route Marker|Goggle Lens/Storm Tint|Blind Summit/North by Sound|Endless White/No Horizon
"""
