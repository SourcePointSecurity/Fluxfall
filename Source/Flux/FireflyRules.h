#pragma once
#include "CrewRules.h"
#include <cmath>

namespace FireflyRules
{
constexpr float RecallAt=.55f;
constexpr double StepSize=24.;
constexpr double Speed=710.;
constexpr float Grace=.90f;
constexpr float Period(float Interval)
{
 return !(Interval>1.16f)?1.4f:Interval>2.16f?2.4f:Interval+.24f;
}
constexpr bool Ranged(int Type)
{
 // Straight bolts and fans only. Exclude charges, repairs, zones,
 // player binds, specialist attacks and every boss pattern.
 return Type==1||Type==3||Type==9||Type==15||Type==20;
}
constexpr bool Lure(int Type,bool Regular,int Left,double ToPlayer,double ToFox,double Separation,double Cos)
{
 // The near edge of a 15 degree spread still needs room to miss.
 return Regular&&Left>0&&Ranged(Type)&&ToPlayer>=420.&&ToFox>=260.&&ToFox<=2150.&&
        Separation>=370.&&Cos<=.86;
}
constexpr float Barrier(float Max,float Existing,float Fraction)
{
 const float Space=.25f*Max-Existing;
 return Space<=0||Max<=0||Fraction<=0?0.f:Space<Max*Fraction?Space:Max*Fraction;
}

// One bit per distinct beat. A late-arriving direct hit uses its original
// release time. Never spend a second beat on extra pellets from that release.
struct FScore
{
 int Scored=0,Announced=0,Expired=0,Count=0;
 static int Index(const Crew::FCast& S,double T)
 {
  if(S.Hero!=Crew::Orris||!std::isfinite(T)||!(S.Interval>0.)||T<0.||T>=S.Interval*S.Shots)return -1;
  return Crew::Bound(int(T/S.Interval),0,S.Shots-1);
 }
 static double Center(const Crew::FCast& S,int I){return S.Interval*(I+.5);}
 static bool Inside(const Crew::FCast& S,double T,bool Crit)
 {
  const int I=Index(S,T);
  return I>=0&&I<6&&std::abs(T-Center(S,I))<=S.Mark*(S.Mode==2||Crit?1.:.5)+.00001;
 }
 bool Credit(const Crew::FCast& S,double Released,bool Crit)
 {
  if(!Inside(S,Released,Crit))return false;
  const int Bit=1<<Index(S,Released);
  if(Scored&Bit)return false;
  Scored|=Bit;++Count;return true;
 }
 int Next(const Crew::FCast& S,double T)
 {
  for(int I=0;I<S.Shots;++I)
  {
   const int Bit=1<<I;
   if(!(Announced&Bit)&&T>=Center(S,I)-S.Mark)
   {
    Announced|=Bit;
    return 1;
   }
   if(!(Expired&Bit)&&T>Center(S,I)+S.Mark+Grace)
   {
    Expired|=Bit;
    if(!(Scored&Bit))return -1;
   }
  }
  return 0;
 }
};
}
