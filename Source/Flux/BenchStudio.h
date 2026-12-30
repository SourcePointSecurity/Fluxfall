#pragma once
#include "CoreMinimal.h"
#include "CharmRig.h"
class UProceduralMeshComponent;
class USceneComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class APlayerController;
class AField;
class AFluxHUD;
class UCanvas;

// All pieces are disposable preview components. Never mutate a live gun,
// its ammo, the player's profile or the shared shape library for a preview.
struct FBenchStudio
{
 bool Active=false,Compare=false,Focus=false;
 bool Dragging=false,Demonstrating=false;
 float DragX=0,DragY=0;
 int64 Showing=-1;
 float Yaw=77,Roll=-11,Turn=0,Tilt=0,Zoom=0,OriginalFov=94,Travel=0;
 TWeakObjectPtr<UMaterialInstanceDynamic> SensorGlow;
 FLinearColor LampBase=FLinearColor::Black;
 FCharmRig Pendulum;
 // Six lower and front slots, two optic pieces, then five small mechanisms.
 TWeakObjectPtr<UProceduralMeshComponent> Parts[13];
 TWeakObjectPtr<UPointLightComponent> Rim;
 TArray<TWeakObjectPtr<USceneComponent>> Hidden;
 FBox Limits=FBox(ForceInit);
 FVector Pivot=FVector::ZeroVector;
 void Enter(AField& F);
 // Mount an independent display without opening or editing a gunsmith draft.
 void Mount(AField& F,bool Hardware);
 void End(AField& F,bool Silent=false);
 void Input(AField& F,APlayerController& PC,bool Accept,bool Trigger=false);
 void Fit(AField& F,int64 Code,int32 Item=INDEX_NONE);
 void Pose(AField& F,float Dt);
 void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas);
};

