#pragma once
#include "CoreMinimal.h"
#include "BenchStudio.h"

class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;

// A reversible, read-only turntable over the current armory filter, finish
// draft or melee roster. The commit action only highlights a menu row.
struct FGearStudio
{
 enum class ESource:uint8 {Armory,Finish,Melee};
 bool Active=false,Compare=false,CloseUp=false,Spin=false,Dragging=false;
 ESource Source=ESource::Armory;
 int32 Index=INDEX_NONE,Shown=INDEX_NONE,Paint=INDEX_NONE,Original=INDEX_NONE;
 int32 Draft=INDEX_NONE;
 float Yaw=84,Tilt=0,Zoom=0,Turn=0,Lift=0,LastX=0,LastY=0;
 bool LeftLatch=false,RightLatch=false,HasArt=false;
 TArray<int32> Options;
 FBenchStudio Stage;

 void Enter(AField& F,APlayerController& PC,ESource From);
 void Input(AField& F,APlayerController& PC,float Dt,bool Accept);
 void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const;
 void End(AField& F);
 void Show(AField& F);
 void Pose(AField& F,float Dt);
 int32 Item(const AField& F)const;
 bool Blade()const{return Source==ESource::Melee;}
};
