#pragma once
#include "CoreMinimal.h"
class AField;
class UProceduralMeshComponent;

// Five bounded auxiliaries. The built-in preview component carries the stationary base.
struct FStudioPortrait
{
 enum EPart : int32 {Chest,Head,Left,Right,Tool,Count};
 TWeakObjectPtr<UProceduralMeshComponent> Part[Count];
 FTransform Body=FTransform::Identity,Helmet=FTransform::Identity,Shoulder=FTransform::Identity;
 int32 Active=INDEX_NONE;
 float Started=0;
 void Load(AField& F,int32 Pilot,const FString& Asset);
 void Pose(AField& F,int32 Pilot);
 void Hide();
 static bool Classic();
};
#if !UE_BUILD_SHIPPING
void FluxPortraitTrial(AField& F,float Previous);
#endif
