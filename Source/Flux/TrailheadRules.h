#pragma once
#include "WayfinderRules.h"
#include "ConfluenceRules.h"
#include "DepartRules.h"
#include "VigilRules.h"

// A read-only index into the existing desks. A route and site have exactly
// one entry, even if a checkpoint, a reward and a stamp all point there.
namespace Trailhead
{
 constexpr int Parcel=Confluence::Routes,Score=Parcel+1,Types=Score+1;
 constexpr int Capacity=Types+4,Window=7;
 enum class EStamp { Off, Start, Finish, Used };
 struct FTrip
 {
  int Route=-1,Site=0;
  bool Claim=false,Resume=false,Close=false;
  EStamp Stamp=EStamp::Off;
  constexpr int Priority()const{
   return Claim?0:Resume?1:Stamp==EStamp::Finish?2:Close?3:
          Stamp==EStamp::Start?4:Stamp==EStamp::Used?6:5;
  }
  constexpr bool Same(const FTrip& R)const{return Route==R.Route&&Site==R.Site;}
 };
 struct FList
 {
  FTrip Row[Capacity]{};
  int Count=0;
  int Find(const FTrip& Trip)const{
   for(int I=0;I<Count;++I)if(Trip.Same(Row[I]))return I;
   return -1;
  }
  void Add(const Confluence::FStatus& Bonus,FTrip T){
   if(Count>=Capacity||Find(T)>=0)return;
   if(Bonus.Live&&Bonus.Offer.Has(T.Route))
    T.Stamp=Bonus.Marked==T.Route?EStamp::Used:Bonus.Marked>=0?EStamp::Finish:EStamp::Start;
   int I=Count++;
   for(;I>0&&T.Priority()<Row[I-1].Priority();--I)Row[I]=Row[I-1];
   Row[I]=T;
  }
 };
 struct FStops
 {
  Confluence::FStatus Bonus;
  int Clears[3]{},Offers[3]={-1,-1,-1};
  bool Chest=false,Beacon=false,Voyage=false,Theatre=false;
  int Act=-1;
  bool Passage=false,Defense=false;
  int Room=0,Wave=0;
 };
 inline FList Plan(const RouteCompass::FSurvey& S,const FStops& T){
  FList Out;
  if(S.Sector<1||Driftbound::Step(S.Sector))return Out;
  auto Add=[&](FTrip Trip){Out.Add(T.Bonus,Trip);};
  if(S.Journey.Rank>S.Journey.Paid)Add({Parcel,0,true});
  Add({Confluence::Basin,0,T.Chest});
  if(T.Theatre)Add({Confluence::Opera,0,T.Act==4,T.Act>=0&&T.Act<4});
  if(T.Passage)Add({Confluence::Wardrobe,0,T.Room==3,T.Room==1||T.Room==2});
  if(T.Beacon)Add({Confluence::Beacon,0,false,T.Voyage});
  if(T.Defense)Add({Confluence::Battery,0,false,T.Wave>0});
  for(int Z=0;Z<3;++Z){
   if(S.Accessible[Z])Add({Confluence::Vault,Z,false,S.Room[Z]>0,T.Clears[Z]==5});
   if(T.Offers[Z]>=0&&SummitRules::Unlocked(S.Sector,Z))
    Add({Confluence::Peak,Z,false,false,S.Stars[Z]==SummitRules::Grades-1});
  }
  Add({Score});
  return Out;
 }

 // Scores are awarded in increments of 25. Show an attainable target, not
 // the raw reward boundary (e.g. 950 for the Crown bracket at 940).
 constexpr int Target(int Best,bool Hard){
  const int Top=Hard?1000:800;
  for(int Points=Hard?600:400;Points<Top;Points+=25)if(ZenithRun::Tier(Points)>ZenithRun::Tier(Best))return Points;
  return Top;
 }
 struct FKeys
 {
  float X=0,Y=0;
  bool Up=false,Down=false,Accept=false,Back=false,Other=false,Held=false;
 };
 enum class EMove { Wait, Browse, Visit, Return };
 struct FCursor
 {
  int Row=0;
  bool Neutral=false,Centered=false;
  int Top(int Count)const{
   const int Start=Row-Window/2;
   return Count<=Window||Start<0?0:Start+Window>Count?Count-Window:Start;
  }
  EMove Read(const FKeys& K,int Count){
   if(K.Back||Count<=0||Row<0||Row>=Count)return EMove::Return;
   const bool Valid=std::isfinite(K.X)&&std::isfinite(K.Y);
   const float X=std::abs(K.X),Y=std::abs(K.Y);
   const bool Center=Valid&&X<.34f&&Y<.34f;
   if(Center)Centered=true;
   if(!Neutral){
    Neutral=Valid&&!K.Up&&!K.Down&&!K.Accept&&!K.Held&&!K.Other;
    if(!Center)Centered=false;
    return EMove::Wait;
   }
   if(!Valid||K.Other||(K.Up&&K.Down)||(K.Accept&&(K.Up||K.Down||!Center))){
    Neutral=Centered=false;return EMove::Wait;
   }
   if(K.Accept)return EMove::Visit;
   int D=int(K.Down)-int(K.Up);
   if(!D&&Centered&&Y>.71f&&Y>X+.1f)D=K.Y>0?1:-1;
   if(!D)return EMove::Wait;
   Centered=false;
   Row=(Row+D+Count)%Count;
   return EMove::Browse;
  }
 };
}
