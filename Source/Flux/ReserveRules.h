#pragma once
#include "StrongholdRules.h"
#include "TalentRules.h"

// The offer lives on the existing contract. Only a confirmed selection is saved.
// ID 0 is a real weapon. Zero in an older save has to mean no extra grant.
namespace ReserveStudy
{
 constexpr int Size=3,Limit=FluxTalent::Gates[FluxTalent::Weapon][FluxTalent::Limit-1];
 constexpr int XP(int Seals){return Seals>=0&&Seals<=3?180+200*Seals:0;}
 constexpr int Needed(int Mk){return Mk>=1&&Mk<=Limit?10*(Mk-1)*(Mk+6):0;}
 constexpr int Budget(int Mk){return FluxTalent::Budget(FluxTalent::Weapon,Mk);}
 constexpr int Promote(int Mk,int Total){
  while(Mk>0&&Mk<Limit&&Total>=Needed(Mk+1))++Mk;
  return Mk;
 }
 struct FQuote
 {
  int Mk=0,Current=0,Low=0,High=0,Next=0,Short=0;
 };
 template<class S> FQuote Quote(const S& P,int Id){
  const int Mk=P.GunLevel(Id),Total=P.GunXP[Id],Next=FluxTalent::Next(FluxTalent::Weapon,Mk);
  if(Mk<1||Mk>=Limit||Total<0||Total>=Needed(Limit)||Next<1)return {};
  return {Mk,Budget(Mk),Budget(Promote(Mk,Total+XP(0))),Budget(Promote(Mk,Total+XP(3))),
          Next,Needed(Next)-Total};
 }
 template<class S> bool Usable(const S& P,int Id){
  return Id>=0&&Id<P.GunCount()&&P.GunXP.IsValidIndex(Id)&&P.Rolls.IsValidIndex(Id)
      &&P.GunXP[Id]>=0;
 }
 template<class S> bool Candidate(const S& P,int Id){
  return Id!=P.Equipped&&Usable(P,Id)&&P.GunXP[Id]<Needed(Limit);
 }
 template<class S> int Read(const S& P){
  if(P.JourneyId!=1||P.Wave<1||P.TrekLane!=Driftbound::Collection||
     !Driftbound::Signed(P)||P.TrekPaid>=P.TrekHall||
     P.TrekReserve<1||P.TrekReserve>P.GunCount())return -1;
  const int Id=P.TrekReserve-1;
  // The player may change guns or cross the last talent threshold during a keep.
  // A once-valid order stays payable. A repaired or missing weapon is never replaced.
  return Id!=P.TrekGun&&Usable(P,Id)&&Usable(P,P.TrekGun)
      &&P.Owned.Contains(Id)&&P.Owned.Contains(P.TrekGun)?Id:-1;
 }
 template<class S> void Repair(S& P){
  if(P.JourneyId==1&&Read(P)<0)P.TrekReserve=0;
 }
 template<class S> bool Sign(S& P,int Id){
  if(P.JourneyId!=1||P.Wave<1||Driftbound::Step(P.Wave)!=0||P.TrekPaid>=Driftbound::Hall(P.Wave)||
     !Candidate(P,Id)||!P.Owned.Contains(Id)||!P.Owned.Contains(P.Equipped)||Driftbound::Scout(P)>=0)return false;
  if(!Driftbound::Book(P,Driftbound::Collection,P.Equipped))return false;
  P.TrekReserve=Id+1;
  return true;
 }
 // Called only after the original TrekPay claim succeeded. No loot RNG or
 // stat changes here. The save's XP value and the Vault receipt agree at cap.
 template<class S> int Grant(S& P,int Id,int Seals){
  if(P.JourneyId!=1||P.Wave<1||P.TrekPaid!=P.TrekHall||P.TrekLane!=Driftbound::Collection||
     !Driftbound::Signed(P)||Driftbound::Step(P.Wave)!=3||Id==P.TrekGun||
     !Usable(P,Id)||P.TrekReserve!=Id+1||!P.Owned.Contains(Id)||!XP(Seals))return 0;
  P.TrekReserve=0;
  int& Total=P.GunXP[Id];
  const int Left=2147483647-Total,Added=Left<XP(Seals)?Left:XP(Seals);
  Total+=Added;
  return Added;
 }

 // One small hand per keep. A favourite comes first when possible. Prefer
 // different mechanisms and trainees who can reach another talent this clear.
 // A seeded open pick can also find guns between widely spaced late gates.
 struct FHand
 {
  int Guns[Size]={-1,-1,-1},Count=0,Slot=0,PinCount=0;
  int Equipped=-1,Owned=-1,Level=-1,Offer=-2;
  bool Open=false;
  int Pick()const{return Open&&Slot>=0&&Slot<Count?Guns[Slot]:-1;}
  void Close(){Open=false;Slot=0;}
  bool Toggle(){
   if(!Count)return false;
   if(Open)Close();else Open=true;
   return true;
  }
  void Step(int D){
   if(Open&&Count&&(D==1||D==-1))Slot=(Slot+Count+D)%Count;
  }
  template<class S> void Deal(const S& P,int Find,int Preferred=-1){
   *this=FHand{};
   Level=P.Level;Owned=P.Owned.Num();Equipped=P.Equipped;Offer=Find;
   if(P.JourneyId!=1||Find>=0||P.Wave<1||Driftbound::Signed(P)||Driftbound::Step(P.Wave)!=0||
      P.TrekPaid>=Driftbound::Hall(P.Wave)||!Usable(P,Equipped)||!P.Owned.Contains(Equipped))return;
   const unsigned Seed=Driftbound::Mix(unsigned(P.CampaignSeed)^unsigned(Driftbound::Hall(P.Wave))*0x13d59127u);
   for(int I=0;I<Size;++I){
    int Best=-1,Top=-1;unsigned High=0;
    for(int Id:P.Owned){
     if(!Candidate(P,Id))continue;
     bool Used=false,Other=P.Gun(Id).Model!=P.Gun(Equipped).Model;
     for(int J=0;J<I;++J){
      Used|=Id==Guns[J];
      Other&=P.Gun(Id).Model!=P.Gun(Guns[J]).Model;
     }
     if(Used)continue;
     const bool Pin=P.Rolls[Id].Favorite;
     if(!I&&Pin)++PinCount;
     // Keep one unpinned alternative whenever a favourite takes the first slot.
     const int Rank=(!I&&Pin?(Id==Preferred?8:4):0)+4*int(I==1&&PinCount&&!Pin)+2*int(Other)+
      int(I!=Size-1&&Quote(P,Id).Short<=XP(3));
     const unsigned Draw=Driftbound::Mix(Seed^(unsigned(I)*0x9e3779b9u)^unsigned(Id));
     if(Rank>Top||(Rank==Top&&Draw>High)){Top=Rank;High=Draw;Best=Id;}
    }
    if(Best==-1)break;
    Guns[Count++]=Best;
   }
  }
  template<class S> bool Changed(const S& P,int Find)const{
   return Offer!=Find||Equipped!=P.Equipped||Owned!=P.Owned.Num()||Level!=P.Level||
      (Pick()>=0&&!Candidate(P,Pick()));
  }
  template<class S> bool NextPin(const S& P){
   if(!Open||!PinCount)return false;
   int First=-1,After=-1;
   bool Pass=false;
   for(int Id:P.Owned){
    if(!Candidate(P,Id)||!P.Rolls[Id].Favorite)continue;
    if(First<0)First=Id;
    if(Pass){After=Id;break;}
    if(Id==Pick())Pass=true;
   }
   if(First<0)return false;
   Deal(P,-1,After<0?First:After);
   Open=Count>0;
   return Open;
  }
 };
}
