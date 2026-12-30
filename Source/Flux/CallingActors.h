#pragma once
#include "CoreMinimal.h"
#include "CallingKinematics.h"
class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

namespace CallingActors
{
 // 0..2 spectral gunners, 3 sentry, 4 hunting lynx, 5 winged medic,
 // 6 string puppet, 7 kestrel. Combat and clocks belong to the caller.
 // Coordinates are
 // world cm and degrees. Pace, Fire (recoil pulse) and Presence are normalized.
 struct FRig
 {
  void Pose(AField& F,int32 Variant,const FVector& Ground,float Yaw,float Pitch,
            float Seconds,float Pace,float Fire,float Presence=1.f);
  void Hide();
  void Destroy();
  FVector Muzzle()const{return Tip;}
  bool Visible()const{return Showing;}
#if !UE_BUILD_SHIPPING
  bool Inspect(const AField& F,int32 Variant,bool Near,bool On)const;
#endif
 private:
  bool Bind(AField& F,int32 Variant);
  TWeakObjectPtr<UProceduralMeshComponent> Pieces[CallingKinematics::Capacity];
  TWeakObjectPtr<UMaterialInstanceDynamic> Signal;
  FVector Tip=FVector::ZeroVector;
  int32 Loaded=INDEX_NONE,LightStep=INDEX_NONE;
  bool Showing=false,Low=false;
 };
}

