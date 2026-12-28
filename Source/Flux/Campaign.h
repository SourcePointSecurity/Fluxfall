#pragma once
#include "CoreMinimal.h"
#include "SummitDuel.h"
namespace FluxRun {
 // Two wardens per eight sectors. Moving the first by one random sector
 // in either direction keeps both gaps in [3,5] without storing a schedule.
 inline int32 NextBoss(int32 Seed,int32 Wave){
  const int32 Base=((Wave-1)/8)*8;
  const int32 First=Base+FRandomStream(Seed^Base^0x574623).RandRange(3,5);
  return Wave<=First?First:Base+8;
 }
 inline int32 Biome(int32 Seed,int32 Wave){
  // Shuffle adjacent pairs without ever repeating a biome across a boundary.
  int32 Index=(Wave-1)%4;
  if(FRandomStream(Seed^((Wave-1)/2)*31271u).RandRange(0,1)) Index^=1;
  return 1+((Index+(Seed&3))%4);
 }
 inline int32 LegacyEncounter(int32 Seed,int32 Wave){
  const int32 Bosses[]={5,6,11,12,13,14,21,22,23,24};
  // All ten bosses appear once per shuffled rotation. Tier and environment vary independently.
  int32 I=(Wave-1)%10;
  FRandomStream R(int32(uint32(Seed)+uint32((Wave-1)/10)*1973u));
  int32 Order[]={0,1,2,3,4,5,6,7,8,9};
  for(int32 K=9;K>0;K--)Swap(Order[K],Order[R.RandRange(0,K)]);
  return Bosses[Order[I]];
 }
 inline constexpr int32 BossOrder[]={5,6,11,12,13,14,21,22,23,24,25,26,30,31,32};
 inline constexpr int32 BossCount=UE_ARRAY_COUNT(BossOrder);
 template<int32 N>
 inline int32 Rotation(int32 Seed,int32 Wave){
  static_assert(N>2&&N<=BossCount);
  // Preserve a complete deck. The final card is deterministic
  // for the previous shuffle even if the first two cards there were swapped.
  auto Shuffle=[&](int32 Deck,int32* Out){
   FRandomStream R(int32(uint32(Seed)+uint32(Deck)*1973u+0x5b73d917u));
   for(int32 K=0;K<N;K++)Out[K]=BossOrder[K];
   for(int32 K=N-1;K>0;K--)Swap(Out[K],Out[R.RandRange(0,K)]);
  };
  const int32 Deck=(Wave-1)/N,Slot=(Wave-1)%N;
  int32 Order[N];Shuffle(Deck,Order);
  if(Deck>0&&Slot<2){
   int32 Prev[N];Shuffle(Deck-1,Prev);
   if(Order[0]==Prev[N-1])Swap(Order[0],Order[1]);
  }
  return Order[Slot];
 }
 inline int32 TempestEncounter(int32 Seed,int32 Wave){return Rotation<12>(Seed,Wave);}
 inline int32 DriftEncounter(int32 Seed,int32 Wave){return Rotation<13>(Seed,Wave);}
 inline int32 CarillonEncounter(int32 Seed,int32 Wave){return Rotation<14>(Seed,Wave);}
 inline int32 Encounter(int32 Seed,int32 Wave){return Rotation<BossCount>(Seed,Wave);}
 inline int32 Chapter(int32 Wave){return ((Wave-1)/10)%30;}
 inline const TCHAR* ChapterName(int32 Wave){
  static const TCHAR* Names[]={TEXT("Lost signal"),TEXT("Glass frontier"),TEXT("The cold foundry"),TEXT("Supply lines"),TEXT("Blackout"),TEXT("Dead reckoning"),TEXT("The quarantine"),TEXT("Sky burial"),TEXT("Blind orbit"),TEXT("Sundown"),TEXT("The last relay"),TEXT("Homecoming"),
   TEXT("Afterlight"),TEXT("Spare parts"),TEXT("Blue district"),TEXT("The old port"),TEXT("Thin air"),TEXT("Relay six"),TEXT("Quarantine line"),TEXT("Signal thieves"),TEXT("Mirror city"),TEXT("Night crossing"),TEXT("Last tram"),TEXT("The vault"),TEXT("Ashfall"),TEXT("False dawn"),TEXT("Beacon hill"),TEXT("Long shadow"),TEXT("First light"),TEXT("Open channel")};
  return Names[Chapter(Wave)];
 }
 inline const TCHAR* Story(int32 Wave){
  static const TCHAR* Lines[]={TEXT("The city went quiet. Trace the distress call."),TEXT("Follow the evacuation beacons past the wall."),TEXT("The furnaces are making soldiers. Cut their power."),TEXT("Find the medics who stayed behind."),TEXT("The grid is dark. Bring back the eastern line."),TEXT("Someone is transmitting from inside the swarm."),TEXT("Hold the gates until the convoy crosses."),TEXT("The orbital lift is moving again. Secure its base."),TEXT("A stolen satellite is guiding the wardens."),TEXT("The signal is ours. Break the siege."),TEXT("Find the last relay before it burns out."),TEXT("Clear a road home for the survivors."),
   TEXT("A second flare. Rook needs a repair crew."),TEXT("Recover the machines that built the grid."),TEXT("Follow the blue lamps to the docks."),TEXT("The last tug is hauling a sealed reactor."),TEXT("Keep the cooling stacks online."),TEXT("Iris has found the source of the pulses."),TEXT("Escort the crew through the barriers."),TEXT("The swarm is copying our voices."),TEXT("Ignore the copies. Track the echo."),TEXT("Eclipse has cut off the sunlight."),TEXT("Defend the railhead until dawn."),TEXT("Citadel holds the reactor keys."),TEXT("Reach the towers above the smoke."),TEXT("That glow is a targeting beam. Move."),TEXT("Raise the last receiver."),TEXT("Draw the moth away from the signal."),TEXT("Restart the mirror array."),TEXT("Broadcast the route to every district.")};
  return Lines[Chapter(Wave)];
 }
 inline const TCHAR* Event(int32 Kind){
  static const TCHAR* EventNames[]={TEXT(""),TEXT("LOW GRAVITY"),TEXT("ION STORM"),TEXT("OVERDRIVE"),TEXT("NIGHT HUNT"),TEXT("MARKSMAN"),TEXT("GOLD RUSH"),TEXT("DEEP FREEZE")};
  return EventNames[Kind];
 }
 inline const TCHAR* Rule(int32 Kind){
  static const TCHAR* Rules[]={TEXT(""),TEXT("Higher jumps and longer air time"),TEXT("Dodge the red circles"),TEXT("Double spell recovery on kills"),TEXT("More assassins. Kills restore 4% HP"),TEXT("Critical kills grant 40 extra weapon XP"),TEXT("Extra elites. Each drops 12 bonus Alloy"),TEXT("Shatter stunned foes for a frost pulse")};
  return Rules[Kind];
 }
 inline const TCHAR* RelicName(int32 I){
  static const TCHAR* Names[]={TEXT("Empty socket"),TEXT("Aegis coil"),TEXT("Storm engine"),TEXT("Phase drive"),TEXT("Echo chamber"),TEXT("Phoenix cell"),TEXT("Blood capacitor")};
  return Names[FMath::Clamp(I,0,6)];
 }
 inline const TCHAR* RelicText(int32 I){
  static const TCHAR* Info[]={TEXT("Defeat a warden to recover a core"),TEXT("Healing grants a 40 HP shield"),TEXT("Every fourth hit arcs to nearby enemies"),TEXT("Dash twice as often and leave a blast"),TEXT("Nova erupts again after one second"),TEXT("Revive once per sector with 50% HP"),TEXT("Kills cut reload time and restore 5% HP")};
  return Info[FMath::Clamp(I,0,6)];
 }
 // Keep the first 16 sectors and the established shuffled deck untouched.
 // An additional warden from the Summit pool can only occupy a full arena.
 inline int32 SummitSlot(int32 Seed,int32 Wave){
  const int32 Group=SummitDuel::Chapter(Wave);
  if(Group<0)return INDEX_NONE;
  const int32 Begin=16+16*Group;
  const int32 Slot=SummitDuel::Late(Seed,Group)?NextBoss(Seed,Begin+9):Begin+8;
  return Wave==Slot?SummitDuel::Roster(Seed,Group):INDEX_NONE;
 }
 inline int32 FieldWarden(int32 Seed,int32 Wave){
  const int32 Extra=SummitSlot(Seed,Wave);
  return Extra==INDEX_NONE?Encounter(Seed,Wave):Extra;
 }
 inline const TCHAR* Name(int32 Type){
  static const TCHAR* Names[]={TEXT("Vanguard"),TEXT("Lancer"),TEXT("Bulwark"),TEXT("Wisp"),TEXT("Reaper"),TEXT("MOLTEN TITAN"),TEXT("THE SERAPH"),TEXT("Sentinel"),TEXT("Hornet"),TEXT("Harvester"),TEXT("Mender"),TEXT("THE KRAKEN"),TEXT("SUN KING"),TEXT("FORGEHEART"),TEXT("THE ORACLE"),TEXT("Bastion"),TEXT("Scorpion"),TEXT("Specter"),TEXT("Sapper"),TEXT("Monk"),TEXT("Wasp"),TEXT("THE HYDRA"),TEXT("THE REGENT"),TEXT("ECLIPSE"),TEXT("THE CITADEL"),TEXT("CARAPACE"),TEXT("NIMBUS"),TEXT("Prism"),TEXT("Weevil"),TEXT("Sentry"),TEXT("ORRERY"),TEXT("CARILLON"),TEXT("BRAMBLEHEART"),TEXT("THE NACRE"),TEXT("THE ANVIL"),TEXT("THE WEAVER")};
  return Names[FMath::Clamp(Type,0,int32(UE_ARRAY_COUNT(Names))-1)];
 }
}
