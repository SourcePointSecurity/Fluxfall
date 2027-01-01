#pragma once
#include "PetLaw.h"
#include "VocationAspects.h"
#include "WildDuetEncore.h"

// A duet starts with a real class cast and a separate, confirmed contact.
// Its clock belongs to the operator, not to individual guns, pets or slots.
// Portable so balance, targeting and the in-engine trial use identical rules.
namespace WildDuet
{
 using Tone=FluxArts::ETone;
 namespace P=FieldPet;
 namespace C=FluxClasses;
 inline constexpr double Window=4.,Recovery=11.;
 inline constexpr int Signature=-1,MaxTargets=4;
 enum class EGesture : unsigned char {None,Wait,Play};
 struct FMove
 {
  const char* Name;
  int Targets,Beats;
  double Hit[3],Life;
  float Power,Radius;
 };
 // Distances in centimetres. Power is a fraction of a second of equipped
 // weapon cycle DPS, split between a primary and smaller secondary hits.
 inline constexpr FMove Moves[]={
  {"Fault horns", 4,3,{.18,.32,.46},.78,.216f,155.f},
  {"Cinder latch",4,1,{.74,0,0},1.07,.255f,365.f},
  {"Tide stitch", 2,2,{.34,.89,0},1.10,.139f,245.f},
  {"Scissorwing", 4,2,{.39,.63,0},.95,.246f,475.f},
  {"Knot trap",   4,1,{.58,0,0},.96,.185f,310.f},
  {"Icefall",     3,2,{.40,.68,0},1.05,.230f,360.f},
  {"Cinder run",  4,3,{.22,.43,.62},1.04,.199f,165.f},
  {"Wave crest",  4,2,{.32,.64,0},1.02,.202f,415.f},
  {"Rock auger",  3,1,{.55,0,0},.99,.252f,275.f},
  {"Silk halo",   3,2,{.38,.72,0},1.12,.162f,398.f},
  {"Pearl watch",4,2,{.25,.61,0},1.03,.17f,380.f},
  {"Star drift",4,3,{.21,.48,.77},1.14,.158f,418.f},
  {"Cold cache",3,2,{.31,.76,0},1.07,.225f,228.f},
  {"Riptide fang",3,2,{.32,.67,0},.94,.22f,216.f},
  {"Red scissors",4,2,{.29,.56,0},.89,.213f,204.f},
  {"Aerie pass",4,3,{.17,.44,.68},1.05,.203f,465.f},
  {"Piston crack",3,3,{.22,.43,.77},1.12,.211f,270.f},
  {"Spiral song",3,2,{.35,.83,0},1.15,.177f,320.f},
  {"Glass orchard",4,3,{.26,.49,.71},1.14,.191f,178.f},
  {"Live wire",4,3,{.18,.37,.56},.91,.197f,419.f}
 };
 static_assert(sizeof(Moves)/sizeof(*Moves)==P::Count);
 constexpr const FMove& Move(int Pet){return Moves[P::Valid(Pet)?Pet-1:0];}
 constexpr int Sound(int Pet){return P::Newcomer(Pet)?P::MechanicalCue(Pet,2):P::Valid(Pet)?1448+Pet:-1;}
 constexpr bool Lane(int Pet){return Pet==P::Faro||Pet==P::Brim||Pet==P::Burr;}
 struct FAccent
 {
  const char* Name;
  unsigned Color;
 };
 inline constexpr FAccent Accents[]={
  {"Steel",0xffcf92},{"Fire",0xff671e},{"Frost",0x66ecff},{"Volt",0x96acff},
  {"Light",0xffeb9c},{"Shadow",0xe986ff},{"Growth",0x81ff93},{"Gravity",0x36ffce},{"Water",0x47caff}
 };
 static_assert(sizeof(Accents)/sizeof(*Accents)==int(Tone::Count));
 struct FStyle
 {
  Tone Element;
  const char* Challenge;
 };
 // A signature rewards its class's own style. Paths instead reward putting
 // three points in the pet branch corresponding to the cast button.
 inline constexpr FStyle Styles[]={
  {Tone::Steel,  "Magazine at half or less"},
  {Tone::Growth, "Health below 75%"},
  {Tone::Gravity,"Mana below half"},
  {Tone::Light,  "Have a shield"},
  {Tone::Volt,   "Hit a burning, chilled or shocked foe"},
  {Tone::Steel,  "Hit within 6 m"},
  {Tone::Shadow, "Hit a foe above 80% health"},
  {Tone::Fire,   "Health below half"},
  {Tone::Shadow, "Hit a foe bound by your signature"},
  {Tone::Shadow, "Finish a foe with the triggering hit"},
  {Tone::Growth, "Hit at 14 m or farther"},
  {Tone::Steel,  "Stand still for the hit"},
  {Tone::Steel,  "Land a critical hit"},
  {Tone::Growth, "Stand inside your briar patch"},
  {Tone::Light,  "Land a melee strike"},
  {Tone::Light,  "Hit on the beat"},
  {Tone::Gravity,"Hit in the last 2 s"},
  {Tone::Growth, "Follow a partner assist"},
  {Tone::Light,  "Hit your challenged opponent"},
  {Tone::Volt,   "Hit a shocked foe"},
  {Tone::Fire,   "Hit a burning foe"},
  {Tone::Frost,  "Hit a chilled foe or trigger a shatter"},
  {Tone::Fire,   "Hit a group of three or more"}
 };
 static_assert(sizeof(Styles)/sizeof(*Styles)==C::Original);
 constexpr FStyle Style(int Role){
  if(!C::Valid(Role))return {Tone::Count,""};
  if(C::Extended(Role))return {FluxAspects::Rule(Role).Tone,Encore::Read(Role).Hint};
  return Styles[Role];
 }
 constexpr bool CastType(int Role,int Col){
  return C::Valid(Role)&&Col>=Signature&&Col<C::Cols;
 }
 constexpr Tone Element(int Role,int Col,Tone Branch){
  return !CastType(Role,Col)?Tone::Count:Col==Signature?Style(Role).Element:Branch;
 }
 constexpr bool Bonus(int Role,int Col,int PetBuild,double Left,const FHit& Hit){
  if(!CastType(Role,Col)||!(Left>0&&Left<=Window))return false;
  if(Col!=Signature)return P::Spent(PetBuild,Col)>=3;
  if(C::Extended(Role))return Encore::Fits(Role,Left,Hit);
  switch(Role){
   case C::Gunner:return Hit.Magazine<=.5f;
   case C::Medic:return Hit.HP<.75f;
   case C::Arcanist:return Hit.Mana<.5f;
   case C::Paladin:return Hit.Shield;
   case C::Sorcerer:return Hit.Burning||Hit.Cold||Hit.Charged;
   case C::Fighter:return Hit.Distance<=600;
   case C::Rogue:return Hit.HealthBefore>.8f;
   case C::Berserker:return Hit.HP<.5f;
   case C::Warlock:return Hit.Bound;
   case C::Necromancer:return Hit.Kill;
   case C::Ranger:return Hit.Distance>=1400;
   case C::Engineer:return Hit.Still;
   case C::Gunslinger:return Hit.Crit;
   case C::Druid:return Hit.Inside;
   case C::Monk:return Hit.Melee;
   case C::Bard:return Hit.OnBeat;
   case C::Chronomancer:return Left<=2.;
   case C::Beastmaster:return Hit.Partner;
   case C::Duelist:return Hit.Duel;
   case C::Stormcaller:return Hit.Charged;
   case C::Pyromancer:return Hit.Burning;
   case C::Cryomancer:return Hit.Cold;
   case C::Demolitionist:return Hit.Pack;
   default:return false;
  }
 }
 constexpr float Limit(float Value,float Ceiling){
  return Value>0&&Ceiling>0?(Value>Ceiling?Ceiling:Value):0;
 }
 // Exclude non-finite values and leave quest carriers untouched. A missed
 // or absorbed attack is not a positive acknowledgement for the duet.
 struct FVictim
 {
  float HP=0,Max=0;
  bool Major=false,Reserved=false;
  constexpr bool Available()const{return !Reserved&&HP>0&&Max>0&&HP<3.e38f&&Max<3.e38f;}
 };
 struct FPlan
 {
  int Pet=0,Role=-1,Col=Signature;
  Tone Hue=Tone::Count;
  constexpr bool Valid()const{
   return P::Valid(Pet)&&CastType(Role,Col)&&Hue>=Tone::Steel&&Hue<Tone::Count&&
    Hue==Element(Role,Col,Hue);
  }
  constexpr const FMove& Move()const{return WildDuet::Move(Pet);}
  constexpr const FAccent& Accent()const{return Accents[Valid()?int(Hue):0];}
  constexpr float Radius()const{return Valid()?Move().Radius+(Hue==Tone::Fire?55.f:0.f):0.f;}
  constexpr float Damage(float DPS,const FVictim& Target,bool Lead,bool Strong)const{
   if(!Valid()||!Target.Available()||!(DPS>0&&DPS<3.e38f))return 0;
   const float Scale=Hue==Tone::Steel?1.1f:Hue==Tone::Shadow&&Target.HP<=Target.Max*.45f?1.25f:1.f;
   const float Power=DPS*Move().Power*(Lead?1.f:.55f)*(Strong?1.2f:1.f)*Scale;
   return Limit(Power,Target.Max*(Target.Major?.0045f:.21f));
  }
  // X runs down the firing lane, Y crosses it, Z is the absolute offset
  // from the moving lane (ram) or the impact height (all other partners).
  constexpr bool Reaches(int Beat,double Span,double X,double Y,double Z)const{
   if(!Valid()||Beat<0||Beat>=Move().Beats||!(Span>=0))return false;
   const double R=Radius(),DX=X-Span;
   switch(Pet){
   case P::Faro:case P::Brim:case P::Burr:{
    const double Front=Span*Move().Hit[Beat]/Move().Hit[2];
    const double Past=Beat?Span*Move().Hit[Beat-1]/Move().Hit[2]:0;
    return X>=Past-70&&X<=Front+(Beat==2?R:0)&&Y*Y+Z*Z<=R*R;
   }
   case P::Cirrus:
    return DX*DX+Z*Z<=165.*165.&&Y>=-R&&Y<=R&&(Beat?Y>=-36.:Y<=36.);
   case P::Nori:if(Beat)return false;break; // return to operator, no second strike
   case P::Rime:if(!Beat)return DX*DX+Y*Y+Z*Z<=135.*135.;break;
   case P::Fin:return DX*DX+Z*Z<=198.*198.&&Y>=-R&&Y<=R&&(Beat?Y<=52.:Y>=-52.);
   case P::Lux:if(!Beat)return DX*DX+Y*Y+Z*Z<=R*R*.30;break;
   case P::Nacre:return DX*DX+Y*Y+Z*Z<=R*R*(Beat?1.:.22);
   case P::Ora:return DX*DX+Y*Y+Z*Z<=R*R*(Beat==0?.15:Beat==1?.52:1.);
   case P::Skip:return DX*DX+Z*Z<=R*R&&Y>=-R&&Y<=R&&(Beat?Y<=40.:Y>=-40.);
   case P::Rasp:return DX*DX+(Y*Y+Z*Z)*1.45<=R*R&&(Beat?DX>=-56.:DX<=56.);
   case P::Chit:return DX*DX+Y*Y+Z*Z<=R*R&&(Beat?Y>=-54.:Y<=54.);
   case P::Flit:{
    const double Cross=Y-(Beat-1)*R*.54;
    return DX*DX+Cross*Cross+Z*Z<=R*R*.27&&DX*DX+Y*Y+Z*Z<=R*R;
   }
   case P::Pogo:return DX*DX+Y*Y+Z*Z<=R*R*(Beat==0?.21:Beat==1?.46:1.);
   case P::Coil:return DX*DX+Y*Y+Z*Z<=R*R*(Beat?.64:1.);
   case P::Silt:return DX*DX+(Y*Y+Z*Z)*(Beat==0?5.:Beat==1?2.:1.)<=R*R;
   default:break;
   }
   return DX*DX+Y*Y+Z*Z<=R*R;
  }
 };
 constexpr FPlan SignaturePlan(int Pet,int Role){
  return {Pet,Role,Signature,Element(Role,Signature,Tone::Count)};
 }
 constexpr FPlan PathPlan(int Pet,const FluxArts::FPlan& Path,bool Loan=false){
  return Path.CanCast(Loan)&&Path.Col>=0?FPlan{Pet,Path.Id,Path.Col,Path.Cast->Tone}:FPlan{};
 }
 struct FGrant
 {
  float Health=0,Ward=0,Mana=0,Dash=0,Nova=0;
  int Rounds=0;
  FluxTalents::FPrize Extra{};
  constexpr bool Any()const{return Health>0||Ward>0||Mana>0||Dash>0||Nova>0||Rounds>0||Extra.Value>0;}
 };
 struct FClock
 {
  FPlan Plan;
  EGesture Action=EGesture::None;
  double Left=0,Rest=0,Age=0;
  int Beat=0,Hits=0;
  bool Strong=false,Paid=false;
  constexpr bool Primed()const{return Action==EGesture::Wait;}
  constexpr bool Active()const{return Action==EGesture::Play;}
  constexpr bool Ready()const{return Action==EGesture::None&&Rest<=0;}
  constexpr void Stop(){
   const auto Keep=Rest;
   *this=FClock{};Rest=Keep;
  }
  constexpr bool Arm(FPlan Cast){
   if(!Ready()||!Cast.Valid())return false;
   Plan=Cast;Action=EGesture::Wait;Left=Window;
   return true;
  }
  constexpr bool Fire(bool Eligible,bool BonusHit){
   if(!Eligible||!Primed()||Left<=0)return false;
   Left=0;Action=EGesture::Play;Rest=Recovery;Strong=BonusHit;
   return true;
  }
  constexpr void Step(double Dt){
   if(!(Dt>0&&Dt<1.e9))return;
   Rest=Rest>Dt+1.e-6?Rest-Dt:0.;
   if(Primed()){
    if(Left<=Dt+1.e-6)Stop();else Left-=Dt;
   }else if(Active())Age+=Dt;
  }
  constexpr int Take(){
   if(!Active()||Beat>=Plan.Move().Beats||Age+1.e-6<Plan.Move().Hit[Beat])return -1;
   return Beat++;
  }
  constexpr bool Over()const{return Active()&&Age+1.e-6>=Plan.Move().Life;}
  constexpr bool Confirm(float Actual){
   if(!(Actual>0&&Actual<3.e38f)||!Active()||Beat<1||Hits>=Plan.Move().Targets)return false;
   ++Hits;return true;
  }
  constexpr FGrant Collect(bool Eligible){
   if(Paid||!Eligible||!Active()||!Hits||(Plan.Pet==P::Nori&&Beat<2))return {};
   Paid=true;
   FGrant G;
   if(Plan.Pet==P::Faro)G.Ward=.04f;
   if(Plan.Pet==P::Gasket)G.Rounds=8;
   if(Plan.Pet==P::Nori){G.Health=.03f;G.Mana=5.f;}
   if(Plan.Pet==P::Cirrus)G.Dash=.75f;
   if(Plan.Pet==P::Tock)G.Nova=1.f;
   if(Plan.Pet==P::Rime)G.Dash=.93f;
   if(Plan.Pet==P::Brim){G.Rounds=6;G.Nova=.45f;}
   if(Plan.Pet==P::Fin)G.Mana=10.f;
   if(Plan.Pet==P::Mica){G.Ward=.03f;G.Dash=.45f;}
   if(Plan.Pet==P::Lux){G.Health=.035f;G.Mana=3.f;}
   if(Plan.Pet==P::Nacre){G.Ward=.035f;G.Mana=4.f;}
   if(Plan.Pet==P::Ora){G.Dash=.52f;G.Mana=6.f;}
   if(Plan.Pet==P::Skip){G.Rounds=9;G.Dash=.28f;}
   if(Plan.Pet==P::Rasp){G.Health=.03f;G.Nova=.55f;}
   if(Plan.Pet==P::Chit){G.Ward=.024f;G.Rounds=5;}
   if(Plan.Pet==P::Flit){G.Dash=.84f;G.Rounds=3;}
   if(Plan.Pet==P::Pogo){G.Nova=.8f;G.Ward=.015f;}
   if(Plan.Pet==P::Coil){G.Health=.022f;G.Mana=8.f;}
   if(Plan.Pet==P::Burr){G.Nova=.68f;G.Rounds=4;}
   if(Plan.Pet==P::Silt){G.Ward=.023f;G.Dash=.62f;}
   if(Plan.Hue==Tone::Light)G.Ward+=.025f;
   if(Plan.Hue==Tone::Growth)G.Health+=.02f;
   if(Strong&&Plan.Col==Signature&&C::Extended(Plan.Role))G.Extra=Encore::Share(Plan.Role).Pay;
   return G;
  }
 };
 static_assert(SignaturePlan(P::Faro,C::Paladin).Valid());
 static_assert(!SignaturePlan(P::Alone,C::Paladin).Valid());
 static_assert(!SignaturePlan(P::Faro,C::Count).Valid());
}
