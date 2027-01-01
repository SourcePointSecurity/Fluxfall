#include "EdgeFight.h"

namespace EdgeText
{
 const TCHAR* Name(int Id){
  static const TCHAR* const Items[]={
   TEXT("Dockhand"),TEXT("Vane Runner"),TEXT("Breaksalt"),TEXT("Sixpenny"),TEXT("Windward Debt"),TEXT("Speedwell"),
   TEXT("Halyard"),TEXT("Blue Corsair"),TEXT("Pale Cavalry"),TEXT("Galleon King"),TEXT("Last Letter"),TEXT("Mercy of Kings"),
   TEXT("Rivet Head"),TEXT("Anvil Tide"),TEXT("Storm Nail"),TEXT("Keelsetter"),TEXT("Roundhouse"),TEXT("Dynamo"),
   TEXT("Freight Bell"),TEXT("Cragbreaker"),TEXT("Hearth Law"),TEXT("Council Weight"),TEXT("Unquiet Earth"),TEXT("Continental Drift"),
   TEXT("Grid Key"),TEXT("Volta"),TEXT("Snapcoil"),TEXT("Kilowatt"),TEXT("Spark Gap"),TEXT("Wire Service"),
   TEXT("Leak Current"),TEXT("Divergence"),TEXT("Bridge Rectifier"),TEXT("Fault Finder"),TEXT("Wild Charge"),TEXT("God Circuit"),
   TEXT("Spindrift"),TEXT("Reef Cutter"),TEXT("Portside"),TEXT("Cradle Moon"),TEXT("Cape Horn"),TEXT("Breaker Axe"),
   TEXT("Sunset Tax"),TEXT("Black Straits"),TEXT("Axe of Orbits"),TEXT("Half a World"),TEXT("Blind Meridian"),TEXT("Equinox Debt"),
   TEXT("Twin Tine"),TEXT("Landfall"),TEXT("Barb Lantern"),TEXT("Widemouth"),TEXT("Shoal Needle"),TEXT("Pilgrim Staff"),
   TEXT("Saint Elmo"),TEXT("Pole Star"),TEXT("Sailmaker"),TEXT("Breakwater Pike"),TEXT("Parallel Suns"),TEXT("Northern Crown"),
   TEXT("Catch Hook"),TEXT("Anchor Weed"),TEXT("Cold Harvest"),TEXT("Sedge Blade"),TEXT("Crow Beak"),TEXT("Sawgrass"),
   TEXT("Dead Reckoning"),TEXT("Quicksilver"),TEXT("Low Reaper"),TEXT("Far Serration"),TEXT("River God"),TEXT("Harvest of Stars"),
   TEXT("Deck Press"),TEXT("Lock Jaw"),TEXT("Turnbolt"),TEXT("Handstamp"),TEXT("Bellows"),TEXT("Split Knuckle"),
   TEXT("Hot Rivet"),TEXT("Longshore"),TEXT("Bear Trap"),TEXT("Iron Promise"),TEXT("Counterweight"),TEXT("World Engine"),
   TEXT("Flint Glass"),TEXT("Sea Mirror"),TEXT("Lead Crystal"),TEXT("Lattice Edge"),TEXT("Vesper Blade"),TEXT("Stained Light"),
   TEXT("Brilliant Cut"),TEXT("Salt Cathedral"),TEXT("Blue Nacre"),TEXT("Gravity Well"),TEXT("Glacial Choir"),TEXT("Heart of Day"),
   TEXT("Brass Halo"),TEXT("Rising Rim"),TEXT("Sungazer"),TEXT("Whitecap Disc"),TEXT("Salt Orbit"),TEXT("Zenith Glass"),
   TEXT("Twin Parhelion"),TEXT("Far Horizon"),TEXT("Crown of Noon"),TEXT("Sun Eater"),TEXT("Last Sundial"),TEXT("Solstice Engine"),
   TEXT("Drizzle Bell"),TEXT("Lucent Coal"),TEXT("Shrine Smoke"),TEXT("High Pressure"),TEXT("Azure Wick"),TEXT("Distant Thunder"),
   TEXT("Pilgrim Lamp"),TEXT("Chain of Rain"),TEXT("Squall Lantern"),TEXT("Copper Monsoon"),TEXT("Violet Corona"),TEXT("Storm Cathedral"),
   TEXT("Keeper Plate"),TEXT("Tower Buckler"),TEXT("Long Vigil"),TEXT("Iron Quay"),TEXT("Gate Watch"),TEXT("Garrison Bell"),
   TEXT("Steady Hand"),TEXT("Fathom Gate"),TEXT("Queenside"),TEXT("Citadel Mirror"),TEXT("Nine Ramparts"),TEXT("Fortress of Dawn"),
   TEXT("Rigging Line"),TEXT("Salt Whip"),TEXT("Black Current"),TEXT("Reef Rattle"),TEXT("Double Hitch"),TEXT("Trawl Fang"),
   TEXT("Glass Braid"),TEXT("Serpent Wake"),TEXT("Sea of Barbs"),TEXT("Dragon Mooring"),TEXT("Tidal Lock"),TEXT("Abyssal Choir"),
   TEXT("Paper Kestrel"),TEXT("Rice Wind"),TEXT("Willow Screen"),TEXT("Open Court"),TEXT("Feather Ink"),TEXT("Mica Breeze"),
   TEXT("Noonday Veil"),TEXT("Seven Rivers"),TEXT("Cobalt Cyclone"),TEXT("Crown of Plumes"),TEXT("The Storm Unfolds"),TEXT("A Sky of Knives"),
   TEXT("Canvas Snip"),TEXT("Cuff Cutter"),TEXT("Silk Seam"),TEXT("Seamstress"),TEXT("Reef Tailor"),TEXT("Calico Twins"),
   TEXT("Torn Pennant"),TEXT("Dividing Line"),TEXT("Cutwater Pact"),TEXT("Parted Sea"),TEXT("Split Eternity"),TEXT("End of the Thread"),
   TEXT("Borer Bee"),TEXT("Iron Flute"),TEXT("Spiral Root"),TEXT("Tunnel Rose"),TEXT("Deep Screw"),TEXT("Well Drinker"),
   TEXT("Helix Wake"),TEXT("Slate Heart"),TEXT("Diver Below"),TEXT("Bedrock Bloom"),TEXT("Hollow Continent"),TEXT("Core of the Ocean"),
   TEXT("Loose Link"),TEXT("Moored Star"),TEXT("Bow Chain"),TEXT("Round Shot"),TEXT("Black Mooring"),TEXT("Foundry Plum"),
   TEXT("Prison Moon"),TEXT("Sunk Weight"),TEXT("Hill of Iron"),TEXT("Seaquake"),TEXT("Chain of Command"),TEXT("Last Orbit"),
   TEXT("Cross Guard"),TEXT("Short Spoke"),TEXT("Pivot Bell"),TEXT("Jetty Watch"),TEXT("Hook Turn"),TEXT("Blue Return"),
   TEXT("Midnight Patrol"),TEXT("Passing Gate"),TEXT("Red Disciple"),TEXT("Cyclone Handle"),TEXT("Axis of Mercy"),TEXT("Still at the Center"),
   TEXT("Rust Tooth"),TEXT("Shell Knife"),TEXT("Ragged Bay"),TEXT("Fringe Reef"),TEXT("Salt Cutter"),TEXT("Copper Jaw"),
   TEXT("Fossil Disc"),TEXT("Garnet Eel"),TEXT("Spiral Shark"),TEXT("Tide Thresher"),TEXT("Rose of Fangs"),TEXT("The Hungry Atoll"),
   TEXT("Marsh Fork"),TEXT("Silt Crown"),TEXT("Pilchard"),TEXT("Three Folds"),TEXT("Breaker Crest"),TEXT("High Watermark"),
   TEXT("Pearl of the North"),TEXT("Sky Tines"),TEXT("Harbor Regent"),TEXT("Towers of Salt"),TEXT("A Crown for Waves"),TEXT("The Sea Remembers"),
   TEXT("Latchkey"),TEXT("Copper Talon"),TEXT("Pincer Cat"),TEXT("Palm Lynx"),TEXT("Silent Panther"),TEXT("Mountain Paw"),
   TEXT("Smoke Tines"),TEXT("Hand of Ash"),TEXT("Brass Wyvern"),TEXT("Wingless Hawk"),TEXT("Starved for Steel"),TEXT("Grip of the Eclipse"),
   TEXT("Signal Chime"),TEXT("Even Watch"),TEXT("Copper Matins"),TEXT("Beacon Bell"),TEXT("Gate Peal"),TEXT("Low Vespers"),
   TEXT("Quiet Abbey"),TEXT("Thirteen Bells"),TEXT("Orb of Bronze"),TEXT("Vigil of Stars"),TEXT("Call the Horizon"),TEXT("One Last Morning"),
   TEXT("Rock Finch"),TEXT("Shale Point"),TEXT("Frost Mine"),TEXT("Meteor Chip"),TEXT("Copper Quarry"),TEXT("Cinder Spire"),
   TEXT("Gem Cutter"),TEXT("Boulder Beak"),TEXT("Orbit Splinter"),TEXT("Comet Spur"),TEXT("Iron Avalanche"),TEXT("Atlas in Pieces"),
   TEXT("Tide Tongs"),TEXT("Oyster Tong"),TEXT("Clamp Shell"),TEXT("Dockside Grip"),TEXT("Pressure Test"),TEXT("Deep Pliers"),
   TEXT("Bright Mandible"),TEXT("Giant Oyster"),TEXT("Tectonic Kiss"),TEXT("Crystal Custody"),TEXT("Bite the Moon"),TEXT("Sea Under Glass"),
   TEXT("Map Needle"),TEXT("Sight Line"),TEXT("Cardinal Pin"),TEXT("Wander Light"),TEXT("East Passage"),TEXT("Compass Rose"),
   TEXT("North by Silver"),TEXT("Longitude"),TEXT("Duel at Dusk"),TEXT("The Morning Star"),TEXT("Cut the Meridian"),TEXT("A Point Beyond"),
   TEXT("Valve Seat"),TEXT("Primer Iron"),TEXT("Pressure Mate"),TEXT("Back Boiler"),TEXT("Iron Artery"),TEXT("Kettle Fist"),
   TEXT("Red Compressor"),TEXT("Driving Wheel"),TEXT("Fifty Bar"),TEXT("Column of Steam"),TEXT("Under the Hammer"),TEXT("Pulse of the Earth"),
   TEXT("Oar Comb"),TEXT("Gravel Rasp"),TEXT("Old Furrow"),TEXT("Runnel Fork"),TEXT("Gull Collector"),TEXT("Three Men Adrift"),
   TEXT("Reef Planter"),TEXT("Silver Furrow"),TEXT("Empress of Kelp"),TEXT("Wheat of the Deep"),TEXT("Six Rows of Salt"),TEXT("A Field of Stars"),
   TEXT("Lamp Lifter"),TEXT("Crooked Quay"),TEXT("Mail Catcher"),TEXT("String of Pearls"),TEXT("A Tall Order"),TEXT("Pick the Flag"),
   TEXT("Rescue Pole"),TEXT("Lighthouse Key"),TEXT("Royal Derrick"),TEXT("The Last Ferry"),TEXT("Lost and Landed"),TEXT("Heave the Horizon"),
   TEXT("Paper Moon"),TEXT("Apogee Tin"),TEXT("Axial Tilt"),TEXT("Almanac Day"),TEXT("Copper Equinox"),TEXT("Dance of Two"),
   TEXT("Small Satellite"),TEXT("Venus at Dawn"),TEXT("Blue Perihelion"),TEXT("Eclipse Machine"),TEXT("Music of Spheres"),TEXT("Celestial Prison"),
   TEXT("Skate Key"),TEXT("Slip Bearing"),TEXT("Low Turbine"),TEXT("Whisker Kite"),TEXT("Pinwheel Dance"),TEXT("Ice Dancer"),
   TEXT("Mercury Wings"),TEXT("Tiger Spinner"),TEXT("Wind Rose Red"),TEXT("Lacquer Hurricane"),TEXT("Rolling Paradise"),TEXT("Tempest in Amber"),
   TEXT("Reed Keeper"),TEXT("Corn Moon"),TEXT("Cane Crook"),TEXT("Haymaker Green"),TEXT("Folded Solstice"),TEXT("Cut the Reeds"),
   TEXT("Barley Halo"),TEXT("Reaping Season"),TEXT("October Crown"),TEXT("Scarf of Winter"),TEXT("Midnight Harvest"),TEXT("The Longest Night")
  };
  static_assert(UE_ARRAY_COUNT(Items)==EdgeLaw::Count);
  return EdgeLaw::Valid(Id)?Items[Id]:TEXT("Empty");
 }
 const TCHAR* Family(int Index){
  static const TCHAR* const Names[]={TEXT("Cutlass"),TEXT("Maul"),TEXT("Shock baton"),TEXT("Crescent axe"),
   TEXT("Twin spear"),TEXT("Hook sickle"),TEXT("Pile gauntlet"),TEXT("Prism sword"),
   TEXT("Dawnwheel"),TEXT("Storm censer"),TEXT("Rook shield"),TEXT("Tide lash"),
   TEXT("Gale fan"),TEXT("Seam shears"),TEXT("Keel auger"),TEXT("Anchor flail"),
   TEXT("Rift tonfa"),TEXT("Coral saw"),TEXT("Spire trident"),TEXT("Iron claw"),
   TEXT("Bell staff"),TEXT("Star pick"),TEXT("Pearl vise"),TEXT("Compass rapier"),
   TEXT("Impact shunt"),TEXT("Tide harrow"),TEXT("Signal gaff"),TEXT("Tether orrery"),TEXT("Skate rotor"),TEXT("Pocket scythe")};
  static_assert(UE_ARRAY_COUNT(Names)==EdgeLaw::Families);
  return Index<0||Index>=EdgeLaw::Families?TEXT("Edge"):Names[Index];
 }
 const TCHAR* Tab(int Index){
  static const TCHAR* const Titles[]={TEXT("Cutlass"),TEXT("Maul"),TEXT("Baton"),TEXT("Axe"),
   TEXT("Spear"),TEXT("Sickle"),TEXT("Gauntlet"),TEXT("Sword"),TEXT("Wheel"),TEXT("Censer"),TEXT("Shield"),TEXT("Lash"),
   TEXT("Fan"),TEXT("Shears"),TEXT("Auger"),TEXT("Flail"),TEXT("Tonfa"),TEXT("Saw"),
   TEXT("Trident"),TEXT("Claw"),TEXT("Bell"),TEXT("Pick"),TEXT("Vise"),TEXT("Rapier"),
   TEXT("Shunt"),TEXT("Harrow"),TEXT("Gaff"),TEXT("Orrery"),TEXT("Rotor"),TEXT("Scythe")};
  static_assert(UE_ARRAY_COUNT(Titles)==EdgeLaw::Families);
  return Titles[FMath::Clamp(Index,0,EdgeLaw::Families-1)];
 }
 const TCHAR* Trait(int Index){
  static const TCHAR* const Lines[]={
   TEXT("Riposte   /   Combo hits build +12% damage each."),
   TEXT("Crush   /   +32% damage to armor and bosses."),
   TEXT("Induction   /   Heavy hits grant 12 mana."),
   TEXT("Reaping   /   +38% damage below half health."),
   TEXT("Tip strike   /   +42% damage beyond 2.5 m."),
   TEXT("Siphon   /   A heavy hit restores 6% health."),
   TEXT("Piston   /   +45% damage inside 1.7 m."),
   TEXT("Sun glass   /   Heavy hits prime guns +20% for 3 s."),
   TEXT("Twin suns   /   Hit 2 or more foes to gain 6 mana."),
   TEXT("Incense   /   Heavy hits cut spell timers by 0.8 s."),
   TEXT("Rampart   /   A heavy hit grants a 6% shield."),
   TEXT("Deep cut   /   +30% damage beyond 3 m."),
   TEXT("Crosswind   /   +25% damage after the first foe in a swing."),
   TEXT("Pinch   /   +29% to the first foe on the second swing."),
   TEXT("Bore   /   +36% to armor or bosses beyond 2 m."),
   TEXT("Ballast   /   Heavy strikes stagger for 0.38 s longer."),
   TEXT("Short turn   /   Heavy hits cut dodge recovery by 1.25 s."),
   TEXT("Back teeth   /   +28% damage to already staggered foes."),
   TEXT("Three points   /   Hit 3 foes to grant a 10% shield."),
   TEXT("Lock on   /   +31% inside 1.6 m on wounded foes below 60%."),
   TEXT("Overtone   /   Each extra foe restores 4 mana, up to 16."),
   TEXT("Flint   /   Heavy hits on armor or bosses gain 23 crit points."),
   TEXT("Press   /   Hit a single foe to advance pet recovery by 1 s."),
   TEXT("Measure   /   Critical hits hasten reload by 0.8 s."),
   TEXT("Full bore   /   First heavy hits deal +32% within 1.9 m."),
   TEXT("Bycatch   /   Hitting three foes cuts Nova recovery by 1.8 s."),
   TEXT("Landfall   /   First hit of a combo deals +28% beyond 2.7 m."),
   TEXT("Gravity   /   A critical hit cuts both spell timers by 0.65 s."),
   TEXT("Runout   /   Each foe past the first grants 0.45 s off dash."),
   TEXT("First frost   /   +23% damage to foes above 75% health.")
  };
  static_assert(UE_ARRAY_COUNT(Lines)==EdgeLaw::Families);
  return Lines[FMath::Clamp(Index,0,EdgeLaw::Families-1)];
 }
 const TCHAR* Grade(int Id){
  static const TCHAR* const Tiers[]={TEXT("Standard"),TEXT("Refined"),TEXT("Rare"),TEXT("Epic"),TEXT("Legend"),TEXT("Astral")};
  return Tiers[EdgeLaw::Grade(Id)];
 }
 FLinearColor Color(int Id){
  static const FLinearColor Colors[]={{.73f,.84f,.87f},{.39f,1,.66f},{.26f,.67f,1},{.8f,.5f,1},{1,.66f,.2f},{1,.34f,.48f}};
  return Colors[EdgeLaw::Grade(Id)];
 }
 const TCHAR* Perk(int Id){
  static const TCHAR* const Lines[]={
   TEXT("First blood   /   +35% damage to targets above 80% HP."),
   TEXT("Wellspring   /   Restore 4 mana on contact."),
   TEXT("Crossfeed   /   Heavy hits refill 18% of your magazine."),
   TEXT("Bastion   /   Heavy hits grant a 12% shield."),
   TEXT("Whetstone   /   +18% critical chance on heavy attacks."),
   TEXT("Reprise   /   A critical hit cuts evade cooldown by 1 s."),
   TEXT("Hand signal   /   Hits advance companion readiness by 0.6 s."),
   TEXT("Outrider   /   Heavy hits prime guns +15% for 4 s."),
   TEXT("Sundial   /   Hits cut both power timers by 0.35 s."),
   TEXT("Headwind   /   +28% damage while sprinting or evading."),
   TEXT("Conductor   /   Heavy hits cut spell timers by 2 s."),
   TEXT("Titan tax   /   +36% damage to bosses and elites.")
  };
  return Lines[EdgeLaw::Perk(Id)];
 }
 const TCHAR* Skill(int N){
  static const TCHAR* const Names[]={TEXT("Hone"),TEXT("Long arm"),TEXT("True edge"),TEXT("Overhand"),
   TEXT("Tempo"),TEXT("Fracture"),TEXT("Bulwark"),TEXT("Second wind"),
   TEXT("Draw"),TEXT("Resonate"),TEXT("Pact"),TEXT("Full circle")};
  return Names[FMath::Clamp(N,0,11)];
 }
 const TCHAR* SkillInfo(int N){
  static const TCHAR* const Names[]={TEXT("+5.2% base power per rank."),TEXT("+14 cm, +4 degrees. Rank 3 adds one target."),
   TEXT("+4% critical chance per rank."),TEXT("Heavy attacks deal 65% more damage."),
   TEXT("Reduce swing time by 3.8% of base per rank."),TEXT("+12% stagger on regular enemies per rank."),
   TEXT("Gain 5% shield per rank on a heavy hit."),TEXT("A heavy hit restores 8% health and readies evade."),
   TEXT("Gain 2 mana per rank on contact."),TEXT("Cut spell timers by 0.2 s per rank on contact."),
   TEXT("Cut pet cooldown by 0.25 s per rank on contact."),TEXT("A heavy hit starts +25% gun damage for 5 s.")};
  return Names[FMath::Clamp(N,0,11)];
 }
 const TCHAR* Layout(int Id){
  return Id==1?TEXT("D-pad left"):Id==2?TEXT("RB"):TEXT("R3");
 }
}
