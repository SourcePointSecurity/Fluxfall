#pragma once
#include "ArsenalBook.h"
// Driftbound uses the campaign wave as its only checkpoint. There is no
// separate room cursor to reset on a death, or to fall behind after a save.
namespace Driftbound
{
 constexpr int Collection=1, Temper=2, Rooms=4, Gates=3, Length=Rooms*Gates, Cards=15;
 constexpr int Hall(int Wave){return Wave>0?(Wave-1)/Rooms+1:1;}
 constexpr int Trip(int Wave){return Wave>0?(Wave-1)/Length+1:1;}
 constexpr int Step(int Wave){return Wave>0?(Wave-1)%Rooms:0;}
 constexpr int Leg(int Wave){return (Hall(Wave)-1)%Gates;}
 constexpr int End(int Wave){return Wave>2147483644?2147483647:Hall(Wave)*Rooms;}
 constexpr int Before(int Wave){return (1<<Step(Wave))-1;}
 constexpr int Count(int Bits){return (Bits&1)+((Bits>>1)&1)+((Bits>>2)&1);}
 constexpr bool Route(int Lane){return Lane==Collection||Lane==Temper;}
 constexpr unsigned Mix(unsigned V){
  V^=V>>16; V*=0x7feb352du; V^=V>>15; V*=0x846ca68bu; return V^(V>>16);
 }
 // A forecast is a function of the campaign and sector alone. Dealing a
 // preview, retrying or opening another activity never consumes loot rolls.
 // Keep the last two cards fixed. The first three can then be rearranged
 // against the previous deck in constant time, even after a very long break.
 template<int Size> inline int Assignment(unsigned Seed,unsigned Salt,int Ordinal){
  static_assert(Size>=5);
  auto Deal=[&](int Group,int (&Hand)[Size]){
   unsigned Key=Mix(Seed^Salt^(unsigned(Group)+1u)*0x9e3779b9u);
   for(int I=0;I<Size;++I)Hand[I]=I;
   for(int I=Size-1;I>0;--I){
    Key=Mix(Key+0x7f4a7c15u);
    const int J=int(Key%unsigned(I+1)),Old=Hand[J];
    Hand[J]=Hand[I];Hand[I]=Old;
   }
  };
  const int Group=Ordinal/Size,Slot=Ordinal%Size;
  int Hand[Size];Deal(Group,Hand);
  if(Group>0&&Slot<3){
   int Prior[Size];Deal(Group-1,Prior);
   auto Recent=[&](int Id){return Id==Prior[Size-1]||Id==Prior[Size-2];};
   auto Exchange=[&](int I,int J){const int Old=Hand[I];Hand[I]=Hand[J];Hand[J]=Old;};
   if(Recent(Hand[0]))Exchange(0,Recent(Hand[1])?2:1);
   if(Hand[1]==Prior[Size-1])Exchange(1,2);
  }
  return Hand[Slot];
 }
 constexpr int ForecastStart=17;
 inline int Bounty(unsigned Seed,int Wave){
  return Wave<ForecastStart?-1:Assignment<5>(Seed,14853u,Wave-ForecastStart);
 }
 inline int Anomaly(unsigned Seed,int Wave){
  if(Wave<ForecastStart||Step(Wave)==3)return 0;
  // Wardens spend a bounty, but never spend an environmental effect.
  return 1+Assignment<7>(Seed,54321u,3*((Wave-ForecastStart)/Rooms)+Step(Wave));
 }
 // Three independent chains. Each consumes three fixed foes and two possible
 // gatekeepers from one seeded deck. A reroute never changes a room in play.
 struct FPlan
 {
  int Order[Cards]{};
  int Goals[4]{};
  int Start=0,Room=0;
  void Deal(int Seed,int Wave,bool FreshOpening=true){
   unsigned R=Mix(unsigned(Seed)^unsigned(Trip(Wave))*0x8422e801u);
   auto Shuffle=[&](int* Values,int N){
    for(int I=0;I<N;++I)Values[I]=I;
    for(int I=N-1;I>0;--I){
     R=Mix(R+0x9e3779b9u);
     const int J=int(R%unsigned(I+1)),A=Values[I];
     Values[I]=Values[J];Values[J]=A;
    }
   };
   Shuffle(Order,Cards);Start=5*Leg(Wave);Room=Step(Wave);
   R^=Mix(unsigned(Hall(Wave))*0xe890b205u);Shuffle(Goals,4);
   // Avoid following a chapter Warden with the same ordinary boss. Only
   // reorder the first three districts. Both old contract choices, all
   // objective rolls and the identities of every Keep Warden stay fixed.
   if(FreshOpening&&Trip(Wave)>1&&Leg(Wave)==0){
    int Previous[Cards];
    R=Mix(unsigned(Seed)^unsigned(Trip(Wave)-1)*0x8422e801u);
    Shuffle(Previous,Cards);
    auto Returning=[&](int Id){return Id==Previous[Cards-2]||Id==Previous[Cards-1];};
    if(Returning(Order[0])){
     const int Pick=Returning(Order[2])?1:2;
     const int Old=Order[0];Order[0]=Order[Pick];Order[Pick]=Old;
    }
   }
  }
  int Warden(int Lane)const{return Order[Start+(Lane==Temper?4:3)];}
  int Foe(int Lane)const{return Room<3?Order[Start+Room]:Warden(Lane);}
  int Rule(int Lane)const{return Goals[Lane==Temper?2:0];}
  int Task(int Lane)const{return Room<3?Goals[Lane==Temper?2-Room:Room]:Rule(Lane);}
 };
 enum ETask:int {Close,Distance,Precision,Arcana};
 constexpr int Need(int Task){return Task==Arcana?1:Task==Precision?2:4;}
 constexpr bool Match(int Task,float Cm,bool Critical,bool Spell){
  if(Spell)return Task==Arcana;
  return Task==Precision?Critical:Task==Close?Cm<=1000:Task==Distance?Cm>=1300:false;
 }
 // Percent is added to the warden's original HP, including Tempest scaling.
 constexpr int Extra(int Wave){return 8*Leg(Wave)+4*(Trip(Wave)>12?11:Trip(Wave)-1);}
 constexpr int XP(int Lane,int Seals){return (Lane==Temper?260:100)+Seals*80;}
 constexpr int Alloy(int Seals){return 25+15*Seals;}
 constexpr int Seconds(int Seals){return 4+Seals;}
 struct FChallenge
 {
  int Score=0;
  float OpenUntil=-1,Next=-1;
  bool Try(int Goal,bool Warden,int Seals,float Time){
   if(Warden){
    if(Time<OpenUntil)return false;
    OpenUntil=Time+Seconds(Seals);return true;
   }
   if(Score>=Need(Goal)||Time<Next)return false;
   Next=Time+.12f; ++Score;
   return Score==Need(Goal);
  }
  float Scale(float Time)const{return Time<OpenUntil?1.10f:.85f;}
 };
 // Repair fields even when a checkpoint was written one frame after advance.
 // Earned seals cannot exceed the number of completed rooms in this hall.
 template<class S> void Repair(S& P){
  const int Last=Hall(P.Wave);
  if(P.TrekPaid<0)P.TrekPaid=0;
  if(P.TrekPaid>Last)P.TrekPaid=Last;
  if(P.TrekHall!=Last||!Route(P.TrekLane)){
   if constexpr(requires{P.TrekReserve;})P.TrekReserve=0;
   if constexpr(requires{P.TrekFreshOpening;})P.TrekFreshOpening=false;
   if constexpr(requires{P.TrekForecast;})P.TrekForecast=false;
   P.TrekHall=P.TrekLane=P.TrekSeals=0;P.TrekGun=-1;return;
  }
  P.TrekSeals=(P.TrekSeals<0||P.TrekSeals>7)?0:(P.TrekSeals&Before(P.Wave));
  if(P.TrekGun<0||P.TrekGun>=P.GunCount()||
    (P.TrekLane==Temper?!P.Owned.Contains(P.TrekGun):!P.CanFind(P.TrekGun))){
   if constexpr(requires{P.TrekReserve;})P.TrekReserve=0;
   P.TrekGun=P.Equipped;
  }
 }
 template<class S> bool Signed(const S& P){
  return P.TrekHall==Hall(P.Wave)&&Route(P.TrekLane);
 }
 // A saved 1.0 route has no flag. It keeps its original ordinary
 // district opponents until the player reaches an unsigned fork.
 template<class S> bool FreshDeck(const S& P){
  return !Signed(P)||P.TrekFreshOpening;
 }
 template<class S> bool FreshAssignments(const S& P){
  return !Signed(P)||P.TrekForecast;
 }
 template<class S> bool Book(S& P,int Lane,int Weapon){
  if(Signed(P)||!Route(Lane)||Weapon<0||Weapon>=P.GunCount())return false;
  if(Lane==Temper?!P.Owned.Contains(Weapon):!P.CanFind(Weapon))return false;
  if constexpr(requires{P.TrekReserve;})P.TrekReserve=0;
  if constexpr(requires{P.TrekFreshOpening;})P.TrekFreshOpening=true;
  if constexpr(requires{P.TrekForecast;})P.TrekForecast=true;
  P.TrekLane=Lane;P.TrekHall=Hall(P.Wave);P.TrekGun=Weapon;P.TrekSeals=0;return true;
 }
 template<class S> bool Record(S& P,bool Goal){
  if(!Signed(P)||!Goal||Step(P.Wave)>=3)return false;
  const int Bit=1<<Step(P.Wave);
  if(P.TrekSeals&Bit)return false;
  P.TrekSeals|=Bit;return true;
 }
 template<class S> bool Claim(S& P){
  if(!Signed(P)||Step(P.Wave)!=3||P.TrekPaid>=P.TrekHall)return false;
  P.TrekPaid=P.TrekHall;return true;
 }
 // Missing firing families first, then any missing eligible weapon. The card
 // names a specific prize. If found en route, grant the next eligible find.
 template<class S> int Scout(const S& P){
  bool Models[Arsenal::ModelCount]{};
  for(int Id:P.Owned){
   if(Id<0||Id>=P.GunCount())continue;
   const int M=P.Gun(Id).Model;
   if(M>=0&&M<Arsenal::ModelCount)Models[M]=true;
  }
  const unsigned Seed=Mix(unsigned(P.CampaignSeed)^unsigned(Hall(P.Wave))*0x6ae6517du);
  int Best=-1,Priority=0;unsigned Key=0;
  for(int Id=0;Id<P.GunCount();++Id){
   const auto& G=P.Gun(Id);
   if(!P.CanFind(Id)||P.Owned.Contains(Id))continue;
   const int Rank=G.Model>=0&&G.Model<Arsenal::ModelCount&&!Models[G.Model]?2:1;
   const unsigned Draw=Mix(Seed^unsigned(Id));
   if(Rank>Priority||(Rank==Priority&&Draw>Key)){Best=Id;Key=Draw;Priority=Rank;}
  }
  return Best;
 }
 constexpr int Grade(int Level,int Unlock,int Seals){
  // Use the same high-level thresholds as elite drops. Never jump to
  // an aspirational grade by repeatedly selecting the same starter.
  const int Gate=Level>=500?9:Level>=300?8:Level>=180?7:Level>=90?6:Level>=60?5:4;
  const int Floor=Unlock>=650?9:Unlock>=420?8:Unlock>=280?7:Unlock>=200?6:Unlock>=130?5:Unlock>=58?4:3;
  const int ExtraGrade=Seals==3?1:0;
  const int Base=Level>=500?8:Level>=300?7:Level>=180?6:Level>=90?5:Level>=60?4:3;
  const int Desired=Floor>Base?Floor:Base;
  return Desired+ExtraGrade>Gate?Gate:Desired+ExtraGrade;
 }
}
