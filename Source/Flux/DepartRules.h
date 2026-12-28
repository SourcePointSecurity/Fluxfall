#pragma once
#include <cmath>

namespace Departure
{
enum EStop:int { Keeps, Caverns, Summits, Lantern, Wetlands, Theatre, Scoring, Rewards, Builds, Count };
constexpr int Choices(int Place){return Place==Keeps?2:Place==Caverns||Place==Summits?3:1;}
constexpr int Step(int Where,int X,int Y){
 if(Where<0||Where>=Count)return 0;
 if(bool(X)==bool(Y))return Where;
 const int Column=Where%3,Row=Where/3;
 return ((Row+Y+3)%3)*3+(Column+X+3)%3;
}
// An analog trigger and a digital trigger may be two events for the same press.
// Require a real release on this Atlas page, including after Notes or a hot-plug.
struct FGate
{
 bool Rest=false;
 bool Rising(float Left,bool Trigger,bool L,bool Valid){
  if(!Valid||!std::isfinite(Left)){Rest=false;return false;}
  if(!Trigger&&!L&&Left<.18f){Rest=true;return false;}
  if(!L&&!Trigger&&Left<.57f)return false;
  const bool Fire=Rest;Rest=false;return Fire;
 }
};
struct FPulse
{
 bool Up=false,Down=false,Left=false,Right=false,Prev=false,Next=false;
 bool Confirm=false,Back=false,Help=false,Held=false,Other=false;
 float X=0,Y=0;
};
enum class EAction { Stay, Move, Cycle, Read, Return, Go };
struct FCursor
{
 int Place=0,Slot[Count]={};
 bool Open=false,Help=false,Neutral=false,Centered=false;
 void Barrier(){Neutral=Centered=false;}
 void Start(int Where,int Contract,int Cave,int Peak){
  *this={};
  Open=true;Place=Where>=0&&Where<Count?Where:0;
  Slot[Keeps]=Contract==1;
  Slot[Caverns]=Cave>=0&&Cave<3?Cave:0;
  Slot[Summits]=Peak>=0&&Peak<3?Peak:0;
 }
 EAction Input(const FPulse& P){
  if(!Open)return EAction::Stay;
  const float AX=std::abs(P.X),AY=std::abs(P.Y);
  const bool Valid=std::isfinite(AX)&&std::isfinite(AY);
  const bool AtRest=Valid&&AX<.34f&&AY<.34f;
  if(AtRest)Centered=true;
  const bool Nudge=P.Up||P.Down||P.Left||P.Right;
  const bool Button=Nudge||P.Prev||P.Next||P.Help||P.Confirm||P.Back||P.Other;
  if(!Neutral){
   if(!Button&&!P.Held)Neutral=true;
   if(!AtRest)Centered=false;
   return EAction::Stay;
  }
  if(P.Back||(Help&&P.Help)){
   Barrier();
   if(Help){Help=false;return EAction::Read;}
   Open=false;return EAction::Return;
  }
  if(Help||P.Other)return EAction::Stay;
  if(P.Help){Help=true;Barrier();return EAction::Read;}
  if(Nudge||P.Prev||P.Next){
   Centered=false;
   if(Nudge&&(P.Prev||P.Next))return EAction::Stay;
   if(P.Prev||P.Next){
    const int N=Choices(Place);
    if(P.Prev==P.Next||N==1)return EAction::Stay;
    Slot[Place]=(Slot[Place]+N+(P.Prev?-1:1))%N;
    return EAction::Cycle;
   }
   if(int(P.Left)+P.Right+P.Up+P.Down!=1)return EAction::Stay;
   Place=Step(Place,int(P.Right)-P.Left,int(P.Down)-P.Up);
   return EAction::Move;
  }
  if(Valid&&Centered&&(AX>.71f||AY>.71f)){
   Centered=false;
   if(std::abs(AX-AY)<.1f)return EAction::Stay;
   Place=Step(Place,AX>AY?(P.X>0?1:-1):0,AY>AX?(P.Y<0?1:-1):0);
   return EAction::Move;
  }
  return P.Confirm?EAction::Go:EAction::Stay;
 }
};
}
