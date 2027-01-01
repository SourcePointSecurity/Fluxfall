#include "TalentDeck.h"
#include "Field.h"
#include "Hero.h"
#include "Armor.h"

namespace FluxTalent
{
 namespace Data
 {
  template<typename T> auto& Scores(T& P,int PageId){
   switch(PageId){
    case Specialization:return P.ClassTraining;
    case Operator:return P.OperatorTraining;
    case Weapon:return P.WeaponTraining;
    case Spell:return P.SpellTraining;
    default:return P.ArmorTraining;
   }
  }
  constexpr int Sizes[Pages]={3,Crew::Count,Arsenal::End,UFluxSave::SchoolCount,UndertowPlate::Count};
  inline bool Valid(int K,int I){return Page(K)&&I>=0&&I<Sizes[K];}
 }
 int Owner(const UFluxSave& P,int PageId,int Side){
  switch(PageId){
   case Specialization:return P.Spec;
   case Operator:return P.Hero;
   case Weapon:return P.Equipped;
   case Spell:return P.SpellSlot(Side);
   case Plate:return P.Plate;
   default:return INDEX_NONE;
  }
 }
 int Level(const UFluxSave& P,int PageId,int Id){
  if(!Data::Valid(PageId,Id))return -1;
  switch(PageId){
   case Specialization:return P.Level;
   case Operator:return P.Shards;
   case Weapon:return P.Owned.Contains(Id)?P.GunLevel(Id):-1;
   case Spell:return P.SpellMK(Id);
   case Plate:return P.PlateRank(Id);
   default:return -1;
  }
 }
 int Read(const UFluxSave& P,int PageId,int Id){
  if(!Data::Valid(PageId,Id))return 0;
  const auto& R=Data::Scores(P,PageId);
  return R.IsValidIndex(Id)?R[Id]&All:0;
 }
 int Points(const UFluxSave& P,int PageId,int Id){return Budget(PageId,Level(P,PageId,Id));}
 int Free(const UFluxSave& P,int PageId,int Id){
  return FMath::Max(0,Points(P,PageId,Id)-Spent(Read(P,PageId,Id)));
 }
 void Repair(UFluxSave& P){
  for(int K=0;K<Pages;K++){
   auto& Set=Data::Scores(P,K);Set.SetNumZeroed(Data::Sizes[K]);
   for(int I=0;I<Set.Num();I++)if(Set[I]){
    Set[I]=Clean(Set[I],Points(P,K,I));
   }
  }
 }
 bool Apply(UFluxSave& P,const FPlan& Plan){
  const int K=Plan.PageId,Id=Plan.Subject;
  if(!Data::Valid(K,Id)||P.ReadOnly())return false;
  if(Owner(P,K)!=Id&&(K!=Spell||Owner(P,Spell,1)!=Id))return false;
  auto& T=Data::Scores(P,K);
  if(!T.IsValidIndex(Id)||!Plan.CanApply(K,Id,T[Id],Points(P,K,Id)))return false;
  T[Id]=Plan.Draft;
  return true;
 }

 namespace Data
 {
  struct FNote {const TCHAR* Label;const TCHAR* Info;};
  constexpr const TCHAR* Lanes[][Width]={
   {TEXT("Overwatch"),TEXT("Endurance"),TEXT("Tempo")},
   {TEXT("Triage"),TEXT("Fortitude"),TEXT("Response")},
   {TEXT("Evocation"),TEXT("Warding"),TEXT("Flow")},
   {TEXT("Signature"),TEXT("Safety"),TEXT("Momentum")},
   {TEXT("Precision"),TEXT("Force"),TEXT("Handling")},
   {TEXT("Power"),TEXT("Protection"),TEXT("Tempo")},
   {TEXT("Plating"),TEXT("Field kit"),TEXT("Mobility")}
  };
  constexpr FNote Choices[][Nodes]={
   { // Overwatch / Endurance / Tempo
    {TEXT("Quick sight"),TEXT("+4% damage while aiming.")},
    {TEXT("Keep low"),TEXT("Take 2% less damage.")},
    {TEXT("Drilled"),TEXT("4% faster reloads.")},
    {TEXT("Tight grouping"),TEXT("Reduce spread by 5%.")},
    {TEXT("Scrapper"),TEXT("+7% damage below 40% health.")},
    {TEXT("Stride"),TEXT("Run and strafe 3% faster.")},
    {TEXT("Vanguard"),TEXT("+7% damage to foes above 80% health.")},
    {TEXT("Field ration"),TEXT("Recover 1% health on a kill.")},
    {TEXT("Rhythm"),TEXT("Kills return 0.2s to Heal and Nova.")},
    {TEXT("Spotter"),TEXT("+7% critical damage.")},
    {TEXT("Tough hide"),TEXT("Take 3% less damage.")},
    {TEXT("Belt runner"),TEXT("Kills return one round to the magazine.")},
    {TEXT("Hunt leader"),TEXT("+18% gun damage against bosses.")},
    {TEXT("Hold fast"),TEXT("+12% maximum health and +6% damage up close.")},
    {TEXT("Reversal"),TEXT("Reduce Heal and Nova cooldowns by 12%.")}
   },
   { // Triage / Fortitude / Response
    {TEXT("Trauma kit"),TEXT("Heal restores 4% more maximum health.")},
    {TEXT("Vital signs"),TEXT("+4% maximum health.")},
    {TEXT("First response"),TEXT("Move 3% faster.")},
    {TEXT("Pressure point"),TEXT("+5% damage against stunned enemies.")},
    {TEXT("Bandage"),TEXT("Kills recover 1% maximum health.")},
    {TEXT("Ready hands"),TEXT("4% faster reloads.")},
    {TEXT("Last word"),TEXT("+8% damage to foes under 40% health.")},
    {TEXT("Insulation"),TEXT("Take 3% less incoming damage.")},
    {TEXT("Respite"),TEXT("Heal and Nova recharge 5% faster.")},
    {TEXT("Close care"),TEXT("+7% gun damage inside 9 m.")},
    {TEXT("Insurance"),TEXT("+10% damage while below 40% health.")},
    {TEXT("Defibrillator"),TEXT("Nova stuns last 12% longer.")},
    {TEXT("Ambulance"),TEXT("Kills recover 2% health and return 0.2s to Heal and Nova.")},
    {TEXT("Last shelter"),TEXT("Take 6% less damage. Heal restores an extra 7% max HP.")},
    {TEXT("Shock treatment"),TEXT("Nova gains 16% radius and 24% damage.")}
   },
   { // Evocation / Warding / Flow
    {TEXT("Sparks"),TEXT("All spells deal 3% more damage.")},
    {TEXT("Quiet shell"),TEXT("Take 2% less damage.")},
    {TEXT("Waterline"),TEXT("All spells cost 3% less mana.")},
    {TEXT("Open circle"),TEXT("Nova has 6% more radius.")},
    {TEXT("Restoration"),TEXT("Heal restores 4% more maximum health.")},
    {TEXT("Light step"),TEXT("Move 3% faster.")},
    {TEXT("Rupture"),TEXT("+8% gun damage to stunned enemies.")},
    {TEXT("Bright ward"),TEXT("Spells grant a 3% shield on cast. Stronger shields stay.")},
    {TEXT("Well read"),TEXT("Spell cooldowns are 4% shorter.")},
    {TEXT("Spark shower"),TEXT("+9% Nova damage.")},
    {TEXT("Wellspring"),TEXT("+6% maximum health.")},
    {TEXT("Relay"),TEXT("Kills return 0.25s to Heal and Nova.")},
    {TEXT("Wild fire"),TEXT("All spells deal 14% more damage but cost 6% more mana.")},
    {TEXT("Phoenix"),TEXT("Every successful spell heals 4% of your maximum health.")},
    {TEXT("Tide change"),TEXT("Return 0.5s to your other equipped spell on each cast.")}
   },
   { // Signature / Safety / Momentum
    {TEXT("Fresh start"),TEXT("Operator power restores 5 mana.")},
    {TEXT("First aid"),TEXT("Operator power heals 3% max HP.")},
    {TEXT("Lift off"),TEXT("Operator power returns 0.6s to Dash.")},
    {TEXT("Line up"),TEXT("+4% gun damage beyond 16 m.")},
    {TEXT("Hard case"),TEXT("Take 2% less damage.")},
    {TEXT("Second wind"),TEXT("Operator power takes 1s off Heal.")},
    {TEXT("Escalation"),TEXT("+5% gun damage against bosses.")},
    {TEXT("Safeguard"),TEXT("Operator power grants at least a 6% shield.")},
    {TEXT("Wingman"),TEXT("Operator power returns 1.5s to your active pet.")},
    {TEXT("Second volley"),TEXT("Operator power returns 1.75s to Nova.")},
    {TEXT("Reserves"),TEXT("+9% damage below 40% health.")},
    {TEXT("Top off"),TEXT("Operator power restores 15% of the current magazine.")},
    {TEXT("Signature"),TEXT("Your own two-part operator bonus.")},
    {TEXT("Refuge"),TEXT("Operator power grants at least a 15% shield and heals 4% max HP.")},
    {TEXT("Aftercast"),TEXT("Operator power returns 2.25s to both equipped spells.")}
   },
   { // Precision / Force / Handling
    {TEXT("Sight picture"),TEXT("+4% damage while aiming.")},
    {TEXT("Assault"),TEXT("+4% damage from the hip.")},
    {TEXT("Loose grip"),TEXT("4% faster reloads.")},
    {TEXT("Zero in"),TEXT("Reduce spread by 5%.")},
    {TEXT("Heavy stock"),TEXT("+5% damage against bosses.")},
    {TEXT("Quick feet"),TEXT("Move 2% faster with this gun equipped.")},
    {TEXT("Clear lane"),TEXT("+6% damage past 16 m.")},
    {TEXT("Choke point"),TEXT("+6% damage inside 9 m.")},
    {TEXT("Deep well"),TEXT("Increase magazine capacity by 6%.")},
    {TEXT("Polish"),TEXT("+6% critical damage.")},
    {TEXT("Weapons drill"),TEXT("Bonus for this firearm family.")},
    {TEXT("First contact"),TEXT("+6% damage to foes above 80% health.")},
    {TEXT("Perfect link"),TEXT("+22% damage when both signature traits fire together at Tier 2 or higher.")},
    {TEXT("Finishing blow"),TEXT("+16% damage to targets below 40% health.")},
    {TEXT("Field kit"),TEXT("Kills return one round. Reload 10% faster.")}
   },
   { // Power / Protection / Tempo
    {TEXT("Intensify"),TEXT("Deal 4% more damage with this spell.")},
    {TEXT("Quiet focus"),TEXT("Cast for 4% less mana.")},
    {TEXT("Short cycle"),TEXT("Reduce this cooldown by 4%.")},
    {TEXT("Wider arc"),TEXT("Increase this spell's radius by 6%.")},
    {TEXT("Companion"),TEXT("Return 0.5s to your pet on cast.")},
    {TEXT("Momentum"),TEXT("Take 0.4s off Dash on cast.")},
    {TEXT("High cost"),TEXT("+8% spell damage at 4% more mana.")},
    {TEXT("Regrowth"),TEXT("Restore 2% maximum health on cast.")},
    {TEXT("Flash point"),TEXT("Take 0.7s off Nova on cast.")},
    {TEXT("Lead edge"),TEXT("Deal 5% more damage with this spell.")},
    {TEXT("Reservoir"),TEXT("Take 0.8s off Heal on cast.")},
    {TEXT("Repeat"),TEXT("Reduce this spell's cooldown by 5%.")},
    {TEXT("Awakening"),TEXT("Evolve the selected spell.")},
    {TEXT("Veil"),TEXT("Gain a shield of at least 8% max HP on cast.")},
    {TEXT("Inside turn"),TEXT("Take 1.5s off your other spell on cast.")}
   },
   { // Plating / Field kit / Mobility
    {TEXT("Hard coat"),TEXT("+2 points of block or +1 point of guard.")},
    {TEXT("Ration"),TEXT("Restore 2 mana on activation.")},
    {TEXT("Loose straps"),TEXT("Recover 0.2s faster.")},
    {TEXT("Tempered"),TEXT("Take 1% less damage while wearing this armor.")},
    {TEXT("Padded"),TEXT("Gain at least 2% max HP as a shield on activation.")},
    {TEXT("Pivot"),TEXT("Return 0.35s to Dash on activation.")},
    {TEXT("Hard points"),TEXT("+3 points of block or +1 point of guard.")},
    {TEXT("First response"),TEXT("Restore 2% max HP on activation.")},
    {TEXT("Courier"),TEXT("Move 2% faster while wearing this armor.")},
    {TEXT("Pressure plate"),TEXT("Armed defenses last 0.4s longer. Reef blocks 3 extra points.")},
    {TEXT("Rescue kit"),TEXT("Take 0.7s off Heal on activation.")},
    {TEXT("Counterstep"),TEXT("Take 0.6s off Nova on activation.")},
    {TEXT("Second skin"),TEXT("+7 points of block or +4 points of guard.")},
    {TEXT("Kinetic return"),TEXT("Activate to restore 6 mana and 4% health.")},
    {TEXT("Rapid reset"),TEXT("Armor recovers 12% faster and calls your pet 0.8s sooner.")}
   }
  };
  constexpr FNote Key[]={
   {TEXT("Fast hands"),TEXT("Quickdraw returns 1.2s to Dash and 3s to Nova.")},
   {TEXT("Nursery"),TEXT("Sanctuary restores 16 mana and 2.5s of pet recovery.")},
   {TEXT("Accretion"),TEXT("Singularity returns 2.5s to Nova and restores 20% of a magazine.")},
   {TEXT("Hot reload"),TEXT("Firestorm returns 1.5s to both spells and restores 25% of a magazine.")},
   {TEXT("Slipstream"),TEXT("Phase step grants a 10% shield and restores 15 mana.")},
   {TEXT("Sundial"),TEXT("Sun swarm returns 2s to both spells and 1s to Dash.")},
   {TEXT("Interlock"),TEXT("Aegis net restores 6% health and 20% of a magazine.")},
   {TEXT("Backwash"),TEXT("Tidal well returns 2s to pet recovery and 1.8s to both spells.")},
   {TEXT("Cloudburst"),TEXT("Updraft returns 3s to Nova and restores 12 mana.")},
   {TEXT("Homing call"),TEXT("Field Kite restores 5% health and returns 3s to pet recovery.")},
   {TEXT("Star chart"),TEXT("Star Loom restores 18 mana and returns 1s to both spells.")},
   {TEXT("Tolling"),TEXT("Ward Bell returns 2s to Heal and 3s to Nova.")},
   {TEXT("Retrace"),TEXT("Backtrace restores 35% of a magazine and returns 1s to Dash.")},
   {TEXT("Field winding"),TEXT("Lodestone grants a 9% shield and returns 3s to Nova.")},
   {TEXT("Steel spring"),TEXT("Sunsteel returns 2s to Heal and restores 25% of a magazine.")},
   {TEXT("Wayfarer"),TEXT("Waystones grant a 10% shield and return 1.5s to both spells.")},
   {TEXT("Outrun"),TEXT("Slipcut restores 5% health and returns 1.5s to Dash.")},
   {TEXT("Earthsong"),TEXT("Tremor grants a 9% shield and returns 2.5s to pet recovery.")},
   {TEXT("Kindle"),TEXT("Foxfire restores 12 mana and 30% of a magazine.")},
   {TEXT("Refrain"),TEXT("Peal returns 2s to both spells and 1.75s to Nova.")},
   {TEXT("Film speed"),TEXT("Sunprint grants a 9% shield and restores 25% of a magazine.")},
   {TEXT("Crosswind"),TEXT("Ramjet returns 1.2s to Dash and 3s to pet recovery.")},
   {TEXT("Slip air"),TEXT("Crosswind grants 25% of a magazine and 1.3s off Dash.")},
   {TEXT("Forge kick"),TEXT("Pile driver grants a 9% shield and 3s off Nova.")},
   {TEXT("Rain check"),TEXT("Blue mercy grants 15 mana and 2.5s off pet recovery.")},
   {TEXT("Amber resin"),TEXT("Hexcast grants 15 mana and 25% of a magazine.")},
   {TEXT("Salvage"),TEXT("Brinehook grants a 9% shield and 25% of a magazine.")},
   {TEXT("Sky draft"),TEXT("Gale crown grants 1.3s off Dash and 2.5s off pet recovery.")},
   {TEXT("Dusk hunt"),TEXT("Blackout grants a 9% shield and 5% HP.")},
   {TEXT("Strip feed"),TEXT("Rivet gun grants 25% of a magazine and 2s off Heal.")},
   {TEXT("Slack water"),TEXT("Stillwater grants 15 mana and 3s off Nova.")},
   {TEXT("Momentum"),TEXT("Crash rail grants 1.3s off Dash and 3s off Nova.")},
   {TEXT("Ice bank"),TEXT("Frostwire grants 15 mana and 1.6s off both spells.")},
   {TEXT("Moonrise"),TEXT("Moon twins grants a 9% shield and 1.3s off Dash.")},
   {TEXT("Cut glass"),TEXT("Glasshouse grants a 9% shield and 2s off Heal.")},
   {TEXT("Flight cell"),TEXT("Needler grants 25% of a magazine and 2.5s off pet recovery.")},
   {TEXT("Range book"),TEXT("Dead reckon grants 25% of a magazine and 1.6s off both spells.")},
   {TEXT("Afterburner"),TEXT("Flashfall grants 1.3s off Dash and 1.6s off both spells.")},
   {TEXT("Field kit"),TEXT("Wake mines grants 2.5s off pet recovery and 5% HP.")},
   {TEXT("Molting"),TEXT("Fang mist grants 2s off Heal and 5% HP.")},
   {TEXT("Warm cover"),TEXT("Suncatch grants a 9% shield and 15 mana.")},
   {TEXT("Wing guard"),TEXT("Pierce sky grants 3s off Nova and 2.5s off pet recovery.")},
   {TEXT("Skate step"),TEXT("Frost wheel grants 1.3s off Dash and 5% HP.")},
   {TEXT("Ore cart"),TEXT("Bore line grants 25% of a magazine and 3s off Nova.")},
   {TEXT("Foam crest"),TEXT("Red tide grants 3s off Nova and 2s off Heal.")},
   {TEXT("Tail draft"),TEXT("Wind relay grants 1.3s off Dash and 2s off Heal.")},
   {TEXT("Chrome link"),TEXT("Hot mirror grants 2s off Heal and 1.6s off both spells.")},
   {TEXT("Flower bed"),TEXT("Crownflare grants 5% HP and 1.6s off both spells.")},
   {TEXT("Solar charge"),TEXT("Dawn fan grants 15 mana and 3s off Nova.")},
   {TEXT("Brass shield"),TEXT("Bell return grants a 9% shield and 2s off Heal.")},
   {TEXT("Aqueduct"),TEXT("Wellspring grants 5% HP and 3s off Nova.")},
   {TEXT("Weld line"),TEXT("Scissor rail grants 25% of a mag and 15 mana.")},
   {TEXT("Pressure seal"),TEXT("Bathysphere grants a 9% shield and 2.5s off pet recovery.")},
   {TEXT("Cloud race"),TEXT("Outriders grants 1.3s off Dash and 15 mana.")},
   {TEXT("Lockdown"),TEXT("Breakwater grants a 9% shield and 25% of a mag.")},
   {TEXT("Bass pulse"),TEXT("Wake drum grants 1.3s off Dash and 2s off Heal.")},
   {TEXT("Signal relay"),TEXT("Pin rain grants 2.5s off pet recovery and 1.6s off both spells.")},
   {TEXT("Silver tide"),TEXT("Moon pool grants 5% HP and 15 mana.")},
   {TEXT("Roadside"),TEXT("Long convoy grants 25% of a mag and 2.5s off pet recovery.")},
   {TEXT("Deep spiral"),TEXT("Vortex grants 1.6s off both spells and 3s off Nova.")},
  };
  constexpr FNote Awake[]={
   {TEXT("Thunderhead"),TEXT("+18% chain radius and 0.2s more stun per arc.")},
   {TEXT("Flare core"),TEXT("+14% fireball damage and +12% blast radius.")},
   {TEXT("Whiteout"),TEXT("Storm ticks 16% sooner with 0.2s more stun per tick.")},
   {TEXT("Long howl"),TEXT("Wolves last 2.5s longer and strike 8% sooner.")},
   {TEXT("Undercurrent"),TEXT("+20% reach and +30% pull on the wave.")},
   {TEXT("Harvest moon"),TEXT("Gates have +15% radius and pulse 12% sooner.")},
   {TEXT("Deep roots"),TEXT("Thorns last 2s longer and stun for 0.24s longer.")},
   {TEXT("Coronal mass"),TEXT("Sun Lens fires 14% sooner with a 20% wider beam.")}
  };
  constexpr FNote Skill[]={
   {TEXT("Pressure valve"),TEXT("+9% gun damage in the last third of a magazine.")},
   {TEXT("Snap shot"),TEXT("+9% gun damage when hip firing within 9 m.")},
   {TEXT("Surveyor"),TEXT("+9% gun damage to aimed critical hits past 16 m.")}
  };
  static_assert(UE_ARRAY_COUNT(Key)==Crew::Count&&UE_ARRAY_COUNT(Awake)==UFluxSave::SchoolCount);
  static_assert(UE_ARRAY_COUNT(Choices)==Pages+2&&UE_ARRAY_COUNT(Choices)==UE_ARRAY_COUNT(Lanes));
  int Layout(int K,int I){return K==Specialization?I:K+2;}
  FNote Describe(int K,int I,int N){
   if(!Valid(K,I)||!Cell(N))return {TEXT("Unavailable"),TEXT("Select equipped gear first.")};
   if(N==12&&K==Operator)return Key[I];
   if(N==12&&K==Spell)return Awake[I];
   if(N==10&&K==Weapon)return Skill[UFluxSave::ArtFamily(I)];
   return Choices[Layout(K,I)][N];
  }
  void Cut(float& Timer,float Seconds){Timer=FMath::Max(0.f,Timer-Seconds);}
  void Mana(AField& F,float Amount){
   F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+Amount);
  }
  void Mend(AField& F,float Amount){
   const float M=F.P->MaxHP();
   if(F.HP>0&&F.HP<M)F.HP=FMath::Min(M,F.HP+M*Amount);
  }
  void Guard(AField& F,float Amount){F.Shield=FMath::Max(F.Shield,F.P->MaxHP()*Amount);}
  void Pet(AField& F,float Seconds){if(F.P->PetSlot>0)Cut(F.Pets.Cooldown,Seconds);}
  void Other(AField& F,int Skip,float Seconds){
   const int A=F.P->SpellSlot(0),B=F.P->SpellSlot(1);
   if(A!=Skip&&Valid(Spell,A))Cut(F.Magic.Cooldown[A],Seconds);
   if(B!=A&&B!=Skip&&Valid(Spell,B))Cut(F.Magic.Cooldown[B],Seconds);
  }
  void Pair(AField& F,float Seconds){Other(F,INDEX_NONE,Seconds);}
  void Load(AField& F,float Amount){
   const int Cap=F.P->Magazine();
   if(F.Ammo>=Cap||F.Ammo<0)return;
   F.Ammo=FMath::Min(Cap,F.Ammo+FMath::CeilToInt(Amount*Cap));
   F.Mags.Add(F.P->Equipped,F.Ammo);
  }
  void PlateUp(UndertowPlate::FStats& S,int Block,int GuardPoints){
   if(S.Reserve>0)S.Reserve+=GuardPoints;
   else S.Cut=FMath::Min(95,S.Cut+Block);
  }
  void Signature(AField& F,int Id){
   switch(Id){
    case 0:Cut(F.DashCD,1.2f);Cut(F.Pulse,3);break;
    case 1:Mana(F,16);Pet(F,2.5f);break;
    case 2:Cut(F.Pulse,2.5f);Load(F,.2f);break;
    case 3:Pair(F,1.5f);Load(F,.25f);break;
    case 4:Guard(F,.1f);Mana(F,15);break;
    case 5:Pair(F,2);Cut(F.DashCD,1);break;
    case 6:Mend(F,.06f);Load(F,.2f);break;
    case 7:Pet(F,2);Pair(F,1.8f);break;
    case 8:Cut(F.Pulse,3);Mana(F,12);break;
    case 9:Mend(F,.05f);Pet(F,3);break;
    case 10:Mana(F,18);Pair(F,1);break;
    case 11:Cut(F.Heal,2);Cut(F.Pulse,3);break;
    case 12:Load(F,.35f);Cut(F.DashCD,1);break;
    case 13:Guard(F,.09f);Cut(F.Pulse,3);break;
    case 14:Cut(F.Heal,2);Load(F,.25f);break;
    case 15:Guard(F,.10f);Pair(F,1.5f);break;
    case 16:Mend(F,.05f);Cut(F.DashCD,1.5f);break;
    case 17:Guard(F,.09f);Pet(F,2.5f);break;
    case 18:Mana(F,12);Load(F,.3f);break;
    case 19:Pair(F,2);Cut(F.Pulse,1.75f);break;
    case 20:Guard(F,.09f);Load(F,.25f);break;
    case 21:Cut(F.DashCD,1.2f);Pet(F,3);break;
    case 22:Load(F,.25f);Cut(F.DashCD,1.3f);break;
    case 23:Guard(F,.09f);Cut(F.Pulse,3);break;
    case 24:Mana(F,15);Pet(F,2.5f);break;
    case 25:Mana(F,15);Load(F,.25f);break;
    case 26:Guard(F,.09f);Load(F,.25f);break;
    case 27:Cut(F.DashCD,1.3f);Pet(F,2.5f);break;
    case 28:Guard(F,.09f);Mend(F,.05f);break;
    case 29:Load(F,.25f);Cut(F.Heal,2);break;
    case 30:Mana(F,15);Cut(F.Pulse,3);break;
    case 31:Cut(F.DashCD,1.3f);Cut(F.Pulse,3);break;
    case 32:Mana(F,15);Pair(F,1.6f);break;
    case 33:Guard(F,.09f);Cut(F.DashCD,1.3f);break;
    case 34:Guard(F,.09f);Cut(F.Heal,2);break;
    case 35:Load(F,.25f);Pet(F,2.5f);break;
    case 36:Load(F,.25f);Pair(F,1.6f);break;
    case 37:Cut(F.DashCD,1.3f);Pair(F,1.6f);break;
    case 38:Pet(F,2.5f);Mend(F,.05f);break;
    case 39:Cut(F.Heal,2);Mend(F,.05f);break;
    case 40:Guard(F,.09f);Mana(F,15);break;
    case 41:Cut(F.Pulse,3);Pet(F,2.5f);break;
    case 42:Cut(F.DashCD,1.3f);Mend(F,.05f);break;
    case 43:Load(F,.25f);Cut(F.Pulse,3);break;
    case 44:Cut(F.Pulse,3);Cut(F.Heal,2);break;
    case 45:Cut(F.DashCD,1.3f);Cut(F.Heal,2);break;
    case 46:Cut(F.Heal,2);Pair(F,1.6f);break;
    case 47:Mend(F,.05f);Pair(F,1.6f);break;
    case 48:Mana(F,15);Cut(F.Pulse,3);break;
    case 49:Guard(F,.09f);Cut(F.Heal,2);break;
    case 50:Mend(F,.05f);Cut(F.Pulse,3);break;
    case 51:Load(F,.25f);Mana(F,15);break;
    case 52:Guard(F,.09f);Pet(F,2.5f);break;
    case 53:Cut(F.DashCD,1.3f);Mana(F,15);break;
    case 54:Guard(F,.09f);Load(F,.25f);break;
    case 55:Cut(F.DashCD,1.3f);Cut(F.Heal,2);break;
    case 56:Pet(F,2.5f);Pair(F,1.6f);break;
    case 57:Mend(F,.05f);Mana(F,15);break;
    case 58:Load(F,.25f);Pet(F,2.5f);break;
    case 59:Pair(F,1.6f);Cut(F.Pulse,3);break;
   }
  }
  void Evolve(int Id,FFluxSpellStats& S){
   switch(Id){
    case 0:S.Radius*=1.18f;S.Stun+=.2f;break;
    case 1:S.Damage*=1.14f;S.Radius*=1.12f;break;
    case 2:S.Interval*=.84f;S.Duration=S.Interval*S.Count;S.Stun+=.2f;break;
    case 3:S.Duration+=2.5f;S.Interval*=.92f;break;
    case 4:S.Reach*=1.2f;S.Pull*=1.3f;break;
    case 5:S.Radius*=1.15f;S.Interval*=.88f;break;
    case 6:S.Duration+=2.f;S.Stun+=.24f;break;
    case 7:S.Interval*=.86f;S.Radius*=1.2f;break;
   }
  }
 }

 void Passive(const UFluxSave& P,int WeaponId,FFluxSkills& S){
  if(const int B=Read(P,Specialization,P.Spec)){
   switch(P.Spec){
    case 0:
     if(Has(B,0)){S.AimBonus+=.04f;}
     if(Has(B,1)){S.Incoming*=.98f;}
     if(Has(B,2)){S.Reload*=.96f;}
     if(Has(B,3)){S.Spread*=.95f;}
     if(Has(B,4)){S.LowHP*=1.07f;}
     if(Has(B,5)){S.Speed*=1.03f;}
     if(Has(B,6)){S.FreshBonus+=.07f;}
     if(Has(B,7)){S.Life+=.01f;}
     if(Has(B,8)){S.Recovery+=.2f;}
     if(Has(B,9)){S.Crit*=1.07f;}
     if(Has(B,10)){S.Incoming*=.97f;}
     if(Has(B,11)){S.Rounds+=1;}
     if(Has(B,12)){S.BossBonus+=.18f;}
     if(Has(B,13)){S.Health*=1.12f;S.NearBonus+=.06f;}
     if(Has(B,14)){S.Delay*=.88f;}
     break;
    case 1:
     if(Has(B,0)){S.Heal+=.04f;}
     if(Has(B,1)){S.Health*=1.04f;}
     if(Has(B,2)){S.Speed*=1.03f;}
     if(Has(B,3)){S.Stunned*=1.05f;}
     if(Has(B,4)){S.Life+=.01f;}
     if(Has(B,5)){S.Reload*=.96f;}
     if(Has(B,6)){S.Finisher*=1.08f;}
     if(Has(B,7)){S.Incoming*=.97f;}
     if(Has(B,8)){S.Delay*=.95f;}
     if(Has(B,9)){S.NearBonus+=.07f;}
     if(Has(B,10)){S.LowHP*=1.10f;}
     if(Has(B,11)){S.Stun*=1.12f;}
     if(Has(B,12)){S.Life+=.02f;S.Recovery+=.2f;}
     if(Has(B,13)){S.Incoming*=.94f;S.Heal+=.07f;}
     if(Has(B,14)){S.NovaRadius*=1.16f;S.NovaDamage*=1.24f;}
     break;
    case 2:
     if(Has(B,1)){S.Incoming*=.98f;}
     if(Has(B,3)){S.NovaRadius*=1.06f;}
     if(Has(B,4)){S.Heal+=.04f;}
     if(Has(B,5)){S.Speed*=1.03f;}
     if(Has(B,6)){S.Stunned*=1.08f;}
     if(Has(B,9)){S.NovaDamage*=1.09f;}
     if(Has(B,10)){S.Health*=1.06f;}
     if(Has(B,11)){S.Recovery+=.25f;}
     break;
   }
  }
  if(const int B=Read(P,Operator,P.Hero)){
   if(Has(B,3)){S.FarBonus+=.04f;}
   if(Has(B,4)){S.Incoming*=.98f;}
   if(Has(B,6)){S.BossBonus+=.05f;}
   if(Has(B,10)){S.LowHP*=1.09f;}
  }
  if(const int B=Read(P,Weapon,WeaponId)){
   if(Has(B,0)){S.AimBonus+=.04f;}
   if(Has(B,1)){S.HipBonus+=.04f;}
   if(Has(B,2)){S.Reload*=.96f;}
   if(Has(B,3)){S.Spread*=.95f;}
   if(Has(B,4)){S.BossBonus+=.05f;}
   if(Has(B,5)){S.Speed*=1.02f;}
   if(Has(B,6)){S.FarBonus+=.06f;}
   if(Has(B,7)){S.NearBonus+=.06f;}
   if(Has(B,8)){S.Capacity*=1.06f;}
   if(Has(B,9)){S.Crit*=1.06f;}
   if(Has(B,10)){S.TrainedFamily=1+UFluxSave::ArtFamily(WeaponId);}
   if(Has(B,11)){S.FreshBonus+=.06f;}
   if(Has(B,12)){S.LinkBonus+=.22f;}
   if(Has(B,13)){S.Finisher*=1.16f;}
   if(Has(B,14)){S.Rounds+=1;S.Reload*=.9f;}
  }
  if(const int B=Read(P,Plate,P.Plate)){
   if(Has(B,3)){S.Incoming*=.99f;}
   if(Has(B,8)){S.Speed*=1.02f;}
  }
 }
 void School(const UFluxSave& P,int Id,FFluxSpellStats& S){
  using namespace Data;
  if(P.Spec==2){
   const int B=Read(P,Specialization,2);
   if(Has(B,0)){S.Damage*=1.03f;}
   if(Has(B,2)){S.Cost*=.97f;}
   if(Has(B,8)){S.Cooldown*=.96f;}
   if(Has(B,12)){S.Damage*=1.14f;S.Cost*=1.06f;}
  }
  const int B=Read(P,Spell,Id);
  if(Has(B,0)){S.Damage*=1.04f;}
  if(Has(B,1)){S.Cost*=.96f;}
  if(Has(B,2)){S.Cooldown*=.96f;}
  if(Has(B,3)){S.Radius*=1.06f;}
  if(Has(B,6)){S.Damage*=1.08f;S.Cost*=1.04f;}
  if(Has(B,9)){S.Damage*=1.05f;}
  if(Has(B,11)){S.Cooldown*=.95f;}
  if(Has(B,12)){Evolve(Id,S);}
 }
 void Armor(const UFluxSave& P,UndertowPlate::FStats& S){
  using namespace Data;
  if(!S.Equipped())return;
  const int B=Read(P,Plate,S.Id);
  if(Has(B,0)){PlateUp(S,2,1);}
  if(Has(B,2)){S.Delay-=.2f;}
  if(Has(B,6)){PlateUp(S,3,1);}
  if(Has(B,9)){if(S.Life>0)S.Life+=.4f;else PlateUp(S,3,1);}
  if(Has(B,12)){PlateUp(S,7,4);}
  if(Has(B,14)){S.Delay*=.88f;}
  S.Delay=FMath::Max(3.8f,S.Delay);
 }
 void Activated(AField& F,int PageId,int Id){
  using namespace Data;
  if(!F.P||F.Proof.Active||F.Dead||!Valid(PageId,Id))return;
  const auto& P=*F.P;
  if(Owner(P,PageId)!=Id&&(PageId!=Spell||Owner(P,Spell,1)!=Id))return;
  if(PageId==Spell&&P.Spec==2){
   const int B=Read(P,Specialization,2);
   if(Has(B,7)){Guard(F,.03f);}
   if(Has(B,13)){Mend(F,.04f);}
   if(Has(B,14)){Other(F,Id,.5f);}
  }
  const int B=Read(P,PageId,Id);
  if(!B)return;
  switch(PageId){
   case Operator:
    if(Has(B,0)){Mana(F,5);}
    if(Has(B,1)){Mend(F,.03f);}
    if(Has(B,2)){Cut(F.DashCD,.6f);}
    if(Has(B,5)){Cut(F.Heal,1);}
    if(Has(B,7)){Guard(F,.06f);}
    if(Has(B,8)){Pet(F,1.5f);}
    if(Has(B,9)){Cut(F.Pulse,1.75f);}
    if(Has(B,11)){Load(F,.15f);}
    if(Has(B,12)){Signature(F,Id);}
    if(Has(B,13)){Guard(F,.15f);Mend(F,.04f);}
    if(Has(B,14)){Pair(F,2.25f);}
    break;
   case Spell:
    if(Has(B,4)){Pet(F,.5f);}
    if(Has(B,5)){Cut(F.DashCD,.4f);}
    if(Has(B,7)){Mend(F,.02f);}
    if(Has(B,8)){Cut(F.Pulse,.7f);}
    if(Has(B,10)){Cut(F.Heal,.8f);}
    if(Has(B,13)){Guard(F,.08f);}
    if(Has(B,14)){Other(F,Id,1.5f);}
    break;
   case Plate:
    if(Has(B,1)){Mana(F,2);}
    if(Has(B,4)){Guard(F,.02f);}
    if(Has(B,5)){Cut(F.DashCD,.35f);}
    if(Has(B,7)){Mend(F,.02f);}
    if(Has(B,10)){Cut(F.Heal,.7f);}
    if(Has(B,11)){Cut(F.Pulse,.6f);}
    if(Has(B,13)){Mana(F,6);Mend(F,.04f);}
    if(Has(B,14)){Pet(F,.8f);}
    break;
  }
 }
 FString Name(int K,int I){
  if(!Data::Valid(K,I))return K==Plate?TEXT("Choose armor"):TEXT("Unavailable");
  switch(K){
   case Specialization:return I==0?TEXT("Gunner"):I==1?TEXT("Medic"):TEXT("Arcanist");
   case Operator:return Crew::Name(I);
   case Weapon:return UFluxSave::Gun(I).Name;
   case Spell:return UFluxSave::SpellName(I);
   case Plate:return FFluxArmor::Name(I);
   default:return {};
  }
 }
 FString Subject(const UFluxSave& P,int K,int I){
  if(!Data::Valid(K,I))return TEXT("Equip armor to unlock.");
  if(K==Operator)return Crew::Power(I);
  if(K==Weapon)return P.SignatureName(I);
  if(K==Plate)return FFluxArmor::StyleName(I,P.Lining);
  if(K==Spell)return Data::Awake[I].Label;
  return K==Specialization&&P.Spec==I?P.SpecBonus():TEXT("");
 }
 FString Progress(const UFluxSave& P,int K,int I){
  const int L=Level(P,K,I);
  if(L<0)return TEXT("Open the armor rack");
  const TCHAR* Kind[]={TEXT("LV"),TEXT("SHARDS"),TEXT("MK"),TEXT("MK"),TEXT("RANK")};
  const int Goal=Next(K,L);
  return FString::Printf(TEXT("%s %d    /    %s"),Kind[K],L,Goal<0?TEXT("MAX"):*FString::Printf(TEXT("NEXT %d"),Goal));
 }
 FString Title(int K,int I,int N){return Data::Describe(K,I,N).Label;}
 FString Description(int K,int I,int N){return Data::Describe(K,I,N).Info;}
 const TCHAR* Lane(int K,int I,int Col){
  return Data::Valid(K,I)&&Col>=0&&Col<3?Data::Lanes[Data::Layout(K,I)][Col]:TEXT("");
 }
 FLinearColor Color(int K){
  switch(K){
   case Specialization:return {1.f,.65f,.16f};
   case Operator:return {.36f,.89f,.62f};
   case Weapon:return {1.f,.42f,.23f};
   case Spell:return {.63f,.55f,1.f};
   case Plate:return {.16f,.85f,1.f};
   default:return {.67f,.76f,.84f};
  }
 }
}
