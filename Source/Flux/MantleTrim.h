#pragma once
#include "CoreMinimal.h"
#include "MantleBook.h"

class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USceneComponent;

namespace VictoryMantles
{
inline FLinearColor Tone(unsigned Value)
{
    return FLinearColor::FromSRGBColor(FColor((Value>>16)&255,(Value>>8)&255,Value&255));
}

struct FTrim
{
    bool Show(AField& Field,int32 Id,float Time,bool Animate,bool Visible,
        USceneComponent* Head,USceneComponent* Chest,USceneComponent* Belt);
    void Hide();
#if !UE_BUILD_SHIPPING
    bool Inspect(int32 Id,int32 Expected)const;
    FQuat Rotation()const;
#endif
private:
    static constexpr int32 Hinges=4;
    int32 Current=0;
    TWeakObjectPtr<UProceduralMeshComponent> Metal[Hinges];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamp[Hinges];
    void Remove(int32 Index);
};
}
