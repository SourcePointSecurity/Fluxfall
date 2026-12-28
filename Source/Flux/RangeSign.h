#pragma once
#include "CoreMinimal.h"
#include "SemaphorePose.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;
namespace BrassSign
{
bool Classic();
const TCHAR* File(int Variant,int Part);
struct FSign
{
    // Components are owned by the short-lived proof dummy. These references
    // cannot keep a previous exercise, actor or level alive.
    TWeakObjectPtr<UProceduralMeshComponent> Tile[Pieces];
    TWeakObjectPtr<UMaterialInstanceDynamic> Light[3];
    bool Visible=false,Mint=false;
    int Signal=-1;
    bool Ready()const;
    void Bind(const FHostile& B,int Study);
    void Hide();
    bool Pose(const FDisplay& Display);
#if !UE_BUILD_SHIPPING
    bool Inspect(const FHostile& B,bool Active,bool Success)const;
#endif
};
}
