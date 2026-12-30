#pragma once
#include "CoreMinimal.h"
#include "ChasingFinish.h"
#include "CharmRig.h"

class AField;
class APlayerController;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USpotLightComponent;

// One local kit per player. Components belong to the actor. A zero item is the
// unmodified factory part. Tick after gun, hand and reload transforms settle.
struct FWorkshopRig
{
 enum EStation : int32 { Muzzle,Barrel,Grip,Magazine,Stock,Laser,Count };
 static constexpr int Variants=8;
 static const TCHAR* Asset(int32 Station,int32 Variant);
 static FTransform Socket(int32 Model,int32 Station);
 static FTransform FittedSocket(int32 Model,int32 Station,int32 Item);
 static void MountDisplay(UProceduralMeshComponent* Child,int32 Model,int32 Station,int32 Item);
 // The lower side rail is shared by the hand, comparison and gear views.
 // The spring compresses along X. All other motion pivots at the axle.
 static constexpr int AuxCount=5;
 static FTransform AuxSocket(int32 Model,int32 Station,float Kick=0,float Aim=0,float Sway=0);
 static UMaterialInstanceDynamic* AuxDisplay(UProceduralMeshComponent* Piece,int32 Model,int32 Station,int32 Item);
 void Tick(AField& Field,float Dt,int32 Model,const int32* Slots,int32 CharmItem=0,bool Powered=false);
 void Hide();
 int32 BoundModel()const{return Current;}
 int32 VariantAt(int32 Station)const{return Station>=0&&Station<Count?Choice[Station]:0;}
 int32 VisibleCount()const;
private:
#if !UE_BUILD_SHIPPING
 friend void FluxWorkshopTrial(AField&,APlayerController&,float);
 friend void FluxCharmRigCheck(AField&,APlayerController&,float);
#endif
 TWeakObjectPtr<UProceduralMeshComponent> Modules[Count],Paired[Count],Beam,Dot;
 TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[Count],Ray,Spot;
 struct FCartridge {
  TWeakObjectPtr<UProceduralMeshComponent> Piece,Twin;
  TWeakObjectPtr<UMaterialInstanceDynamic> Glow,Mirror;
  int Item=0;
  float LastLevel=-1;
 };
 FCartridge Aux[AuxCount];
 float Swing=0,Velocity=0;
 void Operate(AField& Field,int32 Model,int64 Code,float Dt);
 TWeakObjectPtr<USpotLightComponent> Light;
 FluxChasing::FMonitor Witness;
 FCharmRig Charm;
 int32 Current=INDEX_NONE,Choice[Count]{};
 float Clock=0;
 void Fit(AField& Field,int32 Model,int32 Part,int32 Item);
 void Illuminate(AField& Field,float Dt,int32 Item);
};
