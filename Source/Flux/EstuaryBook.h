#pragma once
#include "StrongholdRules.h"

// All durable state is on the Expedition save. A departure can never erase
// a won chest, including when the player visits another activity before it.
namespace EstuaryBook
{
 constexpr int Count=3,Ceiling=100000000;
 constexpr int Bit(int I){return I>=0&&I<3?1<<I:0;}
 constexpr bool Ward(int I){return I>=0&&I<Count;}
 constexpr bool Bits(int V){return V>=0&&V<=7;}
 constexpr int Total(int V){return int((V&1)!=0)+int((V&2)!=0)+int((V&4)!=0);}
 constexpr int Taken(int V){return Total(V)+Total(V>>3);}
 constexpr int Since(int A){return A>0&&A<=Ceiling?A:0;}
 constexpr int Grow(int A){return A<Ceiling?A+1:Ceiling;}
 constexpr int Next(int A){return A<Ceiling?A+1:1;}
 template<class S> int Victories(const S& P,int I){
  return Ward(I)&&P.EstuaryWins.IsValidIndex(I)?Since(P.EstuaryWins[I]):0;
 }
 template<class S> int Heroic(const S& P,int I){
  return Ward(I)&&P.EstuaryHero.IsValidIndex(I)?Since(P.EstuaryHero[I]):0;
 }
 template<class S> void Close(S& P){
  P.EstuaryParcel=0;P.EstuaryGun=-1;P.EstuaryPlus=0;P.EstuaryStamp=0;
 }
 template<class S> bool Ready(const S& P){
  if(P.EstuaryParcel<1||P.EstuaryParcel>3)return false;
  const int I=P.EstuaryParcel-1;
  return P.JourneyId==1&&P.CampaignSeed>0&&P.EstuaryStamp==P.CampaignSeed&&Ward(I)&&
   Since(P.EstuaryCycle)>0&&Bits(P.EstuaryPaid)&&!(P.EstuaryPaid&Bit(I))&&
   P.EstuaryGun>=0&&P.EstuaryGun<P.GunCount()&&
   (P.Owned.Contains(P.EstuaryGun)||P.CanFind(P.EstuaryGun))&&
   P.EstuaryPlus>=0&&P.EstuaryPlus<=1;
 }
 template<class S> void Repair(S& P){
  if(P.JourneyId!=1)return;
  if(!Since(P.EstuaryCycle))P.EstuaryCycle=1;
  if(!Bits(P.EstuaryPaid))P.EstuaryPaid=0;
  if(!Bits(P.EstuaryGold))P.EstuaryGold=0;
  if(!Bits(P.EstuaryViews))P.EstuaryViews=0;
  if(P.EstuaryFinds<0||P.EstuaryFinds>63)P.EstuaryFinds=0;
  P.EstuaryWins.SetNumZeroed(Count);P.EstuaryHero.SetNumZeroed(Count);
  for(int I=0;I<Count;++I){
   const int N=Victories(P,I),H=Heroic(P,I);
   P.EstuaryWins[I]=N;P.EstuaryHero[I]=H>N?N:H;
   if(!N)P.EstuaryPaid&=~Bit(I);
   if(!P.EstuaryHero[I])P.EstuaryGold&=~Bit(I);
  }
  P.EstuaryGold&=P.EstuaryPaid;
  if(!Ready(P))Close(P);
 }
 template<class S> bool Fresh(S& P){
  if(P.JourneyId!=1||P.EstuaryPaid!=7||Ready(P)||!Since(P.EstuaryCycle))return false;
  P.EstuaryCycle=Next(P.EstuaryCycle);P.EstuaryPaid=P.EstuaryGold=0;
  return true;
 }
 template<class S> bool Find(S& P,int Index,bool Overlook){
  if(P.JourneyId!=1||Index<0||Index>=(Overlook?3:6))return false;
  auto& Mask=Overlook?P.EstuaryViews:P.EstuaryFinds;
  if(Mask&(1<<Index))return false;
  Mask|=1<<Index;return true;
 }
 template<class S> bool Album(const S& P,int I){
  return Ward(I)&&(P.EstuaryViews&Bit(I))!=0&&((P.EstuaryFinds>>(I*2))&3)==3;
 }
 // Rank the three rewards together. An unclaimed chest is immutable.
 // Keeping each ward's top three is sufficient. The two other cards can
 // exclude at most two ids, so no fourth choice could improve the board.
 struct FOffers{int Id[Count]={-1,-1,-1};};
 template<class S> FOffers Choose(const S& P){
  FOffers Out;
  if(P.JourneyId!=1)return Out;
  const int Saved=Ready(P)?P.EstuaryParcel-1:-1;
  bool Seen[64]{};
  for(int Id:P.Owned)if(Id>=0&&Id<P.GunCount()){
   const int M=P.Gun(Id).Model;
   if(M>=0&&M<64)Seen[M]=true;
  }
  struct FChoice{int Id=-1,Score=0;unsigned Draw=0;};
  FChoice Top[Count][Count];
  int N[Count]{};
  for(int I=0;I<Count;++I){
   if(I==Saved){Top[I][0].Id=P.EstuaryGun;N[I]=1;continue;}
   if(P.EstuaryPaid&Bit(I)){N[I]=1;continue;}
   const unsigned Season=Driftbound::Mix(unsigned(P.CampaignSeed)^unsigned(P.EstuaryCycle)*900139u^unsigned(I)*48829u);
   for(int Id=0;Id<P.GunCount();++Id){
    const bool Own=P.Owned.Contains(Id);
    if(!Own&&!P.CanFind(Id))continue;
    const auto& G=P.Gun(Id);
    const int M=G.Model;
    const bool Fit=I==0?(G.Pellets>1||G.Spread>2.5f):I==1?(G.Interval<=.12f&&G.Pellets==1):(G.Interval>.12f&&G.Pellets==1);
    // Base four lets each priority outweigh all three lower-ranked cards.
    const int Score=(Own?0:64)+(Fit?16:0)+(!Own&&M>=0&&M<64&&!Seen[M]?4:0)+(Own&&P.Equipped==Id?1:0);
    const unsigned Draw=Driftbound::Mix(Season^unsigned(Id));
    int J=0;
    while(J<N[I]&&(Top[I][J].Score>Score||(Top[I][J].Score==Score&&Top[I][J].Draw>=Draw)))++J;
    if(J==Count)continue;
    if(N[I]<Count)++N[I];
    for(int K=N[I]-1;K>J;--K)Top[I][K]=Top[I][K-1];
    Top[I][J]={Id,Score,Draw};
   }
   if(!N[I])N[I]=1;
  }
  int Best=-1;
  for(int X=0;X<N[0];++X)for(int Y=0;Y<N[1];++Y)for(int Z=0;Z<N[2];++Z){
   const auto& A=Top[0][X];const auto& B=Top[1][Y];const auto& C=Top[2][Z];
   const int Unique=int(A.Id>=0)+int(B.Id>=0&&B.Id!=A.Id)+int(C.Id>=0&&C.Id!=A.Id&&C.Id!=B.Id);
   const int Value=256*Unique+A.Score+B.Score+C.Score;
   if(Value>Best){Best=Value;Out.Id[0]=A.Id;Out.Id[1]=B.Id;Out.Id[2]=C.Id;}
  }
  return Out;
 }
 template<class S> int Focus(const S& P,int I){
  return Ward(I)?Choose(P).Id[I]:-1;
 }
 struct FTicket{
  int Seed=0,Cycle=0,Area=-1,Id=-1;
  template<class S> bool Match(const S& P)const{
   return Ward(Area)&&Seed>0&&P.JourneyId==1&&P.CampaignSeed==Seed&&Since(Cycle)>0&&P.EstuaryCycle==Cycle&&
     Bits(P.EstuaryPaid)&&!(P.EstuaryPaid&Bit(Area))&&Id>=0&&Id<P.GunCount()&&
     (P.Owned.Contains(Id)||P.CanFind(Id));
  }
  template<class S> bool Cash(const S& P)const{
   return Match(P)&&Ready(P)&&Area+1==P.EstuaryParcel&&Id==P.EstuaryGun;
  }
 };
 template<class S> FTicket Parcel(const S& P){
  if(!Ready(P))return {};
  return {P.CampaignSeed,P.EstuaryCycle,P.EstuaryParcel-1,P.EstuaryGun};
 }
 template<class S> FTicket Enter(const S& P,int I){
  if(P.JourneyId!=1||Ready(P)||!Ward(I)||(P.EstuaryPaid&Bit(I)))return {};
  const FTicket New{P.CampaignSeed,P.EstuaryCycle,I,Focus(P,I)};
  return New.Match(P)?New:FTicket{};
 }
 template<class S> bool Lock(S& P,const FTicket& T,bool Hard){
  if(!T.Match(P)||Ready(P))return false;
  P.EstuaryStamp=T.Seed;P.EstuaryParcel=T.Area+1;P.EstuaryGun=T.Id;P.EstuaryPlus=int(Hard);
  return true;
 }
 struct FAward{
  int Area=-1,Gun=-1,WeaponXP=0,Alloy=0,Grade=0,Old=0;
  bool Owned=false,Hard=false,Final=false,Complete=false,Special=false;
 };
 template<class S> bool Pay(S& P,const FTicket& T,FAward& Out){
  if(!T.Cash(P)||!P.EstuaryWins.IsValidIndex(T.Area)||!P.EstuaryHero.IsValidIndex(T.Area)||
     !P.GunXP.IsValidIndex(T.Id)||!P.Rolls.IsValidIndex(T.Id))return false;
  const int I=T.Area,Mask=Bit(I),Wins=Grow(Victories(P,I));
  Out={};
  Out.Owned=P.Owned.Contains(T.Id);Out.Hard=P.EstuaryPlus!=0;Out.Gun=T.Id;Out.Area=I;
  Out.Old=P.Rolls[T.Id].Quality;Out.Special=Album(P,I);
  P.EstuaryWins[I]=Wins;P.EstuaryPaid|=Mask;
  if(Out.Hard){P.EstuaryHero[I]=Grow(Heroic(P,I));P.EstuaryGold|=Mask;}
  Close(P);
  Out.Final=P.EstuaryPaid==7;Out.Complete=P.EstuaryGold==7;
  const int Base=Driftbound::Grade(P.Level,P.Gun(T.Id).Unlock,Out.Hard?3:0);
  int Tier=Base+int(Out.Special&&Out.Hard)+int(Out.Final);
  if(Out.Complete)Tier=Out.Special?11:10;
  // A first circuit is playable from the opening junction. Reserve the top
  // grades for veterans. An existing high-tier gun never loses quality.
  const int Gate=P.Level>=500?11:P.Level>=300?9:P.Level>=180?8:P.Level>=90?7:P.Level>=60?6:5;
  if(Tier>Gate)Tier=Gate;
  Out.Grade=Tier>Out.Old?Tier:Out.Old;
  Out.WeaponXP=100+80*int(Out.Hard)+100*int(Out.Final)+70*int(Out.Special);
  Out.Alloy=20+20*int(Out.Hard)+45*int(Out.Final)+15*int(Out.Special);
  return true;
 }
}
