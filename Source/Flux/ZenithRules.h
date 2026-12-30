#pragma once
#include "ArsenalBook.h"
#include "StrongholdRules.h"
#include "AuroraBook.h"
#include "VaultRules.h"
#include "SoundingRules.h"
#include "TempestRules.h"

// All evidence belongs to this Expedition save. A rank is a durable milestone,
// never a read of the current contract, a practice inventory or a rotating season.
struct FZenithWallet
{
 template<class S> static int Balance(const S& P){return P.Sparks;}
 template<class S> static void Credit(S& P,int Amount){
  if(Amount>0&&P.Sparks>=0&&P.Sparks<=Tempest::SparkLimit-Amount)P.Sparks+=Amount;
 }
};
namespace Rankbook
{
 constexpr int Last=9,Max=2147483647;
 constexpr int Clip(int Value,int Limit){return Value<0?0:Value>Limit?Limit:Value;}
 constexpr int Larger(int A,int B){return A>B?A:B;}
 enum ETask:int { Defeats,Keeps,Dungeons,Peaks,Destinations,Ascended,Summits };
 struct FTask { ETask Type=Defeats; int Need=0; };
 struct FGoal { FTask A,B,C; };
 constexpr FGoal Requirements(int N){
  switch(N){
   case 1:return {{Defeats,10},{},{}};
   case 2:return {{Keeps,1},{},{}};
   case 3:return {{Keeps,3},{},{}};
   case 4:return {{Dungeons,1},{},{}};
   case 5:return {{Peaks,1},{},{}};
   case 6:return {{Destinations,4},{},{}};
   case 7:return {{Dungeons,3},{},{}};
   case 8:return {{Ascended,1},{Peaks,2},{}};
   case 9:return {{Ascended,3},{Peaks,3},{Summits,6}};
   default:return {};
  }
 }
 struct FRecord
 {
  int Counts[7]{};
  int Rank=0,Paid=0;
  int Value(FTask Task)const{return Clip(Counts[int(Task.Type)],Task.Need);}
  bool Complete(int N)const{
   const FGoal G=Requirements(N);
   return N>=1&&N<=Last&&Value(G.A)==G.A.Need&&Value(G.B)==G.B.Need&&Value(G.C)==G.C.Need;
  }
  int First()const{return Paid>=Last?Last:Paid+1;}
 };
 // Invalid journals never manufacture credit or replay a previously paid parcel.
 constexpr int Claimed(int Raw){return Raw>=0&&Raw<=Last?Raw:Last;}
 template<class S> FRecord History(const S& P){
  FRecord R;
  if(P.JourneyId!=1||P.Wave<1)return R;
  R.Counts[Defeats]=Clip(P.Kills,10);
  R.Counts[Keeps]=Clip(P.TrekPaid,(P.Wave-1)/4);
  for(int Z=0;Z<3;++Z){
   if(P.DungeonReceipts.IsValidIndex(Z)&&P.DungeonReceipts[Z]>0){
    ++R.Counts[Dungeons];
    if(P.DungeonReceipts[Z]>=2&&P.DungeonStage(Z)==2)++R.Counts[Ascended];
   }
   if((P.Wave-1)/12>Z&&P.PeakWins.IsValidIndex(Z)&&P.PeakWins[Z]>0){
    ++R.Counts[Peaks];R.Counts[Summits]+=Clip(P.PeakWins[Z],6);
   }
  }
  R.Counts[Destinations]=R.Counts[Dungeons]+R.Counts[Peaks];
  while(R.Rank<Last&&R.Complete(R.Rank+1))++R.Rank;
  R.Rank=Larger(R.Rank,P.ZenithRank>=0&&P.ZenithRank<=Last?P.ZenithRank:0);
  R.Paid=Clip(Claimed(P.ZenithPaid),R.Rank);
  return R;
 }
 template<class S> void Repair(S& P){
  if(P.JourneyId!=1){P.ZenithRank=P.ZenithPaid=0;return;}
  P.ZenithRank=History(P).Rank;
  if(P.ZenithPaid<0||P.ZenithPaid>Last)P.ZenithPaid=P.ZenithRank;
 }
 struct FParcel
 {
  int Number=0,Id=-1,Grade=0,XP=0,Alloy=0,Sparks=0;
  bool Fresh=false,NewFamily=false;
  bool Same(const FParcel& B)const{
   return Id==B.Id&&Number==B.Number&&Grade==B.Grade&&XP==B.XP&&Alloy==B.Alloy&&
          Sparks==B.Sparks&&Fresh==B.Fresh&&NewFamily==B.NewFamily;
  }
 };
 template<class S> FParcel Offer(const S& P,int N){
  FParcel A;
  if(P.JourneyId!=1||P.Level<1||P.Level>100000000||N<1||N>Last||P.Alloy<0||
     FZenithWallet::Balance(P)<0||FZenithWallet::Balance(P)>Tempest::SparkLimit)return A;
  // Skip signatures even after a clear. Their traits always come from their
  // dungeons. Target an unknown fighting style, then the highest open tier.
  bool Families[Arsenal::ModelCount]{};
  for(int I:P.Owned)if(I>=0&&I<P.GunCount()){
   const int Model=P.Gun(I).Model;
   if(Model>=0&&Model<Arsenal::ModelCount)Families[Model]=true;
  }
  int Best=-1;
  unsigned Priority=0;
  for(int I=0;I<P.GunCount();++I){
   if(AuroraBook::Zone(I)>=0||P.Gun(I).Unlock>P.Level||!P.CanFind(I)||P.Owned.Contains(I))continue;
   const int Model=P.Gun(I).Model;
   const bool New=Model>=0&&Model<Arsenal::ModelCount&&!Families[Model];
   const int Key=P.Gun(I).Unlock;
   const unsigned Tie=Driftbound::Mix(unsigned(P.CampaignSeed)^unsigned(N)*0xba6c73c5u^unsigned(I));
   if(A.Id<0||(New&&!A.NewFamily)||(New==A.NewFamily&&(Key>Best||(Key==Best&&Tie>Priority)))){
    Priority=Tie;Best=Key;A.Id=I;A.Fresh=true;A.NewFamily=New;
   }
  }
  if(!A.Fresh)A.Id=P.Equipped;
  if(A.Id<0||A.Id>=P.GunCount()||!P.Rolls.IsValidIndex(A.Id)||!P.GunXP.IsValidIndex(A.Id)||
     (!A.Fresh&&!P.Owned.Contains(A.Id))||P.GunXP[A.Id]<0)return {};
  const auto& Gear=P.Rolls[A.Id];
  if(Gear.Quality<0||Gear.Quality>11||Gear.FirstValue<0||Gear.SecondValue<0)return {};
  A.Number=N;
  A.Grade=Larger(N+1,Gear.Quality);
  A.XP=Clip(N*(A.Fresh?80:160),Max-P.GunXP[A.Id]);
  A.Alloy=Clip(N*20,Max-P.Alloy);
  A.Sparks=Clip((N-3)*2,Tempest::SparkLimit-FZenithWallet::Balance(P));
  return A;
 }
}


namespace Rankbook
{
 template<class S> bool Redeem(S& P,const FParcel& Expected){
  if(Expected.Id<0||P.JourneyId!=1||P.ZenithPaid<0||P.ZenithPaid>=Last||
     Expected.Number!=P.ZenithPaid+1||P.CampaignSeed<=0||P.Wave<1||
     Driftbound::Step(P.Wave)!=0||P.PeakAt||Driftbound::Signed(P))return false;
  const FRecord R=History(P);
  if(Expected.Number>R.Rank)return false;
  const auto A=Offer(P,Expected.Number);
  if(!A.Same(Expected))return false;
  const int Id=A.Id;
  auto& Gear=P.Rolls[Id];
  const int Before=Gear.Quality,First=Gear.FirstValue,Second=Gear.SecondValue;
  if(A.Fresh)P.Owned.Add(Id);
  Gear.Quality=A.Grade;
  Gear.ItemLevel=Larger(Gear.ItemLevel,P.Level);
  if(!First&&!Second){
   const unsigned Seed=Driftbound::Mix(unsigned(P.CampaignSeed)^unsigned(Id)*0x39ab3655u);
   Gear.Primary=int(Seed%8u);
   Gear.Secondary=(Gear.Primary+1+int((Seed>>8)%7u))%8;
  }
  const int Floor=Clip(3+2*A.Grade,Sounding::Cap(A.Grade,P.Level));
  Gear.FirstValue=Larger(First,Floor);
  Gear.SecondValue=Larger(Second,Floor);
  P.GunXP[Id]+=A.XP;
  P.GrantAlloy(A.Alloy);
  FZenithWallet::Credit(P,A.Sparks);
  P.ZenithPaid=A.Number;P.ZenithRank=R.Rank;
  P.Findings.Push({Id,P.Wave,VaultTrail::ESource::Rank,A.Fresh,false,Before,Gear.Quality,First,Second,
   Gear.FirstValue,Gear.SecondValue,Gear.Primary,Gear.EffectiveSecondary(),A.XP,A.Alloy,A.Sparks});
  return true;
 }
 struct FStick
 {
  bool Centered=false;
  int Step(float Y){
   if(Y>-.34f&&Y<.34f)Centered=true;
   if(!Centered||!(Y>.70f||Y<-.70f))return 0;
   Centered=false;return Y>0?-1:1;
  }
 };
}
