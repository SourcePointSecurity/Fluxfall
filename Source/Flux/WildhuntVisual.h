#pragma once
#include "CoreMinimal.h"

struct FHostile;
class USceneComponent;
class UMaterialInstanceDynamic;

namespace WildhuntVisual
{
struct FCarapace;
// Integration map. Add FRig Visual to FHostile. Bind after root registration
// and uniform actor scale, instead of entering the legacy body loop. Call
// Pose at the very start of Anim and return on true. PanelOwner is true only
// for an active Panel whose Owner is this actor. Release before handing the
// actor to a wreck if the signal should dim. Actor destruction owns cleanup.
//
// All pivots below are local cm relative to Body(B) after scaled RestLift.
// 27  Limb 0/1 = feet, 2 = kite, 3 = cannon. Core pivot (13,0,44).
//     Projector is the live luminous kite face. Use it for links only.
// 28  Limb 0..3 = front/middle legs, Extra 0/1 = rear, 2 = mortar.
//     Core pivot (31,0,4). The raised cup meets Muzzle within 0.41 cm.
// 29  Limb 0/1 = left/right vanes, 2 = tail. Core pivot (17+12*C,0,0).
//     The lens is 42 cm ahead. Locked holds the yaw and lamp through release.
// Eye is the gameplay weak point, not a mesh's frontmost vertex. The world
// owns shots, frozen Hunt.Origin/LineEnd, indicator geometry, orbs and panels.
// The scene actor owns all components. Carapace keeps weak references
// to four additional local mechanisms and survives a moving hostile array.
struct FRig
{
    USceneComponent* Trunk=nullptr;
    USceneComponent* Extra[3]={};
    TWeakObjectPtr<UMaterialInstanceDynamic> Signal;
    int32 LightCode=INDEX_NONE;
    TSharedPtr<FCarapace> Carapace;
};
bool Bind(FHostile& B);
bool Pose(FHostile& B,float Dt,float Speed,float Age,const FVector& Target,bool PanelOwner=false);
FVector Projector(const FHostile& B);
FVector Eye(const FHostile& B);
void Release(FHostile& B);
#if !UE_BUILD_SHIPPING
struct FInspection
{
    FTransform Main=FTransform::Identity,Accessory=FTransform::Identity;
    float Draw=0;
    int32 Scars=0,Triangles=0;
    bool Amber=false;
};
bool Study();
bool Inspect(const FHostile& B,FInspection& State);
#endif
}
