#pragma once
#include "VocationRules.h"
#include "EdgeLaw.h"

// Class experience is earned on the active save, never part of a swappable
// loadout. Banks are monotonic, capped and independent of operator level.
namespace FluxMastery
{
 constexpr int MaxRank=30;
 constexpr int Milestones[]={3,6,10,15,21};
 constexpr int Cost(int Rank){
  const int Step=Rank-1;
  return Rank<1||Rank>=MaxRank?0:60+Step*(21+2*Step);
 }
 constexpr int Target(int Rank){
  const int N=Rank<=1?0:Rank>MaxRank?MaxRank-1:Rank-1;
  return N*60+21*N*(N-1)/2+(N-1)*N*(2*N-1)/3;
 }
 constexpr int Full=Target(MaxRank);
 constexpr int Rank(int XP){
  int Lo=1,Hi=MaxRank;
  while(Lo<Hi){const int Mid=(Lo+Hi+1)/2;if(XP>=Target(Mid))Lo=Mid;else Hi=Mid-1;}
  return Lo;
 }
 constexpr int Advance(int XP,int Earned){
  const int Old=XP<0?0:XP>Full?Full:XP;
  return Earned<=0?Old:Earned>=Full-Old?Full:Old+Earned;
 }
 constexpr int Bonus(int Rank){
  int Sum=0;for(int T:Milestones)Sum+=int(Rank>=T);return Sum;
 }
 constexpr int Budget(int Level,int Rank){
  const int Count=FluxClasses::Points(Level)+Bonus(Rank);
  return Count>FluxClasses::Budget?FluxClasses::Budget:Count;
 }
 constexpr int Next(int Rank){
  for(int M:Milestones)if(M>Rank)return M;
  return 0;
 }
 // Eligible for genuine kills only. The player who fires a finishing
 // signature gets the same progress as a shot or a melee hit.
 constexpr int Reward(bool Warden,bool Elite,bool InPower){
  return (Warden?55:Elite?10:5)+(InPower?2:0);
 }
 enum EArm:int { Rifle,Sidearm,Shotgun,Heavy,SMG,Marksman,Launcher,Energy,Bow,Oddity,Arms };
 constexpr const char* ArmNames[]={"Rifle","Sidearm","Shotgun","Machine gun","SMG","Marksman","Launcher","Energy","Bow","Special"};
 // Ordered by model ID, not by inventory order. Adding a model also requires
 // making its matches explicit. Burst rifles and carbines share Rifle.
 constexpr EArm Line[]={
  Rifle,Sidearm,Shotgun,Heavy,SMG,Marksman,Rifle,Sidearm,Shotgun,Marksman,Heavy,SMG,
  Rifle,Marksman,Shotgun,SMG,Heavy,Rifle,Rifle,Shotgun,Marksman,Heavy,
  Rifle,Launcher,Energy,Oddity,Bow,Shotgun,Energy,Oddity,
  Sidearm,Heavy,Shotgun,Rifle,Launcher,Sidearm,Launcher,Oddity,Energy,
  Rifle,Shotgun,Energy,Heavy,Rifle,Heavy,Heavy,Sidearm,
  Bow,Shotgun,Energy,Marksman,Heavy,Sidearm,SMG,Sidearm,Marksman,Shotgun,
  Energy,Sidearm,Marksman,Heavy,
  Rifle,Sidearm,Marksman,Shotgun,Heavy,Oddity,
  Rifle,Sidearm,Shotgun,Marksman,Heavy,SMG,Oddity,Energy,Bow,Launcher,Sidearm,
  Rifle,Sidearm,Bow,Energy,Shotgun,Launcher,Marksman,Heavy,SMG,Oddity,Bow,
  Heavy,Sidearm,Shotgun,SMG,Launcher,Energy,Rifle,Marksman,Oddity,Sidearm,Launcher,
  Launcher,SMG,Rifle,Sidearm,Marksman,Shotgun,Bow,Heavy,Energy,SMG,Sidearm,
  Oddity,Rifle,Shotgun,Launcher,Marksman,Bow,Energy,Sidearm,Rifle,Shotgun,Marksman,
  Heavy,Bow,Oddity,Launcher,SMG,Energy,Sidearm,Shotgun,Rifle,Heavy,Launcher,
  Marksman,
  Rifle,Sidearm,Heavy,Marksman,SMG,Bow,Shotgun,Energy,Launcher,Oddity,Sidearm,Shotgun,Marksman,SMG,Heavy,Rifle,Bow,Rifle,Sidearm,Energy,Heavy,SMG,Launcher,Marksman,Bow,Shotgun,Oddity,Energy,Launcher,Sidearm,Heavy,Shotgun,SMG,Marksman
 };
 constexpr int Models=sizeof(Line)/sizeof(*Line);
 struct FKit {EArm Main,Alt;int Edge,Plate,Spell,Second;const char* Mark;};
 // Arm pairs, melee family, armor, two spell schools and a unique crest.
 constexpr FKit Kits[]={
  {Rifle,Heavy,1,5,1,7,"Brass anchor"},
  {SMG,Sidearm,2,0,4,6,"Harbor lamp"},
  {Energy,Oddity,7,9,5,0,"Veiled page"},
  {Shotgun,Rifle,7,3,7,4,"Altar shield"},
  {Energy,Sidearm,2,2,1,0,"Solar prism"},
  {Shotgun,SMG,0,5,6,1,"Front line"},
  {Sidearm,Bow,5,4,5,2,"Lost shadow"},
  {Shotgun,Heavy,3,8,1,3,"Red wake"},
  {Oddity,Energy,5,9,5,6,"Last covenant"},
  {Bow,Heavy,5,2,3,5,"Grave lantern"},
  {Marksman,Bow,4,6,3,6,"Trail feather"},
  {Rifle,Launcher,1,5,0,7,"Watch gear"},
  {Sidearm,Marksman,0,1,7,1,"Golden spur"},
  {Bow,Oddity,4,0,6,4,"Green heart"},
  {SMG,Oddity,6,4,4,0,"Open palm"},
  {Rifle,Sidearm,2,7,7,3,"Refrain"},
  {Marksman,Energy,7,9,5,2,"Borrowed hour"},
  {Rifle,Bow,3,7,3,4,"Hunting horn"},
  {Sidearm,Shotgun,0,6,7,5,"White glove"},
  {Energy,Heavy,2,4,0,4,"Storm knot"},
  {Launcher,SMG,3,8,1,7,"Live ember"},
  {Energy,Marksman,4,3,2,4,"Glass crown"},
  {Launcher,Heavy,1,5,1,6,"Hot fuse"},
  {Sidearm,Shotgun,0,4,4,7,"Brine crest"},
  {Bow,Oddity,4,0,4,7,"Breaker crest"},
  {Launcher,SMG,3,5,1,5,"Pumice crest"},
  {Energy,Heavy,4,2,0,7,"Relay crest"},
  {Shotgun,Rifle,7,4,4,7,"Coral crest"},
  {Shotgun,Heavy,3,8,1,5,"Torch crest"},
  {Heavy,Oddity,1,6,0,7,"Knuckle crest"},
  {Rifle,Sidearm,2,0,4,7,"Drizzle crest"},
  {Rifle,Heavy,1,5,1,7,"Smelter crest"},
  {Launcher,Heavy,1,2,0,5,"Dynamos crest"},
  {Bow,Marksman,4,4,4,7,"Marlin crest"},
  {SMG,Sidearm,2,8,1,7,"Hearth crest"},
  {Energy,Sidearm,2,6,0,5,"Stormbird crest"},
  {Sidearm,Bow,5,0,4,5,"Breakwater crest"},
  {Energy,Marksman,4,5,1,2,"Vitreous crest"},
  {Energy,Oddity,7,2,0,2,"Boreal crest"},
  {Bow,Heavy,5,4,4,7,"Diver crest"},
  {Shotgun,SMG,0,8,1,7,"Flare crest"},
  {Oddity,Energy,5,6,0,7,"Conductive crest"},
  {Marksman,Energy,7,0,4,5,"Lunar crest"},
  {Bow,Heavy,5,5,1,5,"Embersong crest"},
  {Sidearm,Marksman,0,2,0,7,"Pulse crest"},
  {Shotgun,Rifle,7,4,2,7,"Permafrost crest"},
  {Bow,Oddity,4,7,6,7,"Sapling crest"},
  {Marksman,Energy,7,1,5,1,"Singularity crest"},
  {Marksman,Bow,4,3,7,4,"Rifled crest"},
  {Rifle,Heavy,1,5,7,1,"Anvil crest"},
  {Rifle,Marksman,4,8,1,7,"Platoon crest"},
  {Sidearm,Bow,5,5,7,5,"Revolver crest"},
  {Launcher,Heavy,1,8,1,7,"Siege crest"},
  {Shotgun,SMG,0,5,7,1,"Buckshot crest"},
  {Marksman,Energy,4,2,0,7,"Cathode crest"},
  {Bow,Rifle,4,0,6,7,"Yewwood crest"},
  {Sidearm,Bow,5,4,5,1,"Footfall crest"},
  {Rifle,SMG,4,7,7,4,"Lancer crest"},
  {Sidearm,Rifle,0,3,7,4,"Scabbard crest"},
  {Shotgun,Heavy,3,9,5,4,"Execution crest"},
  {Shotgun,Rifle,7,3,7,4,"Pavise crest"},
  {Shotgun,Sidearm,6,5,1,5,"Prizefighter crest"},
  {Heavy,Rifle,7,9,5,7,"Headsman crest"},
  {Sidearm,SMG,5,1,5,0,"Rawhide crest"},
  {Rifle,Shotgun,4,7,6,7,"Bramble crest"},
  {Heavy,Shotgun,1,4,4,7,"Maul crest"},
  {Sidearm,Energy,0,2,7,4,"Tuning crest"},
  {Sidearm,Bow,0,9,5,7,"Phantom crest"},
  {Rifle,Launcher,1,3,7,4,"Flanking crest"},
  {Marksman,Launcher,4,6,0,7,"Wingtip crest"},
  {SMG,Shotgun,0,7,6,7,"Runner crest"},
  {Sidearm,Rifle,0,7,7,4,"Sentinel crest"},
  {Rifle,Bow,3,7,7,3,"Peregrine crest"},
  {Rifle,Bow,3,7,6,3,"Tracker crest"},
  {Rifle,Bow,3,7,4,3,"Dolphin crest"},
  {SMG,Sidearm,2,7,7,3,"Hatchling crest"},
  {SMG,Energy,2,7,0,3,"Honeycomb crest"},
  {Oddity,Energy,5,7,5,3,"Moonlit crest"},
  {Bow,Oddity,4,0,4,7,"Spinnaker crest"},
  {Energy,Heavy,4,6,0,7,"Cloudbank crest"},
  {Launcher,SMG,3,8,1,7,"Firetail crest"},
  {Sidearm,Bow,5,9,5,7,"Velour crest"},
  {SMG,Sidearm,2,2,7,4,"Golden crest"},
  {SMG,Oddity,6,1,5,7,"Gliding crest"},
  {SMG,Sidearm,2,7,6,7,"Herbal crest"},
  {Shotgun,Rifle,7,7,7,4,"Chapel crest"},
  {Energy,Sidearm,2,8,1,4,"Reagent crest"},
  {Marksman,Energy,7,7,7,5,"Foretold crest"},
  {Energy,Oddity,7,3,2,7,"Etched crest"},
  {Oddity,Energy,5,9,5,7,"Dreaming crest"},
  {Energy,Oddity,7,9,5,7,"Compass crest"},
  {Rifle,Launcher,1,5,7,4,"Lathe crest"},
  {Launcher,Energy,1,2,0,7,"Cluster crest"},
  {Heavy,Energy,6,6,0,7,"Switchboard crest"},
  {Oddity,Energy,2,3,2,7,"Pendulum crest"},
  {Heavy,Rifle,1,4,4,7,"Shipyard crest"},
#include "VocationSeasKits.inl"
 };
 static_assert(sizeof(Kits)/sizeof(*Kits)==FluxClasses::Count&&Models==168);
 constexpr bool Gun(int Id,int Model){
  return FluxClasses::Valid(Id)&&Model>=0&&Model<Models&&(Line[Model]==Kits[Id].Main||Line[Model]==Kits[Id].Alt);
 }
 constexpr bool Spell(int Id,int School){
  return FluxClasses::Valid(Id)&&(Kits[Id].Spell==School||Kits[Id].Second==School);
 }
 // Preserve the preferred classic family and the rune weapon for each class.
 constexpr int Companion(int Id){
  using namespace FluxClasses;
  constexpr int Additional[]={
   11,11,9,9,10,11,10,9,10,10,11,9,8,11,
   10,9,9,10,11,8,9,8,10,11,8,11,10,10,
   11,10,10,10,11,11,8,8,11,10,10,8,11,10,
   10,8,11,10,9,8,8,11,11,11,9,8,11,11,
   9,9,11,9,8,9,10,8,8,9,11,9,10,10,
   10,8,10,
#include "VocationSeasCompanions.inl"
  };
  static_assert(sizeof(Additional)/sizeof(*Additional)==Count-Original);
  if(Extended(Id))return Additional[Id-Original];
  switch(Id){
   case Gunner:case Paladin:case Fighter:case Engineer:case Cryomancer:case Demolitionist:return EdgeLaw::Rook;
   case Medic:case Arcanist:case Necromancer:case Bard:case Stormcaller:case Pyromancer:return EdgeLaw::Censer;
   case Sorcerer:case Gunslinger:case Monk:case Chronomancer:case Duelist:return EdgeLaw::Dawnwheel;
   case Rogue:case Berserker:case Warlock:case Ranger:case Druid:case Beastmaster:return EdgeLaw::Lash;
   default:return -1;
  }
 }
 // A third choice grants the same single affinity. Three matches can
 // never stack because only one hand weapon can be worn at a time.
 constexpr int Armature(int Id){
  using namespace FluxClasses;
  if(Id>=Helmsman&&Id<Count)return EdgeLaw::Gale+(Id-Helmsman)%12;
  switch(Id){
   case Sorcerer:case Druid:case Rainsinger:case Mistwalker:case Harrier:case Stormwing:case Tailwind:case Veilkeeper:
    return EdgeLaw::Gale;
   case Medic:case Warlock:case Swordmaster:case Executioner:case Sailmaker:case Nightblade:case Greensinger:case Apothecary:
    return EdgeLaw::Shears;
   case Gunner:case Pyromancer:case Furnacer:case Kilnkeeper:case Railweaver:case Railgunner:case Automaton:case Machinist:
    return EdgeLaw::Auger;
   case Berserker:case Paladin:case Firebrand:case Thunderer:case Reaver:case Shieldbearer:case Bombardier:case Firetail:
    return EdgeLaw::Flail;
   case Fighter:case Monk:case Galvanist:case Conduit:case Pitfighter:case Tactician:case Outrider:case Arclighter:
    return EdgeLaw::Tonfa;
   case Ranger:case Necromancer:case Saltwright:case Corsair:case Saboteur:case Whipmaster:case Swarmwright:case Shipwright:
    return EdgeLaw::Coral;
   case Stormcaller:case Cryomancer:case Hydromancer:case Harpooner:case Tidekeeper:case Pikewarden:case Valkyrie:case Reefcaller:
    return EdgeLaw::Trident;
   case Rogue:case Beastmaster:case Falconer:case Kennelmaster:case Nestwarden:case Beastbinder:case Dragoon:case Warden:
    return EdgeLaw::Claw;
   case Bard:case Arcanist:case Aurorist:case Undertaker:case Ashspeaker:case Oracle:case Dreamcaller:case Chaplain:
    return EdgeLaw::Chime;
   case Demolitionist:case Volcanist:case Skybreaker:case Coalrunner:case Hammerhand:case Bombsmith:case Rimeguard:case Scattergunner:
    return EdgeLaw::Starpick;
   case Engineer:case Chronomancer:case Glassblower:case Gunsmith:case Clockmaker:case Alchemist:case Runesmith:case Bowyer:
    return EdgeLaw::Vise;
   case Gunslinger:case Duelist:case Astronomer:case Sharpshooter:case Musketeer:case Bladesinger:case Sunweaver:case Cartographer:
    return EdgeLaw::Foil;
   default:return -1;
  }
 }
 // Shared handling skills pair the original machines with the new tools.
 constexpr int TideBlade(int Id){
  switch(Armature(Id)){
   case EdgeLaw::Starpick:case EdgeLaw::Tonfa:return EdgeLaw::Shunt;
   case EdgeLaw::Coral:case EdgeLaw::Trident:return EdgeLaw::Harrow;
   case EdgeLaw::Claw:case EdgeLaw::Shears:return EdgeLaw::Gaff;
   case EdgeLaw::Chime:case EdgeLaw::Foil:return EdgeLaw::Orrery;
   case EdgeLaw::Auger:case EdgeLaw::Gale:return EdgeLaw::Rotor;
   case EdgeLaw::Vise:case EdgeLaw::Flail:return EdgeLaw::Reaper;
   default:return -1;
  }
 }
 constexpr bool Edge(int Id,int Family){
  return FluxClasses::Valid(Id)&&Family>=0&&Family<EdgeLaw::Families&&(Kits[Id].Edge==Family||Companion(Id)==Family||Armature(Id)==Family||TideBlade(Id)==Family);
 }
 constexpr bool Armor(int Id,int Plate){return FluxClasses::Valid(Id)&&Kits[Id].Plate==Plate;}
 constexpr int Affinity(int Rank){return Rank<2?0:Rank<8?3:Rank<16?5:Rank<25?7:9;}
 constexpr int Protection(int Rank){return (Affinity(Rank)+1)/2;}
 constexpr int Strength(int Rank){return Rank<4?0:Rank<12?4:Rank<20?8:Rank<30?12:16;}
 constexpr int Crest(int Rank,int Matches){return Rank<5||Matches<2?0:Rank>=30?3:Rank>=15?2:1;}
 struct FWorn {
  bool Weapon,Strike,Plate,Spell;
  int Total()const{return int(Weapon)+int(Strike)+int(Plate)+int(Spell);}
 };
 constexpr FWorn Wearing(int Id,int Model,int Family,int Plate,int Left,int Right){
  return {Gun(Id,Model),Edge(Id,Family),Armor(Id,Plate),Spell(Id,Left)||Spell(Id,Right)};
 }
 static_assert(Target(2)==60&&Target(3)==143&&MaxRank==Rank(Full)&&Rank(Full-1)==MaxRank-1);
 static_assert(Budget(1,1)==1&&Budget(225,30)==20&&Budget(90,21)==20);
}
