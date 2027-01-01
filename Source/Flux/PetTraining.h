#pragma once
#include "PetTraits.h"

// Each six-point finisher already exists in the save. It also teaches a short
// two-action technique. The windows and prepared hits belong to the fight,
// never the character or a loan kit. No new fields or save migration.
namespace PetTraining
{
inline constexpr float Window=5.f,Recovery=12.f;
enum class EStep : uint8_t { Assist,Melee,Shot,Crit,Aim,Cast,Other };
constexpr const char* Prompt(EStep S)
{
 switch(S){
  case EStep::Assist:return "ASSIST";
  case EStep::Melee:return "MELEE";
  case EStep::Shot:return "HIT";
  case EStep::Crit:return "CRIT";
  case EStep::Aim:return "ADS HIT";
  case EStep::Cast:return "CAST";
  default:return "ALT CAST";
 }
}
struct FEvent
{
 EStep Step;
 int School=-1;
 bool Critical=false,Aiming=false;
 constexpr bool Matches(EStep Need,int FirstSchool)const
 {
  if(Step==EStep::Cast){
   if(School<0||School>=8)return false;
   return Need==EStep::Cast||(Need==EStep::Other&&FirstSchool>=0&&FirstSchool!=School);
  }
  if(Step==EStep::Shot)return Need==Step||(Need==EStep::Crit&&Critical)||(Need==EStep::Aim&&Aiming);
  return (Step==EStep::Assist||Step==EStep::Melee)&&Need==Step;
 }
};
struct FBoost
{
 float Power=0,Stun=0;
 int Extras=0;
 constexpr bool Any()const{return Power>0||Stun>0||Extras>0;}
};
struct FGain
{
 FieldPet::FAction Gift{};
 FBoost Next{};
 float Advance=0,Mark=0,Duration=0,Radius=0,Stagger=0;
 bool Surplus=false,AtTarget=false;
 constexpr FGain Give(FieldPet::EStat Stat,float Value)const{
  auto G=*this;G.Gift.Add(Stat,Value);return G;
 }
 constexpr FGain Prime(float Power,float Stun=0,int Extras=0)const{
  auto G=*this;G.Next={Power,Stun,Extras};return G;
 }
 constexpr FGain Hasten(float Seconds)const{auto G=*this;G.Advance=Seconds;return G;}
 constexpr FGain Paint(float Fraction,float Seconds)const{
  auto G=*this;G.Mark=Fraction;G.Duration=Seconds;return G;
 }
 constexpr FGain Shock(float Metres,float Seconds,bool Hit=false)const{
  auto G=*this;G.Radius=Metres;G.Stagger=Seconds;G.AtTarget=Hit;return G;
 }
 constexpr FGain Convert()const{auto G=*this;G.Surplus=true;return G;}
};
struct FRule
{
 EStep Start,End;
 const char *Pattern,*Result,*Cue;
 FGain Gain;
};
namespace Rules
{
 using S=FieldPet::EStat;
 using E=EStep;
 inline constexpr FRule List[]={
  {E::Assist,E::Melee,"Assist > melee hit","12% shield floor + 5m stun (0.8s)","BRACE",FGain{}.Give(S::Guard,12).Shock(5,.8f)},
  {E::Cast,E::Melee,"Cast > melee hit","Block 4 bolts + heal timer -2s","BLOCK",FGain{}.Give(S::Screen,4).Give(S::Mend,2)},
  {E::Melee,E::Shot,"Melee hit > gun hit","Mark +16% for 4s + nova timer -1.5s","EXPOSE",FGain{}.Paint(.16f,4).Give(S::Nova,1.5f)},

  {E::Cast,E::Crit,"Cast > gun crit","20% mag refill + assist timer -1s","REFILL",FGain{}.Give(S::Rounds,20).Hasten(1)},
  {E::Crit,E::Melee,"Gun crit > melee hit","5m stun (0.6s) + next assist +35%","FUSE",FGain{}.Shock(5,.6f).Prime(.35f)},
  {E::Melee,E::Cast,"Melee hit > cast","14% shield floor + 10% mag refill","WELD",FGain{}.Give(S::Guard,14).Give(S::Rounds,10)},

  {E::Melee,E::Assist,"Melee hit > assist","7% heal, excess shields + dash -1s","REGROW",FGain{}.Give(S::Cure,7).Convert().Give(S::Evade,1)},
  {E::Cast,E::Other,"Cast > different school","14 mana + assist timer -1.2s","FLOW",FGain{}.Give(S::Mana,14).Hasten(1.2f)},
  {E::Assist,E::Crit,"Assist > gun crit","Block 3 bolts + 12 mana","TIDE",FGain{}.Give(S::Screen,3).Give(S::Mana,12)},

  {E::Assist,E::Aim,"Assist > aimed gun hit","Mark +20% for 5s + 5% mag refill","SIGHT",FGain{}.Paint(.2f,5).Give(S::Rounds,5)},
  {E::Aim,E::Melee,"Aimed gun hit > melee hit","Next assist +40% + 1 extra foe","TALONS",FGain{}.Prime(.4f,0,1)},
  {E::Melee,E::Crit,"Melee hit > gun crit","Dash timer -2s + 12% mag refill","GLIDE",FGain{}.Give(S::Evade,2).Give(S::Rounds,12)},

  {E::Crit,E::Cast,"Gun crit > cast","Next assist +25% + 0.35s stun","SURGE",FGain{}.Prime(.25f,.35f)},
  {E::Cast,E::Shot,"Cast > gun hit","3m hit stun (0.65s) + block 2 bolts","DARK",FGain{}.Shock(3,.65f,true).Give(S::Screen,2)},
  {E::Assist,E::Melee,"Assist > melee hit","Assist timer -2s + dash timer -1.5s","HASTE",FGain{}.Hasten(2).Give(S::Evade,1.5f)},

  // Rime
  {E::Melee,E::Cast,"Melee hit > cast","Next leap +30% and 0.5s stun","LEAP",FGain{}.Prime(.30f,.5f)},
  {E::Assist,E::Crit,"Assist > gun crit","4m hit stun (0.7s) + 8 mana","FROST",FGain{}.Shock(4,.7f,true).Give(S::Mana,8)},
  {E::Cast,E::Aim,"Cast > aimed gun hit","12% shield + Evade timer -1.5s","VEIL",FGain{}.Give(S::Guard,12).Give(S::Evade,1.5f)},

  // Brim
  {E::Cast,E::Shot,"Cast > gun hit","Mark +17% for 4s + 8% mag refill","SEAR",FGain{}.Paint(.17f,4).Give(S::Rounds,8)},
  {E::Melee,E::Assist,"Melee hit > assist","Block 3 bolts + heal 5% HP","SMELT",FGain{}.Give(S::Screen,3).Give(S::Cure,5)},
  {E::Crit,E::Cast,"Gun crit > cast","Next strike +30% and 1 extra foe","FLARE",FGain{}.Prime(.3f,0,1)},

  // Fin
  {E::Cast,E::Other,"Cast > different school","10 mana + Nova timer -2s","WAVE",FGain{}.Give(S::Mana,10).Give(S::Nova,2)},
  {E::Aim,E::Melee,"Aimed gun hit > melee hit","Next arc +30% and 0.4s stun","SPARK",FGain{}.Prime(.3f,.4f)},
  {E::Assist,E::Shot,"Assist > gun hit","15% mag refill + Evade timer -1s","SURF",FGain{}.Give(S::Rounds,15).Give(S::Evade,1)},

  // Mica
  {E::Melee,E::Crit,"Melee hit > gun crit","Mark +23% for 5s + 6 mana","SPLIT",FGain{}.Paint(.23f,5).Give(S::Mana,6)},
  {E::Cast,E::Melee,"Cast > melee hit","Next roll +38% and 1 extra foe","BORE",FGain{}.Prime(.38f,0,1)},
  {E::Crit,E::Assist,"Gun crit > assist","Block 3 bolts + 11% shield","FORT",FGain{}.Give(S::Screen,3).Give(S::Guard,11)},

  // Lux
  {E::Assist,E::Melee,"Assist > melee hit","Heal 6%, excess shields + 7 mana","SIPHON",FGain{}.Give(S::Cure,6).Convert().Give(S::Mana,7)},
  {E::Cast,E::Crit,"Cast > gun crit","4m hit stun (0.7s) + block 2 bolts","BLIND",FGain{}.Shock(4,.7f,true).Give(S::Screen,2)},
  {E::Melee,E::Cast,"Melee hit > cast","Assist timer -1.5s + 12 mana","MOON",FGain{}.Hasten(1.5f).Give(S::Mana,12)},

  // Nacre
  {E::Assist,E::Melee,"Assist > melee hit","12% shield + block 2 bolts","SHELL",FGain{}.Give(S::Guard,12).Give(S::Screen,2)},
  {E::Melee,E::Cast,"Melee hit > cast","Next pulse +35% + 0.5s stun","BREAK",FGain{}.Prime(.35f,.5f)},
  {E::Cast,E::Aim,"Cast > aimed gun hit","Heal 6%, excess shields + 4 mana","TEND",FGain{}.Give(S::Cure,6).Convert().Give(S::Mana,4)},

  // Ora
  {E::Cast,E::Other,"Cast > different school","4m stun (0.6s) + 9 mana","BRINE",FGain{}.Shock(4,.6f).Give(S::Mana,9)},
  {E::Aim,E::Assist,"Aimed gun hit > assist","Assist timer -1.6s + 8% shield","SHINE",FGain{}.Hasten(1.6f).Give(S::Guard,8)},
  {E::Assist,E::Crit,"Assist > gun crit","Mark +18% for 5s + block 1 bolt","GLASS",FGain{}.Paint(.18f,5).Give(S::Screen,1)},

  // Skip
  {E::Melee,E::Aim,"Melee hit > aimed gun hit","18% mag refill + 8 mana","CATCH",FGain{}.Give(S::Rounds,18).Give(S::Mana,8)},
  {E::Cast,E::Shot,"Cast > gun hit","Next dive +20% and 1 extra foe","FLOE",FGain{}.Prime(.2f,0,1)},
  {E::Assist,E::Cast,"Assist > cast","Heal 5% + Evade timer -1.7s","RAISE",FGain{}.Give(S::Cure,5).Give(S::Evade,1.7f)},

  // Rasp
  {E::Crit,E::Melee,"Gun crit > melee hit","Mark +22% for 4s + heal 4%","FANG",FGain{}.Paint(.22f,4).Give(S::Cure,4)},
  {E::Aim,E::Cast,"Aimed gun hit > cast","Next bite +45% and 0.25s stun","BITE",FGain{}.Prime(.45f,.25f)},
  {E::Assist,E::Crit,"Assist > gun crit","Heal 7%, excess shields + 5% ammo","FEED",FGain{}.Give(S::Cure,7).Convert().Give(S::Rounds,5)},

  // Chit
  {E::Assist,E::Melee,"Assist > melee hit","3m hit stun (0.9s) + 7% shield","TRAP",FGain{}.Shock(3,.9f,true).Give(S::Guard,7)},
  {E::Shot,E::Cast,"Gun hit > cast","Block 3 bolts + Evade timer -2s","HULL",FGain{}.Give(S::Screen,3).Give(S::Evade,2)},
  {E::Cast,E::Crit,"Cast > gun crit","Assist timer -1.6s + Nova -1s","DRUM",FGain{}.Hasten(1.6f).Give(S::Nova,1)},

  // Flit
  {E::Cast,E::Aim,"Cast > aimed gun hit","Mark +19% for 5s + 9% ammo","PERCH",FGain{}.Paint(.19f,5).Give(S::Rounds,9)},
  {E::Crit,E::Assist,"Gun crit > assist","4m stun (0.6s) + Nova timer -1.4s","SWOOP",FGain{}.Shock(4,.6f).Give(S::Nova,1.4f)},
  {E::Melee,E::Shot,"Melee hit > gun hit","Evade timer -2.2s + 7 mana","TAIL",FGain{}.Give(S::Evade,2.2f).Give(S::Mana,7)},

  // Pogo
  {E::Assist,E::Aim,"Assist > aimed gun hit","5m hit stun (0.6s) + block 2 bolts","PUNCH",FGain{}.Shock(5,.6f,true).Give(S::Screen,2)},
  {E::Melee,E::Crit,"Melee hit > gun crit","Mark +24% for 4s + 6% ammo","PRISM",FGain{}.Paint(.24f,4).Give(S::Rounds,6)},
  {E::Cast,E::Melee,"Cast > melee hit","Nova timer -2s + 10% shield","PRESS",FGain{}.Give(S::Nova,2).Give(S::Guard,10)},

  // Coil
  {E::Melee,E::Cast,"Melee hit > cast","Heal 5%, excess shields + 10 mana","DRAW",FGain{}.Give(S::Cure,5).Convert().Give(S::Mana,10)},
  {E::Aim,E::Crit,"Aimed gun hit > gun crit","4m hit stun (0.75s) + 7% shield","MIST",FGain{}.Shock(4,.75f,true).Give(S::Guard,7)},
  {E::Cast,E::Other,"Cast > different school","Next siphon +28% and 1 extra foe","GYRO",FGain{}.Prime(.28f,0,1)},

  // Burr
  {E::Aim,E::Melee,"Aimed gun hit > melee hit","Mark +16% for 5s + Nova -1.6s","COAL",FGain{}.Paint(.16f,5).Give(S::Nova,1.6f)},
  {E::Assist,E::Cast,"Assist > cast","Next flare +40% and 0.35s stun","EMBER",FGain{}.Prime(.4f,.35f)},
  {E::Crit,E::Shot,"Gun crit > gun hit","Heal timer -2s + 12% ammo","SOLAR",FGain{}.Give(S::Mend,2).Give(S::Rounds,12)},

  // Silt
  {E::Crit,E::Cast,"Gun crit > cast","Next arc +24% and 1 extra foe","VOLT",FGain{}.Prime(.24f,0,1)},
  {E::Cast,E::Melee,"Cast > melee hit","4m hit stun (0.8s) + Evade -1.2s","EDDIES",FGain{}.Shock(4,.8f,true).Give(S::Evade,1.2f)},
  {E::Assist,E::Aim,"Assist > aimed gun hit","9% shield + heal 5% HP","PORT",FGain{}.Give(S::Guard,9).Give(S::Cure,5)}
 };
 static_assert(sizeof(List)/sizeof(*List)==FieldPet::Count*FieldPet::Trees);
}
constexpr bool Branch(int Index){return Index>=0&&Index<FieldPet::Trees;}
constexpr const FRule& Rule(int Id,int Tree)
{
 return Rules::List[FieldPet::Valid(Id)&&Branch(Tree)?(Id-1)*FieldPet::Trees+Tree:0];
}
constexpr const char* Name(int Id,int Tree){return FieldPet::Talent(Id,Tree*FieldPet::Rows+4).Label;}
constexpr int Learned(int CleanCode)
{
 int Mask=0;
 for(int T=0;T<FieldPet::Trees;++T)if(FieldPet::Rank(CleanCode,T*FieldPet::Rows+4))Mask|=1<<T;
 return Mask;
}
struct FTrack
{
 float Left=0,Rest=0,Notice=0;
 int School=-1;
 bool Pending=false,Loaded=false;
 constexpr bool Ready()const{return !Pending&&!Loaded&&Rest<=0;}
};
struct FPractice
{
 int Id=0,Mask=0;
 FTrack Tracks[FieldPet::Trees]{};
 constexpr bool Knows(int T)const{return Branch(T)&&(Mask&(1<<T));}
 // Canonicalize at the profile boundary. Preserve recovery through refunds,
 // changing partner, dismissing and re-equipping. Clear all unspent rewards.
 constexpr void Select(int Pet,int Code,int Bond)
 {
  const int Next=FieldPet::Valid(Pet)?Pet:0;
  const int Skills=Next?Learned(FieldPet::Canon(Code,Bond)):0;
  if(Id==Next&&Mask==Skills)return;
  float Shared=0;
  for(auto& T:Tracks)if(T.Rest>Shared)Shared=T.Rest;
  for(int I=0;I<FieldPet::Trees;++I){
   if(Id==Next&&(Skills&Mask&(1<<I)))continue;
   const float Debt=Id==Next?Tracks[I].Rest:Shared;
   Tracks[I]={};Tracks[I].Rest=Debt;
  }
  Id=Next;Mask=Skills;
 }
 constexpr void Advance(float Dt)
 {
  if(!(Dt>0))return;
  for(auto& T:Tracks){
   T.Left=T.Left>Dt?T.Left-Dt:0;
   T.Rest=T.Rest>Dt?T.Rest-Dt:0;
   T.Notice=T.Notice>Dt?T.Notice-Dt:0;
   if(T.Left<=0)T.School=-1;
  }
 }
 constexpr int Offer(FEvent Event)
 {
  int Fired=0;
  for(int I=0;I<FieldPet::Trees;++I){
   auto& T=Tracks[I];
   if(!Knows(I)||!T.Ready())continue;
   const auto& R=Rule(Id,I);
   if(T.Left>0&&Event.Matches(R.End,T.School)){
    T.Left=0;T.School=-1;T.Rest=Recovery;T.Pending=true;T.Notice=1.3f;
    Fired|=1<<I;
   }else if(T.Left<=0&&Event.Matches(R.Start,-1)){
    T.Left=Window;T.School=Event.School;
   }
  }
  return Fired;
 }
 // Drain once from the safe tick. Rejected assists and echoes never consume
 // a prepared primary hit. No partner has two simultaneous boost techniques.
 constexpr bool Take(int Tree)
 {
  if(!Knows(Tree)||!Tracks[Tree].Pending)return false;
  auto& T=Tracks[Tree];T.Pending=false;T.Loaded=Rule(Id,Tree).Gain.Next.Any();
  return true;
 }
 constexpr FBoost Boost()const
 {
  for(int T=0;T<FieldPet::Trees;++T)if(Knows(T)&&Tracks[T].Loaded)return Rule(Id,T).Gain.Next;
  return {};
 }
 constexpr void Spent(){for(auto& T:Tracks)T.Loaded=false;}
 constexpr void Cancel(){
  for(auto& T:Tracks){const float Debt=T.Rest;T={};T.Rest=Debt;}
 }
};
}
