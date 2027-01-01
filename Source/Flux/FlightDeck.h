#pragma once
#include "CoreMinimal.h"
#include "OperatorCardRules.h"
#include "AfterimageRig.h"
#include "Portrait.h"
#include "OperatorWall.h"
#include "Wardrobe.h"
class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
class UPointLightComponent;
class UProceduralMeshComponent;

// The selected operator belongs to the title. Browsing never edits P or Story.
struct FFlightDeck
{
 int32 Selected=INDEX_NONE,Shown=INDEX_NONE;
 OperatorCards::FStudy Study;
 FOperatorWall Roster;
 // -1 leaves the loaded profile alone. 0 is an explicit solo deployment.
 int32 Partner=INDEX_NONE;
 float Yaw=0,Velocity=0,Pushed=0,Hold=0;
 bool Visible=false;
 bool BrowseArmed=false;
 int32 BrowseDirection=0;
 float BrowseRepeat=0;
 TWeakObjectPtr<UPointLightComponent> Rim;
 TWeakObjectPtr<UProceduralMeshComponent> Drive;
 int32 Mechanism=INDEX_NONE;
 Afterimage::FPresentation CastRig;
 FStudioPortrait Portrait;
 FluxWardrobe::FDisplay Wardrobe;
 void Animate(AField& F,int32 Pilot);
 bool Fitting=false,Dressed=false,Refit=false,Turned=false;
 float FittingYaw=0,FittingTilt=0,FittingVelocity=0;
 bool PlateZoom=false,PlateMatch=false,PlateLatch=false,PlateDrag=false;
 float PlateFocus=0,PlateX=0,PlateY=0;
 int32 Fitted=INDEX_NONE;
 TWeakObjectPtr<UProceduralMeshComponent> Cuirass;
 void Suit(AField& F,int32 Id);
 bool Look(AField& F,APlayerController& PC,float Dt);
 void Inspect(AField& F,APlayerController& PC,float Dt);
 void Hide(AField& F,bool Reset=false);
 void Deploy(AField& F);
 void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const;
};
#if !UE_BUILD_SHIPPING
void FluxFlightTest(AField& F,float Prev);
#endif
