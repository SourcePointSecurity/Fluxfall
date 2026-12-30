#pragma once
#include "PetBond.h"
#include "BondArts.h"

// Pure rules for the five mechanical companions. World effects are applied
// after confirming damage and resolving the actor again, never by array index.
namespace PartnerCombat
{
 using namespace FieldPet;
 using S=EStat;
 constexpr int TrailTargets=4,MaxPulses=9;
 constexpr double PulseGap=.46,Radius=142.,Length=920.;
 struct FEmbers
 {
  int Total=0,Spent=0;
  double Age=0.;
  constexpr bool Active()const{return Spent<Total;}
  constexpr void Start(int Pulses){Total=Clamp(Pulses,0,MaxPulses);Spent=0;Age=0.;}
  constexpr void Advance(double Delta){if(Active()&&Delta>0.&&Delta<1.e8)Age+=Delta;}
  constexpr int Take(){
   if(!Active()||Age+1.e-6<PulseGap*(Spent+1))return -1;
   return Spent++;
  }
 };
 // Closest point on the lit portion of a lane. The head is trimmed so
 // a very long shot never turns a whole arena into one damage volume.
 constexpr double Along(double SpanSquared,double Projection){
  return !(SpanSquared>1.)?1.:Projection<=0.?0.:Projection>=SpanSquared?1.:Projection/SpanSquared;
 }
 constexpr float Heat(float DPS,float Maximum,bool Major){
  if(!(DPS>0&&DPS<3.e38f&&Maximum>0&&Maximum<3.e38f))return 0;
  const float Base=.032f*DPS,Limit=Maximum*(Major?.00063f:.026f);
  return Base<Limit?Base:Limit;
 }
 struct FState
 {
  bool Ordinary=false,Armor=false,Wet=false;
 };
 struct FImpact
 {
  float Scale=1.f,Chill=0,Stun=0,Soak=0,Arc=0,Mark=0,Time=0,Blind=0,Drain=0;
  int Pulses=0;
  FAction Aid;
 };
 constexpr FImpact Assist(int Id,const FAction& Move,FState Target,bool Echo=false,bool Secondary=false)
 {
  FImpact Out;
  if(Id==Fin&&Target.Wet)Out.Scale=1.20f;
  if(Id==Mica&&Target.Armor)Out.Scale=1.18f;
  if(Echo)return Out;
  if(Newcomer(Id)&&Target.Ordinary)Out.Stun=Move.Read(S::Stun);
  switch(Id){
   case Rime:Out.Chill=Move.Read(S::Chill);break;
   case Brim:if(!Secondary)Out.Pulses=Clamp(int(Move.Read(S::Cinders)),0,MaxPulses);break;
   case Fin:Out.Soak=Move.Read(S::Soak);Out.Arc=1.9f;break;
   case Mica:
    if(!Secondary){
     Out.Mark=(Move.Read(S::Mark)+(Target.Armor?Move.Read(S::Breach):0.f))*.01f;
     Out.Time=3.2f+Move.Read(S::Duration);
    }
    break;
   case Lux:
    if(Target.Ordinary)Out.Blind=Move.Read(S::Daze);
    if(!Secondary)Out.Drain=Move.Read(S::Drain);
    break;
   default:break;
  }
  return Out;
 }
 constexpr FImpact Art(FieldPet::Arts::FPlan Plan,int Beat,FState Target)
 {
  FImpact Out;
  if(Beat<0||Beat>=Plan.Count())return Out;
  switch(Plan.Id){
   case Rime:
    Out.Chill=3.5f;if(Target.Ordinary)Out.Stun=.9f;
    if(Plan.Gift(2))Out.Aid.Add(S::Evade,.7f);
    break;
   case Brim:
    if(!Beat)Out.Pulses=Plan.Gift(0)?5:3;
    if(Plan.Gift(1))Out.Aid.Add(S::Guard,10);
    break;
   case Fin:
    Out.Scale=Target.Wet?1.2f:1.f;Out.Soak=3.5f;Out.Arc=2.1f;
    if(Target.Ordinary&&Plan.Gift(1))Out.Stun=.4f;
    if(Plan.Gift(2))Out.Aid.Add(S::Mana,4);
    break;
   case Mica:
    Out.Scale=Target.Armor?1.18f:1.f;
    Out.Mark=(Target.Armor?.22f:.12f)+(Plan.Gift(0)?.08f:0.f);Out.Time=4.2f;
    if(Plan.Gift(2))Out.Aid.Add(S::Guard,12);
    break;
   case Lux:
    Out.Drain=Plan.Gift(0)?3.f:2.f;
    if(Target.Ordinary)Out.Blind=Plan.Gift(1)?1.7f:1.2f;
    if(Plan.Gift(2))Out.Aid.Add(S::Screen,1.f);
    break;
   default:break;
  }
  return Out;
 }
}
