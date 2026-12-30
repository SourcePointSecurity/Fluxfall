#pragma once
#include "SpellVerseRules.h"
#include "SpellEvolutionDesk.h"

namespace FluxVerses
{
 using FBox=SpellEvo::FRect;
 inline constexpr FBox Entry{842,585,381,29};
 constexpr FBox Row(int I){return {55,164.f+132.f*I,467,121};}
 inline constexpr FBox Apply{55,619,467,52},Close{917,619,306,52};
 inline constexpr FBox Compare{987,95,236,45};
 struct FDesk {
  SpellEvo::FLatch Stick;
  int Id=-1,MK=0,Base=0,Look=0;
  bool Locked=false,Neutral=false,PadReady=false,ShowMaster=false;
  constexpr bool Open()const{return School(Id);}
  constexpr bool Future()const{return Need(Look)>MK;}
  constexpr bool Projected()const{return Open()&&ShowMaster&&Look&&MK<Master;}
  constexpr bool CompareRanks(){
   if(!Open()||!Look||MK>=Master)return false;
   ShowMaster=!ShowMaster;return true;
  }
  constexpr bool CanApply()const{return Open()&&!Locked&&!Projected()&&Base!=Look&&Allowed(Look,MK);}
  constexpr int PreviewMK()const{return Projected()?Master:Max(MK,Need(Look));}
  constexpr void Show(int Which,int Level,int Choice,bool ReadOnly){
   *this=FDesk{};
   if(!School(Which)||Level<=0||!Allowed(Choice,Level))return;
   Id=Which;MK=Level;Base=Choice;Look=Choice?Choice:1;Locked=ReadOnly;
  }
  constexpr bool Select(int Choice){
   if(!Open()||!Valid(Choice)||Choice==Look)return false;
   Look=Choice;if(!Look)ShowMaster=false;return true;
  }
  constexpr bool Move(int By){return Select((Look+Kinds+By%Kinds)%Kinds);}
  constexpr bool Commit(){
   if(!CanApply())return false;
   Base=Look;return true;
  }
 };
}
