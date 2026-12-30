#pragma once
#include "BenchStudio.h"
#include "TitleActions.h"

namespace BenchLayout
{
 using FluxTitle::FRect;
 constexpr FRect Front{318,94,913,274};
 constexpr FRect Full{318,94,913,475};
 constexpr FRect Finish{646,26,162,47};
 constexpr FRect Back{1097,30,134,40};
 constexpr FRect Track{1081,330,140,31};
 constexpr FRect Reset{327,330,126,31};
 constexpr FRect Previous{48,633,195,48},Next{251,633,195,48};
 constexpr FRect Compare{454,633,199,48},Center{661,633,159,48};
 constexpr FRect CloseUp{828,633,161,48},Apply{997,633,234,48};
 constexpr FRect Part(int Index){return {318.f+(Index%3)*193.f,425.f+(Index/3)*49.f,189,46};}
 constexpr FRect Skin(int Index,int Count){
  const float Step=Count>16?22.f:27.f;
  return {48.f,130.f+Step*Index,263.f,Step-1};
 }
 // Bounds in receiver coordinates include every fitted accessory.
 FTransform Frame(const FBox& Bounds,const FRotator& Turn,int Width,int Height,bool Palette,float Zoom);
}

// A live receiver stays under the parts grid. A finish is a separate,
// per-weapon choice. The inspection rig never writes the profile itself.
struct FBenchShowroom
{
 FBenchStudio Stage;
 int32 Gun=INDEX_NONE,Coat=INDEX_NONE,Pick=0;
 bool Palette=false,Compare=false,Latch=true,Failed=false,Dragging=false,Close=false;
 float LastX=0,LastY=0,Yaw=-82,Roll=-12,Turn=0,Lift=0,Zoom=0;
 void Sync(AField& F);
 void Pose(AField& F,float Dt);
 void Pause(AField& F);
 void Reset();
 void Paint(AField& F);
 bool Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const;
};
