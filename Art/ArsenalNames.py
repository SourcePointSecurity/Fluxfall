"""Curated model names and signature marks. A leading / means the family title."""
from ArsenalDesign import FAMILIES, variants
import ArsenalTide
TEXT="""
# Bellworks
/First Toll|Watchtower/Far Alarm|Bronze Hour/Rising Clamor|Belfry Guard/Iron Voice|High Alarm/Outer Echo|Peal Runner/Copper Shout|Firewatch/Double Toll|Clock Ward/Last Chime|Great Bell/Thunder Peal
/Solo Entry|Rooftop Lad/Gutter Song|Winter Choir/Singing Snow|Hearth Solo/Red Verse|Choir Door/Second Breath|Street Singer/March Call|Festival Boy/Final Coda|Last Carol/Hearth Reply|December Star/Longest Night
/Steam Chorus|Fairground/Turn of Steam|Bronze Horse/Carousel Step|Oak Organ/Valve Song|Mirrored Tent/Ring Show|River Parade/Float Brass|Chestnut Mare/Gold Stirrup|Ringmaster/Last Applause|Royal Engine/Crown Fanfare
/Quiet Air|Lullaby/Still Voice|Glass Piper/Thread Tone|Blue Chamber/Deep Silence|Quiet Table/Hushed Room|Silver Swell/Mute Current|Chapel Door/Soft Entrance|Mute Choir/Fine Breath|Pure Note/Vaulted Air
/Heavy Tongue|Yard Bell/Harbor Call|Bell Foundry/Molten Bronze|Bellows Rope/Long Swing|Iron Chapel/Hollow Note|Conductor/Brazen Bow|Day Tower/Noon Reply|Big Bronze/Strike of Twelve|Curfew/Emergency Call
/Tooth Skip|Ratchet Key/Turning Sound|Millhand/Dry Tooth|Quick Spring/Trip Wire|Dust Guard/Loose Bearing|Pin Wheel/Fast Cogs|Tin Sparrow/Snap Call|Chain Gear/Sharp Rotation|Runaway Mill/Flying Teeth
/Hide Beat|Festival Red/Heel Strike|Dancer/Twin Steps|Rosette/Bronze Flourish|Salt Dance/Tapping Ring|King Tide/Jingle Tide|Hand Rattle/Ribbon Fling|Reveler/Crowd Step|Carnival/Final Parade
/Upper Pair|Black Key/Sharp Step|Open String/White Harmonic|Horn Octet/Eight Voices|Counterpart/Lower Voice|Undertone/Hidden Choir|Full Scale/Chord Ladder|High Register/Thin Ice Note|Grand Organ/Eighth Fold
/Seal of Wax|Ledger Hand/Perfect Script|Red Seal/Official Mark|Candle Clerk/Ink Arc|Key Drawer/Secret Order|Blue Ribbon/Sealed Packet|Quill Court/Royal Line|Tax Warden/Due Notice|King's Writ/Final Decree
/Breath of Coal|Pipe Kiln/Steam Choir|Oak Chest/Lung Fire|Pipe Bridge/Tube Blast|Engine Boy/Copper Stop|Furnace Hymn/Hot Reed|Choral Smoke/Rising Fire|Grand Flue/Long Draft|Final Chorus/All Stops
/Joyful Entry|Choir Rail/Next Voice|Vesper Hall/Evening Call|Hymnal/Turning Page|Lead Alto/Warm Contrast|East Choir/New Singer|Treble Room/High Answer|Flying Tenor/Two Lines|Full Chapel/Grand Refrain
# Orchard
/Split Seed|Sweet Clover/Leaf Bomb|Lemon Balm/Sour Drop|Green Apple/Falling Fruit|Berry Row/Soft Shock|Pear Valley/Heavy Branch|Orchard Gate/Harvest Bell|Vine Runner/Coiled Seed|Wild Garden/Root Break
/Sugar Lift|Peach Drop/Late Bloom|Honey Jar/Amber Rush|Apricot Sun/Fresh Juice|Plum Market/Sticky Hands|Beekeeper/Queen's Flight|Orange Grove/Crush Fruit|Pear Blossom/Fresh Burst|Summer Feast/Sugar Crown
/Thorn Flight|Rosepath/Long Thorn|Black Thorn/Tangled Cut|Hedge Mage/Woven Path|Hedge Knight/Bramble Gate|Barbed Rose/Petal Lance|Ramble Wood/Open Trail|Thorn Lord/Hardened Stem|Castle Wall/Hedge Pierce
/Wet Thread|Dew Catcher/Bright Draught|Rain Cup/Full Vessel|Morning Glass/Gleam Return|Marsh Honey/Sticky Reach|Flytrap/Hungry Leaf|Little Bog/Slow Cycle|Sun Spoon/Liquid Light|Bog Queen/Solar Harvest
/Spore Kick|Puffcap/Dust Burst|Forest Loaf/Soft Foot|Moss Tower/Low Blast|Mushroom Ring/Circle Jump|Hollow Stump/Root Shout|Night Cap/Underfoot|Glow Cavern/Mushroom Tide|March Morel/Spore Front
/Orange Burst|Citrus Box/Rind Pop|Golden Peel/Oil Fire|Twin Fruit/Second Zest|Yellow Swell/Sour Splash|Lemon Grove/Fallen Sun|Hot Marmalade/Amber Splash|Bitter Seed/Roast Pit|High Orchard/Citrus Shower
/White Kernel|Witch Hazel/Icy Branch|Nut Basket/Deep Winter|Hard Shell/Cold Shard|Frozen Lake/Thin Branch|Dormouse/Long Sleep|Snow Lawn/Cold Grove|Crystal Wood/White Branch|February Sun/Winter End
/Purple Fall|Grape Arbor/Heavy Bunch|Porch Vine/Curled Arm|Plum Rain/Violet Point|Purple Shade/Long Vine|Hanging Veil/Chain Bloom|Trellis/Upper Knot|Vine Temple/Garden Veil|Old Arbor/Petal Storm
/Leaf Trail|Hot Vein/Copper Leaf|Orange Edge/Coral Line|Wild Border/Gilded Rib|Fallen Color/Autumn Run|Fire Leaf/Leaf Arc|Red Garden/Striped Wind|Ember Trail/Coiled Stem|Last Autumn/Falling Crown
/Pod Twist|Pod Shuffle/Quick Split|Pea Whip/Stalk Whirl|Green Comet/Spring Pod|Paper Shell/Crack Open|Rope Climber/Curly Path|Rattle Pod/Dry Snap|Field Dinner/Garden Cut|Early Harvest/Double Crop
/Dusk Root|Lunar Vine/Deep Bruise|Black Petal/Quiet Stumble|Purple Haze/Blurred Sight|Violet Mist/Sudden Sleep|Owl Garden/Midnight Sap|Witchberry/Sleeping Fruit|Velvet Thorn/Poison Sleep|Dark Harvest/Deep Dream
# Cinder Hall
/Air Blast|Black Flue/Coal Breath|Cinder Mill/Hot Grind|Soot Pipe/Smoky Pulse|Carbon Lung/Gas Wave|Forge Ward/Kindle Mark|Fuel Train/Plume Ride|Iron Tide/Steel Fire|Grand Kiln/Last Embers
/Water Hammer|Cold Bath/Steam Blanch|Brine Tank/Salt Freeze|Steam Knife/Frozen Rim|Steel Rain/Water Hiss|Slag Pond/Coolant Arc|Blue Temper/Shock Cool|Frost Tongs/Cold Pinch|Zero Heat/Steam Collapse
/Lift Gate|Foundry Step/Upper Blast|Brass Ladder/Climbing Edge|Vent Door/Steel Draft|Heat Stack/Up Through|Coal Elevator/Upward Force|Fume Tower/Smokestack|Iron Stair/Top Floor
/Flint Snap|Spark Punch/Chain Spark|Red Clapper/Impact Set|Forge Hand/Glove Blow|Polished Jaw/Bare Tooth|Cinder Fist/Short Impact|Powder Horn/Spiral Spark|Bright Match/Fifth Impact
/Cold Flask|Water Flask/Frost Orb|Crystal Jug/Glass Frost|Vial Keeper/Shaking Ice|Snow Jar/Winter Drop|White Bottle/Slush Crush|Frost Cellar/Blue Bottle|Alchemist/Locked Vessel
/Steam Focus|Boil Point/Pressure Rise|Tea House/Scalding Pot|Iron Pour/Steam Spiral|Red Boiler/Safety Valve|Coal Scuttle/Hot Cup|Kitchen King/Sharp Whistle|Crown Boiler/Crimson Steam
/Grit Kick|Sand Coat/Polished Dust|Fine Powder/Dust Refund|Red Sand/Steel Abrasion|Road Salt/Bitter Cut|Ceramic Grit/Surface Cut|Glass Dust/Sharp Return|Last Grain/Final Flake
/Opening Heat|Steel Seed/First Cast|Ingot/Hot Metal|Iron Bridge/First Steam|White Steel/Carbon Cut|Bronze Guild/Starting Pour|Metal Storm/Pure Strike|Furnace King/First Verdict
/Stone Slide|Clay Plate/Low Crack|Red Plain/Dry Earth|Desert Clay/Baked Rock|Salt Basin/Salt Bounce|Earth Gate/Open Ground|Iron Mesa/Stone Shout|Red Canyon/Fault Storm
/Wire Pinch|Edge Roller/Draw Die|Wire Hand/Bent Rod|Ring Pliers/Cold Draw|Copper Pull/Dual Press|Steel Punch/Deep Shape|Mill Press/Force Back|Titan Press/Crown Mold
/Clean Skim|Cinder Foam/Final Fuel|Grey Heap/Waste Heat|Soot Finder/Flying Ash|Slag Ladle/Last Pour|Refiner/Gold Residue|Ash Crown/Final Smoke|Last Casting/Burn Out
# Undersound
/Shell Spiral|Ivory Coil/Pearl Thread|Cork Float/Light Jump|Cellar Shell/Sealed Arc|Amber Diver/Dipped Copper|Sea Lantern/Blue Flash|Pearl Diver/Shell Circuit|White Armada/Grand Current
/Cold Sprint|Reef Runner/Frost Fin|Blue Skate/Ice Wake|Wave Walker/Tide Runner|Dartfin/Frozen Wing|Manta Ray/Pale Glide|Swift Gulf/Glacial Dash|Polar Current/Cold Passage
/Whisker Lash|River Bar/Gravel Split|Benthic/Bottom Search|Jade Carp/Twin Wake|Stone Loach/Shale Impact|Silver Fin/Freshwater Leap|Flathead/Muddy Shock|Gold Sturgeon/Old River
/Coral Torch|Royal Snail/Salt Ember|Violet Shell/Dye Fire|Paint Crab/Hot Ink|Tyrian Seal/Spire Burn|Cinder Snail/Slow Flame|Ink Monarch/Fire Dye|Royal Purple/Imperial Brand
/Reed Skewer|Sea Grass/Thin Pass|Coral Reed/Hook Point|Trumpetfish/Curved Thread|Pipe Current/Curling Spear|Long Reef/Double Thread|Sawtooth/Hooked Lance|Salt Ribbon/Shell Pierce
/Crab Crush|Red Pincher/Brine Bite|Stone Crab/Low Claw|Cliff Lobster/Hard Grip|Breaker Crab/Deep Pinch|Ghost Claw/Buried Claw|Claw King/Final Grip|Giant Lobster/Crusher
/Flying Wing|Storm Skim/Windward Dash|Long Journey/Far Tide|Sea Glide/Light Feather|Wind Rider/Quick Wing|Crest Runner/Wind Charge|Sea Swallow/Cloud Chase|Great Soarer/Ocean Flight
/Deep Drop|Black Water/Rush Down|Salt Bones/Heavy Rest|Sunken Crown/Fading Light|Last Whale/Whale Song|Cold Trench/Final Wave|Deep Country/Great Weight|Ocean Floor/Seabed Fall
/Deep Drill|Glow Worm/Cold Ray|Glass Eel/Hollow Scales|Blind Shark/Dark Pierce|Abyss Port/Depth Beam|Midnight Sea/Final Glimmer|Trench Runner/Sea Drill|Blue Abyss/Endless Cut
/Silver Dash|Bait Run/Flying Silver|Shallow Shoal/Lateral Run|Silver School/Second Fish|Fast Tackle/Wet Switch|Shoal Guard/School Split|Cloud Shoal/Active Water|Silver Armada/Quick Fleet
/Broadside|Hook Guard/Saber Beat|Sail Thief/Stolen Wind|Red Bandana/Deck March|Plank Walk/Sudden Turn|Rogue Captain/War Chest|Black Sails/Pirate Step|High Captain/Last Broadside
/Money Shell|Golden Tide/Opening Price|Pearl Coin/Wet Gold|Shallow Mint/First Coin|Salt Broker/New Deal|Exchange/Trade Route|Merchant King/First Bargain|Ocean Bank/Deep Fortune
/Siphon Scale|Hook Tail/Gathering Fish|Sticky Fin/Pale Return|Diving School/Riding Current|Black Shark/Tail Hook|Whale Rider/Grand Escort|Symbiote/Feeding Line|Ocean Pair/Royal Escort
/Cold Stroke|Oar Hand/Pull Water|Frost Paddle/Glacier Blade|River Ferry/Rising Oar|Stern Rudder/White Water|Longboat/Rowing Chant|Twelve Oars/Northern Row|Frozen Lakebed/Frost Row
/Drag Net|Sand Net/Deep Drag|Rope Maker/Wet Cord|Catch Hold/Sea Hook|Wire Net/Salt Mesh|Herring Boat/Shoal Lance|Seine King/Grand Haul|Great Catch/Seabed Slice
/Ivory Horn|White Whale/Ice Jump|Floe Rider/Cold Jump|Tusk Diver/Twin Tooth|Aurora Bay/Northern Horn|Northern Star/Icebound Arc|Ivory Armada/Glacier Crown|King of Ice/Polar Leap
/Scarlet Mane|Long Ribbon/Retreating Fin|Tidal Mane/Red Needle|Copper Eel/Braided Mane|Silver Snake/Flowing Thread|Surf Dragon/Wave Needle|Dragon King/Sharp Crest|Ocean Ribbon/Ribbon Crown
# Star Court
/Light Prayer|Chapel Star/Evening Verse|Moon Prayer/Silent Song|Rose Window/Gilded Glass|Crown Chapel/Star Service|Star Pilgrim/Far Prayer|High Chapel/Night Litany|Sky Temple/Grand Prayer
/Sun Shell|Beetle King/Amber Kick|Desert Wing/Gilt Shell|Sand Gate/Solar Rush|Dune Torch/Morning Turn|Gold Beetle/Flight Plate|Tomb Guard/Stone Wings|Sun Chariot/Golden Rush
/Star Beam|Morning Tide/Morning Point|White Spiral/Silver Route|Crown Star/First Ray|Night Line/Quiet Pierce|Bright Axis/Solar Point|Royal Beacon/Stellar Pierce|Star Summit/Ivory Beam
/Double Door|Temple Gate/Second Face|Twin Hall/Joined Arch|Mirror Way/Passing Look|Open Secret/Dual Vision|Twin Keeper/Double Key|Two Thrones/Next Monarch|King of Doors/Through Glass
/Silver Gaze|Moon Pool/Still Phase|Star Mirror/Fixed Image|Crescent Glass/Perfect Curve|Sky Vigil/Moon Glint|Full Circle/Center Moon|Silver Crown/Final Phase|Moon Regent/Night Verdict
/Stone Point|Basalt Tower/Towering Edge|Ivory Tomb/Final Stone|Monument/Eternal Point|Sky Pillar/Crown Stone|Black Marble/Hard Edge|Great Pyramid/Third Facet|Basalt Point/Grand Obelisk
/Twin Fang|Viper Star/Second Venom|Copper Adder/Soft Coil|Shed Skin/Repeat Bite|Jade Coil/Curving Bite|Red Viper/Forked Fang|Sun Python/Helix Bite|Star Serpent/Serpent Crown
/Solar Shift|Shadow Hand/Sun Sweep|Marble Dial/Bright Hand|Midday/Small Shadow|Horizon Key/Turning Hour|Night Clock/Zero Hour|Sun Courier/Fast Shadow|Longest Day/Daylight Cycle
/Stardust|Dark Cloud/Cloud Frost|Purple Veil/Cold Haze|Glass Fog/Chilled Cloud|Rose Nebula/Cold Stars|Sky Nursery/Born Cold|First Stars/Sky Cradle|Void Garden/Silent Frost
/Twin Flight|Parallel/Double Arc|Sibling/Shared Edge|Double Star/Twin Trade|Two Moons/Second Orbit|Split Crown/Shared Reign|Sun Twins/Double Sun|Mirror Crown/Both Hands
/Star Loop|Belt of Fire/Solar Loop|Ruby Shift/Arc Shift|Figure Eight/Orbital Link|Solar Orbit/Paired Orbit|Chain Stars/Star Relay|Night Circuit/Celestial Loop|Eternal Year/Year Ring
/Scarab Dawn|Sun Disk/Waking Light|First Beetle/Temple Dawn|Sand Crown/Gold Dawn|Rolling Sun/Day Rise|High Noon/Bright Spot|Dawn Palace/Sun Gate|Crown of Day/Horizon Point
/Season Turn|Spring Hour/Frozen Hour|Falling Day/Autumn Step|Equal Night/Balanced Step|Summer Gate/March Crossing|Crown Season/Autumn Gate|Royal Cycle/Day Exchange|Long Twilight/Light Balance
/King's Leap|Royal Thread/Silver Landing|First Crown/Heir Apparent|Queen Bee/Crown Wings|Golden Stair/Royal Step|Throne Room/High Throne|Coronation/Quick Oath|Crown of Wind/King's Return
/Binding Fate|Night Thread/Severed Thread|Fate Loom/Spindle Fall|Time Scale/Last Weight|Chosen End/Final Thread|Sister Star/Fated Turn|Iron Law/Law of Night|Inevitable/Final Measure
/Comet Wake|First Stone/Hot Arrival|Red Visitor/Initial Fall|Sky Furnace/Opening Blaze|Star Rain/Raining Stone|Solar Stone/Falling Fire|Orbital Crown/Celestial Fire|Dawn Impact/Bolide
/Last Orbit|Star Window/Final Glint|Long Orbit/Spiral Tail|Orbital Eye/Moon Needle|Outer Rim/Twilight Spiral|Sky Court/Crown Orbit|Heavenward/Last Spiral|Highest Star/End of Heaven
"""
# Permanent mesh stems stay stable even if the roster adds an operator
# whose class shares a workshop's original working title.
DISPLAY={'Sailmaker':'Jackstay','Rimeguard':'Rimewing'}
def names():
    rows=[s.strip() for s in (TEXT+ArsenalTide.TEXT).splitlines() if s.strip() and not s.startswith('#')]
    assert len(rows)==len(FAMILIES)
    for i,(spec,row) in enumerate(zip(FAMILIES,rows)):
        items=[s.split('/') for s in row.split('|')]
        items[0][0]=DISPLAY.get(spec.name,spec.name)
        assert len(items)==variants(i),(i,spec.name,len(items),variants(i))
        yield items
