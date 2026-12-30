#pragma once
#include "ArsenalBook.h"
#include <cmath>

namespace QuickRules
{
 constexpr int Slots=6;
 constexpr bool Slot(int Id){return Id>=0&&Id<Slots;}
 constexpr int Step(int At,int Direction){
  return ((Slot(At)?At:0)+Direction%Slots+Slots)%Slots;
 }
 // Up is slot one. The stick supplies positive Y upward; keyboard/wheel
 // rotate through the same clockwise slot order. Crossing a wedge requires
 // a few degrees of intent after the first choice.
 constexpr double Degrees=57.29577951308232;
 inline int Pick(double X,double Y,int Current){
  if(!std::isfinite(X)||!std::isfinite(Y)||X*X+Y*Y<.0025)return -1;
  double Angle=std::atan2(X,Y)*Degrees;
  if(Angle<0)Angle+=360;
  if(Slot(Current)){
   const double D=std::abs(60*Current-Angle);
   if(D<36||D>324)return Current;
  }
  return int((Angle+30.)/60.)%Slots;
 }
 struct FPointer
 {
  double X=0,Y=0;
  bool StickArmed=false,Analog=false,Mouse=false;
  int Prior=-1;
  void Clear(){Analog=Mouse=false;X=Y=0;Prior=-1;}
  void Digital(){Clear();StickArmed=false;}
  int Stick(double H,double V){
   const double R=H*H+V*V;
   if(R<=.30*.30){
    StickArmed=true;
    if(Analog)Clear();
    return -1;
   }
   if(!StickArmed||(!Analog&&R<.56*.56)||!std::isfinite(R))return -1;
   Analog=true;Mouse=false;
   const double L=std::sqrt(R);
   X=H/L;Y=V/L;
   return Prior=Pick(X,Y,Prior);
  }
  int Motion(double DX,double DY){
   if(!std::isfinite(DX)||!std::isfinite(DY)||DX*DX+DY*DY<.04)return -1;
   if(!Mouse){Digital();Mouse=true;}
   X+=DX/96.;Y+=DY/96.;
   const double R=std::sqrt(X*X+Y*Y);
   if(R>1){X/=R;Y/=R;}
   return Prior=R<.14?-1:Pick(X,Y,Prior);
  }
 };
 // Deliberately small matching groups. The automatic fill prioritizes a
 // player's pins, then a different role, then the best sheet DPS within it.
 constexpr int Role(int Model){
  if(Arsenal::Handles(Model))return Arsenal::Quick(Model);
  switch(Model){
   case 1:case 7:case 30:case 35:case 62:return 1;
   case 2:case 8:case 14:case 19:case 27:case 32:case 64:return 2;
   case 3:case 10:case 16:case 21:case 31:case 65:return 3;
   case 4:case 11:case 15:case 37:return 4;
   case 5:case 9:case 13:case 20:case 26:case 28:case 63:return 5;
   case 23:case 34:case 36:return 6;
   case 24:case 25:case 29:case 38:case 66:return 7;
   default:return 0;
  }
 }
 constexpr int Priority(bool Favorite,bool NewRole){return (Favorite?2:0)+(NewRole?1:0);}
 constexpr float Ratio(float Value,float From,float To){
  return Value>0?Value*To/(From>.01f?From:.01f):Value;
 }
 inline double Diameter(float Spread,double Range){
  return Range*2.*std::tan((Spread<0?0:Spread>70?70:Spread)/Degrees);
 }
}
