#pragma once
#include <cmath>

// A second jump edge belongs to the same voluntary takeoff. This policy
// doesn't store any state in a save game, consume mana or alter gravity.
namespace Windstep
{
constexpr double MaxGap=.115, Lifetime=1.32;
enum class EEdge : unsigned char { None, Push, Land };
inline constexpr double Bound(double X,double A,double B){return X<A?A:X>B?B:X;}
struct FInAir
{
 int Path=-1;
 double T=0.;
 bool Left=false,Released=false,Used=false;
 bool Ready()const{return Path>=0&&Left&&Released&&!Used&&T>=.064&&T<=Lifetime;}
 void End(){*this=FInAir{};}
 EEdge Update(int Spec,double Dt,bool Ground,bool Falling,bool Tap,bool Held,bool Clear,bool HigherPriority)
 {
  if(!Clear||Spec<0||Spec>2||!(Dt>0.)||Dt>MaxGap||!std::isfinite(Dt)||
     (Ground==Falling)||HigherPriority){End();return EEdge::None;}
  if(Ground)
  {
   const bool Settled=Left&&Used&&Spec==Path;
   End();
   if(Tap)Path=Spec;
   return Settled?EEdge::Land:EEdge::None;
  }
  if(Path<0)return EEdge::None;
  if(Path!=Spec){End();return EEdge::None;}
  T+=Dt;
  Left=true;
  if(!Tap&&!Held)Released=true;
  if(!Tap||!Ready())return EEdge::None;
  // An intentional trigger is spent even under a low ceiling. A held
  // button can never fire on its own after leaving shelter.
  Used=true;
  return EEdge::Push;
 }
};
struct FKick
{
 double X=0.,Y=0.,Z=0.;
 bool Ok=false;
};
// Horizontal inputs are camera-relative directions in world space.
// Vertical clearance and rise use centimetres above the takeoff point.
inline FKick Plan(int Spec,double VX,double VY,double VZ,double DX,double DY,double Rise,
 double Gravity,double Ceiling)
{
 if(Spec<0||Spec>2||!(Gravity>=400.&&Gravity<=1800.)||!(Ceiling>=0.)||Ceiling>2000.||
    !std::isfinite(VX)||!std::isfinite(VY)||!std::isfinite(VZ)||!std::isfinite(DX)||!std::isfinite(DY)||
    !std::isfinite(Rise)||Rise< -315.||Rise>355.||VZ< -950.||VZ>580.||
    VX*VX+VY*VY>1700.*1700.||DX*DX+DY*DY>1.01)return {};
 const double Intent=std::sqrt(DX*DX+DY*DY);
 const double Speed=std::sqrt(VX*VX+VY*VY);
 const double Blend=Bound((Intent-.10)/.52,0.,1.);
 const double NX=Intent>.10?DX/Intent:0.,NY=Intent>.10?DY/Intent:0.;
 double X=0.,Y=0.,Up=0.;
 if(Spec==0)
 {
  // A deliberate reversal should work even at sprint speed. A neutral
  // press continues existing momentum instead of picking a camera axis.
  const double Stride=Bound(Speed+446.,912.,1250.);
  X=VX*(1.-Blend)+Blend*NX*Stride;
  Y=VY*(1.-Blend)+Blend*NY*Stride;
  Up=Bound(VZ,175.,375.);
 }
 else if(Spec==1)
 {
  // Brake over a narrow ledge. Give back a little time to place the feet.
  X=VX*.13+NX*172.*Blend;
  Y=VY*.13+NY*172.*Blend;
  Up=Bound(VZ*.42+133.,120.,307.);
 }
 else
 {
  // Lift near the crest for height. Stick input corrects a mistimed jump.
  X=VX*(1.-.35*Blend)+NX*234.*Blend;
  Y=VY*(1.-.35*Blend)+NY*234.*Blend;
  Up=433.;
 }
 const double Limit=Gravity<800.?306.:221.;
 const double Room=Bound(Limit-Rise,0.,Bound(Ceiling-12.,0.,Limit));
 const double Peak=std::sqrt(2.*Gravity*Room);
 const double Z=Bound(Up,0.,Peak);
 if(Ceiling<12.||Z<45.||((Spec==2)&&Z+1.<VZ))return {};
 return {X,Y,Z,true};
}
}
