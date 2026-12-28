#pragma once

// The three frames are overlays on existing equipment IDs. Worn, painted,
// rolled, pinned and levelled data stay in their original inventory slots.
namespace BeaconBook
{
constexpr int Models=3,Limit=100000000;
constexpr bool Valid(int Frame){return Frame>=0&&Frame<Models;}
constexpr int Id(int Frame){return Valid(Frame)?415+16*Frame:-1;}
constexpr int FrameFor(int Gun){return Gun==415?0:Gun==431?1:Gun==447?2:-1;}
constexpr int Flag(int Frame){return Valid(Frame)?1<<Frame:0;}
constexpr int Bits(int Value){return (Value&1)+((Value>>1)&1)+((Value>>2)&1);}
constexpr bool Mask(int Value){return Value>=0&&Value<=7;}
constexpr bool Available(int Journey,int Sector){return Journey==1&&Sector>=5;}
constexpr int StepFloor(int Wins,bool Master)
{
 return Wins>=6||Master?11:Wins>=3?10:Wins>=2?9:7;
}
constexpr int Next(int Epoch){return Epoch<1||Epoch>=Limit?1:Epoch+1;}
template<class T> bool Has(const T& P,int Frame)
{
 return P.JourneyId==1&&Valid(Frame)&&Mask(P.BeaconIssued)&&
    (P.BeaconIssued&Flag(Frame))&&P.Owned.Contains(Id(Frame));
}
template<class T> bool Worn(const T& P,int Gun)
{
 const int Frame=FrameFor(Gun);
 return Has(P,Frame)&&Mask(P.BeaconActive)&&(P.BeaconActive&Flag(Frame));
}
template<class T> bool Mastered(const T& P,int Frame)
{
 return Has(P,Frame)&&Mask(P.BeaconMastered)&&(P.BeaconMastered&Flag(Frame));
}
template<class T> int Wins(const T& P,int Frame)
{
 if(!Valid(Frame)||!P.BeaconClears.IsValidIndex(Frame))return 0;
 const int N=P.BeaconClears[Frame];
 return N<1||N>Limit?0:N;
}
template<class T> void Release(T& P)
{
 P.BeaconPick=0;P.BeaconRisk=0;P.BeaconStep=0;P.BeaconSecrets=0;
}
template<class T> bool ValidTrip(const T& P)
{
 return Available(P.JourneyId,P.Wave)&&P.CampaignSeed>0&&P.BeaconEpoch>0&&P.BeaconEpoch<=Limit&&
   P.BeaconPick>=1&&P.BeaconPick<=3&&P.BeaconRisk>=0&&P.BeaconRisk<=1&&
   (!P.BeaconRisk||P.BeaconIssued>0)&&P.BeaconStep>=0&&P.BeaconStep<=3&&Mask(P.BeaconSecrets)&&
   (P.BeaconStep>=2||P.BeaconSecrets<(1<<(P.BeaconStep+1)));
}
template<class T> void Repair(T& P)
{
 if(P.JourneyId!=1)return;
 P.BeaconClears.SetNumZeroed(Models);
 int Known=0;
 for(int I=0;I<Models;++I){
  const bool Earned=Has(P,I)&&Wins(P,I)>0;
  if(Earned)Known|=Flag(I);else P.BeaconClears[I]=0;
 }
 P.BeaconIssued=Known;
 P.BeaconActive=Mask(P.BeaconActive)?P.BeaconActive&Known:0;
 P.BeaconMastered=Mask(P.BeaconMastered)?P.BeaconMastered&Known:0;
 if(!ValidTrip(P))Release(P);
 if(P.BeaconEpoch<0||P.BeaconEpoch>Limit)P.BeaconEpoch=0;
}
struct FTicket
{
 int Frame=-1,Risk=0,Epoch=0,Seed=0,Stage=0;
 template<class T> bool Match(const T& P)const
 {
  return ValidTrip(P)&&Frame==P.BeaconPick-1&&Epoch==P.BeaconEpoch&&Seed==P.CampaignSeed&&
    Risk==P.BeaconRisk&&Stage==P.BeaconStep;
 }
};
template<class T> bool Reserve(T& P,int Frame,int Risk,FTicket& Out)
{
 if(!Available(P.JourneyId,P.Wave)||P.CampaignSeed<=0||!Valid(Frame)||Risk<0||Risk>1)return false;
 Repair(P);
 if(Risk&&!P.BeaconIssued)return false;
 if(ValidTrip(P)){
  if(Frame!=P.BeaconPick-1||Risk>P.BeaconRisk)return false;
  if(Risk!=P.BeaconRisk){P.BeaconRisk=Risk;P.BeaconEpoch=Next(P.BeaconEpoch);}
 }else{
  P.BeaconEpoch=Next(P.BeaconEpoch);P.BeaconPick=Frame+1;P.BeaconRisk=Risk;
 }
 Out={Frame,Risk,P.BeaconEpoch,P.CampaignSeed,P.BeaconStep};
 return true;
}
template<class T> bool Advance(T& P,FTicket& Ticket)
{
 if(!Ticket.Match(P)||Ticket.Stage>=3)return false;
 ++P.BeaconStep;++Ticket.Stage;
 return true;
}
template<class T> bool Collect(T& P,const FTicket& Ticket,int Floor)
{
 const int Bit=Flag(Floor);
 if(!Ticket.Match(P)||!Bit||Floor>Ticket.Stage||(P.BeaconSecrets&Bit))return false;
 P.BeaconSecrets|=Bit;
 return true;
}
struct FReceipt
{
 int Gun=-1,Grade=0,Windows=0,Visit=0;
 bool NewFrame=false,Perfected=false,NewRank=false,Owned=false;
 int WeaponXP=0,Alloy=0;
};
template<class T> bool Settle(T& P,const FTicket& Ticket,FReceipt& Out)
{
 if(!Ticket.Match(P)||Ticket.Stage!=3||!P.BeaconClears.IsValidIndex(Ticket.Frame))return false;
 const int I=Ticket.Frame,Gun=Id(I),Bit=Flag(I);
 const int Old=Wins(P,I);
 if(Old!=P.BeaconClears[I]||!P.GunXP.IsValidIndex(Gun)||!P.Rolls.IsValidIndex(Gun))return false;
 const int NextCount=Old>=Limit?Limit:Old+1;
 const bool Perfect=Ticket.Risk||P.BeaconSecrets==7;
 const bool Knew=Has(P,I);
 const bool NewRank=Perfect&&!Mastered(P,I);
 Out={Gun,StepFloor(NextCount,Perfect),Bits(P.BeaconSecrets),NextCount,!Knew,Perfect,NewRank,P.Owned.Contains(Gun)};
 P.BeaconIssued|=Bit;
 if(!Knew)P.BeaconActive|=Bit;
 if(Perfect)P.BeaconMastered|=Bit;
 P.BeaconClears[I]=NextCount;
 Release(P);
 return true;
}
#if defined(TEXT)
inline const TCHAR* Name(int Frame)
{
 return Frame==0?TEXT("Breaksong"):Frame==1?TEXT("Northglass"):Frame==2?TEXT("Twinflash"):TEXT("Unknown");
}
inline const TCHAR* ClassName(int Frame)
{
 return Frame==0?TEXT("Pump shotgun"):Frame==1?TEXT("Lever rifle"):TEXT("Burst pistol");
}
#endif
}
