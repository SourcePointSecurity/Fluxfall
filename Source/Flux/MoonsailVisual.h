#pragma once
#include "CoreMinimal.h"

class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UPointLightComponent;
struct FHostile;

namespace MoonsailVisual
{
constexpr int32 Count=29;
struct FRig
{
    UProceduralMeshComponent* Part[Count]{};
    int32 Near[Count]{},Sections[2]{},Triangles[2]{},Tier=0;
    // Aperture, fore/aft instruments, sail beacons and crown.
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[6];
    int32 Keys[6]{INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
    FVector Socket[6]{},Port[2]{};
    float Forward=0,Slip=0,LastRaise=0,LastStrike=0,LastStagger=0,LastFall=0,LastHurt=0;
    float Banners=0,Recorded=0;
    int32 LastAction=0,LastPhase=-1;
    TWeakObjectPtr<UPointLightComponent> Fill;
    int32 LightKey=INDEX_NONE;
    bool Posed=false;
};
bool Bind(AField&,FHostile&);
bool IsBound(const FHostile&);
void Pose(AField&,FHostile&,float Dt,float Speed);
void Release(FHostile&);
FVector Core(const FHostile&);
FVector Tip(const FHostile&,int32 Side);
// 0 central iris, 1 port (-Y), 2 starboard (+Y), 3 keel, 4 head, 5 neck.
// Returns false for out-of-range or unbound calls. World centimeters.
bool Body(const FHostile&,int32 Slot,FVector& At,float& Radius);
}
