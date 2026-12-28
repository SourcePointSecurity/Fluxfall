#pragma once
#include <cmath>

// No clocks, RNG, actor references or file IO in the collection ledger.
namespace Filigree
{
 enum ESet:int { Quay,Kiln,Loom,Choir,Reef,Gale,Sets };
 constexpr int Slots=4, Pieces=Sets*Slots, Full=(1<<Pieces)-1;
 constexpr bool Valid(int Id){return Id>=0&&Id<Pieces;}
 constexpr int Group(int Id){return Valid(Id)?Id/Slots:-1;}
 constexpr int Socket(int Id){return Valid(Id)?Id%Slots:-1;}
 constexpr int Bit(int Id){return Valid(Id)?1<<Id:0;}
 constexpr bool Has(int Bag,int Id){return Bag>=0&&(Bag&Bit(Id))!=0;}
 constexpr int Size(int Bag){
  int N=0;
  if(Bag>0)for(int V=Bag&Full;V;V&=V-1)++N;
  return N;
 }
 // Four 3-bit fields, each with zero meaning empty. A missing field from a
 // legacy profile must never implicitly equip a set.
 constexpr int At(int Code,int Slot){
  if(Code<0||Code>=4096||Slot<0||Slot>=Slots)return -1;
  const int Set=((Code>>(Slot*3))&7)-1;
  return Set<0||Set>=Sets?-1:Set*Slots+Slot;
 }
 constexpr int Put(int Code,int Slot,int Id){
  if(Slot<0||Slot>=Slots||Code<0||Code>=4096||(Id!=-1&&Socket(Id)!=Slot))return Code;
  return (Code&~(7<<(Slot*3)))|((Group(Id)+1)<<(Slot*3));
 }
 constexpr int Restore(int Code,int Bag){
  int Clean=0;
  for(int Slot=0;Slot<Slots;++Slot){
   const int Id=At(Code,Slot);
   if(Has(Bag,Id))Clean=Put(Clean,Slot,Id);
  }
  return Clean;
 }
 constexpr int Toggle(int Code,int Id){
  const int Slot=Socket(Id);
  return Valid(Id)?Put(Code,Slot,At(Code,Slot)==Id?-1:Id):Code;
 }
 constexpr int Count(int Code,int Set){
  int N=0;
  if(Set>=0&&Set<Sets)for(int I=0;I<Slots;++I)N+=int(Group(At(Code,I))==Set);
  return N;
 }
 constexpr int Tier(int Code,int Set){
  const int N=Count(Code,Set);
  return N==4?4:N>=2?2:0;
 }
 constexpr int Pin(int Bag,int Id){
  if(Valid(Id))for(int I=0;I<Slots;++I){
   const int Offset=Group(Id)*Slots+(Socket(Id)+I)%Slots;
   if(!Has(Bag,Offset))return Offset;
  }
  return -1;
 }
 // The first two awards match and the next two fit the unused sockets.
 // A focused piece takes priority, then the missing parts of that same set.
 constexpr int Next(int Bag,int Focus,int Seed){
  const int Target=Pin(Bag,Focus);
  if(Target>=0)return Target;
  const int First=int((unsigned(Seed)*0x9e3779b9u>>8)%Sets);
  for(int N=0;N<Pieces;N++){
   const int Set=(First+N/2)%Sets;
   const int Slot=2*(((N/2)&1)^(N/(Sets*2)))+N%2;
   const int Id=Set*Slots+Slot;
   if(!Has(Bag,Id))return Id;
  }
  return -1;
 }
 constexpr int Keeps(int Sector,int Paid){
  if(Sector<1)return 0;
  const int Won=Sector-1,Rooms=Won%4,Past=Won/4;
  if(Past>=12)return Pieces;
  // The final fight pays the hall before Advance increments the sector.
  // Preserve the earlier claims during that window, but never grant early.
  const int PaidKeeps=Paid>0&&Paid<=Past+1?(Paid>Past?Past:Paid):0;
  const int N=2*Past+int(Rooms>=1)+int(Rooms>=3)+PaidKeeps;
  return N>Pieces?Pieces:N;
 }
 template<class T> int Receipts(const T& P){
  if(P.JourneyId!=1||P.Wave<1||P.CampaignSeed<=0)return 0;
  int N=Keeps(P.Wave,P.TrekPaid);
  auto Include=[&](const auto& Ledger,int Limit){
   for(int I=0;I<Limit&&N<Pieces;++I)if(Ledger.IsValidIndex(I)&&Ledger[I]>0)
    N+=Ledger[I]>=Pieces-N?Pieces-N:Ledger[I];
  };
  Include(P.DungeonReceipts,3);
  Include(P.PeakWins,3);
  Include(P.BeaconClears,3);
  Include(P.EstuaryWins,3);
  Include(P.OperaWins,6);
  // Passages is optional. The owner increments its destination first, then
  // calls Settle with the desired item before Store. No second claim flag.
  if constexpr(requires{P.PassageWins.IsValidIndex(0);})Include(P.PassageWins,3);
  return N;
 }
 template<class T> int Kit(const T& P){
  if(P.JourneyId!=1||!P.InlayFits.IsValidIndex(P.Hero))return 0;
  return Restore(P.InlayFits[P.Hero],P.InlayBag);
 }
 // Reconcile only proven milestones. In particular, first launch on an
 // existing Expedition, reloading the same sector and a death all take
 // this identical path. No additional per-run claim counter is required.
 template<class T> int Repair(T& P,int Pilots,int FirstAward=-1){
  if(P.JourneyId!=1||P.Wave<1||P.CampaignSeed<=0)return 0;
  const int Budget=Receipts(P);
  int Bag=P.InlayBag>0?P.InlayBag&Full:0;
  for(int I=Pieces-1;I>=0&&Size(Bag)>Budget;--I)Bag&=~Bit(I);
  P.InlayFits.SetNumZeroed(Pilots);
  for(int I=0;I<Pilots;I++)P.InlayFits[I]=Restore(P.InlayFits[I],Bag);
  int Last=Has(Bag,P.InlayRecent)?P.InlayRecent:-1;
  int Goal=Pin(Bag,P.InlayPin);
  const int Gain=Budget-Size(Bag);
  for(int I=0;I<Gain;I++){
   // A receipt owner may direct exactly one paid find to a missing
   // piece. An invalid or duplicate override follows the player's pin.
   Last=!I&&Valid(FirstAward)&&!Has(Bag,FirstAward)?FirstAward:Next(Bag,Goal,P.CampaignSeed);
   Bag|=Bit(Last);
   Goal=Pin(Bag,Goal);
  }
  P.InlayBag=Bag;P.InlayPin=Goal;P.InlayRecent=Last;
  return Gain;
 }
 struct FChange
 {
  int Pilot=-1,Before=-1,After=-1;
  template<class T> bool ValidFor(const T& P)const{
   return Pilot>=0&&P.Hero==Pilot&&P.JourneyId==1&&P.InlayFits.IsValidIndex(Pilot)&&
    Before>=0&&Before!=After&&Restore(Before,P.InlayBag)==Before&&Kit(P)==After;
  }
  template<class T> bool Set(T& P,int Id){
   if(P.JourneyId!=1||!P.InlayFits.IsValidIndex(P.Hero)||!Has(P.InlayBag,Id))return false;
   Pilot=P.Hero;Before=Kit(P);After=Toggle(Before,Id);P.InlayFits[Pilot]=After;
   return true;
  }
  template<class T> bool Undo(T& P){
   if(!ValidFor(P))return false;
   const int N=After;After=Before;Before=N;
   P.InlayFits[Pilot]=After;
   return true;
  }
 };
 struct FTrigger
 {
  bool Ready=false;
  bool Rising(float LT,bool Press,bool Available){
   if(!Available||!std::isfinite(LT)){Ready=false;return false;}
   if(!Press&&LT<.18f)Ready=true;
   if(!Press&&LT<.57f)return false;
   const bool Fire=Ready;Ready=false;return Fire;
  }
 };
 struct FPointer
 {
  int AtId=0;
  bool Neutral=false,Centered=false;
  void Fence(){Neutral=Centered=false;}
  void Start(int Id){AtId=Valid(Id)?Id:0;Fence();}
  bool Move(int X,int Y,float AX,float AY){
   const float A=std::abs(AX),B=std::abs(AY);
   if(!std::isfinite(A)||!std::isfinite(B))Centered=false;
   if(A<.34f&&B<.34f)Centered=true;
   if(!X&&!Y&&Centered&&(A>.71f||B>.71f)){
    Centered=false;
    if(std::abs(A-B)<.1f)return true;
    if(A>B)X=AX>0?1:-1;else Y=AY<0?1:-1;
   }
   if(!X&&!Y)return false;
   Centered=false;
   if(X&&Y)return true;
   const int S=(Group(AtId)+(Y>0?1:Y<0?-1:0)+Sets)%Sets;
   const int K=(Socket(AtId)+(X>0?1:X<0?-1:0)+Slots)%Slots;
   AtId=S*Slots+K;
   return true;
  }
 };
}
