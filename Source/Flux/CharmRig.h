#pragma once
#include "CoreMinimal.h"

class AField;
class APlayerController;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

// Reusable, local-only receiver pendant. One rig belongs to the first-person
// receiver, a second to the private inspection model. Never share their pose.
struct FCharmRig
{
 static constexpr int32 Count=8,Parts=4;
 static FString Asset(int32 Item,int32 Piece);
 void Tick(AField& F,float Dt,int32 Model,int32 Item,UProceduralMeshComponent* Studio=nullptr,bool Powered=false);
 void Hide();
 void Close();
 bool Visible()const;
private:
#if !UE_BUILD_SHIPPING
 friend void FluxCharmRigCheck(AField&,APlayerController&,float);
#endif
 TWeakObjectPtr<UProceduralMeshComponent> Mesh[Parts];
 TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[Parts];
 int32 Current=0,Family=INDEX_NONE;
 float Time=0,Angle=0,Speed=0,LastKick=0,Wheel=0,Light=0;
 double Facing=0;
 bool Primed=false;
 bool Bind(AField& F,int32 Item,UProceduralMeshComponent* Studio);
};
