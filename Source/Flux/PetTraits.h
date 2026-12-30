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
 {"Lux","Moth","Lamp sip","Blinds attackers and draws health from a confirmed hit.",{"Siphon","Dazzle","Moon dust"}}
};
constexpr const FCard& Card(int Id){return Cards[Valid(Id)?Id-1:0];}
// Short, plain-language roles for the deployment portrait and first sighting.
inline constexpr const char* Roles[]={"Shields you","Feeds ammo","Heals you","Marks foes","Chains shocks",
 "Freezes prey","Lays fire","Soaks and arcs","Cracks armor","Drains foes"};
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
 {"Full moon",EWhen::Always,EStat::Tempo,1.67f}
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
 {24,6.f,.285f},{19,6.5f,.205f},{25,6.5f,.215f},{21,6.f,.285f},{22,7.f,.215f}};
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
