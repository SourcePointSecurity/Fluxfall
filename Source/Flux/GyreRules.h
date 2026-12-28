#pragma once
#include <cmath>

// A small receipt for one district. The low three bits are the gyres
// and the higher one is the optional roof crossing. Partial sets survive
// a wipe and none of the four rewards can fire again after a restart.
namespace Updraft
{
constexpr int Full=7, Leap=8;
constexpr int Count(int Flags)
{
 return (Flags&1)+((Flags>>1)&1)+((Flags>>2)&1);
}
constexpr int Read(int Wave,int Last,int Flags)
{
 return Wave>0&&Last==Wave&&Flags>=0&&Flags<=15?Flags:0;
}
struct FPrize
{
 int Bit=0;
 int Alloy=0,Mastery=0,Mana=0;
 bool Complete=false;
};
constexpr FPrize Offer(int Flags,int Which)
{
 if(Which<0||Which>3||Flags<0||Flags>15||(Flags&(1<<Which)))return {};
 if(Which==3)return {Leap,12,45,0,false};
 const bool Last=Count(Flags)==2;
 return {1<<Which,Last?40:8,Last?140:20,Last?50:20,Last};
}
inline bool Touch(double DX,double DY,double DZ,double Foot,bool Air)
{
 return Air&&Foot>=550.&&Foot<=756.&&std::abs(DZ)<=52.&&DX*DX+DY*DY<=15625.;
}

// Coordinates measured from a point 160 cm before the near lip, projected
// onto the line to the opposite landing.  Do not credit teleports,
// knockbacks, a tour of the ramps or walking back from the target.
struct FJump
{
 double LastX=0.,LastY=0.,Time=0.;
 bool Start=false,Left=false,Center=false;
 void Clear(){*this=FJump{};}
 bool Move(double Dt,double X,double Y,double Foot,bool Ground,bool Voluntary,bool Taken)
 {
  if(!(Dt>0.&&Dt<=.125&&X>=-440.&&X<=1500.&&std::abs(Y)<=418.&&Foot>=474.&&Foot<=1180.)||Taken)
  {
   Clear();
   return false;
  }
  if(Start)
  {
   Time+=Dt;
   const double Speed=2350.*Dt+54.;
   if(Time>2.4||(X-LastX)*(X-LastX)+(Y-LastY)*(Y-LastY)>Speed*Speed)
    Clear();
  }
  if(Ground)
  {
   const bool Won=Start&&Left&&Center&&Time>.19&&X>=728.&&std::abs(Foot-512.)<=20.;
   Clear();
   if(!Won&&Voluntary&&X<=195.&&std::abs(Foot-512.)<=18.)Start=true;
   LastX=X;LastY=Y;
   return Won;
  }
  if(Start)
  {
   if(Foot>536.)Left=true;
   if(Left&&Foot>532.&&X>=277.&&X<=615.)Center=true;
   LastX=X;LastY=Y;
  }
  return false;
 }
};
}
