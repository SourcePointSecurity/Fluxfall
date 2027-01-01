#pragma once
#include "EdgeLaw.h"
#include <cmath>

// Secondary motion lives in world centimetres and seconds. The camera rig,
// render rate and reduced-motion controls never change its range or cost.
namespace Armature
{
 enum class ETravel:int { Lane,Arc,Mark,Ring,Fall,Clamp,Cross };
 struct FFlight {
  ETravel Travel;
  float Delay,Duration,Radius,Power;
  int Lanes,Targets;
  constexpr float Span()const{return Delay+Duration;}
 };
 constexpr FFlight Flights[]={
  {ETravel::Lane, .04f,.54f,  59,.62f,2,4}, // squall gate
  {ETravel::Lane, .40f,.18f,  53,.76f,2,3}, // sail tear
  {ETravel::Lane, .05f,.59f,  71,.84f,1,3}, // keel chase
  {ETravel::Arc,  .06f,.82f, 236,.83f,1,4}, // deep mooring
  {ETravel::Lane, .04f,.84f,  75,.74f,1,4}, // slip lock
  {ETravel::Lane, .04f,.80f,  49,.68f,2,4}, // rasp tide
  {ETravel::Lane, .09f,.51f,  44,.67f,3,5}, // breaker crown
  {ETravel::Mark, .00f,.64f, 523,1.19f,1,1}, // shadow pounce
  {ETravel::Ring, .13f,.82f, 416,.57f,1,6}, // echo draught
  {ETravel::Fall, .09f,.79f, 244,.92f,1,4}, // furnace fall
  {ETravel::Clamp,.00f,.72f, 185,.96f,1,3}, // pressure vault
  {ETravel::Cross,.33f,.44f,  61,.72f,2,4}, // cardinal cut
  {ETravel::Lane, .12f,.40f, 79,.93f,1,3}, // pile line
  {ETravel::Lane, .13f,.58f, 63,.63f,3,5}, // drag net
  {ETravel::Lane, .02f,.76f, 72,.84f,1,3}, // snag line
  {ETravel::Lane, .08f,.88f, 66,.74f,2,5}, // eclipse
  {ETravel::Lane, .06f,.68f, 56,.71f,3,4}, // skipping teeth
  {ETravel::Lane, .17f,.71f, 77,.81f,2,5}  // red moon
 };
 static_assert(sizeof(Flights)/sizeof(*Flights)==EdgeLaw::Families-EdgeLaw::Classic);
 constexpr bool Echo(int Mode){return Mode>=2*EdgeLaw::Classic&&Mode<2*EdgeLaw::Families&&Mode%2==1;}
 constexpr FFlight Flight(int Family){return EdgeLaw::Mechanical(Family)?Flights[Family-EdgeLaw::Classic]:FFlight{};}
 constexpr double Bound(double T){return T<=0.?0.:T<1.?T:1.;}
 constexpr double Smooth(double T){return T*T*(3.-2.*T);}
 struct FPoint {double X,Y,Z;};
 inline FPoint Lane(int Kind,int Index,double Fraction,double Gravity=980.)
 {
  const double A=6.283185307179586,T=Bound(Fraction);
  const double Side=Index==0?-1.:1.;
  switch(Kind){
   case EdgeLaw::Gale:return {119.*T,Side*283.*T,31.*std::sin(3.14159265359*T)};
   case EdgeLaw::Shears:return {41.*Side*(1.-2.*T),Side*167.*(2.*T-1.),77.*(1.-2.*T)};
   case EdgeLaw::Auger:return {370.*T,13.*std::sin(2.*T*A),13.*std::cos(2.*T*A)};
   case EdgeLaw::Flail:{
    const auto S=Flight(Kind).Duration;
    return {234.*T,0.,.5*Gravity*S*S*T*(1.-T)-83.*T};
   }
   case EdgeLaw::Tonfa:{
    // Draw a complete circle after attaining working radius, then retreat.
    const double R=164.*Smooth(Bound(T/.12))*Smooth(Bound((1.-T)/.12));
    const double U=Bound((T-.12)/.76);
    return {R*std::cos(U*A),R*std::sin(U*A),21.*std::sin(2.*T*A)};
   }
   case EdgeLaw::Coral:return {251.*std::sin(.5*T*A),Side*132.*std::sin(T*A),24.*std::sin(1.5*T*A)};
   case EdgeLaw::Trident:return {(Index==1?438.:402.)*T,(Index-1)*175.*T,(Index==1?15.:-9.)*T};
   case EdgeLaw::Starpick:{
    const auto S=Flight(Kind).Duration;
    return {0.,0.,.5*Gravity*S*S*(1.-T*T)};
   }
   case EdgeLaw::Shunt:return {454.*T,0.,-23.*std::sin(T*A)};
   case EdgeLaw::Harrow:return {-281.*T,(Index-1)*251.*Smooth(T),-27.*T};
   case EdgeLaw::Gaff:return {287.*std::sin(.5*T*A)-127.*T,139.*std::sin(T*A),27.*std::sin(T*A)};
   case EdgeLaw::Orrery:{
    const double Q=185.*std::sin(.5*T*A);
    return {Side*Q*std::cos(T*A),Side*Q*std::sin(T*A),Side*31.*std::sin(T*A)};
   }
   case EdgeLaw::Rotor:return {329.*T,(Index-1)*151.*T+17.*std::sin(2.*T*A),32.*std::abs(std::sin(2.*T*A))};
   case EdgeLaw::Reaper:return {-312.*T,Side*197.*std::sin(.5*T*A),32.*std::sin(T*A)};
   case EdgeLaw::Foil:return {Index?0.:218.*(2.*T-1.),Index?218.*(2.*T-1.):0.,0.};
   default:return {};
  }
 }
 constexpr float Power(float Original,float Maximum,bool Large){
  if(!(Original>0.f&&Maximum>0.f))return 0.f;
  return Large&&Original>Maximum*.012f?Maximum*.012f:Original;
 }
 constexpr float Punch(int Family,int Combo,int Slot,double Range,bool Protected,bool Stunned,float HP,float Maximum){
  switch(Family){
   case EdgeLaw::Gale:return Slot?1.25f:1.f;
   case EdgeLaw::Shears:return Combo==1&&!Slot?1.29f:1.f;
   case EdgeLaw::Auger:return Range>200.&&Protected?1.36f:1.f;
   case EdgeLaw::Coral:return Stunned?1.28f:1.f;
   case EdgeLaw::Shunt:return Combo==2&&!Slot&&Range<190.?1.32f:1.f;
   case EdgeLaw::Gaff:return Combo==0&&Range>270.?1.28f:1.f;
   case EdgeLaw::Reaper:return HP>Maximum*.75f?1.23f:1.f;
   case EdgeLaw::Claw:return Range<160.&&HP<Maximum*.60f?1.31f:1.f;
   default:return 1.f;
  }
 }
 constexpr int Critical(int Kind,bool Heavy,bool Protected){
  return Kind==EdgeLaw::Starpick&&Heavy&&Protected?23:0;
 }
 constexpr float Stagger(int Kind,bool Heavy){return Kind==EdgeLaw::Flail&&Heavy?.38f:0.f;}
 constexpr float Mana(int Kind,int Landed){return Kind==EdgeLaw::Chime&&Landed>1?4.f*(Landed>5?4:Landed-1):0.f;}
 constexpr float SweepWidth(int Kind){
  switch(Kind){
   case EdgeLaw::Shunt:case EdgeLaw::Rotor:return 6.f;
   case EdgeLaw::Orrery:case EdgeLaw::Reaper:return 8.f;
   case EdgeLaw::Harrow:return 9.f;
   case EdgeLaw::Gaff:return 3.5f;
   case EdgeLaw::Foil:return 2.5f;
   case EdgeLaw::Gale:case EdgeLaw::Flail:return 9.f;
   case EdgeLaw::Coral:case EdgeLaw::Starpick:case EdgeLaw::Chime:return 7.f;
   case EdgeLaw::Trident:case EdgeLaw::Shears:return 5.f;
   default:return EdgeLaw::Mechanical(Kind)?4.f:0.f;
  }
 }
}
