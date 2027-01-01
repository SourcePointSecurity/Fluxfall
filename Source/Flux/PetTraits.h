#pragma once
#include "PetLaw.h"

namespace FieldPet
{
struct FCard{
 const char *Name,*Type,*Signature,*About,*Branch[Trees];
};
inline constexpr FCard Cards[]={
 {"Faro","Ram","Aegis charge","Breaks a nearby windup and braces your shield.",{"Battering ram","Stone wall","Tremors"}},
 {"Gasket","Beetle","Field service","Strikes a target and feeds your magazine.",{"Loader","Blasting","Armorer"}},
 {"Nori","Axolotl","Mending wave","Attacks, heals you and restores mana.",{"Regrowth","River song","Bubble veil"}},
 {"Cirrus","Hawk","Target paint","Tags a foe for increased follow-up damage.",{"Farsight","Talon","Slipstream"}},
 {"Tock","Storm hare","Chain spark","Jolts up to three targets with an electric arc.",{"Lightning","Static","Momentum"}},
 {"Rime","Snow lynx","Frost pounce","Leaps onto a foe, freezes it and leaves it chilled.",{"Pounce","Glacier","Snow veil"}},
 {"Brim","Salamander","Cinder wake","Scorches a lane. Enemies crossing it take repeated fire damage.",{"Fire trail","Kiln","Stoke"}},
 {"Fin","Stingray","Surf arc","Soaks nearby foes and shocks them. Wet targets conduct more damage.",{"Wake","Conduct","Tide pool"}},
 {"Mica","Pangolin","Shale roll","Burrows under a foe and cracks its guard. Armored targets take a deeper mark.",{"Fault","Roll","Bastion"}},
 {"Lux","Moth","Lamp sip","Blinds attackers and draws health from a confirmed hit.",{"Siphon","Dazzle","Moon dust"}},
 {"Nacre","Sea turtle","Pearl dome","Intercepts bolts while reinforcing your shield.",{"Shell guard","Breakers","First aid"}},
 {"Ora","Moon jelly","Brine pulse","Soaks two enemies and blanks a ranged attack.",{"Brine","Lumens","Refraction"}},
 {"Skip","River otter","Pocket dive","Chills a foe and reloads your active weapon.",{"Scavenge","Ice line","Recovery"}},
 {"Rasp","Hammerhead","Shark bite","Tracks wounded enemies and exposes their armor.",{"Blood trail","Jawbreaker","Feeding"}},
 {"Chit","Fiddler crab","Pincer lock","Pins an attacker and deflects the next incoming bolt.",{"Clamps","Bulkhead","Drumbeat"}},
 {"Flit","Kingfisher","Needle dive","Singles out distant enemies and shortens Evade.",{"Skyline","Raking dive","Tailwind"}},
 {"Pogo","Mantis shrimp","Cavitation","Opens armor with a shock and accelerates Nova.",{"Shockwave","Prism claw","Compression"}},
 {"Coil","Nautilus","Shell siphon","Feeds on enemy energy, restoring health and mana.",{"Siphon","Salt mist","Gyroscope"}},
 {"Burr","Reef iguana","Solar spine","Ignites a path and drives attackers out of cover.",{"Coal seam","Ember fan","Sunstones"}},
 {"Silt","Ribbon eel","Arc stitch","Chains through wet targets and collects a guard charge.",{"Voltage","Stream","Safe harbor"}}
};
constexpr const FCard& Card(int Id){return Cards[Valid(Id)?Id-1:0];}
// Short, plain-language roles for the deployment portrait and first sighting.
inline constexpr const char* Roles[]={"Shields you","Feeds ammo","Heals you","Marks foes","Chains shocks",
 "Freezes prey","Lays fire","Soaks and arcs","Cracks armor","Drains foes",
 "Blocks fire","Dazes packs","Recovers ammo","Hunts weak foes","Pins attackers","Marks at range","Splits armor","Feeds spells","Burns lanes","Shocks wet foes"};
static_assert(sizeof(Roles)/sizeof(*Roles)==Count);
constexpr const char* Role(int Id){return Valid(Id)?Roles[Id-1]:"Solo";}
enum class EWhen : uint8_t{
 Always,Warning,Dodge,Low,Hurt,Pack,Close,Dry,Aim,Reload,Cast,Healthy,Spent,Far,Wounded,Boss,Armor,Total
};
enum class EStat : uint8_t{
 Power,Stun,Echo,Guard,Screen,Mend,Chain,Evade,Mark,Rounds,Tempo,Cure,Mana,Nova,Duration,
 Chill,Cinders,Soak,Breach,Daze,Drain,Total
};
struct FTalent{
 const char* Label;
 EWhen When;
 EStat Effect;
 float Value;
};
inline constexpr FTalent Talents[]={
 // Faro / Battering ram
 {"Iron crown",EWhen::Always,EStat::Power,0.17f},
 {"First strike",EWhen::Warning,EStat::Power,0.34f},
 {"Trailblazer",EWhen::Dodge,EStat::Power,0.38f},
 {"Stagger",EWhen::Always,EStat::Stun,0.46f},
 {"Headlong",EWhen::Always,EStat::Echo,0.70f},
 // Faro / Stone wall
 {"Capstone",EWhen::Always,EStat::Guard,3.00f},
 {"Redoubt",EWhen::Low,EStat::Guard,4.00f},
 {"Firm footing",EWhen::Hurt,EStat::Screen,1.00f},
 {"Stony hide",EWhen::Always,EStat::Mend,1.50f},
 {"Portcullis",EWhen::Always,EStat::Screen,5.00f},
 // Faro / Tremors
 {"Aftershock",EWhen::Always,EStat::Chain,1.00f},
 {"Flint",EWhen::Pack,EStat::Power,0.21f},
 {"Rockslide",EWhen::Close,EStat::Stun,0.29f},
 {"Rebound",EWhen::Always,EStat::Evade,0.90f},
 {"Ground fault",EWhen::Always,EStat::Mark,11.00f},
 // Gasket / Loader
 {"Belt drive",EWhen::Always,EStat::Rounds,5.00f},
 {"Empty clip",EWhen::Dry,EStat::Rounds,8.00f},
 {"Spot weld",EWhen::Aim,EStat::Power,0.26f},
 {"Auto clutch",EWhen::Always,EStat::Tempo,0.65f},
 {"Spare drum",EWhen::Always,EStat::Rounds,25.00f},
 // Gasket / Blasting
 {"Shrapnel",EWhen::Always,EStat::Chain,1.00f},
 {"Fuse",EWhen::Reload,EStat::Power,0.35f},
 {"Bomblets",EWhen::Pack,EStat::Power,0.24f},
 {"Shell shock",EWhen::Always,EStat::Stun,0.52f},
 {"Second fuse",EWhen::Always,EStat::Echo,0.67f},
 // Gasket / Armorer
 {"Plating",EWhen::Always,EStat::Guard,4.00f},
 {"Spare plate",EWhen::Hurt,EStat::Guard,4.00f},
 {"Heat sink",EWhen::Cast,EStat::Mana,8.00f},
 {"Field repair",EWhen::Always,EStat::Cure,4.00f},
 {"Arc weld",EWhen::Always,EStat::Mark,14.00f},
 // Nori / Regrowth
 {"New buds",EWhen::Always,EStat::Cure,2.00f},
 {"Cold spring",EWhen::Low,EStat::Cure,3.00f},
 {"High tide",EWhen::Healthy,EStat::Guard,6.00f},
 {"Rejuvenate",EWhen::Always,EStat::Mend,2.00f},
 {"Overflow",EWhen::Always,EStat::Guard,17.00f},
 // Nori / River song
 {"Flow",EWhen::Always,EStat::Mana,4.00f},
 {"Deep well",EWhen::Spent,EStat::Mana,8.00f},
 {"Spell pearl",EWhen::Cast,EStat::Power,0.46f},
 {"Ripples",EWhen::Always,EStat::Nova,1.80f},
 {"Ebb tide",EWhen::Always,EStat::Tempo,1.90f},
 // Nori / Bubble veil
 {"Foam",EWhen::Always,EStat::Screen,1.00f},
 {"Spray",EWhen::Close,EStat::Stun,0.30f},
 {"Rain",EWhen::Pack,EStat::Chain,1.00f},
 {"Pearl coat",EWhen::Always,EStat::Guard,7.00f},
 {"Undertow",EWhen::Always,EStat::Stun,1.15f},
 // Cirrus / Farsight
 {"Sightline",EWhen::Always,EStat::Mark,3.00f},
 {"High perch",EWhen::Far,EStat::Mark,5.00f},
 {"Dive focus",EWhen::Aim,EStat::Mark,4.00f},
 {"Long watch",EWhen::Always,EStat::Duration,1.70f},
 {"Open sky",EWhen::Always,EStat::Chain,2.00f},
 // Cirrus / Talon
 {"Razor beak",EWhen::Always,EStat::Power,0.19f},
 {"Execution",EWhen::Wounded,EStat::Power,0.38f},
 {"Big game",EWhen::Boss,EStat::Power,0.40f},
 {"Downstroke",EWhen::Always,EStat::Stun,0.45f},
 {"Twin talons",EWhen::Always,EStat::Echo,0.85f},
 // Cirrus / Slipstream
 {"Tailwind",EWhen::Always,EStat::Tempo,0.33f},
 {"Flyby",EWhen::Dodge,EStat::Tempo,0.56f},
 {"Updraft",EWhen::Reload,EStat::Rounds,10.00f},
 {"Wind shear",EWhen::Always,EStat::Evade,1.25f},
 {"Feather fan",EWhen::Always,EStat::Screen,4.00f},
 // Tock / Lightning
 {"Polarity",EWhen::Always,EStat::Power,0.17f},
 {"Conduction",EWhen::Pack,EStat::Power,0.22f},
 {"Capacitor",EWhen::Cast,EStat::Power,0.33f},
 {"Fork",EWhen::Always,EStat::Chain,1.00f},
 {"Thunderhead",EWhen::Always,EStat::Echo,0.65f},
 // Tock / Static
 {"Static cling",EWhen::Always,EStat::Stun,0.22f},
 {"Dynamo",EWhen::Aim,EStat::Mark,4.00f},
 {"Flicker",EWhen::Warning,EStat::Stun,0.28f},
 {"Current",EWhen::Always,EStat::Mana,10.00f},
 {"Blackout",EWhen::Always,EStat::Mark,10.00f},
 // Tock / Momentum
 {"Quick feet",EWhen::Always,EStat::Evade,0.55f},
 {"Live wire",EWhen::Dodge,EStat::Power,0.32f},
 {"Grounded",EWhen::Hurt,EStat::Guard,7.00f},
 {"Backbeat",EWhen::Always,EStat::Nova,1.60f},
 {"Overdrive",EWhen::Always,EStat::Tempo,1.55f},

 // Rime / Pounce
 {"Ice claws",EWhen::Always,EStat::Power,.16f},
 {"Ambush",EWhen::Far,EStat::Power,.36f},
 {"Spring step",EWhen::Dodge,EStat::Power,.34f},
 {"Soft landing",EWhen::Always,EStat::Evade,.90f},
 {"Second leap",EWhen::Always,EStat::Echo,.68f},
 // Rime / Glacier
 {"Hoarfrost",EWhen::Always,EStat::Chill,.65f},
 {"Cold snap",EWhen::Warning,EStat::Stun,.34f},
 {"Snow pack",EWhen::Pack,EStat::Chain,1.f},
 {"Rime fang",EWhen::Always,EStat::Stun,.41f},
 {"Whiteout",EWhen::Always,EStat::Chain,1.f},
 // Rime / Snow veil
 {"Fur lining",EWhen::Always,EStat::Guard,3.f},
 {"Drift",EWhen::Hurt,EStat::Screen,1.f},
 {"Still hunt",EWhen::Aim,EStat::Mark,5.f},
 {"Mist paws",EWhen::Always,EStat::Tempo,.48f},
 {"Ice shelter",EWhen::Always,EStat::Guard,11.f},

 // Brim / Fire trail
 {"Long fuse",EWhen::Always,EStat::Cinders,1.f},
 {"Firebreak",EWhen::Close,EStat::Screen,1.f},
 {"Kindling",EWhen::Pack,EStat::Power,.23f},
 {"Sear",EWhen::Always,EStat::Mark,7.f},
 {"Rekindle",EWhen::Always,EStat::Cinders,2.f},
 // Brim / Kiln
 {"Hot scales",EWhen::Always,EStat::Guard,4.f},
 {"Smelt",EWhen::Reload,EStat::Rounds,10.f},
 {"Anneal",EWhen::Low,EStat::Cure,3.f},
 {"Forge bell",EWhen::Always,EStat::Stun,.44f},
 {"Fire shell",EWhen::Always,EStat::Screen,5.f},
 // Brim / Stoke
 {"Flare",EWhen::Always,EStat::Power,.17f},
 {"Singe",EWhen::Wounded,EStat::Power,.36f},
 {"Fire eater",EWhen::Cast,EStat::Mana,8.f},
 {"Hot breath",EWhen::Always,EStat::Chain,1.f},
 {"Backdraft",EWhen::Always,EStat::Tempo,1.52f},

 // Fin / Wake
 {"Deep water",EWhen::Always,EStat::Soak,.70f},
 {"Break surf",EWhen::Dodge,EStat::Tempo,.55f},
 {"Salt spray",EWhen::Hurt,EStat::Guard,6.f},
 {"High water",EWhen::Always,EStat::Mark,8.f},
 {"Riptide",EWhen::Always,EStat::Chain,1.f},
 // Fin / Conduct
 {"Arc fin",EWhen::Always,EStat::Power,.15f},
 {"Rip current",EWhen::Cast,EStat::Power,.31f},
 {"Sea storm",EWhen::Pack,EStat::Power,.21f},
 {"Tingle",EWhen::Always,EStat::Stun,.33f},
 {"Double wave",EWhen::Always,EStat::Echo,.61f},
 // Fin / Tide pool
 {"Gills",EWhen::Always,EStat::Mana,5.f},
 {"Upwelling",EWhen::Spent,EStat::Mana,7.f},
 {"Beachhead",EWhen::Healthy,EStat::Rounds,7.f},
 {"Sea glass",EWhen::Always,EStat::Screen,2.f},
 {"Blue hour",EWhen::Always,EStat::Nova,2.2f},

 // Mica / Fault
 {"Split seam",EWhen::Always,EStat::Breach,4.f},
 {"Core drill",EWhen::Armor,EStat::Power,.36f},
 {"Bore sight",EWhen::Aim,EStat::Mark,4.f},
 {"Outcrop",EWhen::Always,EStat::Duration,1.3f},
 {"Rift",EWhen::Always,EStat::Mark,10.f},
 // Mica / Roll
 {"Ballast",EWhen::Always,EStat::Power,.17f},
 {"Ricochet",EWhen::Pack,EStat::Chain,1.f},
 {"Head start",EWhen::Reload,EStat::Tempo,.55f},
 {"Stone skip",EWhen::Always,EStat::Stun,.39f},
 {"Return roll",EWhen::Always,EStat::Echo,.69f},
 // Mica / Bastion
 {"Laminate",EWhen::Always,EStat::Guard,4.f},
 {"Cairn",EWhen::Low,EStat::Guard,5.f},
 {"Scree",EWhen::Warning,EStat::Screen,1.f},
 {"Brace",EWhen::Always,EStat::Mend,1.5f},
 {"Avalanche",EWhen::Always,EStat::Screen,4.f},

 // Lux / Siphon
 {"Long straw",EWhen::Always,EStat::Drain,1.5f},
 {"Hungry",EWhen::Low,EStat::Drain,2.f},
 {"Nectar",EWhen::Healthy,EStat::Mana,7.f},
 {"Dew drop",EWhen::Always,EStat::Mend,1.4f},
 {"Life lamp",EWhen::Always,EStat::Guard,13.f},
 // Lux / Dazzle
 {"Eye spots",EWhen::Always,EStat::Daze,.24f},
 {"Daybreak",EWhen::Warning,EStat::Daze,.30f},
 {"Halo",EWhen::Pack,EStat::Chain,1.f},
 {"Sun fleck",EWhen::Always,EStat::Power,.23f},
 {"Afterimage",EWhen::Always,EStat::Echo,.64f},
 // Lux / Moon dust
 {"Silk",EWhen::Always,EStat::Screen,1.f},
 {"Pollen",EWhen::Cast,EStat::Mark,6.f},
 {"Night flight",EWhen::Dodge,EStat::Evade,.75f},
 {"Glimmer",EWhen::Always,EStat::Mana,8.f},
 {"Full moon",EWhen::Always,EStat::Tempo,1.67f},
 // Nacre / Shell guard
 {"Inlaid plating",EWhen::Always,EStat::Guard,3.f},
 {"Spill guard",EWhen::Low,EStat::Guard,5.f},
 {"Shelter",EWhen::Hurt,EStat::Screen,2.f},
 {"Turning tide",EWhen::Always,EStat::Screen,1.f},
 {"Citadel",EWhen::Always,EStat::Mend,1.2f},
 // Nacre / Breakers
 {"Hammer shell",EWhen::Always,EStat::Power,.14f},
 {"Counterroll",EWhen::Warning,EStat::Stun,.36f},
 {"Rolling start",EWhen::Dodge,EStat::Power,.31f},
 {"Reef hammer",EWhen::Always,EStat::Stun,.45f},
 {"Split marble",EWhen::Always,EStat::Echo,.52f},
 // Nacre / First aid
 {"Life buoy",EWhen::Always,EStat::Cure,1.5f},
 {"Pressure valve",EWhen::Spent,EStat::Mana,7.f},
 {"Field salve",EWhen::Low,EStat::Cure,2.5f},
 {"Anchor line",EWhen::Always,EStat::Mend,.76f},
 {"Safe passage",EWhen::Always,EStat::Evade,1.3f},
 // Ora / Brine
 {"Foam net",EWhen::Always,EStat::Soak,.8f},
 {"Storm basin",EWhen::Pack,EStat::Power,.23f},
 {"Moon jelly",EWhen::Dodge,EStat::Soak,1.5f},
 {"Cold surf",EWhen::Always,EStat::Stun,.33f},
 {"Abyssal reach",EWhen::Always,EStat::Chain,1.f},
 // Ora / Lumens
 {"Nerve lights",EWhen::Always,EStat::Daze,.22f},
 {"Starlit drift",EWhen::Warning,EStat::Daze,.45f},
 {"Silver veil",EWhen::Hurt,EStat::Screen,1.f},
 {"Sundog",EWhen::Always,EStat::Tempo,.52f},
 {"Eclipse",EWhen::Always,EStat::Echo,.58f},
 // Ora / Refraction
 {"Sun scatter",EWhen::Always,EStat::Mana,3.f},
 {"Gale lens",EWhen::Cast,EStat::Mana,6.f},
 {"Slip lens",EWhen::Dodge,EStat::Guard,4.f},
 {"Broken glass",EWhen::Always,EStat::Power,.24f},
 {"Prism gate",EWhen::Always,EStat::Screen,2.f},
 // Skip / Scavenge
 {"Loose rounds",EWhen::Always,EStat::Rounds,4.f},
 {"Low water",EWhen::Dry,EStat::Rounds,8.f},
 {"Smart catch",EWhen::Reload,EStat::Tempo,.56f},
 {"Side pocket",EWhen::Always,EStat::Rounds,9.f},
 {"Reel it in",EWhen::Always,EStat::Evade,1.2f},
 // Skip / Ice line
 {"Shiver",EWhen::Always,EStat::Chill,.8f},
 {"Frozen wake",EWhen::Dodge,EStat::Chill,1.2f},
 {"Ice spike",EWhen::Aim,EStat::Power,.26f},
 {"White spray",EWhen::Always,EStat::Stun,.46f},
 {"Ice floe",EWhen::Always,EStat::Chain,1.f},
 // Skip / Recovery
 {"Warm meal",EWhen::Always,EStat::Cure,2.f},
 {"Lifebelt",EWhen::Hurt,EStat::Guard,4.f},
 {"Clear head",EWhen::Spent,EStat::Mana,8.f},
 {"Hasty mend",EWhen::Always,EStat::Mend,.7f},
 {"Twice shy",EWhen::Always,EStat::Echo,.59f},
 // Rasp / Blood trail
 {"Dash tooth",EWhen::Always,EStat::Power,.13f},
 {"Finish prey",EWhen::Wounded,EStat::Power,.34f},
 {"Long chase",EWhen::Far,EStat::Tempo,.47f},
 {"Lacerate",EWhen::Always,EStat::Drain,2.f},
 {"Second bite",EWhen::Always,EStat::Echo,.59f},
 // Rasp / Jawbreaker
 {"Serration",EWhen::Always,EStat::Breach,4.f},
 {"Saw jaw",EWhen::Armor,EStat::Mark,4.f},
 {"Lure",EWhen::Boss,EStat::Duration,1.2f},
 {"Steel trap",EWhen::Always,EStat::Mark,5.f},
 {"Vise grip",EWhen::Always,EStat::Stun,.72f},
 // Rasp / Feeding
 {"Trawl",EWhen::Always,EStat::Drain,1.f},
 {"Iron feast",EWhen::Low,EStat::Drain,2.f},
 {"Blood rush",EWhen::Wounded,EStat::Evade,.56f},
 {"Reef runner",EWhen::Always,EStat::Tempo,.6f},
 {"Full belly",EWhen::Always,EStat::Guard,9.f},
 // Chit / Clamps
 {"Toe pinch",EWhen::Always,EStat::Stun,.28f},
 {"Tell breaker",EWhen::Warning,EStat::Power,.31f},
 {"Squeeze",EWhen::Close,EStat::Stun,.37f},
 {"Power claw",EWhen::Always,EStat::Power,.26f},
 {"Crush line",EWhen::Always,EStat::Chain,1.f},
 // Chit / Bulkhead
 {"Carapace",EWhen::Always,EStat::Guard,3.f},
 {"Quick cover",EWhen::Hurt,EStat::Guard,5.f},
 {"Tide shield",EWhen::Pack,EStat::Screen,1.f},
 {"Iron lid",EWhen::Always,EStat::Screen,1.f},
 {"Lifeguard",EWhen::Always,EStat::Cure,5.f},
 // Chit / Drumbeat
 {"Quickstep",EWhen::Always,EStat::Tempo,.34f},
 {"Sideways",EWhen::Dodge,EStat::Evade,.64f},
 {"Fast hands",EWhen::Reload,EStat::Rounds,7.f},
 {"War drum",EWhen::Always,EStat::Nova,.9f},
 {"Double beat",EWhen::Always,EStat::Echo,.62f},
 // Flit / Skyline
 {"Clear air",EWhen::Always,EStat::Mark,3.f},
 {"Long sight",EWhen::Far,EStat::Mark,4.f},
 {"Hover",EWhen::Aim,EStat::Duration,1.3f},
 {"Skylight",EWhen::Always,EStat::Power,.2f},
 {"Guide star",EWhen::Always,EStat::Duration,2.2f},
 // Flit / Raking dive
 {"Pinion rake",EWhen::Always,EStat::Power,.15f},
 {"Power dive",EWhen::Healthy,EStat::Power,.24f},
 {"Needle eye",EWhen::Wounded,EStat::Mark,4.f},
 {"Riposte",EWhen::Always,EStat::Stun,.37f},
 {"Double dive",EWhen::Always,EStat::Echo,.61f},
 // Flit / Tailwind
 {"Wind slip",EWhen::Always,EStat::Evade,.39f},
 {"Return flight",EWhen::Reload,EStat::Tempo,.51f},
 {"Blue nimbus",EWhen::Cast,EStat::Mana,6.f},
 {"Whirlwind",EWhen::Always,EStat::Nova,.79f},
 {"Flight circle",EWhen::Always,EStat::Chain,1.f},
 // Pogo / Shockwave
 {"Pressure ring",EWhen::Always,EStat::Power,.15f},
 {"Windup",EWhen::Close,EStat::Power,.23f},
 {"Hydroshock",EWhen::Warning,EStat::Stun,.37f},
 {"Sonic kick",EWhen::Always,EStat::Stun,.38f},
 {"Cascade",EWhen::Always,EStat::Chain,1.f},
 // Pogo / Prism claw
 {"Shard point",EWhen::Always,EStat::Breach,4.f},
 {"Prism cut",EWhen::Armor,EStat::Mark,4.f},
 {"Royal flush",EWhen::Boss,EStat::Power,.21f},
 {"Glint",EWhen::Always,EStat::Duration,1.75f},
 {"Split light",EWhen::Always,EStat::Echo,.54f},
 // Pogo / Compression
 {"Spring coil",EWhen::Always,EStat::Nova,.47f},
 {"Counterflow",EWhen::Hurt,EStat::Guard,5.f},
 {"Half tide",EWhen::Spent,EStat::Mana,7.f},
 {"Rearm",EWhen::Always,EStat::Rounds,12.f},
 {"Detonation",EWhen::Always,EStat::Nova,1.4f},
 // Coil / Siphon
 {"Inner spring",EWhen::Always,EStat::Drain,.95f},
 {"Gather",EWhen::Low,EStat::Drain,2.f},
 {"Harvester",EWhen::Wounded,EStat::Mana,6.f},
 {"Fresh drink",EWhen::Always,EStat::Mend,.75f},
 {"Healing rain",EWhen::Always,EStat::Cure,4.f},
 // Coil / Salt mist
 {"Pale veil",EWhen::Always,EStat::Daze,.22f},
 {"Blank shot",EWhen::Warning,EStat::Daze,.37f},
 {"Foam fence",EWhen::Pack,EStat::Screen,2.f},
 {"Deflect",EWhen::Always,EStat::Screen,1.f},
 {"Ghost shell",EWhen::Always,EStat::Chain,1.f},
 // Coil / Gyroscope
 {"Coiling",EWhen::Always,EStat::Mana,4.f},
 {"Second wind",EWhen::Cast,EStat::Tempo,.53f},
 {"Ebb",EWhen::Spent,EStat::Mana,7.f},
 {"Sailcloth",EWhen::Always,EStat::Evade,.89f},
 {"Returning arc",EWhen::Always,EStat::Echo,.52f},
 // Burr / Coal seam
 {"Hot coals",EWhen::Always,EStat::Cinders,1.f},
 {"Cinder patch",EWhen::Pack,EStat::Power,.23f},
 {"Sun bath",EWhen::Healthy,EStat::Cinders,1.f},
 {"Smolder",EWhen::Always,EStat::Tempo,.49f},
 {"Ash field",EWhen::Always,EStat::Cinders,2.f},
 // Burr / Ember fan
 {"Flint tooth",EWhen::Always,EStat::Power,.17f},
 {"Quick flare",EWhen::Dodge,EStat::Power,.29f},
 {"Spine toss",EWhen::Far,EStat::Stun,.26f},
 {"Crown sparks",EWhen::Always,EStat::Chain,1.f},
 {"Flashover",EWhen::Always,EStat::Echo,.62f},
 // Burr / Sunstones
 {"Lava plate",EWhen::Always,EStat::Guard,3.f},
 {"Warm heart",EWhen::Low,EStat::Cure,3.f},
 {"Hard scales",EWhen::Hurt,EStat::Screen,1.f},
 {"Earthfire",EWhen::Always,EStat::Nova,.85f},
 {"Hot spring",EWhen::Always,EStat::Mend,1.32f},
 // Silt / Voltage
 {"Copper coil",EWhen::Always,EStat::Power,.14f},
 {"Scale charge",EWhen::Armor,EStat::Power,.28f},
 {"Cross current",EWhen::Pack,EStat::Stun,.26f},
 {"Contact",EWhen::Always,EStat::Stun,.43f},
 {"Fork lightning",EWhen::Always,EStat::Chain,1.f},
 // Silt / Stream
 {"Long current",EWhen::Always,EStat::Soak,1.f},
 {"Wet season",EWhen::Cast,EStat::Mana,5.f},
 {"Quick stream",EWhen::Dodge,EStat::Tempo,.58f},
 {"Eddy",EWhen::Always,EStat::Evade,.66f},
 {"Counterwave",EWhen::Always,EStat::Echo,.55f},
 // Silt / Safe harbor
 {"Slip knot",EWhen::Always,EStat::Guard,3.f},
 {"Life line",EWhen::Low,EStat::Guard,4.f},
 {"Surge barrier",EWhen::Hurt,EStat::Screen,1.f},
 {"Mooring",EWhen::Always,EStat::Cure,3.f},
 {"Lightning rod",EWhen::Always,EStat::Screen,2.f}
};
static_assert(sizeof(Cards)/sizeof(Cards[0])==Count);
static_assert(sizeof(Talents)/sizeof(Talents[0])==Count*Nodes);
constexpr const FTalent& Talent(int Id,int Index)
{
 return Talents[(Valid(Id)?Id-1:0)*Nodes+(Node(Index)?Index:0)];
}
struct FSignal{
 bool Winding=false,Dodged=false,Hurt=false,Crowd=false,Aimed=false,Loaded=false,Spell=false,Warden=false;
 float HP=1,Enemy=1,Magazine=1,Mana=1,Distance=0;
 bool Plated=false;
 constexpr bool Check(EWhen W)const{
  switch(W){
   case EWhen::Always:return true;
   case EWhen::Warning:return Winding;
   case EWhen::Dodge:return Dodged;
   case EWhen::Low:return HP<.5f;
   case EWhen::Hurt:return Hurt;
   case EWhen::Pack:return Crowd;
   case EWhen::Close:return Distance<=7;
   case EWhen::Dry:return Magazine<=.35f;
   case EWhen::Aim:return Aimed;
   case EWhen::Reload:return Loaded;
   case EWhen::Cast:return Spell;
   case EWhen::Healthy:return HP>=.8f;
   case EWhen::Spent:return Mana<=.5f;
   case EWhen::Far:return Distance>=14;
   case EWhen::Wounded:return Enemy<=.4f;
   case EWhen::Boss:return Warden;
   case EWhen::Armor:return Plated;
   default:return false;
  }
 }
};
// Cooldown and range are owned by the selected species. Talent values are
// also the source for rank previews in the menu. Nothing rolls random stats.
struct FAbility{
 float Range,Period,Strike;
};
inline constexpr FAbility Calls[]={{18,6.5f,.32f},{23,6.f,.275f},{20,7.5f,.17f},{34,5.5f,.30f},{22,6.5f,.265f},
 {24,6.f,.285f},{19,6.5f,.205f},{25,6.5f,.215f},{21,6.f,.285f},{22,7.f,.215f},
 {20.f,7.f,0.19f},{23.f,6.65f,0.205f},{22.f,5.8f,0.234f},{29.f,6.3f,0.303f},{18.f,5.65f,0.247f},{37.f,5.7f,0.27f},{19.f,6.25f,0.262f},{21.f,7.4f,0.19f},{20.f,6.95f,0.195f},{26.f,6.75f,0.199f}};
static_assert(sizeof(Calls)/sizeof(*Calls)==Count);
constexpr FAbility Call(int Id){return Valid(Id)?Calls[Id-1]:FAbility{0,0,0};}
constexpr float Initial(int Id){return Valid(Id)?2.3f:0;}
struct FAction{
 float Values[int(EStat::Total)]={};
 int Enabled=0;
 constexpr float Read(EStat Stat)const{return Stat<EStat::Total?Values[int(Stat)]:0.f;}
 constexpr void Add(EStat Stat,float Value){if(Stat<EStat::Total)Values[int(Stat)]+=Value;}
 constexpr float Period(int Id)const{
  const float Seconds=Call(Id).Period-Read(EStat::Tempo);
  return Seconds<3.2f?3.2f:Seconds;
 }
 constexpr int Hits()const{return 1+Clamp(int(Read(EStat::Chain)),0,3);}
 constexpr float Strength(int Id)const{return Call(Id).Strike*(1+Read(EStat::Power));}
};
constexpr FAction Prepare(int Id,int CleanCode,const FSignal& Signal)
{
 FAction A;
 if(!Valid(Id))return A;
 switch(Id){
  case Faro:A.Add(EStat::Guard,7);A.Add(EStat::Stun,.70f);break;
  case Gasket:A.Add(EStat::Rounds,12);break;
  case Nori:A.Add(EStat::Cure,7);A.Add(EStat::Mana,11);break;
  case Cirrus:A.Add(EStat::Mark,12);break;
  case Tock:A.Add(EStat::Chain,2);A.Add(EStat::Stun,.31f);break;
  case Rime:A.Add(EStat::Chill,2.4f);A.Add(EStat::Stun,.65f);break;
  case Brim:A.Add(EStat::Cinders,3);break;
  case Fin:A.Add(EStat::Soak,3);A.Add(EStat::Chain,2);break;
  case Mica:A.Add(EStat::Breach,12);A.Add(EStat::Mark,8);break;
  case Lux:A.Add(EStat::Daze,1.05f);A.Add(EStat::Drain,5);break;
  case Nacre:A.Add(EStat::Guard,7.f);A.Add(EStat::Screen,2.f);break;
  case Ora:A.Add(EStat::Soak,3.f);A.Add(EStat::Daze,.80f);A.Add(EStat::Chain,1.f);break;
  case Skip:A.Add(EStat::Rounds,10.f);A.Add(EStat::Chill,1.65f);break;
  case Rasp:A.Add(EStat::Mark,8.f);A.Add(EStat::Breach,7.f);A.Add(EStat::Drain,2.f);break;
  case Chit:A.Add(EStat::Stun,.85f);A.Add(EStat::Screen,1.f);break;
  case Flit:A.Add(EStat::Mark,10.f);A.Add(EStat::Evade,.75f);break;
  case Pogo:A.Add(EStat::Mark,6.f);A.Add(EStat::Breach,12.f);A.Add(EStat::Nova,.95f);break;
  case Coil:A.Add(EStat::Mana,10.f);A.Add(EStat::Drain,4.f);A.Add(EStat::Daze,.55f);break;
  case Burr:A.Add(EStat::Cinders,3.f);A.Add(EStat::Stun,.36f);break;
  case Silt:A.Add(EStat::Chain,2.f);A.Add(EStat::Soak,2.5f);A.Add(EStat::Guard,4.f);break;
  default:break;
 }
 for(int I=0;I<Nodes;I++){
  const int Points=Rank(CleanCode,I);
  if(!Points)continue;
  const FTalent& T=Talent(Id,I);
  if(Signal.Check(T.When)){
   A.Add(T.Effect,T.Value*Points);A.Enabled|=1<<I;
  }
 }
 return A;
}
}
