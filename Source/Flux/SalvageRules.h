#pragma once
#include "KilnGrowth.h"
// Unreal-independent selection and settlement policy. No runtime RNG calls.
// IDs, model indices and unlock gates come from the live roster.
namespace FluxRequests
{
 struct FCandidate
 {
  int Model,Unlock,Rank;
  bool Owned,Favorite;
 };
 struct FDeck { int Ids[3]={-1,-1,-1}; };
 inline unsigned Key(unsigned Seed,int Wave,int Id)
 {
  unsigned X=Seed^(unsigned(Wave)*0x45d9f3bu)^(unsigned(Id+1)*0x9e3779b9u);
  X^=X>>16; X*=0x7feb352du; X^=X>>15; X*=0x846ca68bu;return X^(X>>16);
 }
 template<class List> bool Represented(const List& Rows,int Model)
 {
  for(const auto& R:Rows)if(R.Model==Model&&R.Owned)return true;
  return false;
 }
 template<class List> int Introduction(const List& Rows,int Level)
 {
  constexpr int First[]={128,129,130,131,152,153,154,155};
  for(int Id:First)if(Rows[Id].Unlock<=Level&&!Represented(Rows,Rows[Id].Model))return Id;
  return -1;
 }
 template<class List> FDeck Deal(const List& Rows,int Count,int Level,int Sector,unsigned Seed,int Equipped)
 {
  FDeck Deck;
  // Only two fresh frames exist at LV 1. Always allow a third, future
  // reservation instead of implying a starter gun can drop before its gate.
  if(Level==1)return {{2,3,4}};
  const int Starter=Introduction(Rows,Level);
  for(int Slot=0;Slot<3;++Slot){
   int Best=-1,BestPriority=-1;
   unsigned BestRoll=0;
   for(int Id=0;Id<Count;++Id){
    const auto& R=Rows[Id];
    if(!R.Owned&&R.Unlock>Level)continue;
    bool Same=false;
    for(int Prev=0;Prev<Slot;++Prev)if(Rows[Deck.Ids[Prev]].Model==R.Model)Same=true;
    if(Same)continue;
    // Discovery first, then a second independent style and finally one
    // investment route. A full collection gets equipped, favorite, wildcard.
    int Priority=0;
    if(!R.Owned){
     Priority=Id==Starter?60:Represented(Rows,R.Model)?70:90;
     // Highlight one new Kiln firing style in the discovery column.
     // A choice remains optional and has no effect on the paid receipt.
     if(Slot==0&&Priority==90&&KilnGrowth::Gun(Id))Priority=95;
     // The second card can highlight a new Glassworks style without
     // replacing a compulsory introduction or altering investment rolls.
     if(Slot<=1&&Priority==90&&Glassworks::Gun(Id))Priority=Slot==0?94:96;
     // Offer at most one unrepresented elemental style before returning
     // the final card to a familiar weapon for focused upgrades.
     if(Slot==2)Priority=Priority==90&&StarKit::Gun(Id)?52:10;
    }else{
     Priority=Slot==2?30:15;
     if(Slot==0&&Id==Equipped)Priority=55;
     if(Slot==1&&R.Favorite)Priority=50;
     if(Slot==2&&Deck.Ids[0]!=Equipped&&R.Favorite)Priority=45;
     if(Slot==2&&Id==Equipped)Priority=47;
     // Keep the third card fresh even for a heavily pinned collection.
     if(Slot==1&&!R.Favorite&&R.Rank>1)Priority=25;
    }
    const unsigned Roll=Key(Seed^(unsigned(Slot)*0xd1b54a35u),Sector,Id);
    if(Priority>BestPriority||(Priority==BestPriority&&Roll>BestRoll)){
     Best=Id;BestPriority=Priority;BestRoll=Roll;
    }
   }
   if(Best<0)return FDeck{};
   Deck.Ids[Slot]=Best;
  }
  return Deck;
 }
 enum class EGate { Ready,Inactive,Paid,Locked,Introduction,LastDiscovery,FirstDiscovery,Focus };
 struct FAttempt
 {
  bool Active,Used,Owned,StockNew;
  int Level,Unlock,Target,Guaranteed,Missing,OwnedCount,Focus,FocusProgress;
 };
 inline EGate Gate(const FAttempt& A)
 {
  if(!A.Active||A.Target<0)return EGate::Inactive;
  if(A.Used)return EGate::Paid;
  if(!A.Owned&&A.Level<A.Unlock)return EGate::Locked;
  if(A.Guaranteed>=0&&A.Guaranteed!=A.Target)return EGate::Introduction;
  // Missing is the eligible new-item pool before a guaranteed introduction.
  if(A.Missing==1&&A.Owned)return EGate::LastDiscovery;
  if(A.Missing>0&&A.OwnedCount==2&&A.Owned)return EGate::FirstDiscovery;
  // Never convert a guaranteed focused duplicate to another gun, nor force
  // a different duplicate where the forge's third-find rule must fire.
  if(A.Focus>=0&&A.FocusProgress>=2&&A.Focus!=A.Target&&(A.Owned||!A.StockNew))return EGate::Focus;
  return EGate::Ready;
 }
 inline int Floor(int Unlock)
 {
  return Unlock>=650?9:Unlock>=420?8:Unlock>=280?7:Unlock>=200?6:Unlock>=130?5:Unlock>=58?4:Unlock>=30?3:2;
 }
}
