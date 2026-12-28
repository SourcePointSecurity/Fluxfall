#pragma once
#include "CoreMinimal.h"

class AFluxHUD;
class UCanvas;

struct FRouteNotes
{
 static constexpr int32 Pages=6;
 int32 Page=-1;
 bool Center=false;

 bool Open()const{return Page>=0&&Page<Pages;}
 void Hide(){Page=-1;Center=false;}
 void Read(){Page=0;Center=false;}
 bool Turn(int32 DX,int32 DY,double X,double Y)
 {
  if(!Open())return false;
  const double AX=FMath::Abs(X),AY=FMath::Abs(Y);
  if(AX<.34&&AY<.34)Center=true;
  int32 Delta=DY?DY:DX;
  if(!Delta&&Center&&(AX>.71||AY>.71))
   Delta=AX>AY?(X>0?1:-1):(Y<0?1:-1);
  if(!Delta)return false;
  Center=false;
  Page=(Page+Pages+(Delta>0?1:-1))%Pages;
  return true;
 }
 bool PortraitReady()const;
 void Draw(AFluxHUD& HUD,UCanvas& Canvas)const;
};
