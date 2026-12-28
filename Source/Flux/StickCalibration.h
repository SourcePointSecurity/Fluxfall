#pragma once
#include "SightlineRules.h"

// Calibration is a proposal. Idle noise must never change a player's settings
// until they have seen and accepted both measured centers.
namespace FluxPad
{
 enum class EStage { Off,Settle,Measure,Review,Disconnected,Unsteady };
 struct FCalibration
 {
  EStage Stage=EStage::Off;
  double Begin=0,PeakMove=0,PeakLook=0;
  int Samples=0;
  bool Open()const{return Stage!=EStage::Off;}
  void Start(double At)
  {
   *this={};Begin=At;Stage=EStage::Settle;
  }
  void Step(double At,bool Routed,double Left,double Right)
  {
   if(!Open()||Stage==EStage::Disconnected||Stage==EStage::Unsteady)return;
   if(!Routed){Stage=EStage::Disconnected;return;}
   if(Stage==EStage::Review||At-Begin<.40)return;
   Stage=EStage::Measure;
   if(!std::isfinite(Left)||!std::isfinite(Right)||Left>.27||Right>.27){
    Stage=EStage::Unsteady;return;
   }
   ++Samples;
   if(Left>PeakMove)PeakMove=Left;
   if(Right>PeakLook)PeakLook=Right;
   if(At-Begin>=1.65&&Samples>=20)Stage=EStage::Review;
  }
  static float Suggest(double Peak)
  {
   return float(Bound(std::ceil(100.*Peak)+3.,7.,30.)*.01);
  }
  bool Commit(FConfig& Config)
  {
   if(Stage!=EStage::Review)return false;
   Config.V[Mode]=1;
   Config.V[MoveCenter]=Suggest(PeakMove);
   Config.V[LookCenter]=Suggest(PeakLook);
   Config.Clamp();Stage=EStage::Off;
   return true;
  }
 };
}
