#pragma once
#include "SiegeRules.h"
#include "SwarmRules.h"

namespace FluxSiege
{
// Fastest possible clears. Drain every spawn instantly and require the
// pending boss latch to keep both empty frames and rest breaks open.
constexpr bool ExerciseDistrict(int Sector,bool Warden)
{
 FSchedule Timeline;
 Timeline.Enabled=true;
 Timeline.Begin(Sector);
 int Left=1,Chiefs=0;
 bool Pending=true;
 for(int I=0;I<20;++I)
 {
  if(Clearable(Pending,Left,0,false)||Timeline.Advance(Sector,Left,0))return false;
  Left=0;
  if(Timeline.Advance(Sector,Left,3)||Due(Pending,Left,3))return false;
  if(Timeline.Advance(Sector,Left,0))Left=Timeline.Count;
  if(!Timeline.More()&&Due(Pending,Left,0))
  {
   Pending=false;
   ++Chiefs;
   Left=Arrival(Warden,Sector)-1;
   if(Clearable(Pending,Left,1,false)||Due(Pending,Left,0))return false;
   if((Left>0)!=Warden||Clearable(Pending,0,0,true))return false;
   return Clearable(Pending,0,0,false)&&Timeline.Round==Waves(Sector)&&Chiefs==1;
  }
 }
 return false;
}
constexpr bool ExerciseSwarm(int Sector,bool Warden)
{
 Endless::FClock Clock;
 int Left=3*Front(Sector),Chiefs=0,Breaks=0;
 bool Pending=true;
 for(int I=0;I<3*Front(Sector)+5;++I)
 {
  if(Clearable(Pending,Left,0,false))
   return Chiefs==1&&Breaks==2&&Clock.Finale&&Clock.Issued==Front(Sector);
  if(Clock.AtBreak(Front(Sector)))
  {
   Clock.BeginRest();
   if(Clock.Advance(6.f)||!Clock.Advance(.5f)||Clock.Issued)return false;
   ++Breaks;
   continue;
  }
  if(Clock.CallBoss(Left,Endless::Escort(Sector,Warden)))
  {
   if(!Pending||Left<=0)return false;
   Pending=false;Clock.Finale=true;++Chiefs;
   if(Clearable(Pending,Left,1,false))return false;
   continue;
  }
  if(--Left<0)return false;
  ++Clock.Issued;
 }
 return false;
}
}
