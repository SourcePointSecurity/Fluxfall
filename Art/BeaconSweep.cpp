// The Last Signal receipt and checkpoint sweep. Compile C++20 with Source/Flux on the include path.
#include "BeaconBook.h"
#include <cassert>
#include <cstdio>
#include <array>
#include <algorithm>

using namespace BeaconBook;
struct FTrack
{
 int Value[3]{};
 int Size=3;
 void SetNumZeroed(int N){assert(N==3);for(int I=Size;I<N;++I)Value[I]=0;Size=N;}
 bool IsValidIndex(int I)const{return I>=0&&I<Size;}
 int& operator[](int I){assert(IsValidIndex(I));return Value[I];}
 int operator[](int I)const{assert(IsValidIndex(I));return Value[I];}
};
struct FItems
{
 int Masked=0;
 bool Contains(int Gun)const{return (Masked&Flag(FrameFor(Gun)))!=0;}
 void Add(int Gun){Masked|=Flag(FrameFor(Gun));}
};
struct FCatalog
{
 int Size=448;
 bool IsValidIndex(int I)const{return I>=0&&I<Size;}
};
struct FProfile
{
 int JourneyId=1,Wave=5,CampaignSeed=7;
 FItems Owned;
 FTrack BeaconClears;
 FCatalog GunXP,Rolls;
 int BeaconIssued=0,BeaconActive=0,BeaconMastered=0;
 int BeaconPick=0,BeaconRisk=0,BeaconStep=0,BeaconSecrets=0,BeaconEpoch=0;
};
int main()
{
 FTicket Ticket;
 FReceipt Reward;
 FProfile Base;
 for(int Mode=-1;Mode<4;++Mode)for(int Sector=0;Sector<=12;++Sector)
 for(int K=-1;K<=3;++K)
 {
  auto P=Base;P.JourneyId=Mode;P.Wave=Sector;
  assert(Reserve(P,K,0,Ticket)==(Mode==1&&Sector>=5&&K>=0&&K<3));
 }
 assert(!Reserve(Base,0,1,Ticket));
 int Paid=0,Refused=0,Resumed=0,Found=0,Lowered=0;
 for(int Key=0;Key<3;++Key)
 for(int Prior=0;Prior<9;++Prior)
 for(int Equip=0;Equip<2;++Equip)
 for(int Owned=0;Owned<2;++Owned)
 for(int Challenge=0;Challenge<3;++Challenge)
 for(int Flags=0;Flags<8;++Flags)
 for(int Stay=0;Stay<4;++Stay)
 {
  auto P=Base;
  if(Owned)P.Owned.Add(Id(Key));
  if(Prior)
  {
   P.BeaconClears[Key]=Prior;
   P.Owned.Add(Id(Key));
   P.BeaconIssued=Flag(Key);
   P.BeaconActive=Equip?Flag(Key):0;
  }
  Repair(P);
  const bool Held=P.Owned.Contains(Id(Key));
  const int Risk=Challenge&&Prior?1:0;
  assert(Reserve(P,Key,Risk,Ticket));
  const auto Wrong=Ticket;
  assert(!Reserve(P,(Key+1)%3,Risk,Ticket));
  for(int I=0;I<=3;++I)
  {
   if(Stay==I){
    FProfile Restored=P;
    Repair(Restored);
    FTicket Restore;
    const int NewRisk=Challenge==2?0:Risk;
    assert(Reserve(Restored,Key,NewRisk,Restore)&&Restore.Stage==I);
    if(NewRisk!=Risk){assert(!Ticket.Match(Restored));++Lowered;}
    assert(Restored.BeaconSecrets==P.BeaconSecrets);
    P=Restored;Ticket=Restore;
    ++Resumed;
   }
   assert(Ticket.Stage==I);
   if(I>=3)break;
   assert(!Settle(P,Ticket,Reward));++Refused;
   if(I<2)assert(!Collect(P,Ticket,I+1));
   if(Flags&Flag(I)){
    assert(Collect(P,Ticket,I));assert(!Collect(P,Ticket,I));++Found;
   }
   assert(Advance(P,Ticket));
  }
  assert(!Wrong.Match(P)&&!Advance(P,Ticket));
  for(int Damage=0;Damage<7;++Damage){
   FProfile Test=P;
   switch(Damage){
   case 0:Test.BeaconEpoch+=1;break;
   case 1:Test.JourneyId=2;break;
   case 2:Test.CampaignSeed+=1;break;
   case 3:Test.BeaconSecrets=8;break;
   case 4:Test.GunXP.Size=Id(Key);break;
   case 5:Test.Rolls.Size=Id(Key);break;
   case 6:Test.BeaconStep=0;break;
   }
   assert(!Settle(Test,Ticket,Reward));++Refused;
   assert(Test.BeaconClears[Key]==Prior);
  }
  assert(Settle(P,Ticket,Reward));++Paid;
  const bool Best=Flags==7||Ticket.Risk;
  assert(Reward.Gun==Id(Key)&&Reward.NewFrame==!Prior&&Reward.Owned==Held);
  assert(Reward.Grade==StepFloor(Prior+1,Best));
  assert(Reward.Perfected==Best&&Reward.Windows==Bits(Flags));
  P.Owned.Add(Reward.Gun);
  assert(!Settle(P,Ticket,Reward));++Refused;
  Repair(P);
  assert(!ValidTrip(P)&&Has(P,Key)&&Mastered(P,Key)==Best);
  assert(Worn(P,Id(Key))==(!Prior||Equip));
  FTicket Other;
  assert(Reserve(P,Key,0,Other)&&Other.Epoch!=Ticket.Epoch&&!Ticket.Match(P));
  assert(Other.Stage==0&&!P.BeaconSecrets);
 }
 FProfile Bad;
 Bad.BeaconActive=Bad.BeaconIssued=Bad.BeaconMastered=-1;
 Bad.BeaconClears[0]=1;Bad.Owned.Add(415);Bad.BeaconEpoch=-3;Bad.BeaconPick=3;
 Repair(Bad);
 assert(!Bad.BeaconIssued&&!Bad.BeaconActive&&!Bad.BeaconMastered&&!Bad.BeaconPick&&!Bad.BeaconEpoch);
 std::printf("Beacon receipts PASS awards=%d refused=%d restored=%d discoveries=%d reroutes=%d\n",Paid,Refused,Resumed,Found,Lowered);
}