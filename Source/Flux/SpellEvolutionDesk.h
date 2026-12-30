#pragma once
#include "SpellEvolutionRules.h"

namespace SpellEvo
{
 struct FRect
 {
  float X,Y,W,H;
  constexpr bool Has(float PX,float PY)const{return PX>=X&&PY>=Y&&PX<X+W&&PY<Y+H;}
  template<class T>bool Hit(const T& Pointer)const{return Pointer.Hit(X,Y,W,H);}
  template<class T>bool Hot(const T& Pointer)const{return Pointer.Over(X,Y,W,H);}
 };
 inline constexpr FRect Entry{473,179,268,34};
 constexpr FRect Tab(int I){return {55+147.f*I,92,141,55};}
 constexpr FRect Tile(int I){return {55.f+327*(I%2),188.f+143*(I/2),314,107};}
 inline constexpr FRect Learn{55,619,210,52},Undo{278,619,205,52},Apply{497,619,220,52};
 inline constexpr FRect Reset{732,619,241,52},Exit{986,619,237,52};
 inline constexpr FRect Lose{332,376,298,55},Stay{651,376,304,55};
 inline constexpr int Back=-1,NoPrompt=-2;
 constexpr int Wrap(int Id,int Delta){return ((Id+Delta)%Schools+Schools)%Schools;}
 constexpr int Neighbor(int N,int X,int Y){
  if(!Node(N))return 0;
  return ((N/2+Rows+Y)%Rows)*2+(N%2+Sides+X)%Sides;
 }
 struct FLatch
 {
  bool Center=false;
  constexpr int Read(double X,double Y,bool Suppressed){
   if(Suppressed){Center=false;return 0;}
   const double AX=X<0?-X:X,AY=Y<0?-Y:Y;
   if(AX<.27&&AY<.27)Center=true;
   if(!Center||(AX<.76&&AY<.76))return 0;
   Center=false;
   if(AY>AX)return Y<0?-2:2;
   if(AX>AY)return X<0?-1:1;
   return 0;
  }
 };
 struct FDraft
 {
  int Id=-1,MK=0,Base=0,Code=0,Focus=0,Leaving=NoPrompt;
  bool Locked=false,Neutral=false,PadReady=false;
  FLatch Move;
  constexpr bool Open()const{return Valid(Id);}
  constexpr bool Dirty()const{return Open()&&Code!=Base;}
  constexpr bool Confirm()const{return Leaving!=NoPrompt;}
  constexpr bool CanEdit()const{return Open()&&!Locked&&!Confirm()&&Node(Focus)&&Legal(Code,MK);}
  constexpr int Left()const{return Budget(MK)-Spent(Code);}
  constexpr void Show(int School,int Power,int Current,bool ReadOnly){
   *this=FDraft{};
   if(!Valid(School)||!Legal(Current,Power))return;
   Id=School;MK=Power;Base=Code=Current;Locked=ReadOnly;
   Focus=Side(Current,0)==1?1:0;
  }
  constexpr bool Request(int Destination){
   if(!Open()||Confirm()||Destination==Id||(!Valid(Destination)&&Destination!=Back))return false;
   if(!Dirty())return true;
   Leaving=Destination;Neutral=false;Move={};return false;
  }
  constexpr void Cancel(){Leaving=NoPrompt;Neutral=false;Move={};}
  constexpr bool Change(int Proposed){
   if(!CanEdit()||!Legal(Proposed,MK)||Code==Proposed)return false;
   Code=Proposed;return true;
  }
  constexpr int Preview()const{
   // A player out of points should see the stats of the active rank.
   if(Pick(Code,Focus)&&(!Left()||!CanEdit()))return Code;
   return Illustrate(Code,Focus);
  }
 };
}
