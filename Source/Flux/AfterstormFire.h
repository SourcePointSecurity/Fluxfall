#pragma once
#include "CoreMinimal.h"
#include "AfterstormCycle.h"
class AField;
class AFluxHUD;
class UCanvas;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

struct FAfterstormFire
{
 AfterstormFrame::FFireState Cycle;
 int32 Gun=INDEX_NONE;
 float Clock=0,Flash=0;
 int32 Phase=0;
 #if !UE_BUILD_SHIPPING
 int32 Shots=0,Contacts=0,Tech=0,Passes=0;
 #endif
 void Reset(){*this=FAfterstormFire{};}
 void Equip(AField& F);
 void Cancel(){Cycle.Cancel();Flash=0;}
 void Sample(AField& F,float Depth);
 bool Request(AField& F,float Dt);
 void Reload(AField& F);
 void Shoot(AField& F);
 void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
};

struct FAfterstormRig
{
 TWeakObjectPtr<UProceduralMeshComponent> Drive;
 TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[7];
 AfterstormFrame::FDrive Movement;
 int32 Model=INDEX_NONE,Glow=INDEX_NONE;
 bool Active()const{return AfterstormBook::Handles(Model);}
 static int32 Identify(const FString& Shape);
 static bool IsEmitter(int32 Id,FColor Color);
 void Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action,UMaterialInstanceDynamic* Lamp);
 void Restore(AField& F)const;
 void ReloadPose(AField& F,float Dip)const;
 void Pose(AField& F,float Alpha,float Dt);
 void Pull(AField& F,float Finger)const;
 void Shot(AField& F,float Delay,bool Bonus,bool Show);
 FVector Tip(const AField& F)const;
};

#if !UE_BUILD_SHIPPING
void FluxAfterstormGunsTrial(AField& F,float Previous);
#endif
