#pragma once
#include "PetLaurel.h"
#include <cmath>

// Shared design-space targets. FluxTitle::FPointer and the pet HUD use the
// same centred 1280 by 720 rectangle at every aspect ratio.
namespace PetPairsUI
{
 struct FBox
 {
  float X,Y,W,H;
  template<class T> bool Over(const T& Pointer)const{return Pointer.Over(X,Y,W,H);}
  template<class T> bool Hit(const T& Pointer)const{return Pointer.Hit(X,Y,W,H);}
 };
 constexpr FBox Shortcut{796,18,438,59};
 constexpr FBox Card(int I){return {46+400.f*I,97,388,132};}
 constexpr FBox Apply{641,644,329,54},Cancel{982,644,252,54};

 // One action per release, including controller/keyboard combinations.
 // Mouse selection, navigation and application are separate actions.
 struct FPress
 {
  float X=0,Y=0;
  bool Left=false,Right=false,Confirm=false,Back=false,Busy=false,Held=false;
  int Pick=-1;
 };
 enum class EAction { Stay,Select,Fit,Cancel };
 inline EAction Read(const FPress& P,bool& Ready,int& Pair){
  if(P.Back){Ready=false;return EAction::Cancel;}
  const bool Valid=std::isfinite(P.X)&&std::isfinite(P.Y);
  const bool Rest=Valid&&std::abs(P.X)<.31f&&std::abs(P.Y)<.31f;
  const bool Point=PetLaurel::Choice(P.Pick);
  const bool Command=P.Left||P.Right||Point||P.Confirm;
  if(!Ready){
   Ready=Rest&&!P.Busy&&!Command&&!P.Held;
   return EAction::Stay;
  }
  if(!Valid||P.Busy||!PetLaurel::Choice(Pair)){
   Ready=false;return EAction::Stay;
  }
  const bool Tilt=std::abs(P.X)>.65f&&std::abs(P.X)>std::abs(P.Y)+.12f;
  if(!Command&&!Tilt)return EAction::Stay;
  Ready=false;
  if(Command&&!Rest)return EAction::Stay;
  if(int(P.Left)+int(P.Right)+int(Point)+int(P.Confirm)+int(Tilt)!=1)return EAction::Stay;
  if(P.Confirm)return EAction::Fit;
  Pair=Point?P.Pick:(Pair+(P.Right||(Tilt&&P.X>0.f)?1:2))%3;
  return EAction::Select;
 }

 // A preview can be applied to the exact profile, companion and learned
 // branches it was prepared from. Switching a journey invalidates it.
 struct FSnapshot
 {
  int Seed=0,Journey=0,Pet=0,Active=0,Bond=0,Code=0,Medals=0;
  bool Protected=false;
  template<class T> static FSnapshot Read(const T& P,int Id){
   return {P.CampaignSeed,P.JourneyId,Id,P.PetSlot,FieldPet::Level(FieldPet::XP(P,Id)),
    FieldPet::Code(P,Id),PetLaurel::Medals(P,Id),P.ReadOnly()};
  }
  template<class T> bool Same(const T& P,int Id)const{
   const auto Now=Read(P,Id);
   return FieldPet::Valid(Id)&&Id==Pet&&Seed==Now.Seed&&Journey==Now.Journey&&Active==Now.Active&&
     Bond==Now.Bond&&Code==Now.Code&&Medals==Now.Medals&&Protected==Now.Protected;
  }
  bool Legal(int Pair,int Plan)const{
   return !Protected&&FieldPet::Valid(Pet)&&PetLaurel::Choice(Pair)&&Plan!=Code&&
    FieldPet::Spent(Plan)==Bond&&FieldPet::Canon(Plan,Bond)==Plan&&PetLaurel::Plan(Pet,Pair,Bond)==Plan;
  }
 };
}
