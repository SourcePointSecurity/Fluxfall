#pragma once
#include "SpellVerseStage.h"

namespace FluxVerses
{
 // Keep a fixed framing over the whole pass. Only the selected rule
 // changes the lens. Moving enemies never pull the board around.
 struct FDiagram {
  static constexpr double W=641.,H=250.;
  double X=741.,Y=0.,Scale=.241;
  static constexpr FDiagram Frame(const FPlan& Rule){
   const auto Radius=Rule.Spread();
   switch(Rule.Kind()){
    case EKind::Storm:return {643.,-26.,Clamp(120./(Radius+217.),.203,.273)};
    case EKind::Jet:return {684.,-62.,Clamp(164./(Radius+164.),.128,.208)};
    case EKind::Ice:return {635.,Rule.B()?164.:118.,Clamp(172./(Radius+415.),.159,.23)};
    case EKind::Wolf:return {673.,-23.,Clamp(186./(Radius+342.),.17,.249)};
    case EKind::Thread:return {571.,56.,Clamp(109./(Radius+128.),.194,.289)};
    case EKind::Moon:return {737.,-29.,Clamp(103./Radius,.132,.229)};
    case EKind::Seed:return {652.,-18.,Clamp(166./(Radius+288.),.162,.261)};
    case EKind::Sun:return {817.,-9.,Clamp(151./Rule.Beam(),.143,.217)};
   }
   return {};
  }
  struct FPixel {
   double X=0,Y=0;
   constexpr FPixel operator+(FPixel B)const{return {X+B.X,Y+B.Y};}
   constexpr FPixel operator-(FPixel B)const{return {X-B.X,Y-B.Y};}
   constexpr FPixel operator*(double N)const{return {X*N,Y*N};}
   constexpr bool Inside(double Margin)const{
    return X>=Margin&&Y>=Margin&&X<=W-Margin&&Y<=H-Margin;
   }
  };
  constexpr FPixel Project(FPoint P)const{
   return {W*.5+(P.X-P.Y*.21-X)*Scale,H*.5+(.072*P.X+.493*P.Y-.44*P.Z-Y)*Scale};
  }
  static constexpr bool Cut(FPixel& A,FPixel& B,double Margin){
   const auto Delta=B-A;
   double Start=0.,End=1.;
   const auto Clip=[&](double V,double D,double Length){
    if(V!=V||D!=D)return false;
    if(D>-.000001&&D<.000001)return V>=Margin&&V<=Length-Margin;
    const double From=((D>0?Margin:Length-Margin)-V)/D;
    const double To=((D>0?Length-Margin:Margin)-V)/D;
    if(From>Start)Start=From;
    if(To<End)End=To;
    return Start<End;
   };
   if(!Clip(A.X,Delta.X,W)||!Clip(A.Y,Delta.Y,H))return false;
   B=A+Delta*End;
   A=A+Delta*Start;
   return true;
  }
 };
}
