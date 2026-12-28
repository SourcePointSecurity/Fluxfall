#pragma once
#include "SoundingRules.h"
#include "VaultRules.h"

// Every stamp is a side effect of an accepted, paid solo ticket. No time,
// device data, input or random stream is part of this record.
namespace Confluence
{
 enum ERoute : int { Vault, Basin, Peak, Beacon, Battery, Wardrobe, Opera, Routes };
 constexpr int Top=2147483647, BaseXP=400, Substitute=45, End=100000000;
 constexpr bool Valid(int K){return K>=0&&K<Routes;}
 constexpr unsigned Scramble(unsigned X){
  X^=X>>16;X*=0x7feb352du;X^=X>>15;X*=0x846ca68bu;return X^(X>>16);
 }
 struct FSlate
 {
  int Card[3]={-1,-1,-1};
  bool Has(int K)const{return Valid(K)&&(Card[0]==K||Card[1]==K||Card[2]==K);}
 };
 // Six early activities give eight possible triples. Flip 2 or 3 choices
 // per round. A third exploration route joins once Summits open.
 constexpr FSlate Deal(int Seed,int Round,bool Peaks){
  const auto Start=Scramble(unsigned(Seed)^0xb21389adu);
  const int N=Round+int(Start%24u);
  constexpr int Pairings[]={0,7,1,6,3,4,2,5};
  const int Bits=Pairings[N%8]^int((Start>>9)&7);
  const int Group=Peaks?(N%3):Bits&1;
  return {{Group==2?Peak:Group?Basin:Vault,(Bits&2)?Beacon:Battery,(Bits&4)?Opera:Wardrobe}};
 }
 template<class T> bool Open(const T& P){
  return P.JourneyId==1&&P.Wave>=5&&P.CampaignSeed>0;
 }
 template<class A> long long Count(const A& V,int N){
  long long Total=0;
  for(int I=0;I<N;++I)if(V.IsValidIndex(I)&&V[I]>0)Total+=V[I];
  return Total;
 }
 template<class T> long long Receipts(const T& P,int K){
  switch(K){
   case Vault:return Count(P.DungeonReceipts,3);
   case Basin:return Count(P.EstuaryWins,3);
   case Peak:return Count(P.PeakWins,3);
   case Beacon:return Count(P.BeaconClears,3);
   case Battery:return Count(P.RedoubtMedals,3); // banked bosses, never kills or wave attempts
   case Wardrobe:return Count(P.PassageWins,3);
   case Opera:return Count(P.OperaWins,6);
   default:return -1;
  }
 }
 template<class T> bool Gun(const T& P,int ID){
  return ID>=0&&ID<P.GunCount()&&P.GunXP.IsValidIndex(ID)&&P.Rolls.IsValidIndex(ID)&&P.Owned.Contains(ID);
 }
 struct FBonus
 {
  int ID=-1,XP=0,Metal=0,A=0,B=0;
 };
 template<class T> FBonus Quote(const T& P,int ID){
  if(!Gun(P,ID)||P.GunXP[ID]<0||P.Level<1||P.Alloy<0)return {};
  const auto& R=P.Rolls[ID];
  const int Cap=Sounding::Cap(R.Quality,P.Level);
  if(!Cap||R.FirstValue<0||R.SecondValue<0||R.FirstValue>30||R.SecondValue>30||
     R.Primary<0||R.Primary>7||R.Secondary<0||R.Secondary>7)return {};
  FBonus V;
  V.ID=ID;
  const int Space=Top-P.GunXP[ID];
  V.XP=Space<BaseXP?Space:BaseXP;
  // Never roll a trait onto a bare starter, duplicate a condition, replace
  // research, lower an over-cap value or create a new signature unlock.
  if(R.Primary!=R.Secondary){
   V.A=int(R.FirstValue>0&&R.FirstValue<Cap);
   V.B=int(R.SecondValue>0&&R.SecondValue<Cap);
  }
  const int Conversion=Substitute*(2-V.A-V.B)+(BaseXP-V.XP)/4;
  V.Metal=Top-P.Alloy<Conversion?Top-P.Alloy:Conversion;
  return V;
 }
 // One small record, including the most recent award. High-water marks
 // protect against duplicated notifications and out-of-order bank callbacks.
 namespace Page
 {
  enum EIndex:int { Schema,Owner,Round,Expanded,First,Target,Last,XP,Metal,PlusA,PlusB,At,Seal=At+Routes,Size };
  constexpr int Version=1;
  template<class A> unsigned Tag(const A& V){
   unsigned X=0x60ea4a8fu;
   for(int I=0;I<Seal;++I){
    const auto Y=static_cast<unsigned long long>(V[I]);
    X=Scramble(X^unsigned(Y));
    X=Scramble(X^unsigned(Y>>32));
   }
   return X|1u;
  }
  template<class T> bool Sound(const T& P){
   const auto& V=P.ConfluenceBook;
   if(V.Num()!=Size||V[Schema]!=Version||V[Owner]!=P.CampaignSeed||V[Seal]!=Tag(V)||
      V[Round]<0||V[Round]>End||V[Expanded]<0||V[Expanded]>int(P.Wave>=13)||
      V[First]<-1||V[First]>=Routes||V[Target]<-1||V[Target]>=P.GunCount()||
      V[Last]<-1||V[Last]>=P.GunCount()||V[XP]<0||V[XP]>BaseXP||V[Metal]<0||
      V[Metal]>2*Substitute+BaseXP/4||V[PlusA]<0||V[PlusA]>1||V[PlusB]<0||V[PlusB]>1)return false;
   for(int I=0;I<Routes;++I)if(V[At+I]<0||V[At+I]>Receipts(P,I))return false;
   const int K=int(V[First]);
   if(K>=0&&(!V[At+K]||!Deal(P.CampaignSeed,int(V[Round]),V[Expanded]!=0).Has(K)))return false;
   return (K>=0)==(V[Target]>=0)&&(V[Round]>0)==(V[Last]>=0);
  }
 }
 struct FStatus
 {
  FSlate Offer;
  int Round=0,Marked=-1,Target=-1;
  FBonus Last;
  bool Live=false;
 };
 template<class T> FStatus Preview(const T& P){
  using namespace Page;
  FStatus S;
  if(!Open(P))return S;
  bool Peaks=P.Wave>=13;
  const auto& V=P.ConfluenceBook;
  if(Sound(P)){
   S.Round=int(V[Round]);Peaks=V[Expanded]!=0;
   S.Marked=int(V[First]);S.Target=int(V[Target]);
   if(Gun(P,int(V[Last])))S.Last={int(V[Last]),int(V[XP]),int(V[Metal]),int(V[PlusA]),int(V[PlusB])};
  }
  S.Offer=Deal(P.CampaignSeed,S.Round,Peaks);
  if(S.Marked<0)S.Target=P.Equipped;
  S.Live=!P.ReadOnly()&&S.Round<End&&Quote(P,S.Target).ID>=0;
  return S;
 }
 template<class T> void Repair(T& P){
  using namespace Page;
  if(!Open(P)||P.ReadOnly())return;
  auto& V=P.ConfluenceBook;
  if(!Sound(P)){
   V.Reset();V.SetNumZeroed(Size);
   V[Schema]=Version;V[Owner]=P.CampaignSeed;V[Expanded]=int(P.Wave>=13);
   V[First]=V[Target]=V[Last]=-1;
   for(int I=0;I<Routes;++I)V[At+I]=Receipts(P,I);
  }else if(V[First]>=0&&!Gun(P,int(V[Target]))&&Gun(P,P.Equipped)){
   // If the inventory was repaired separately, preserve genuine route credit.
   V[Target]=P.Equipped;
  }
  V[Seal]=Tag(V);
 }
 enum class EChange { None, Mark, Prize };
 struct FProof
 {
  int Route=-1,Seed=0;
  long long Before=-1,Token=0;
  template<class T> EChange Finish(T& P)const{
   using namespace Page;
   if(!Valid(Route)||!Open(P)||P.ReadOnly()||P.CampaignSeed!=Seed||
      Receipts(P,Route)!=Before+1||!Sound(P))return EChange::None;
   auto& V=P.ConfluenceBook;
   if(V[Seal]!=Token||Before<V[At+Route])return EChange::None;
   const auto S=Preview(P);
   if(!S.Live||!S.Offer.Has(Route)||S.Marked==Route)return EChange::None;
   const auto Gain=Quote(P,S.Target);
   if(Gain.ID<0)return EChange::None;
   V[At+Route]=Before+1;
   if(S.Marked<0){
    V[First]=Route;V[Target]=Gain.ID;V[Seal]=Tag(V);
    return EChange::Mark;
   }
   auto& R=P.Rolls[Gain.ID];
   const int A=R.FirstValue,B=R.SecondValue;
   R.FirstValue+=Gain.A;R.SecondValue+=Gain.B;
   P.GunXP[Gain.ID]+=Gain.XP;P.GrantAlloy(Gain.Metal);
   V[Last]=Gain.ID;V[XP]=Gain.XP;V[Metal]=Gain.Metal;
   V[PlusA]=Gain.A;V[PlusB]=Gain.B;
   V[First]=V[Target]=-1;++V[Round];V[Expanded]=int(P.Wave>=13);
   V[Seal]=Tag(V);
   P.Findings.Push({Gain.ID,P.Wave,VaultTrail::ESource::Confluence,false,false,R.Quality,R.Quality,A,B,
    R.FirstValue,R.SecondValue,R.Primary,R.EffectiveSecondary(),Gain.XP,Gain.Metal,0});
   return EChange::Prize;
  }
 };
 // Capture immediately before the activity's own bank. Use only inside
 // verified solo paths and finish before the same persistence checkpoint.
 template<class T> FProof Observe(const T& P,int K){
  if(!Valid(K)||!Open(P)||P.ReadOnly()||!Page::Sound(P))return {};
  return {K,P.CampaignSeed,Receipts(P,K),P.ConfluenceBook[Page::Seal]};
 }
}
