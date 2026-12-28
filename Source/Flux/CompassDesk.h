#pragma once
#include "DepartRules.h"
#include "RedoubtBank.h"
#include "PassageBook.h"

// Read the actual ledgers once on entry, never on the HUD render loop.
// A suggestion identifies an option, not just the card it lives on.
namespace CompassDesk
{
 struct FMap
 {
  int Suggested=0,Option=0;
  bool PointsTo(int Card,int Slot,bool Locked) const{
   return !Locked&&Suggested==Card&&Option==Slot;
  }
 };
 struct FGear
 {
  int Room=0,Target=-1,Missing=0;
  int Wave=0,Length=0,Gun=-1;
  bool PartsOpen=false,DefenseOpen=false;
 };
 template<class Profile> FGear Read(const Profile& P){
  FGear G;
  G.PartsOpen=PassageBook::Eligible(P);
  G.DefenseOpen=RedoubtBank::Allowed(P);
  const int Bag=PassageBook::Bag(P);
  for(int I=0;I<PassageBook::Jewels;++I)G.Missing+=!PassageBook::Known(Bag,I);
  if(G.PartsOpen){
   const auto Saved=PassageBook::Read(P);
   G.Room=Saved.Room;
   if(G.Room){
    G.Target=Saved.Target;
    // The originally requested piece may since have dropped on another trip.
    if(!PassageBook::Unique(G.Target)||PassageBook::Known(Bag,G.Target))
     G.Target=PassageBook::Default(Bag,PassageBook::Pin(P),PassageBook::Kind(Saved.Venue),P.CampaignSeed);
   }
  }
  if(G.DefenseOpen){
   const auto Hold=RedoubtBank::Read(P);
   G.Wave=Hold.Wave;G.Length=Hold.Length;G.Gun=Hold.Focus;
  }
  return G;
 }
}
