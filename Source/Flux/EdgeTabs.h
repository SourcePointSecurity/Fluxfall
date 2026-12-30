#pragma once
#include "EdgeLaw.h"

// The same twelve cells are used by weapons, skills and techniques.
// Page switches preserve the column. A turn at either edge crosses banks.
namespace EdgeTabs
{
 constexpr int Columns=12,Pages=EdgeLaw::Families/Columns;
 constexpr int X=48,Top=96,Pitch=99,Width=94,Height=43;
 constexpr int FlipX=852,FlipY=30,FlipW=209,FlipH=42;
 constexpr bool Valid(int Kind){return Kind>=0&&Kind<EdgeLaw::Families;}
 constexpr int Page(int Kind){return Valid(Kind)?Kind/Columns:0;}
 constexpr int Slot(int Kind,int I){return I>=0&&I<Columns?Page(Kind)*Columns+I:-1;}
 constexpr int Jump(int Kind,int Direction,int Flip){
  if(!Valid(Kind))return 0;
  const int Step=Flip?Columns*(Flip>0?1:-1):Direction>0?1:Direction<0?-1:0;
  return (Kind+Step+EdgeLaw::Families)%EdgeLaw::Families;
 }
 template<class T> inline int Pick(int Kind,int Turn,int Flip,T Hit){
  if(Hit(FlipX,FlipY,FlipW,FlipH))return Jump(Kind,0,1);
  for(int I=0;I<Columns;++I)if(Hit(X+Pitch*I,Top,Width,Height))return Slot(Kind,I);
  return Jump(Kind,Turn,Flip);
 }
 static_assert(Pages*Columns==EdgeLaw::Families&&Pages==2);
 static_assert(Jump(11,1,0)==12&&Jump(0,-1,0)==23&&Jump(9,-1,1)==21&&Slot(23,1)==13);
}
