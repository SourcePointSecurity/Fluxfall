#pragma once
#include "RelicRules.h"
#include "StrongholdRules.h"

// One permanent row per public relic source. Never key this by the position
// in a shuffled offer, a sector or the current chapter's boss order.
namespace WardenCrest
{
 enum EMark:int { Discovery=1,Mastery=2,ThreeSeals=4,Encore=8,Flawless=16,Duet=32,Mask=63 };
 constexpr int Rows=FluxRelic::Count,Marks=6,Total=Rows*Marks;
 constexpr int Clean(int V)
 {
  if(V<0||V>Mask||!(V&(Discovery|Mastery)))return 0;
  return V&Flawless?V:V&~Duet;
 }
 constexpr int Count(int Masked)
 {
  int N=0;
  for(int Bit=1;Bit<=Duet;Bit<<=1)N+=(Masked&Bit)!=0;
  return N;
 }
 constexpr int Win(int Lane,int Seals,bool Bonus,bool CleanBoth,int Stopped)
 {
  if(!Driftbound::Route(Lane)||Seals<0||Seals>7||Stopped<0||Stopped>2)return 0;
  return (Lane==Driftbound::Collection?Discovery:Mastery)|
         (Seals==7?ThreeSeals:0)|(Bonus?Encore:0)|
         (CleanBoth?Flawless:0)|(CleanBoth&&Stopped==1?Duet:0);
 }
 struct FSettlement
 {
  int After=0,Gain=0,Training=0,Metal=0,Sparks=0;
  bool Repeat=false,Finish=false;
 };
 constexpr FSettlement Quote(int Before,int Result)
 {
  Before=Clean(Before);
  FSettlement R;
  R.After=Before;
  if(!Result||Clean(Result)!=Result||((Result&3)==3))return R;
  R.After=Before|Result;
  R.Gain=Count(Result&~Before);
  R.Repeat=Before==Mask&&(Result&ThreeSeals)&&(Result&Flawless);
  R.Finish=R.After==Mask&&Before!=Mask;
  R.Training=R.Gain*70+(R.Finish?600:R.Repeat?250:0);
  R.Metal=R.Gain*15+(R.Repeat?20:0);
  R.Sparks=R.Finish?4:R.Repeat?1:0;
  return R;
 }
 template<class Profile> int Read(const Profile& P,int Id)
 {
  return P.JourneyId==1&&FluxRelic::Valid(Id)&&P.WardenCrests.IsValidIndex(Id-1)?Clean(P.WardenCrests[Id-1]):0;
 }
 template<class Profile> int Learned(const Profile& P)
 {
  int Sum=0;
  for(int Id=1;Id<=Rows;++Id)Sum+=Count(Read(P,Id));
  return Sum;
 }
 template<class Profile> void Repair(Profile& P)
 {
  if(P.JourneyId!=1){
   P.WardenCrests.Reset();P.CrestThrough=0;
   return;
  }
  P.WardenCrests.SetNumZeroed(Rows);
  for(int Id=1;Id<=Rows;++Id)P.WardenCrests[Id-1]=Read(P,Id);
  if(P.CrestThrough<0)P.CrestThrough=0;
  if(P.CrestThrough>P.TrekPaid)P.CrestThrough=P.TrekPaid<0?0:P.TrekPaid;
 }
 template<class Profile> FSettlement Collect(Profile& P,int Id,int Item,bool Bonus,bool Both,int Stopped)
 {
  const int Hall=Driftbound::Hall(P.Wave);
  if(P.JourneyId!=1||P.ReadOnly()||P.Wave<4||Driftbound::Step(P.Wave)!=3||
     P.TrekPaid!=Hall||P.TrekHall!=Hall||P.CrestThrough>=Hall||
     !FluxRelic::Valid(Id)||!P.GunXP.IsValidIndex(Item)||!P.Owned.Contains(Item))return {};
  const int Result=Win(P.TrekLane,P.TrekSeals,Bonus,Both,Stopped);
  if(!Result)return {};
  Repair(P);
  auto R=Quote(Read(P,Id),Result);
  P.CrestThrough=Hall;
  P.WardenCrests[Id-1]=R.After;
  auto& XP=P.GunXP[Item];
  if(XP<0)R.Training=0;
  else if(R.Training>2147483647-XP)R.Training=2147483647-XP;
  XP+=R.Training;
  const int Stock=P.Alloy;
  if(R.Metal)P.GrantAlloy(R.Metal);
  R.Metal=P.Alloy-Stock;
  if(R.Sparks)R.Sparks=P.GrantStudySparks(R.Sparks);
  return R;
 }
}
