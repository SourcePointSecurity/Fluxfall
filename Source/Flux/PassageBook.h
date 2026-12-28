#pragma once
#include "StrongholdRules.h"

// Three short expeditions. The manifest reserves one item and one weapon
// before travel. The bonus trip is a set of distinct destinations, independent
// of real-world time or consecutive play. Losing a duel never spends it.
namespace PassageBook
{
 constexpr int Count=3,Routes=9,Jewels=24,Ceiling=100000000,Limit=86400000;
 constexpr bool Map(int I){return 0<=I&&I<Routes;}
 constexpr bool Place(int I){return 0<=I&&I<Count;}
 constexpr bool Unique(int I){return 0<=I&&I<Jewels;}
 constexpr int Flag(int I){return Place(I)?1<<I:0;}
 constexpr int Bit(int I){return Unique(I)?1<<I:0;}
 constexpr int Kind(int Key){return Map(Key)?Key/3:-1;}
 constexpr bool Yes(int N){return N==1||N==0;}
 constexpr int Valid(int N){return N>=0&&N<=Ceiling?N:0;}
 constexpr int Renew(int N){return Valid(N)>=Ceiling?1:Valid(N)+1;}
 constexpr int More(int N){return Valid(N)>=Ceiling?Ceiling:Valid(N)+1;}
 constexpr int Full=(1<<Jewels)-1;
 constexpr int Time(int N){return N<0?0:N>=Limit?Limit:N;}
 constexpr int Clipped(int Current,int Gain){
  return Current<0||Gain<=0?0:Current>2147483647-Gain?2147483647-Current:Gain;
 }
 constexpr int Bits(int V){return int(bool(V&1))+int(bool(V&2))+int(bool(V&4));}
 constexpr int SwitchCount=3;
 constexpr int Switch(int ID,int Done){
  if(!Map(ID)||Done<0||Done>=SwitchCount)return -1;
  // Every run opens on the forward target. The far two change order.
  return !Done?0:ID%3==1?3-Done:Done;
 }
 constexpr int Team(int Step){return Step==0?4:Step==1?4:Step==2?5:0;}
 constexpr int Order(int Sent){return !Sent?0:Sent==4?1:Sent==8?2:-1;}
 constexpr int Residents=Team(0)+Team(1)+Team(2);
 constexpr bool Reinforce(int Sent,int Done,int Alive){
  return Done>=0&&Done<=3&&Alive>=0&&Alive<=1&&Order(Sent)>=0&&Done>=Order(Sent);
 }
 constexpr bool Exit(int Sent,int Done,int Alive){
  return Sent==Residents&&Done==3&&Alive==0;
 }
 constexpr int CleanMask(int Mask){return Mask>=0&&Mask<=Full?Mask:0;}
 constexpr bool Known(int Bag,int ID){return (CleanMask(Bag)&Bit(ID))!=0;}
 constexpr int Seek(int Bag,int From,int Direction){
  if(CleanMask(Bag)==Full)return -1;
  int I=Unique(From)?From:Direction<0?0:Jewels-1;
  for(int K=0;K<Jewels;++K){
   I=(I+Jewels+(Direction<0?-1:1))%Jewels;
   if(!Known(Bag,I))return I;
  }
  return -1;
 }
 constexpr int Default(int Bag,int Pin,int Area,int Seed){
  if(Unique(Pin)&&!Known(Bag,Pin))return Pin;
  if(!Place(Area))return -1;
  const int Start=Area*8+int(Driftbound::Mix(unsigned(Seed)+unsigned(Area)*73u)%8u);
  return Seek(Bag,(Start+Jewels-1)%Jewels,1);
 }
 template<class T> int Bag(const T& P){
  if constexpr(requires{P.InlayBag;})return CleanMask(P.InlayBag);
  else return 0;
 }
 template<class T> int Pin(const T& P){
  if constexpr(requires{P.InlayPin;})return P.InlayPin;
  else return -1;
 }
 template<class T> bool Eligible(const T& P){
  return P.JourneyId==1&&P.CampaignSeed>0&&P.Wave>=5;
 }
 template<class T> int Wins(const T& P,int D){
  return Place(D)&&P.PassageWins.IsValidIndex(D)?Valid(P.PassageWins[D]):0;
 }
 template<class T> int Gold(const T& P,int D){
  return Place(D)&&P.PassageGold.IsValidIndex(D)&&P.PassageGold[D]<=Wins(P,D)?Valid(P.PassageGold[D]):0;
 }
 template<class T> int Triplet(const T& P){
  int V=0;for(int I=0;I<Count;++I)if(Gold(P,I))V|=Flag(I);return V;
 }
 template<class T> int Best(const T& P,int Id){
  return Map(Id)&&P.PassageFast.IsValidIndex(Id)&&Wins(P,Kind(Id))&&
   P.PassageFast[Id]>0&&P.PassageFast[Id]<Limit?P.PassageFast[Id]:0;
 }
 template<class T> int Next(const T& P,int D){
  if(!Place(D))return -1;
  const auto N=unsigned(Wins(P,D));
  const unsigned R=Driftbound::Mix(unsigned(P.CampaignSeed)^unsigned(D+1)*1747u);
  // Each region gets one random order per profile. Three visits see all cuts.
  return D*3+int(((R%3u)+N*(1u+((R>>3)&1u)))%3u);
 }
 template<class T> bool Owned(const T& P,int G){
  return G>=0&&G<P.GunCount()&&P.Owned.Contains(G)&&P.Rolls.IsValidIndex(G)&&P.GunXP.IsValidIndex(G);
 }
 template<class T> bool Held(const T& P){
  if(!Eligible(P)||!Map(P.PassageVenue)||P.PassageRoom<1||P.PassageRoom>3||
     P.PassageSeed!=P.CampaignSeed||P.PassageSerial<1||P.PassageSerial>Ceiling||
     !Yes(P.PassageGoldRun)||!Yes(P.PassageSecret)||!Yes(P.PassageFell)||P.PassageMillis<0||
     P.PassageMillis>Limit||P.PassageSecret!=P.PassageGoldRun||
     (P.PassageRoom==1&&(P.PassageSecret||P.PassageGoldRun||P.PassageMillis))||
     (P.PassageRoom>1&&!P.PassageMillis))return false;
  if(Next(P,Kind(P.PassageVenue))!=P.PassageVenue)return false;
  return (P.PassageFocus==-1||Unique(P.PassageFocus))&&Owned(P,P.PassageGun);
 }
 template<class T> void Release(T& P){
  P.PassageSeed=P.PassageVenue=P.PassageRoom=P.PassageFell=P.PassageSecret=P.PassageMillis=P.PassageGoldRun=0;
  P.PassageGun=P.PassageFocus=-1;
 }
 template<class T> void Repair(T& P){
  if(P.JourneyId!=1)return;
  P.PassageWins.SetNumZeroed(Count);P.PassageGold.SetNumZeroed(Count);P.PassageClean.SetNumZeroed(Count);
  P.PassageStamp.SetNumZeroed(Count);P.PassageFast.SetNumZeroed(Routes);
  int Seen=0,Small=Ceiling;
  for(int I=0;I<Count;++I){
   const int N=P.PassageWins[I]=Wins(P,I);
   P.PassageGold[I]=Gold(P,I);
   if(N)Seen|=Flag(I);
   Small=N<Small?N:Small;
   P.PassageClean[I]=P.PassageClean[I]<=N?Valid(P.PassageClean[I]):0;
   if(!N||P.PassageStamp[I]<0||P.PassageStamp[I]>7)P.PassageStamp[I]=0;
  }
  for(int I=0;I<Routes;++I)P.PassageFast[I]=Best(P,I);
  if(P.PassageChain<0||P.PassageChain>6||(P.PassageChain&~Seen))P.PassageChain=0;
  if(P.PassageTour<0||P.PassageTour>Small)P.PassageTour=0;
  P.PassageSerial=Valid(P.PassageSerial);
  if(!Held(P))Release(P);
 }
 struct FTicket{
  int Seed=0,Serial=0,Venue=-1,Room=0,Target=-1,Gun=-1,Hero=0,Secret=0,TimeMs=0,Down=0;
  template<class T> bool Current(const T& P)const{
   return Held(P)&&P.PassageSeed==Seed&&P.PassageSerial==Serial&&P.PassageVenue==Venue&&
    P.PassageRoom==Room&&P.PassageFocus==Target&&P.PassageGun==Gun&&P.PassageGoldRun==Hero&&
    P.PassageSecret==Secret&&P.PassageMillis==TimeMs&&P.PassageFell==Down;
  }
 };
 template<class T> FTicket Read(const T& P){
  return Held(P)?FTicket{P.PassageSeed,P.PassageSerial,P.PassageVenue,P.PassageRoom,P.PassageFocus,P.PassageGun,
   P.PassageGoldRun,P.PassageSecret,P.PassageMillis,P.PassageFell}:FTicket{};
 }
 template<class T> bool Sign(T& P,int D,int Target,int Gun){
  if(!Eligible(P)||!Place(D)||Held(P)||!Owned(P,Gun)||!P.PassageWins.IsValidIndex(D))return false;
  if(Bag(P)==Full?Target!=-1:!Unique(Target)||Known(Bag(P),Target))return false;
  Release(P);P.PassageSeed=P.CampaignSeed;P.PassageSerial=Renew(P.PassageSerial);
  P.PassageVenue=Next(P,D);P.PassageRoom=1;P.PassageGun=Gun;P.PassageFocus=Target;
  return Held(P);
 }
 template<class T> bool Fall(T& P,FTicket& Ticket){
  if(!Ticket.Current(P)||Ticket.Room>=3)return false;
  P.PassageFell=1;Ticket=Read(P);return Ticket.Current(P);
 }
 template<class T> bool Stamp(T& P,FTicket& Ticket,int Millis,bool Secret,bool Heroic){
  if(!Ticket.Current(P)||Ticket.Room>=3||Millis<=0||(Heroic!=Secret))return false;
  if(Ticket.Room==2&&(Ticket.Secret!=int(Secret)||Ticket.Hero!=int(Heroic)))return false;
  P.PassageSecret=int(Secret);P.PassageGoldRun=int(Heroic);
  P.PassageMillis=Time(Ticket.TimeMs+Time(Millis));
  ++P.PassageRoom;Ticket=Read(P);return Ticket.Current(P);
 }

 constexpr int MaxGrade(int Level){
  return Level>=500?11:Level>=300?10:Level>=180?9:Level>=90?8:Level>=60?7:6;
 }
 constexpr int Pace(int Area,bool Heroic){return (Area==0?155:Area==1?165:175)+(Heroic?55:0);}
 template<class T> int Chain(const T& P){
  return P.PassageChain>=0&&P.PassageChain<=6?P.PassageChain:0;
 }
 struct FPrize{
  int Part=-1,Gun=-1,Area=-1,Route=-1,Hero=0,TimeMs=0,Grade=0,Before=0,XP=0,Alloy=0,Chain=0;
  bool Tour=false,Fast=false,Record=false,Clean=false,First=false,Finish=false,Trio=false;
 };
 template<class T> FPrize Quote(const T& P,const FTicket& Tix){
  FPrize Out;
  if(Tix.Room!=3||!Tix.Current(P))return Out;
  const int D=Kind(Tix.Venue),I=Tix.Gun,Mask=Chain(P)|Flag(D);
  const int Before=P.Rolls[I].Quality;
  if(Before<0||Before>11||P.GunXP[I]<0||P.Alloy<0||P.Level<1||P.Level>Ceiling)return Out;
  const int BagNow=Bag(P);
  Out.Part=Unique(Tix.Target)&&!Known(BagNow,Tix.Target)?Tix.Target:Default(BagNow,Pin(P),D,Tix.Seed);
  Out.Area=D;Out.Route=Tix.Venue;Out.Hero=Tix.Hero;Out.Gun=I;Out.TimeMs=Tix.TimeMs;
  Out.Chain=Mask;Out.Tour=Mask==7;Out.Clean=!Tix.Down;Out.First=Wins(P,D)==0;
  Out.Fast=Tix.TimeMs<=Pace(D,Tix.Hero!=0)*1000;
  Out.Finish=Tix.Hero&&!Gold(P,D);
  Out.Trio=Out.Finish&&(Triplet(P)|Flag(D))==7;
  const int Prev=Best(P,Tix.Venue);
  Out.Record=Tix.TimeMs<Limit&&(!Prev||Tix.TimeMs<Prev);
  const int Base=Driftbound::Grade(P.Level,P.Gun(I).Unlock,Tix.Hero?3:0);
  const int Lift=Base+1+Tix.Hero+int(Out.Tour);
  const int Bound=MaxGrade(P.Level);
  const int Aim=Lift>Bound?Bound:Lift;
  Out.Before=Before;Out.Grade=Before>Aim?Before:Aim;
  const int Extra=Out.Part==-1?1:0;
  Out.XP=Clipped(P.GunXP[I],210+120*Tix.Hero+80*int(Out.Clean)+80*int(Out.Fast)+175*Extra+300*int(Out.Tour));
  Out.Alloy=Clipped(P.Alloy,40+25*Tix.Hero+15*int(Out.Clean)+15*int(Out.Fast)+30*Extra+75*int(Out.Tour));
  return Out;
 }
 template<class T> bool Settle(T& P,const FTicket& Tix,FPrize& Out){
  const auto Due=Quote(P,Tix);
  const int D=Due.Area;
  if(!Place(D)||!P.PassageWins.IsValidIndex(D)||!P.PassageClean.IsValidIndex(D)||
     !P.PassageStamp.IsValidIndex(D)||!P.PassageGold.IsValidIndex(D)||!P.PassageFast.IsValidIndex(Tix.Venue))return false;
  P.PassageWins[D]=More(P.PassageWins[D]);
  if(Due.Hero)P.PassageGold[D]=More(P.PassageGold[D]);
  if(Due.Clean)P.PassageClean[D]=More(P.PassageClean[D]);
  if(Due.Tour)P.PassageTour=More(P.PassageTour);
  P.PassageChain=Due.Tour?0:Due.Chain;
  P.PassageStamp[D]|=Flag(Tix.Venue%3);
  if(Due.Record)P.PassageFast[Tix.Venue]=Tix.TimeMs;
  Out=Due;Release(P);return true;
 }
}
