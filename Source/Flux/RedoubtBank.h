#pragma once
#include "ArsenalBook.h"
#include "SummitRules.h"
#include "SoundingRules.h"
#include "VaultRules.h"

// A Redoubt ticket belongs to one solo Expedition profile. Only successful
// transactions touch the ledger. Live input, combat and disk writes are external.
namespace RedoubtBank
{
 constexpr int Start=5,ShortWaves=6,LongWaves=18,InitialScrap=36,RepairAmount=25;
 constexpr int MaxValue=2147483647, ScrapCap=999, HistoryLimit=100000000;
 constexpr bool Location(int Site){return Site>=0&&Site<3;}
 constexpr bool LengthOK(int Length){return Length==ShortWaves||Length==LongWaves;}
 constexpr bool Boss(int Wave){return Wave>=1&&Wave<=LongWaves&&Wave%6==0;}
 constexpr int MinValue(int A,int B){return A<B?A:B;}
 constexpr int MaxOf(int A,int B){return A>B?A:B;}
 constexpr int Bonus(bool Clean,bool Runner){return (Clean?4:0)+(Runner?6:0);}
 constexpr int Grant(int Wave,bool Clean,bool Runner){
  return Wave>=1&&Wave<=LongWaves?(Boss(Wave)?24:12)+Bonus(Clean,Runner):0;
 }
 struct FOffer { int Id[4]={-1,-1,-1,-1}; };
 struct FPass
 {
  int Seed=0,Serial=0,Site=-1,Length=0,Focus=-1,Wave=0;
  int Core=0,Scrap=0,Rank[3]{},Local[2]={-1,-1};
  template<class PType> bool Matches(const PType& P) const;
 };
 struct FPrize
 {
  int Id=-1,Grade=0,XP=0,Alloy=0,Scrap=0,Core=0,Wave=0;
  bool Final=false,Focused=false,Owned=false;
  int Before=0,First=0,Second=0,OldFirst=0,OldSecond=0,Extra=0;
 };
 template<class T> bool Allowed(const T& P){
  return P.JourneyId==1&&P.CampaignSeed>0&&P.Wave>=Start;
 }
 template<class T> bool AtDesk(const T& P){
  return Allowed(P)&&!P.ReadOnly()&&!P.PeakAt&&SummitRules::Junction(P);
 }
 template<class T> bool Eligible(const T& P,int Id){
  return P.JourneyId==1&&Id>=0&&Id<P.GunCount()&&P.CanFind(Id);
 }
 template<class T> int Next(const T& P,int Id,int Step){
  const int N=P.GunCount();
  if((Step!=1&&Step!=-1)||N<1)return -1;
  if(Id<0||Id>=N)Id=Step>0?N-1:0;
  for(int K=0;K<N;++K){
   Id+=Step;if(Id<0)Id=N-1;else if(Id==N)Id=0;
   if(Eligible(P,Id))return Id;
  }
  return -1;
 }
 template<class G> bool Specialty(const G& Gun,int Site){
  if(Site==0)return Gun.Pellets>1;
  if(Site==1)return Gun.Pellets==1&&Gun.Interval<=.135f;
  return Site==2&&Gun.Pellets==1&&Gun.Interval>.135f;
 }
 namespace Detail
 {
  // Two best local arms plus two distinct alternates. Owned and locked
  // entries never crowd out a better find. No player RNG consumption.
  struct FPick
  {
   int Id=-1,Priority=-1;
   unsigned Tie=0;
   bool Above(const FPick& Other) const {
    return Priority>Other.Priority||(Priority==Other.Priority&&Tie>Other.Tie);
   }
  };
  template<class T> FOffer Offers(const T& P,int Site,int Serial,int* Regional=nullptr){
   FOffer OffersOut;
   if(!Location(Site)||P.JourneyId!=1)return OffersOut;
   FPick Local[2],Wide[4];
   const unsigned Draw=Driftbound::Mix(unsigned(P.CampaignSeed)^(unsigned(Serial)*0xd2a97e05u)^unsigned(Site+1)*4523u);
   const int N=P.GunCount();
   // Fast ownership mask for all current entries. Future catalogs
   // beyond the local cache fall back to the profile's normal predicates.
   bool Known[Arsenal::End]{},HaveFamily[Arsenal::ModelCount]{};
   for(int Id:P.Owned)if(Id>=0&&Id<N){
    if(Id<Arsenal::End)Known[Id]=true;
    const int Family=P.Gun(Id).Model;
    if(Family>=0&&Family<Arsenal::ModelCount)HaveFamily[Family]=true;
   }
   auto Owned=[&](int Id){return Id>=0&&Id<N&&(Id<Arsenal::End?Known[Id]:P.Owned.Contains(Id));};
   if(Owned(P.Equipped))OffersOut.Id[3]=P.Equipped;
   for(int Id=0;Id<N;++Id){
    const auto& G=P.Gun(Id);
    const bool Have=Owned(Id);
    if(!Have&&(G.Unlock>P.Level||!Eligible(P,Id)))continue;
    const bool Discovery=G.Model>=0&&G.Model<Arsenal::ModelCount&&!HaveFamily[G.Model];
    FPick Pick{Id,int(!Have)*8+int(Discovery)*4+int(Id!=P.Equipped),Driftbound::Mix(Draw^unsigned(Id+1)*120127u)};
    if(Specialty(G,Site)){
     FPick Arm=Pick;
     for(auto& Other:Local)if(Arm.Above(Other)){const FPick Old=Other;Other=Arm;Arm=Old;}
    }
    for(auto& Other:Wide)if(Pick.Above(Other)){const FPick Old=Other;Other=Pick;Pick=Old;}
   }
   if(Regional){Regional[0]=Local[0].Id;Regional[1]=Local[1].Id;}
   OffersOut.Id[1]=Local[0].Id;
   OffersOut.Id[2]=Local[1].Id;
   // Prefer four separate entries. Do not advertise a nonlocal arm as local.
   for(int K=0;K<4;++K){
    if(OffersOut.Id[K]>=0&&!(K<3&&OffersOut.Id[K]==OffersOut.Id[3]))continue;
    for(const FPick& Item:Wide){
     if(Item.Id<0||Item.Id==OffersOut.Id[0]||Item.Id==OffersOut.Id[1]||
       Item.Id==OffersOut.Id[2]||Item.Id==OffersOut.Id[3])continue;
     OffersOut.Id[K]=Item.Id;break;
    }
    if(OffersOut.Id[K]<0)OffersOut.Id[K]=Wide[0].Id;
   }
   return OffersOut;
  }
 }
 template<class T> FOffer Choices(const T& P,int Site){
  return Detail::Offers(P,Site,P.RedoubtSerial>=0&&P.RedoubtSerial<MaxValue?P.RedoubtSerial+1:0);
 }
 constexpr bool Valid(const FPass& Pass){
  if(Pass.Seed<1||Pass.Serial<1||!Location(Pass.Site)||!LengthOK(Pass.Length)||
    Pass.Focus<0||Pass.Wave<1||Pass.Wave>Pass.Length||Pass.Core<1||Pass.Core>100||
    Pass.Scrap<0||Pass.Scrap>ScrapCap)return false;
  for(int Value:Pass.Rank)if(Value<0||Value>3)return false;
  return true;
 }
 constexpr int Cost(const FPass& Pass,int Item){
  if(!Valid(Pass)||Item<0||Item>3)return -1;
  if(Item==3)return Pass.Core<100?12:-1;
  const int Rank=Pass.Rank[Item];
  return Rank==0?30:Rank==1?45:Rank==2?65:-1;
 }
 constexpr bool CanEnd(const FPass& Pass){
  return Valid(Pass)&&Pass.Length==LongWaves&&(Pass.Wave==7||Pass.Wave==13);
 }
 template<class T> int Wins(const T& P,int Site){
  if(P.JourneyId!=1||!Location(Site)||!P.RedoubtMedals.IsValidIndex(Site))return 0;
  return MinValue(3*HistoryLimit,MaxOf(0,P.RedoubtMedals[Site]));
 }
 template<class T> int LongWins(const T& P,int Site){
  if(P.JourneyId!=1||!Location(Site)||!P.RedoubtMedals.IsValidIndex(Site+3))return 0;
  return MinValue(Wins(P,Site)/3,MaxOf(0,P.RedoubtMedals[Site+3]));
 }
 namespace Detail
 {
  // Versioned small record. Check the full ticket so a torn wallet never
  // becomes spendable. The independent monotone cursor rejects stale runs.
  enum ECell:int {Version,Seed,Serial,Site,Length,Focus,Wave,Core,Scrap,Turret,Snare,Decoy,Early,Late,Check,Cells};
  // Between two clears the only wallet mutation is a debit. A previous
  // shop state must not be accepted against a newer paid cursor.
  constexpr long long Stride=20LL*(ScrapCap+1);
  constexpr long long Cursor(int Run,int Cleared,int Wallet=0){
   return Stride*Run+Cleared*(ScrapCap+1LL)+(ScrapCap-Wallet);
  }
  template<class T> int Tag(const T& P){
   unsigned V=0x52454431u;
   for(int K=0;K<Check;++K)V=Driftbound::Mix(V^unsigned(P.RedoubtRun[K]));
   // A half-restored pre-boss wallet must also agree with the victory record.
   for(int Medal:P.RedoubtMedals)V=Driftbound::Mix(V^unsigned(Medal));
   return int(V&0x7fffffffu);
  }
  template<class T> void Write(T& P,const FPass& Pass){
   auto& R=P.RedoubtRun;
   R.SetNumZeroed(Cells);
   R[Version]=1;R[Seed]=Pass.Seed;R[Serial]=Pass.Serial;R[Site]=Pass.Site;
   R[Length]=Pass.Length;R[Focus]=Pass.Focus;R[Wave]=Pass.Wave;
   R[Core]=Pass.Core;R[Scrap]=Pass.Scrap;
   R[Turret]=Pass.Rank[0];R[Snare]=Pass.Rank[1];R[Decoy]=Pass.Rank[2];
   R[Early]=Pass.Local[0];R[Late]=Pass.Local[1];
   R[Check]=Tag(P);
   P.RedoubtThrough=Cursor(Pass.Serial,Pass.Wave-1,Pass.Scrap);
  }
  template<class T> void Close(T& P){
   P.RedoubtThrough=Cursor(P.RedoubtSerial,19);P.RedoubtRun.Reset();
  }
 }
 template<class T> FPass Read(const T& P){
  const auto& R=P.RedoubtRun;
  if(!Allowed(P)||P.RedoubtSerial<1||R.Num()!=Detail::Cells||P.RedoubtMedals.Num()!=6||
    R[Detail::Version]!=1||R[Detail::Check]!=Detail::Tag(P)||
    R[Detail::Seed]!=P.CampaignSeed||R[Detail::Serial]!=P.RedoubtSerial)return {};
  FPass A{R[Detail::Seed],R[Detail::Serial],R[Detail::Site],R[Detail::Length],
   R[Detail::Focus],R[Detail::Wave],R[Detail::Core],R[Detail::Scrap],
   {R[Detail::Turret],R[Detail::Snare],R[Detail::Decoy]},{R[Detail::Early],R[Detail::Late]}};
  if(!Valid(A)||P.RedoubtThrough!=Detail::Cursor(A.Serial,A.Wave-1,A.Scrap)||!Eligible(P,A.Focus))return {};
  for(int Id:A.Local){
   if(!Eligible(P,Id)||(Id!=A.Focus&&!Specialty(P.Gun(Id),A.Site)))return {};
  }
  return A;
 }
 template<class T> bool Held(const T& P){return Read(P).Wave>0;}
 template<class T> bool FPass::Matches(const T& P)const{
  const FPass Other=Read(P);
  return Wave>0&&Wave==Other.Wave&&Serial==Other.Serial&&Seed==Other.Seed&&
   Site==Other.Site&&Length==Other.Length&&Focus==Other.Focus&&Core==Other.Core&&
   Scrap==Other.Scrap&&Rank[0]==Other.Rank[0]&&Rank[1]==Other.Rank[1]&&Rank[2]==Other.Rank[2]&&
   Local[0]==Other.Local[0]&&Local[1]==Other.Local[1];
 }
 template<class T> void Repair(T& P){
  if(P.JourneyId!=1)return;
  P.RedoubtMedals.SetNumZeroed(6);
  for(int I=0;I<3;++I){
   P.RedoubtMedals[I]=Wins(P,I);P.RedoubtMedals[I+3]=LongWins(P,I);
  }
  // Never reopen from a stale record if the paid cursor is further ahead.
  if(P.RedoubtThrough<0||P.RedoubtThrough>Detail::Cursor(MaxValue,19))P.RedoubtThrough=0;
  P.RedoubtSerial=MaxOf(P.RedoubtSerial,int(P.RedoubtThrough/Detail::Stride));
  if(!Held(P)){
   P.RedoubtRun.Reset();
   P.RedoubtThrough=P.RedoubtSerial>0?Detail::Cursor(P.RedoubtSerial,19):0;
  }
 }
 namespace Detail
 {
  template<class T> bool Draft(const T& P,int Site,int Length,int Focus,FPass& Out){
   if(!AtDesk(P)||P.RedoubtRun.Num()!=0||P.RedoubtSerial<0||P.RedoubtSerial>=MaxValue||
     P.RedoubtThrough!=(P.RedoubtSerial?Detail::Cursor(P.RedoubtSerial,19):0)||
     !Location(Site)||!LengthOK(Length)||!Eligible(P,Focus))return false;
   FPass A{P.CampaignSeed,P.RedoubtSerial+1,Site,Length,Focus,1,100,InitialScrap};
   if(Length==LongWaves)Detail::Offers(P,Site,A.Serial,A.Local);
   for(int& Id:A.Local){
    if(Id<0)Id=Focus;
    if(!Eligible(P,Id)||!P.Rolls.IsValidIndex(Id)||!P.GunXP.IsValidIndex(Id))return false;
   }
   if(!P.Rolls.IsValidIndex(Focus)||!P.GunXP.IsValidIndex(Focus))return false;
   Out=A;return true;
  }
 }
 template<class T> bool Sign(T& P,int Site,int Length,int Focus,FPass& Out){
  FPass A;
  if(!Detail::Draft(P,Site,Length,Focus,A))return false;
  P.RedoubtMedals.SetNumZeroed(6);
  P.RedoubtSerial=A.Serial;
  Detail::Write(P,A);Out=A;
  return true;
 }
 template<class T> bool Buy(T& P,FPass& Pass,int Item){
  const int Price=Cost(Pass,Item);
  if(Price<0||Price>Pass.Scrap||!AtDesk(P)||!Pass.Matches(P))return false;
  FPass After=Pass;
  After.Scrap-=Price;
  if(Item==3)After.Core=MinValue(100,After.Core+RepairAmount);
  else ++After.Rank[Item];
  Detail::Write(P,After);Pass=After;
  return true;
 }
 template<class T> bool End(T& P,const FPass& Pass){
  if(!CanEnd(Pass)||!AtDesk(P)||!Pass.Matches(P))return false;
  Detail::Close(P);return true;
 }
 // Short contracts earn the regional grade. The long finale raises the
 // ceiling by one grade where available and fills both traits more quickly.
 constexpr int Ceiling(int Level){
  return Level>=900?11:Level>=750?10:Level>=500?9:Level>=300?8:
         Level>=180?7:Level>=90?6:Level>=60?5:4;
 }
 constexpr int GradeAt(int Level,int Unlock,int Wave,int Current){
  const int Limit=Ceiling(Level);
  const int Regional=Driftbound::Grade(Level,Unlock,0);
  const int NextQuality=Wave==18?Limit:MinValue(Limit,Regional+int(Wave==12));
  return MaxOf(Current,NextQuality);
 }
 constexpr int GunPay(int Wave,int Length){
  return Wave==18?720:Wave==12?360:Length==6?300:240;
 }
 constexpr int MetalPay(int Wave,int Length){
  return Wave==18?135:Wave==12?70:Length==6?55:45;
 }
 constexpr int Raise(int Old,int Grade,int Level,int Wave){
  const int Gain=Wave==18?4:Wave==12?2:1;
  return MaxOf(Old,MinValue(Sounding::Cap(Grade,Level),MaxOf(3+2*Grade,Old+Gain)));
 }
 namespace Detail
 {
  template<class T> FPrize Quote(const T& P,const FPass& Pass,int Wave){
   FPrize Out;
   const int Id=Wave==Pass.Length?Pass.Focus:Pass.Local[Wave==12?1:0];
   if(!P.Rolls.IsValidIndex(Id)||!P.GunXP.IsValidIndex(Id)||P.GunXP[Id]<0||
     P.Alloy<0||P.Level<1||P.Level>HistoryLimit)return Out;
   const auto& R=P.Rolls[Id];
   if(R.Quality<0||R.Quality>11||R.Primary<0||R.Primary>=8||R.Secondary<0||R.Secondary>=8||
     R.FirstValue<0||R.FirstValue>30||R.SecondValue<0||R.SecondValue>30||
     R.ItemLevel<0||R.ItemLevel>HistoryLimit)return Out;
   Out.Id=Id;Out.Wave=Wave;Out.Final=Wave==Pass.Length;
   Out.Focused=Id==Pass.Focus;Out.Owned=P.Owned.Contains(Id);
   Out.Before=R.Quality;Out.OldFirst=R.FirstValue;Out.OldSecond=R.SecondValue;
   Out.Grade=GradeAt(P.Level,P.Gun(Id).Unlock,Wave,R.Quality);
   Out.First=Raise(Out.OldFirst,Out.Grade,P.Level,Wave);
   Out.Second=Raise(Out.OldSecond,Out.Grade,P.Level,Wave);
   Out.XP=MinValue(MaxValue-P.GunXP[Id],GunPay(Wave,Pass.Length));
   Out.Alloy=MinValue(MaxValue-P.Alloy,MetalPay(Wave,Pass.Length));
   return Out;
  }
  template<class T> void Deposit(T& P,const FPass& Pass,const FPrize& Out){
   const int Id=Out.Id;
   auto& R=P.Rolls[Id];
   if(!Out.Owned)P.Owned.Add(Id);
   R.ItemLevel=MaxOf(P.Level,MinValue(HistoryLimit,R.ItemLevel+int(Out.Owned)));
   R.Quality=Out.Grade;
   // The first roll establishes identity. Existing affixes, alternate
   // selections, the pattern, favorites and refinement are never rerolled.
   if(!R.FirstValue&&!R.SecondValue){
    const unsigned Key=Driftbound::Mix(unsigned(Pass.Seed)^unsigned(Pass.Serial)*37013u^
      unsigned(Id)*911u^unsigned(Pass.Site+1)*65537u);
    R.Primary=int(Key%8u);
    R.Secondary=(R.Primary+1+int((Key>>8)%7u))%8;
   }else if(R.Primary==R.Secondary)R.Secondary=(R.Primary+1)%8;
   R.FirstValue=Out.First;R.SecondValue=Out.Second;
   P.GunXP[Id]+=Out.XP;P.GrantAlloy(Out.Alloy);
   P.Findings.Push({Id,P.Wave,VaultTrail::ESource::Redoubt,!Out.Owned,false,
     Out.Before,Out.Grade,Out.OldFirst,Out.OldSecond,Out.First,Out.Second,
     R.Primary,R.EffectiveSecondary(),Out.XP,Out.Alloy,0});
   P.RedoubtMedals[Pass.Site]=MinValue(3*HistoryLimit,Wins(P,Pass.Site)+1);
   if(Out.Wave==18)P.RedoubtMedals[Pass.Site+3]=MinValue(HistoryLimit,LongWins(P,Pass.Site)+1);
  }
 }
 // Pre-sign reward panel. A quote uses current personal stats, with no
 // speculative compounding if the selected gun is also a local drop.
 template<class T> FPrize Forecast(const T& P,int Site,int Length,int Focus,int BossWave){
  FPass Draft;
  if(!Boss(BossWave)||BossWave>Length||!Detail::Draft(P,Site,Length,Focus,Draft))return {};
  return Detail::Quote(P,Draft,BossWave);
 }
 template<class T> FPrize Preview(const T& P,const FPass& Pass){
  return Pass.Matches(P)?Detail::Quote(P,Pass,((Pass.Wave+5)/6)*6):FPrize{};
 }
 template<class T> bool Bank(T& P,const FPass& Pass,int RemainingCore,bool Runner,FPrize& Out){
  Out={};
  if(!AtDesk(P)||!Pass.Matches(P)||RemainingCore<1||RemainingCore>Pass.Core||
    P.RedoubtMedals.Num()!=6)return false;
  FPrize Price;
  if(Boss(Pass.Wave)){
   Price=Detail::Quote(P,Pass,Pass.Wave);
   if(Price.Id<0)return false;
  }
  Price.Wave=Pass.Wave;Price.Core=RemainingCore;
  Price.Scrap=MinValue(ScrapCap-Pass.Scrap,Grant(Pass.Wave,RemainingCore==Pass.Core,Runner));
  Price.Extra=MaxOf(0,Price.Scrap-Grant(Pass.Wave,false,false));
  // All rejections occur above. Store exactly once after returning success.
  if(Price.Id>=0)Detail::Deposit(P,Pass,Price);
  if(Price.Final)Detail::Close(P);
  else{
   FPass NextWave=Pass;
   ++NextWave.Wave;NextWave.Core=RemainingCore;NextWave.Scrap+=Price.Scrap;
   Detail::Write(P,NextWave);
  }
  Out=Price;return true;
 }
}
