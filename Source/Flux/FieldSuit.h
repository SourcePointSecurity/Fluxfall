#pragma once
#include "CoreMinimal.h"
#include "MantleTrim.h"

namespace FittedCloth {struct FSilk;}
namespace SuitLoupe {struct FAssembly;}
class AField;
class USceneComponent;
class UProceduralMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

// Disposable read-only fitting. The display owns neither the profile
// nor combat components. Every socket is in local Blender bone space.
struct FFieldSuit
{
 static constexpr int32 Slots=24;
 struct FPiece
 {
  int32 Cut=INDEX_NONE,Tier=0;
  int32 Ranks[3]{};
  FLinearColor Tint=FLinearColor::Transparent;
  FLinearColor Gem=FLinearColor::White;
 };
 struct FKit
 {
  int32 Hero=0;
  FPiece Slot[Slots];
  int32 Mantle=0;
 };
 void Show(AField& F,const FKit& Kit,int32 Focus,bool Zoom,float Yaw,float Pitch=0.f);
 void Hide(AField& F);
 bool Active()const{return Root.IsValid();}
#if !UE_BUILD_SHIPPING
 bool Inspect(int32 Slot,int32 Cut)const;
 bool InspectOperator(int32 Pilot)const;
 bool InspectMantle(int32 Id,int32 N)const{return Current.Mantle==Id&&Trim.Inspect(Id,N);}
 bool ClothProbe(int32& Frames,float& Swing,bool& Lit)const;
 bool InspectLoupe(int32 Slot,FTransform& Model,FTransform& Slide)const;
 bool InspectWeave(bool Moving)const;
 bool HasLoupe()const{return Loupe.IsValid();}
 FQuat DialPose()const{return Trim.Rotation();}
#endif
private:
 TWeakObjectPtr<USceneComponent> Root;
 TArray<TWeakObjectPtr<USceneComponent>> Bones;
 TArray<TWeakObjectPtr<UProceduralMeshComponent>> Parts;
 TArray<TWeakObjectPtr<UPointLightComponent>> Lights;
 TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Glows;
 TSharedPtr<FittedCloth::FSilk> Silk;
 TSharedPtr<SuitLoupe::FAssembly> Loupe;
 FKit Current;
 VictoryMantles::FTrim Trim;
 float Present[10]{};
 int32 ZoomTo=INDEX_NONE;
 int32 LastFocus=INDEX_NONE;
 float Began=0,ZoomBlend=0,Turn=0,LastTime=0,FrameHeight=191;
 double StageX=564.;
 FVector Pivot=FVector(0,0,91);
 bool Ready=false;
};

