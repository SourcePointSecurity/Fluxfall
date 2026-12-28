#pragma once
#include "CoreMinimal.h"
#include "Progress.h"
#include "CrewRules.h"
namespace Crew {
inline const TCHAR* Name(int H){static const TCHAR* N[]={TEXT("VEGA"),TEXT("MOSS"),TEXT("LUX"),TEXT("FLINT"),TEXT("NYX"),TEXT("SOL"),TEXT("ROOK"),TEXT("IRIS"),TEXT("TERN"),TEXT("BRIAR"),TEXT("LYRA"),TEXT("BERYL"),TEXT("ECHO"),TEXT("FERRIS"),TEXT("KORA"),TEXT("VALE"),TEXT("JUNO"),TEXT("CAIRN"),TEXT("RILL"),TEXT("ORRIS"),TEXT("SURI"),TEXT("KEST")};static_assert(UE_ARRAY_COUNT(N)==Count);return N[Valid(H)?H:0];}
inline const TCHAR* Power(int H){static const TCHAR* N[]={TEXT("Quickdraw"),TEXT("Sanctuary"),TEXT("Singularity"),TEXT("Firestorm"),TEXT("Phase step"),TEXT("Sun swarm"),TEXT("Aegis net"),TEXT("Tidal well"),TEXT("Updraft"),TEXT("Field Kite"),TEXT("Star Loom"),TEXT("Ward Bell"),TEXT("Backtrace"),TEXT("Lodestone"),TEXT("Sunsteel"),TEXT("Waystones"),TEXT("Slipcut"),TEXT("Tremor"),TEXT("Foxfire"),TEXT("Peal"),TEXT("Sunprint"),TEXT("Ramjet")};static_assert(UE_ARRAY_COUNT(N)==Count);return N[Valid(H)?H:0];}
inline FLinearColor Color(int H){if(H==Suri)return {.22f,.91f,.82f};if(H==Kest)return {1.f,.39f,.15f};if(H==Rill)return {1.f,.31f,.21f};if(H==Orris)return {.68f,.54f,1.f};if(H==Juno)return {1.f,.51f,.09f};if(H==Cairn)return {.48f,.95f,.69f};if(H==Kora)return {1.f,.68f,.18f};if(H==Vale)return {.18f,1.f,.76f};if(H==Echo)return {.19f,.95f,.88f};if(H==Ferris)return {.45f,.97f,.78f};if(H==Lyra)return {1.f,.23f,.68f};if(H==Beryl)return {1.f,.61f,.18f};if(H==Tern)return {.18f,.77f,1.f};if(H==Briar)return {.53f,.84f,.43f};if(H==6)return {.1f,1,.8f};if(H==7)return {1,.27f,.78f};if(H==3)return {1,.24f,.08f};if(H==4)return {.25f,.68f,1};if(H==5)return {1,.89f,.32f};return H==0?FLinearColor(1,.52f,.1f):H==1?FLinearColor(.14f,1,.45f):FLinearColor(.67f,.39f,1);}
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
 {TEXT("Hot start"),TEXT("Long throw"),TEXT("Compressor"),TEXT("Tailwind"),TEXT("Second wind"),TEXT("Wide vanes")}};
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
 {TEXT("2s faster Ramjet"),TEXT("+1.5m wave range"),TEXT("+14% base wave damage"),TEXT("Travel 1m less per wave"),TEXT("+0.9s turbine duration"),TEXT("+4 degrees on each side of the wave")}};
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
