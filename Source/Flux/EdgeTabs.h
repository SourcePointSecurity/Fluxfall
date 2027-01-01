#pragma once
#include "EdgeLaw.h"

// The same twelve cells are used by weapons, skills and techniques.
// Page switches preserve the column. A turn at either edge crosses banks.
namespace EdgeTabs
{
 constexpr int Columns=12,Pages=(EdgeLaw::Families+Columns-1)/Columns;
 constexpr int X=48,Top=96,Pitch=99,Width=94,Height=43;
 constexpr int FlipX=852,FlipY=30,FlipW=209,FlipH=42;
 constexpr bool Valid(int Kind){return Kind>=0&&Kind<EdgeLaw::Families;}
 constexpr int Page(int Kind){return Valid(Kind)?Kind/Columns:0;}
 constexpr int Slot(int Kind,int I){const int K=Page(Kind)*Columns+I;return I>=0&&I<Columns&&Valid(K)?K:-1;}
 constexpr int Jump(int Kind,int Direction,int Flip){
  if(!Valid(Kind))return 0;
  if(Flip){
   // Keep the column. Skip the last bank if that column has no family.
   int P=Page(Kind);
   for(int N=0;N<Pages;++N){
    P=(P+(Flip>0?1:-1)+Pages)%Pages;
    const int Next=P*Columns+Kind%Columns;
    if(Valid(Next))return Next;
   }
   return Kind;
  }
  const int Step=Direction>0?1:Direction<0?-1:0;
  return (Kind+Step+EdgeLaw::Families)%EdgeLaw::Families;
 }
 template<class T> inline int Pick(int Kind,int Turn,int Flip,T Hit){
  if(Hit(FlipX,FlipY,FlipW,FlipH))return Jump(Kind,0,1);
  for(int I=0;I<Columns;++I)if(Valid(Slot(Kind,I))&&Hit(X+Pitch*I,Top,Width,Height))return Slot(Kind,I);
  return Jump(Kind,Turn,Flip);
 }
 static_assert(Pages==3&&Jump(12,0,1)==24&&Jump(23,0,1)==11&&Slot(29,6)==-1);
 static_assert(Jump(11,1,0)==12&&Jump(0,-1,0)==29&&Jump(9,-1,1)==21&&Slot(23,1)==13);
}
