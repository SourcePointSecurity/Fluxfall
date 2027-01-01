#pragma once
#include "CoreMinimal.h"
#include "Progress.h"
#include "CrewRules.h"
namespace Crew {
inline const TCHAR* Name(int H){static const TCHAR* N[]={TEXT("VEGA"),TEXT("MOSS"),TEXT("LUX"),TEXT("FLINT"),TEXT("NYX"),TEXT("SOL"),TEXT("ROOK"),TEXT("IRIS"),TEXT("TERN"),TEXT("BRIAR"),TEXT("LYRA"),TEXT("BERYL"),TEXT("ECHO"),TEXT("FERRIS"),TEXT("KORA"),TEXT("VALE"),TEXT("JUNO"),TEXT("CAIRN"),TEXT("RILL"),TEXT("ORRIS"),TEXT("SURI"),TEXT("KEST"),TEXT("ZIVA"),TEXT("GARR"),TEXT("IONE"),TEXT("HEXA"),TEXT("OMAR"),TEXT("SEYA"),TEXT("NOX"),TEXT("TYCHO"),TEXT("OONA"),TEXT("BRAX"),TEXT("TALA"),TEXT("ORIN"),TEXT("VEXA"),TEXT("ULIX"),TEXT("ZENO"),TEXT("AMRA"),TEXT("IVO"),TEXT("REKO"),TEXT("OPIA"),TEXT("WREN"),TEXT("NEVE"),TEXT("DORO"),TEXT("SUKO"),TEXT("JADA"),TEXT("VOSS"),TEXT("MYRA"),TEXT("ARIS"),TEXT("BECK"),TEXT("CETO"),TEXT("DIAN"),TEXT("ENZO"),TEXT("FAYE"),TEXT("GORO"),TEXT("HALI"),TEXT("IVAR"),TEXT("LUMI"),TEXT("PAX"),TEXT("YARA")};static_assert(UE_ARRAY_COUNT(N)==Count);return N[Valid(H)?H:0];}
inline const TCHAR* Power(int H){static const TCHAR* N[]={TEXT("Quickdraw"),TEXT("Sanctuary"),TEXT("Singularity"),TEXT("Firestorm"),TEXT("Phase step"),TEXT("Sun swarm"),TEXT("Aegis net"),TEXT("Tidal well"),TEXT("Updraft"),TEXT("Field Kite"),TEXT("Star Loom"),TEXT("Ward Bell"),TEXT("Backtrace"),TEXT("Lodestone"),TEXT("Sunsteel"),TEXT("Waystones"),TEXT("Slipcut"),TEXT("Tremor"),TEXT("Foxfire"),TEXT("Peal"),TEXT("Sunprint"),TEXT("Ramjet"),TEXT("Crosswind"),TEXT("Pile driver"),TEXT("Blue mercy"),TEXT("Hexcast"),TEXT("Brinehook"),TEXT("Gale crown"),TEXT("Blackout"),TEXT("Rivet gun"),TEXT("Stillwater"),TEXT("Crash rail"),TEXT("Frostwire"),TEXT("Moon twins"),TEXT("Glasshouse"),TEXT("Needler"),TEXT("Dead reckon"),TEXT("Flashfall"),TEXT("Wake mines"),TEXT("Fang mist"),TEXT("Suncatch"),TEXT("Pierce sky"),TEXT("Frost wheel"),TEXT("Bore line"),TEXT("Red tide"),TEXT("Wind relay"),TEXT("Hot mirror"),TEXT("Crownflare"),TEXT("Dawn fan"),TEXT("Bell return"),TEXT("Wellspring"),TEXT("Scissor rail"),TEXT("Bathysphere"),TEXT("Outriders"),TEXT("Breakwater"),TEXT("Wake drum"),TEXT("Pin rain"),TEXT("Moon pool"),TEXT("Long convoy"),TEXT("Vortex")};static_assert(UE_ARRAY_COUNT(N)==Count);return N[Valid(H)?H:0];}
inline FLinearColor Color(int H){
 if(OperatorRules::Valid(H)){
  static const FLinearColor Dye[]={
  {0.365f,1.000f,0.963f},
  {1.000f,0.510f,0.238f},
  {0.514f,1.000f,0.815f},
  {1.000f,0.881f,0.310f},
  {0.440f,0.984f,0.830f},
  {0.989f,0.790f,0.527f},
  {1.000f,0.235f,0.448f},
  {1.000f,0.598f,0.189f},
  {0.756f,0.713f,1.000f},
  {1.000f,0.400f,0.163f},
  {0.384f,0.891f,1.000f},
  {0.404f,0.979f,0.974f},
  {1.000f,0.584f,0.830f},
  {0.519f,0.989f,0.424f},
  {1.000f,0.497f,0.317f},
  {1.000f,0.776f,0.213f},
  {0.704f,1.000f,0.350f},
  {0.527f,1.000f,0.400f},
  {1.000f,0.891f,0.424f},
  {0.343f,0.870f,1.000f},
  {0.602f,0.891f,0.974f},
  {1.000f,0.881f,0.373f},
  {1.000f,0.416f,0.506f},
  {0.384f,1.000f,0.974f},
  {1.000f,0.358f,0.265f},
  {0.963f,0.638f,1.000f},
  {0.302f,1.000f,1.000f},
  {0.259f,1.000f,0.851f},
  {0.573f,1.000f,0.311f},
  {0.276f,0.752f,1.000f},
  {0.187f,1.000f,1.000f},
  {1.000f,1.000f,0.311f},
  {0.511f,1.000f,0.949f},
  {0.983f,1.000f,0.164f},
  {1.000f,0.349f,0.255f},
  {0.488f,1.000f,0.459f},
  {0.280f,0.966f,1.000f},
  {0.316f,1.000f,0.805f},
  };
  static_assert(UE_ARRAY_COUNT(Dye)==OperatorRules::Total);
  return Dye[H-OperatorRules::First];
 }
 if(H==Suri)return {.22f,.91f,.82f};if(H==Kest)return {1.f,.39f,.15f};if(H==Rill)return {1.f,.31f,.21f};if(H==Orris)return {.68f,.54f,1.f};if(H==Juno)return {1.f,.51f,.09f};if(H==Cairn)return {.48f,.95f,.69f};if(H==Kora)return {1.f,.68f,.18f};if(H==Vale)return {.18f,1.f,.76f};if(H==Echo)return {.19f,.95f,.88f};if(H==Ferris)return {.45f,.97f,.78f};if(H==Lyra)return {1.f,.23f,.68f};if(H==Beryl)return {1.f,.61f,.18f};if(H==Tern)return {.18f,.77f,1.f};if(H==Briar)return {.53f,.84f,.43f};if(H==6)return {.1f,1,.8f};if(H==7)return {1,.27f,.78f};if(H==3)return {1,.24f,.08f};if(H==4)return {.25f,.68f,1};if(H==5)return {1,.89f,.32f};return H==0?FLinearColor(1,.52f,.1f):H==1?FLinearColor(.14f,1,.45f):FLinearColor(.67f,.39f,1);}
inline int Rank(const UFluxSave* P,int Node){
 if(!P || !Valid(P->Hero) || !NodeValid(Node))return 0;
 const int Id=P->Hero*Nodes+Node;return P->HeroRanks.IsValidIndex(Id)?FMath::Clamp(P->HeroRanks[Id],0,2):0;
}
inline int Points(const UFluxSave* P){
 int Points=Budget(P->Shards);
 for(int I=0;I<6;I++)Points-=Rank(P,I);
 return FMath::Max(0,Points);
}
inline bool Open(const UFluxSave* P,int I){return P && Valid(P->Hero) && NodeValid(I) && (I<2||Rank(P,I-2)>=1);}
inline bool Learn(UFluxSave* P,int I){
 if(I<0||I>=6||Rank(P,I)>=2||!Open(P,I)||!Points(P))return false;
 P->HeroRanks.SetNumZeroed(RankSlots);P->HeroRanks[P->Hero*6+I]++;return true;
}
inline void Reset(UFluxSave* P){
 if(!P || !Valid(P->Hero))return;
 P->HeroRanks.SetNumZeroed(RankSlots);for(int I=0;I<6;I++)P->HeroRanks[P->Hero*6+I]=0;
}
inline float Cooldown(const UFluxSave* P){return CooldownFromRank(Rank(P,0));}
inline const TCHAR* Talent(int H,int I){
 static const TCHAR* T[][6]={{TEXT("Fast cycle"),TEXT("Trail runner"),TEXT("Hail of lead"),TEXT("Eagle eye"),TEXT("Long fuse"),TEXT("Fleet feet")},
 {TEXT("Triage"),TEXT("Field armor"),TEXT("First response"),TEXT("Siphon"),TEXT("Stabilize"),TEXT("Last refuge")},
 {TEXT("Resonance"),TEXT("Wide orbit"),TEXT("Crush"),TEXT("Null field"),TEXT("Black star"),TEXT("Shatter")},
 {TEXT("Pilot light"),TEXT("Searing touch"),TEXT("Afterburn"),TEXT("Incinerate"),TEXT("Hot streak"),TEXT("Furnace")},
 {TEXT("Displace"),TEXT("Echo"),TEXT("Assassinate"),TEXT("Afterimage"),TEXT("Heartseeker"),TEXT("Slipstream")},
 {TEXT("Radiance"),TEXT("Accelerator"),TEXT("Flare"),TEXT("Coronal loop"),TEXT("Reflector"),TEXT("Horizon")},
 {TEXT("Cold boot"),TEXT("Broadband"),TEXT("Capacitor"),TEXT("Refraction"),TEXT("Long watch"),TEXT("Recovery")},
 {TEXT("Afterglow"),TEXT("Event tide"),TEXT("Compression"),TEXT("Redshift"),TEXT("Time bend"),TEXT("Aftershock")},
 {TEXT("Turnaround"),TEXT("Lift fins"),TEXT("Runway"),TEXT("Air rudder"),TEXT("Landing zone"),TEXT("Aftershock")},
 {TEXT("Rewire"),TEXT("Long tether"),TEXT("Canopy"),TEXT("Bulwark"),TEXT("Reserve cell"),TEXT("Conduit")},
 {TEXT("Spin up"),TEXT("Long lens"),TEXT("Star core"),TEXT("Extra thread"),TEXT("Open shutter"),TEXT("Dazzle")},
 {TEXT("Retune"),TEXT("Wide bell"),TEXT("Amplifier"),TEXT("Deep chamber"),TEXT("Sustain"),TEXT("Echo shock")},
 {TEXT("Wind back"),TEXT("Long exposure"),TEXT("Overprint"),TEXT("Extra frame"),TEXT("Slow motion"),TEXT("Safety film")},
 {TEXT("Rewind"),TEXT("Long throw"),TEXT("Carbide"),TEXT("Extra tooth"),TEXT("Magnet"),TEXT("Static arc")},
 {TEXT("Draw speed"),TEXT("Long edge"),TEXT("Tempering"),TEXT("Sixth sense"),TEXT("Guard time"),TEXT("Concussion")},
 {TEXT("Quick set"),TEXT("Survey"),TEXT("Resonator"),TEXT("Broad base"),TEXT("Parallel"),TEXT("Keystone")},
 {TEXT("Fast wind"),TEXT("Long cast"),TEXT("Honed rim"),TEXT("Wide axle"),TEXT("Flywheel"),TEXT("Backspin")},
 {TEXT("Quick hitch"),TEXT("Long bore"),TEXT("Hot charge"),TEXT("Blast cap"),TEXT("Shell rack"),TEXT("Aftershock")},
 {TEXT("Kindle"),TEXT("Pathfinder"),TEXT("Wildfire"),TEXT("Chorus"),TEXT("Long tail"),TEXT("Cinders")},
 {TEXT("Refrain"),TEXT("Overtones"),TEXT("Brass"),TEXT("Grace"),TEXT("Round"),TEXT("Echo")},
 {TEXT("Quick exposure"),TEXT("Far sight"),TEXT("Concentrator"),TEXT("Shutter"),TEXT("Long day"),TEXT("Solar reserve")},
 {TEXT("Hot start"),TEXT("Long throw"),TEXT("Compressor"),TEXT("Tailwind"),TEXT("Second wind"),TEXT("Wide vanes")},
 {TEXT("Tailwind"),TEXT("Spar tips"),TEXT("Cutting edge"),TEXT("Wing beat"),TEXT("Second gust"),TEXT("Sight line")},
 {TEXT("Cold start"),TEXT("Broad die"),TEXT("Power stroke"),TEXT("Piston rate"),TEXT("Second anvil"),TEXT("Deep dent")},
 {TEXT("Clear water"),TEXT("Wide pool"),TEXT("Undercut"),TEXT("Fast current"),TEXT("High tide"),TEXT("Life spring")},
 {TEXT("Warm cell"),TEXT("Long link"),TEXT("Stinger"),TEXT("Buzz"),TEXT("Sixth cell"),TEXT("Stored charge")},
 {TEXT("Fast spool"),TEXT("Open barb"),TEXT("Deep barb"),TEXT("Winch"),TEXT("Extra knot"),TEXT("Heavy tackle")},
 {TEXT("First lift"),TEXT("Wingspan"),TEXT("Quill edge"),TEXT("Wing speed"),TEXT("Thermal"),TEXT("High glide")},
 {TEXT("Night air"),TEXT("Black arc"),TEXT("Iron fangs"),TEXT("Snap"),TEXT("Long night"),TEXT("Dark cover")},
 {TEXT("First nail"),TEXT("Wide sight"),TEXT("Steel core"),TEXT("Feed pawl"),TEXT("Spare stud"),TEXT("Loose rounds")},
 {TEXT("Low tide"),TEXT("Deep pool"),TEXT("Still heart"),TEXT("Clock shell"),TEXT("One more turn"),TEXT("Cold brine")},
 {TEXT("Kickoff"),TEXT("Wide gauge"),TEXT("Hard horn"),TEXT("Top speed"),TEXT("Rear axle"),TEXT("Overrun")},
 {TEXT("First spark"),TEXT("Long branch"),TEXT("Ice bite"),TEXT("Arc rate"),TEXT("Overcharge"),TEXT("Permafrost")},
 {TEXT("Draw speed"),TEXT("Blade arc"),TEXT("Sharp light"),TEXT("Footwork"),TEXT("Side cut"),TEXT("Moonlight")},
 {TEXT("Anneal"),TEXT("Tall pane"),TEXT("Edge chip"),TEXT("Quick set"),TEXT("Last pane"),TEXT("Silver lining")},
 {TEXT("Launch rail"),TEXT("Search cone"),TEXT("Long needle"),TEXT("Rotor speed"),TEXT("Aux cell"),TEXT("Reclaim")},
 {TEXT("Quick check"),TEXT("Line width"),TEXT("Dead center"),TEXT("Cycle bolt"),TEXT("Spare round"),TEXT("Paint target")},
 {TEXT("Bright start"),TEXT("Flare spread"),TEXT("Hot core"),TEXT("Drop rate"),TEXT("Flare rack"),TEXT("Hot ash")},
 {TEXT("Prime"),TEXT("Blast ring"),TEXT("Casing"),TEXT("Quick fuse"),TEXT("Spare mine"),TEXT("Stun cap")},
 {TEXT("First breath"),TEXT("Spray width"),TEXT("Venom sac"),TEXT("Fast spray"),TEXT("Deep lung"),TEXT("Caustic")},
 {TEXT("Dawn"),TEXT("Wide dome"),TEXT("Sunstroke"),TEXT("Bright beat"),TEXT("Last ray"),TEXT("Gold leaf")},
 {TEXT("Skyward"),TEXT("Broad point"),TEXT("Steel quill"),TEXT("Thrust rate"),TEXT("Back rank"),TEXT("Heavy point")},
 {TEXT("Free spin"),TEXT("Blade width"),TEXT("Serration"),TEXT("Bearing"),TEXT("One more cut"),TEXT("Whiteout")},
 {TEXT("Wind up"),TEXT("Bit size"),TEXT("Carbide"),TEXT("Drive belt"),TEXT("Cutting pass"),TEXT("Bedrock")},
 {TEXT("First swell"),TEXT("Wide basin"),TEXT("Current"),TEXT("High surf"),TEXT("Undercurrent"),TEXT("Tidal force")},
 {TEXT("Start line"),TEXT("Two lanes"),TEXT("Relay charge"),TEXT("Splits"),TEXT("Spare leg"),TEXT("Second wind")},
 {TEXT("Polish"),TEXT("Bounce reach"),TEXT("Mirror heat"),TEXT("Quick flash"),TEXT("Extra glint"),TEXT("Feed tray")},
 {TEXT("Bud break"),TEXT("Petal width"),TEXT("Bright thorn"),TEXT("Blossom rate"),TEXT("Seventh petal"),TEXT("Sweet sap")},
 {TEXT("Sunrise cue"),TEXT("Wider rays"),TEXT("East light"),TEXT("Flip spring"),TEXT("Outer vane"),TEXT("Solar ink")},
 {TEXT("Bell rope"),TEXT("Swing space"),TEXT("Bronze mass"),TEXT("Short return"),TEXT("Echo stroke"),TEXT("Bell shock")},
 {TEXT("Well key"),TEXT("Spill basin"),TEXT("Silt spark"),TEXT("Valve turn"),TEXT("High spring"),TEXT("Clean source")},
 {TEXT("Steel joint"),TEXT("Rail depth"),TEXT("Edge temper"),TEXT("Snap close"),TEXT("Second shear"),TEXT("Tong marks")},
 {TEXT("Airlock"),TEXT("Diving room"),TEXT("Test depth"),TEXT("Bleed valve"),TEXT("Final gauge"),TEXT("Deep current")},
 {TEXT("Launch clips"),TEXT("Crossdraft"),TEXT("Rider edge"),TEXT("Wing pulse"),TEXT("Tail guard"),TEXT("Split sprint")},
 {TEXT("Door chain"),TEXT("Shield span"),TEXT("Bolted face"),TEXT("Guard beat"),TEXT("Spare catch"),TEXT("Hull plate")},
 {TEXT("Skipper"),TEXT("Wide wake"),TEXT("Hard skin"),TEXT("Double beat"),TEXT("After roll"),TEXT("Surge wall")},
 {TEXT("Bolt lever"),TEXT("Pin spread"),TEXT("Spike depth"),TEXT("Crank feed"),TEXT("Pin bundle"),TEXT("Spark oil")},
 {TEXT("Tide watch"),TEXT("Halo reach"),TEXT("Bright water"),TEXT("Moonrise"),TEXT("Sister moon"),TEXT("Healing light")},
 {TEXT("Truck key"),TEXT("Truck bed"),TEXT("Steel rim"),TEXT("Fast lane"),TEXT("Last wagon"),TEXT("Road kit")},
 {TEXT("Spindle"),TEXT("Outer curl"),TEXT("Coil tension"),TEXT("Tight turn"),TEXT("Final coil"),TEXT("Inrush")},
 };
 static_assert(UE_ARRAY_COUNT(T)==Count);
 return Valid(H)&&NodeValid(I)?T[H][I]:TEXT("");
}
inline const TCHAR* Effect(int H,int I){
 static const TCHAR* T[][6]={{TEXT("2s faster Quickdraw"),TEXT("+6% running speed"),TEXT("+12% active damage"),TEXT("+8% headshot damage"),TEXT("+1s Quickdraw duration"),TEXT("Evade recharges 12% faster")},
 {TEXT("2s faster Sanctuary"),TEXT("Take 5% less damage"),TEXT("+15 barrier on cast"),TEXT("Heal 1.5% HP per kill"),TEXT("+1s Sanctuary duration"),TEXT("Heal +10 shield (50% HP cap)")},
 {TEXT("2s faster Singularity"),TEXT("+12% pull radius"),TEXT("+25% gravity damage"),TEXT("+0.6s stun duration"),TEXT("Kills restore 0.6s to power"),TEXT("+12% versus stunned foes")},
 {TEXT("2s faster Firestorm"),TEXT("+15% damage vs burning"),TEXT("+1s burn duration"),TEXT("+20% burn damage"),TEXT("+1s incendiary rounds"),TEXT("Kills restore 1s to power")},
 {TEXT("2s faster Phase step"),TEXT("+1s mark duration"),TEXT("+12% vs marked foes"),TEXT("+0.2s protection"),TEXT("Mark targets 2m farther"),TEXT("+1s stun on phase step")},
 {TEXT("2s faster Sun swarm"),TEXT("12% faster swarm attacks"),TEXT("+20% swarm damage"),TEXT("+1s swarm duration"),TEXT("+8 shield per swarm hit"),TEXT("+4m target acquisition")},
 {TEXT("2s faster Aegis net"),TEXT("+1m intercept radius"),TEXT("+12 barrier on cast"),TEXT("+25% returned bolt damage"),TEXT("+1s defense duration"),TEXT("+4 shield per interception")},
 {TEXT("2s faster Tidal well"),TEXT("+2m capture radius"),TEXT("+20% pulse damage"),TEXT("+12% gun damage in well"),TEXT("+1s field duration"),TEXT("Final pulse stuns for +0.5s")},
 {TEXT("2s faster Updraft"),TEXT("+55 cm/s vertical launch speed"),TEXT("+95 cm/s base forward speed"),TEXT("+9 points of air control"),TEXT("+0.7m base landing radius"),TEXT("+0.15s base landing stun")},
 {TEXT("2s faster Field Kite"),TEXT("+2m deployment range"),TEXT("+0.8m support radius"),TEXT("+1% max HP shield per pulse"),TEXT("+1s duration. Pulse 5 at rank 2."),TEXT("+2 mana per pulse")},
 {TEXT("2s faster Star Loom"),TEXT("+5m marking range"),TEXT("+18% base damage per strike"),TEXT("+1 distinct target"),TEXT("+0.5s to mark targets"),TEXT("+0.15s stun per target")},
 {TEXT("2s faster Ward Bell"),TEXT("+0.45m guard and +1m wave radius"),TEXT("+18% base damage per bolt"),TEXT("+2 hostile bolts held"),TEXT("+1s until the bell releases"),TEXT("+0.2s stun on release")},
 {TEXT("2s faster Backtrace"),TEXT("+4m replay reach"),TEXT("+15% base damage per shot"),TEXT("+1 replay shot"),TEXT("+0.08s base stun per shot"),TEXT("+2% HP shield on first hit")},
 {TEXT("2s faster Lodestone"),TEXT("+3.5m first throw reach"),TEXT("+17% base damage per hit"),TEXT("+1 distinct target"),TEXT("+2m reach between targets"),TEXT("+0.11s base stun per hit")},
 {TEXT("2s faster Sunsteel"),TEXT("+1.8m slash reach"),TEXT("+15% base strike damage"),TEXT("+0.09s perfect parry window"),TEXT("+0.12s guard before slash"),TEXT("+0.12s stun on regular foes")},
 {TEXT("2s faster Waystones"),TEXT("+2m placement reach"),TEXT("+15% base pulse damage"),TEXT("+0.6m total lane width"),TEXT("+1 target per pulse"),TEXT("+2.5% max HP shield on crossing")},
 {TEXT("2s faster Slipcut"),TEXT("+3m disc range"),TEXT("+14% base disc damage"),TEXT("+22cm cut radius"),TEXT("+1 maximum charge"),TEXT("+4% return damage per charge")},
 {TEXT("2s faster Tremor"),TEXT("+3m firing range"),TEXT("+13% base shell damage"),TEXT("+40cm blast radius"),TEXT("+1 shell and 1.6s deployment"),TEXT("+0.45s armor break")},
 {TEXT("2s faster Foxfire"),TEXT("+3m scout range"),TEXT("+16% base burst damage"),TEXT("Divert 1 extra attack"),TEXT("+0.6s before automatic return"),TEXT("+0.6m burst radius")},
 {TEXT("2s faster Peal"),TEXT("+2m finale range"),TEXT("+15% base chord damage"),TEXT("+45ms either side of a beat"),TEXT("+1 beat before the finale"),TEXT("+1 finale target")},
 {TEXT("2s faster Sunprint"),TEXT("+3m lens range"),TEXT("+14% base ray damage"),TEXT("0.08s faster between rays"),TEXT("+0.8s lens duration"),TEXT("+1 bright ray per spell")},
 {TEXT("2s faster Ramjet"),TEXT("+1.5m wave range"),TEXT("+14% base wave damage"),TEXT("Travel 1m less per wave"),TEXT("+0.9s turbine duration"),TEXT("+4 degrees on each side of the wave")},
 {TEXT("2s faster Crosswind"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.5s to the mark on each target")},
 {TEXT("2s faster Pile driver"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.12s stun on ordinary targets")},
 {TEXT("2s faster Blue mercy"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+1% HP per pulse inside the field")},
 {TEXT("2s faster Hexcast"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+1 mana per successful pulse")},
 {TEXT("2s faster Brinehook"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+55cm pull on ordinary targets")},
 {TEXT("2s faster Gale crown"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.4s sprint on contact")},
 {TEXT("2s faster Blackout"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+1.5% shield per pulse, up to 35%")},
 {TEXT("2s faster Rivet gun"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+4% magazine per successful pulse")},
 {TEXT("2s faster Stillwater"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.35s chill on ordinary targets")},
 {TEXT("2s faster Crash rail"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+55cm push on ordinary targets")},
 {TEXT("2s faster Frostwire"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.35s chill on ordinary targets")},
 {TEXT("2s faster Moon twins"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.5s to the mark on each target")},
 {TEXT("2s faster Glasshouse"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+2% shield on a catch, up to 35%")},
 {TEXT("2s faster Needler"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+1 mana per successful pulse")},
 {TEXT("2s faster Dead reckon"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.5s to the mark on each target")},
 {TEXT("2s faster Flashfall"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.4s burn on ordinary targets")},
 {TEXT("2s faster Wake mines"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.12s stun on ordinary targets")},
 {TEXT("2s faster Fang mist"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.4s burn on ordinary targets")},
 {TEXT("2s faster Suncatch"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+2% shield on a catch, up to 35%")},
 {TEXT("2s faster Pierce sky"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.4s to the stun on the final hit")},
 {TEXT("2s faster Frost wheel"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.35s chill on ordinary targets")},
 {TEXT("2s faster Bore line"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.4s to the stun on the final hit")},
 {TEXT("2s faster Red tide"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+55cm pull on ordinary targets")},
 {TEXT("2s faster Wind relay"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.4s sprint on contact")},
 {TEXT("2s faster Hot mirror"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+4% magazine per successful pulse")},
 {TEXT("2s faster Crownflare"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+1% HP on a successful pulse")},
 {TEXT("2s faster Dawn fan"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.5s to the mark on each target")},
 {TEXT("2s faster Bell return"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.12s stun on ordinary targets")},
 {TEXT("2s faster Wellspring"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+1% HP per pulse inside a spring")},
 {TEXT("2s faster Scissor rail"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.5s to the mark on each target")},
 {TEXT("2s faster Bathysphere"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+55 cm pull on ordinary targets")},
 {TEXT("2s faster Outriders"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.4s sprint on contact")},
 {TEXT("2s faster Breakwater"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+2% shield on a catch, up to 35%")},
 {TEXT("2s faster Wake drum"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+55 cm push on ordinary targets")},
 {TEXT("2s faster Pin rain"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+0.4s burn on ordinary targets")},
 {TEXT("2s faster Moon pool"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+1% HP on a successful pulse")},
 {TEXT("2s faster Long convoy"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+4% magazine per successful pulse")},
 {TEXT("2s faster Vortex"),TEXT("+12% base effect width"),TEXT("+14% base pulse damage"),TEXT("9% less base time between pulses"),TEXT("+1 pulse"),TEXT("+55 cm pull on ordinary targets")},
 };
 static_assert(UE_ARRAY_COUNT(T)==Count);
 return Valid(H)&&NodeValid(I)?T[H][I]:TEXT("");
}

inline int Choice(const UFluxSave* P,int Row){
 if(!P || !Valid(P->Hero) || Row<0 || Row>=Rows)return 0;
 const int Key=P->Hero*Rows+Row;
 return P->HeroChoices.IsValidIndex(Key)?ChoiceValue(P->Shards,Row,P->HeroChoices[Key]):0;
}
inline bool Select(UFluxSave* P,int Node){
 if(!P || !Valid(P->Hero) || !NodeValid(Node) || P->Shards<Requires(Node/2))return false;
 const int Row=Node/2, Pick=1+Node%2;
 if(Choice(P,Row)==Pick)return false;
 P->HeroChoices.SetNumZeroed(ChoiceSlots);
 P->HeroChoices[P->Hero*Rows+Row]=Pick;
 return true;
}
inline bool ClearChoice(UFluxSave* P,int Row){
 if(!Choice(P,Row))return false;
 P->HeroChoices[P->Hero*Rows+Row]=0;
 return true;
}
inline FCast Build(const UFluxSave* P){
 if(!P || !Valid(P->Hero))return {};
 int R[Nodes],C[Rows];
 for(int I=0;I<Nodes;++I)R[I]=Rank(P,I);
 for(int I=0;I<Rows;++I)C[I]=Choice(P,I);
 return Snapshot(P->Hero,R,C,P->Shards);
}
}
