#pragma once
#include "VocationArts.h"

// A signature keeps its own ID, learned tree, timers and mastery. The drive
// supplies the sustained behavior while a two-action sequence changes the
// shape of the cast. One real input can advance at most one stage.
namespace FluxAspects
{
 namespace C=FluxClasses;
 using T=FluxArts::ETone;
 using W=FluxTalents::EWhen;
 using G=FluxTalents::EGain;
 enum class EPattern:int {Fan,Wave,Anvil,Net,Reef,Claw,Fountain,Beam,Torus,Javelin,Bastion,Falcon,Helix,Sentry,Count};
 using P=EPattern;
 struct FRule
 {
  int Drive=-1;
  T Tone=T::Count;
  P Shape=P::Count;
  W First=W::None,Then=W::None;
  G Gift=G::None;
  int Amount=0;
  const char* Prompt="";
 };
 inline constexpr FRule Book[]={
#include "VocationAspects.inl"
#include "VocationSeasAspects.inl"
 };
 inline constexpr FRule Empty{};
 static_assert(sizeof(Book)/sizeof(*Book)==C::Count-C::Original);
 constexpr const FRule& Rule(int Id){return C::Extended(Id)?Book[Id-C::Original]:Empty;}
 constexpr int Drive(int Id){return C::Extended(Id)?Rule(Id).Drive:Id;}
 constexpr bool NeedsPet(int Id){return Rule(Id).First==W::Assist||Rule(Id).Then==W::Assist;}
 constexpr int Cue(int Id,int Event){
  if(!C::Valid(Id)||Event<0||Event>3)return -1;
  if(Id>=C::Helmsman)return 3000+(Id-C::Helmsman)*4+Event;
  if(C::Extended(Id))return 1804+(Id-C::Original)*4+Event;
  return Event==0?1223+Id:Event==3?1246+Id:-1;
 }
 struct FPattern
 {
  const char* Name;
  int Beats,MaxHits;
  float Gap,Radius,Power;
 };
 // Beam, claw and javelin use the cast direction. The remaining profiles
 // sample a frozen aim point, the player, a previous contact or a moving ally.
 inline constexpr FPattern Layout[]={
  {"Broadside",3,6,.16f,2450,.53f},
  {"Wave",5,6,.15f,2380,.49f},
  {"Downpour",3,5,.22f,427,.56f},
  {"Chain",5,5,.17f,608,.55f},
  {"Rising wall",5,6,.14f,326,.51f},
  {"Crosscut",2,5,.28f,798,.67f},
  {"Fountain",3,5,.23f,440,.49f},
  {"Beam",1,6,.25f,3200,.71f},
  {"Ring",4,6,.16f,1060,.52f},
  {"Pierce",3,4,.15f,3100,.78f},
  {"Sanctuary",3,6,.23f,638,.47f},
  {"Dive",2,4,.34f,370,.67f},
  {"Spiral",5,6,.16f,293,.47f},
  {"Sentry",4,4,.21f,2900,.31f}
 };
 static_assert(sizeof(Layout)/sizeof(*Layout)==int(P::Count));
 constexpr const FPattern& Pattern(P Id){return Layout[Id>=P::Fan&&Id<P::Count?int(Id):0];}
 constexpr bool Catalogue(){
  for(const auto& Entry:Book){
   if(Entry.Drive<0||Entry.Drive>=C::Original||Entry.Tone>=T::Count||Entry.Shape>=P::Count||
      Entry.First==W::None||Entry.First>=W::Start||Entry.Then==W::None||Entry.Then>=W::Start||
      Entry.Gift==G::None||Entry.Gift>=G::Count||Entry.Amount<=0||!Entry.Prompt[0])return false;
  }
  for(const auto& Item:Layout)if(Item.Beats<1||Item.Beats>5||Item.MaxHits<1||Item.MaxHits>6||
     Item.Power<=0||Item.Power>.8f||Item.Gap<=.1f||Item.Gap*(Item.Beats-1)>=1.f)return false;
  return Cue(C::Original,0)==1804&&Cue(C::Shipwright,3)==2095&&Cue(C::Helmsman,0)==3000&&Cue(C::Count-1,3)==3095;
 }
 static_assert(Catalogue());
 enum class EAnswer:int {None,Prime,Release};
 struct FSequence
 {
  int Role=-1,Stage=0,Next=0;
  double Age=0;
  constexpr bool Attached()const{return C::Extended(Role);}
  constexpr bool Released()const{return Attached()&&Stage==2;}
  constexpr void Start(int Id){*this=FSequence{};if(C::Extended(Id))Role=Id;}
  constexpr EAnswer Offer(W Action){
   if(!Attached()||Stage>=2||Action<=W::None||Action>=W::Start)return EAnswer::None;
   const auto& M=Rule(Role);
   if(!FluxTalents::Detail::Match(Stage==0?M.First:M.Then,Action))return EAnswer::None;
   ++Stage;
   if(Stage==1)return EAnswer::Prime;
   Age=0;
   return EAnswer::Release;
  }
  constexpr void Advance(double Dt){
   if(Released()&&Dt>0&&Dt<1.e6)Age+=Dt;
  }
  constexpr int Take(){
   if(!Released())return -1;
   const auto& S=Pattern(Rule(Role).Shape);
   if(Next>=S.Beats||Age+.000001<S.Gap*Next)return -1;
   return Next++;
  }
  constexpr bool Finished()const{
   if(!Released())return false;
   const auto& S=Pattern(Rule(Role).Shape);
   return Next==S.Beats&&Age>=S.Gap*(S.Beats-1)+.34;
  }
 };
 // Local coordinates are centimetres in the launch plane. These same
 // profiles drive the tactical viewer and the in-world contact tests.
 constexpr double Width(double X){return X<0?-X:X;}
 constexpr bool Band(P Shape,int Beat,double X,double Y,double Z){
  if(Shape<P::Fan||Shape>=P::Count)return false;
  const auto& S=Pattern(Shape);
  if(Beat<0||Beat>=S.Beats||!(Width(Z)<395)||!(Width(X)<=S.Radius+64.))return false;
  const double R=S.Radius;
  switch(Shape){
   case P::Fan:
    return X>=0&&X<=R&&Width(Y-X*(Beat-1)*.42)<=164.+X*.25;
   case P::Wave:
    return X>=0&&X<=R&&Width(X-R*(Beat+.5)/S.Beats)<=R*.11+33&&Width(Y)<=520.+Beat*55;
   case P::Claw:
    return X>=-52&&X*X+Y*Y<=R*R&&(Beat?Y<=95.:Y>=-95.);
   case P::Beam:
    return X>=0&&X<=R&&Y*Y+Z*Z<=152.*152.;
   case P::Torus:{
    const double Outer=R*(Beat+1)/S.Beats,Inner=Beat?R*Beat/S.Beats-30:0;
    return X*X+Y*Y>=Inner*Inner&&X*X+Y*Y<=Outer*Outer;
   }
   case P::Javelin:
    return X>=0&&X<=R&&Y*Y+Z*Z<=116.*116.&&Width(X-R*(Beat+.5)/S.Beats)<=R/6.+44.;
   default:return X*X+Y*Y+Z*Z<=R*R;
  }
 }
 constexpr FluxTalents::FGrant Element(T Tone,bool Full){
  FluxTalents::FGrant Gained;
  switch(Tone){
   case T::Water:Gained.Soak=Full?4.f:2.3f;break;
   case T::Fire:Gained.Burn=Full?2.2f:1.1f;break;
   case T::Frost:Gained.Chill=Full?3.2f:1.6f;break;
   case T::Volt:Gained.Arc=Full?2.8f:1.8f;break;
   case T::Light:Gained.Blind=Full?1.f:.45f;break;
   case T::Shadow:Gained.Blind=Full?1.25f:.44f;break;
   case T::Growth:Gained.Stun=Full?.56f:.18f;break;
   case T::Gravity:Gained.Impulse=Full?-1.25f:-.4f;break;
   case T::Steel:Gained.Stun=Full?.33f:.15f;break;
   default:break;
  }
  return Gained;
 }
}
