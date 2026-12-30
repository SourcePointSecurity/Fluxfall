#pragma once
#include "StrongholdRules.h"

// A performance is a sealed offer plus four receipts. Timing can improve a
// receipt but can never block an exit or make a collected item disappear.
namespace Playbill
{
 constexpr int Houses=3,Acts=4,Finale=3,Chest=4,First=5,Cap=100000000,Models=134;
 constexpr bool Variant(int X){return X>=0&&X<Houses;}
 constexpr bool Mode(int X){return X==0||X==1;}
 constexpr int Flag(int X){return X>=0&&X<Acts?1<<X:0;}
 constexpr int Number(int Mask){return int((Mask&1)!=0)+int((Mask&2)!=0)+int((Mask&4)!=0)+int((Mask&8)!=0);}
 constexpr int Sat(int Value){return Value>0?(Value>=Cap?Cap:Value):0;}
 constexpr int Next(int Value){return Value>=Cap?1:Value+1;}
 constexpr int Size(int Act,int Difficulty){
  return Act>=0&&Act<3&&Mode(Difficulty)?(8+2*Act+Difficulty*3):0;
 }
 constexpr int Knock(int Act){return Act==0?1:Act==1?3:Act==2?2:0;}
 constexpr int Fast(int Act,int Difficulty){
  return (Act==0?64:Act==1?85:Act==2?91:150)+Difficulty*20;
 }
 constexpr int Points(int Stage,int Difficulty,int Mark,int Pace){
  return Stage*(1100+Difficulty*260)+Number(Mark)*430+Number(Pace)*210;
 }
 constexpr int MaxScore(int Hard){return Points(4,Hard,15,15);}
 constexpr int Band(int Hard,int Total){
  return Total>=MaxScore(Hard)?3:Total>=MaxScore(Hard)-840?2:Total>=MaxScore(Hard)-1700?1:0;
 }
 // No training boss, keep, skill or other quest can be paid by this ledger.
 template<class T> bool Allowed(const T& P){return P.JourneyId==1&&P.CampaignSeed>0&&P.Wave>=First;}
 template<class T> int Clears(const T& P,int Index){
  return Index>=0&&Index<6&&P.OperaWins.IsValidIndex(Index)?Sat(P.OperaWins[Index]):0;
 }
 template<class T> int Best(const T& P,int Index){
  return Index>=0&&Index<6&&Clears(P,Index)&&P.OperaBest.IsValidIndex(Index)&&
   P.OperaBest[Index]>=Points(4,Index/3,0,0)&&P.OperaBest[Index]<=MaxScore(Index/3)?P.OperaBest[Index]:0;
 }
 template<class T> bool Permit(const T& P){return Clears(P,0)>0||Clears(P,1)>0||Clears(P,2)>0;}
 template<class T> int Still(const T& P){return P.OperaAct>=1&&P.OperaAct<=5?P.OperaAct-1:-1;}
 template<class T> bool Eligible(const T& P,int Id){
  return Id>=0&&Id<P.GunCount()&&(P.Owned.Contains(Id)||P.CanFind(Id));
 }
 template<class T> bool Held(const T& P){
  const int Stage=Still(P);
  if(!Allowed(P)||Stage<0||P.OperaStamp!=P.CampaignSeed||P.OperaSeason<1||P.OperaSeason>Cap||
    !Variant(P.OperaShow)||!Mode(P.OperaHard)||(P.OperaHard&&!Permit(P))||P.OperaPicks.Num()!=3)return false;
  const int MaxFind=Stage<4?(1<<(Stage+1))-1:15;
  if(P.OperaFound<0||P.OperaFound>MaxFind||P.OperaFast<0||P.OperaFast>=(1<<Stage))return false;
  for(int Id:P.OperaPicks)if(!Eligible(P,Id))return false;
  return true;
 }
 template<class T> void Release(T& P){
  P.OperaAct=P.OperaStamp=P.OperaFound=P.OperaFast=P.OperaHard=P.OperaShow=0;
  P.OperaPicks.Reset();
 }
 template<class T> void Repair(T& P){
  if(P.JourneyId!=1)return;
  P.OperaWins.SetNumZeroed(6);P.OperaBest.SetNumZeroed(6);
  P.OperaProof.SetNumZeroed(Models);
  for(int I=0;I<6;++I){
   P.OperaWins[I]=Clears(P,I);
   P.OperaBest[I]=Best(P,I);
  }
  for(int I=0;I<Models;++I)if(P.OperaProof[I]<0||P.OperaProof[I]>3||!Permit(P))P.OperaProof[I]=0;
  if(!Held(P))Release(P);
  P.OperaSeason=Sat(P.OperaSeason);
 }
 struct FOffer{
  int Id[3]={-1,-1,-1};
  bool Used(int V)const{return V==Id[0]||V==Id[1]||V==Id[2];}
 };
 template<class T> FOffer Choices(const T& P,int Show){
  FOffer Out;
  if(!Variant(Show)||P.JourneyId!=1)return Out;
  if(Held(P)){
   for(int K=0;K<3;++K)Out.Id[K]=P.OperaPicks[K];
   return Out;
  }
  // Keep the equipped choice. Prefer a new weapon family and a second
  // distinct weapon of the house's featured style in the remaining slots.
  if(Eligible(P,P.Equipped)&&P.Owned.Contains(P.Equipped))Out.Id[2]=P.Equipped;
  bool Have[Models]{};
  for(int Id:P.Owned)if(Id>=0&&Id<P.GunCount()){
   const int M=P.Gun(Id).Model;if(M>=0&&M<Models)Have[M]=true;
  }
  for(int Pick=0;Pick<2;++Pick){
   int Priority=-1;unsigned Draw=0;
   for(int Id=0;Id<P.GunCount();++Id){
    if(!Eligible(P,Id)||Out.Used(Id))continue;
    const auto& W=P.Gun(Id);
    const int Model=W.Model;
    const bool Known=P.Owned.Contains(Id);
    const bool New=Model>=0&&Model<Models&&!Have[Model];
    const bool Style=Show==0?W.Pellets==1&&W.Interval<=.135f:Show==1?W.Pellets>1:W.Interval>.135f&&W.Pellets==1;
    const bool Distinct=Pick==0||Out.Id[0]<0||P.Gun(Out.Id[0]).Model!=Model;
    const int Score=Pick==0?int(!Known)*8+int(New)*2+int(Style):
       int(Style)*8+int(Distinct)*4+int(!Known)*2+int(New);
    const unsigned Rank=Driftbound::Mix(unsigned(P.CampaignSeed)^(unsigned(P.OperaSeason)+1u)*4199u^
     unsigned(Show+1)*65539u^unsigned(Pick)*2731u^unsigned(Id+1)*38113u);
    if(Score>Priority||(Score==Priority&&Rank>Draw)){
     Priority=Score;Draw=Rank;Out.Id[Pick]=Id;
    }
   }
  }
  if(Out.Id[1]<0)Out.Id[1]=Out.Id[0]>=0?Out.Id[0]:Out.Id[2];
  if(Out.Id[0]<0)Out.Id[0]=Out.Id[2];
  return Out;
 }
 struct FPass{
  int Seed=0,Serial=0,Show=-1,Hard=0,Stage=-1;
  template<class T> bool Matches(const T& P)const{
   return Held(P)&&P.OperaSeason==Serial&&P.CampaignSeed==Seed&&P.OperaShow==Show&&
      P.OperaHard==Hard&&Stage==Still(P);
  }
 };
 template<class T> FPass Read(const T& P){
  return Held(P)?FPass{P.CampaignSeed,P.OperaSeason,P.OperaShow,P.OperaHard,Still(P)}:FPass{};
 }
 template<class T> bool Sign(T& P,int Show,int Hard,FPass& Ticket){
  if(!Allowed(P)||Held(P)||!Variant(Show)||!Mode(Hard)||(Hard&&!Permit(P)))return false;
  const auto Offer=Choices(P,Show);
  for(int Id:Offer.Id)if(!Eligible(P,Id))return false;
  Release(P);
  P.OperaStamp=P.CampaignSeed;P.OperaSeason=Next(P.OperaSeason);
  P.OperaShow=Show;P.OperaHard=Hard;P.OperaAct=1;
  for(int Id:Offer.Id)P.OperaPicks.Add(Id);
  Ticket=Read(P);
  return Ticket.Matches(P);
 }
 template<class T> bool Collect(T& P,const FPass& Pass,int Act){
  if(!Pass.Matches(P)||Act>Pass.Stage||!Flag(Act)||(P.OperaFound&Flag(Act)))return false;
  P.OperaFound|=Flag(Act);return true;
 }
 template<class T> bool Bank(T& P,FPass& Pass,float Time){
  if(!Pass.Matches(P)||Pass.Stage>=Chest||!(Time>=0))return false;
  if(Time>0&&Time<=Fast(Pass.Stage,Pass.Hard))P.OperaFast|=Flag(Pass.Stage);
  ++P.OperaAct;++Pass.Stage;
  return true;
 }
 struct FPrize{
  int Id=-1,Rank=0,Score=0,Grade=0,XP=0,Alloy=0,Prints=0,Model=0;
  bool Owned=false,Record=false;
 };
 template<class T> FPrize Preview(const T& P,const FPass& Pass,int Pick){
  FPrize Out;
  if(Pass.Stage!=Chest||!Pass.Matches(P)||!Variant(Pick))return Out;
  const int Id=P.OperaPicks[Pick];
  if(!P.Rolls.IsValidIndex(Id)||!P.GunXP.IsValidIndex(Id))return Out;
  const int Family=P.Gun(Id).Model;
  if(Family<0||Family>=Models||!P.OperaProof.IsValidIndex(Family))return Out;
  Out.Id=Id;Out.Model=Family;Out.Owned=P.Owned.Contains(Id);
  Out.Score=Points(4,Pass.Hard,P.OperaFound,P.OperaFast);
  const int Key=Pass.Show+3*Pass.Hard;
  Out.Rank=Band(Pass.Hard,Out.Score);
  Out.Record=Out.Score>Best(P,Key);
  const int Limit=P.Level>=500?11:P.Level>=300?10:P.Level>=180?9:P.Level>=90?8:P.Level>=60?7:6;
  const int Boost=Out.Rank>=2||Clears(P,Key)>=2?2:1;
  int Grade=Driftbound::Grade(P.Level,P.Gun(Id).Unlock,Pass.Hard?3:0)+Boost+Pass.Hard;
  if(Grade>Limit)Grade=Limit;
  Out.Grade=P.Rolls[Id].Quality>Grade?P.Rolls[Id].Quality:Grade;
  Out.XP=260+120*Pass.Hard+70*Out.Rank+40*Number(P.OperaFound);
  Out.Alloy=55+25*Pass.Hard+15*Out.Rank+10*Number(P.OperaFound);
  const int Know=3-int(P.OperaProof[Family]);
  Out.Prints=Know>0?(Pass.Hard&&Know>=2?2:1):0;
  if(!Out.Prints)Out.XP+=140;
  return Out;
 }
 template<class T> bool Settle(T& P,const FPass& Pass,int Pick,FPrize& Out){
  FPrize Prize=Preview(P,Pass,Pick);
  if(Prize.Id<0)return false;
  const int Key=Pass.Show+3*Pass.Hard;
  if(!P.OperaWins.IsValidIndex(Key)||!P.OperaBest.IsValidIndex(Key))return false;
  const int Wins=Clears(P,Key);
  if(Wins<Cap)P.OperaWins[Key]=Wins+1;
  if(Prize.Record)P.OperaBest[Key]=Prize.Score;
  P.OperaProof[Prize.Model]+=Prize.Prints;
  Out=Prize;Release(P);
  return true;
 }
}
