#pragma once
#include "CoreMinimal.h"
class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

// An appraisal is cosmetic. The source gun has already been awarded when
// Print() runs. No pickup trigger, physics body, gameplay RNG or disk write.
struct FIntaglio
{
    static constexpr int32 Pool=4, Limit=16;
    struct FReceipt
    {
        FVector Location;
        float Life;
        FLinearColor Tint;
        int32 Id;
        float Span;
        int32 Tier,Receiver;
        uint32 Serial;
        FVector Origin;
        int32 Lane;
        bool Shown=false;
    };
    struct FSlot
    {
        TWeakObjectPtr<UProceduralMeshComponent> Shape;
        TWeakObjectPtr<UMaterialInstanceDynamic> Enamel,Dial;
        uint32 Serial=0;
        int32 Receiver=INDEX_NONE;
        bool Show(AField& F,const FReceipt& Ticket,float Gain);
        void Hide();
    };
    FSlot Slots[Pool];
    uint32 Next=0;
    static bool Enabled();
    static void Warm();
    bool Print(AField& F,FVector At,int32 Id,float Minimum=1.18f);
    void Refresh(AField& F);
    void Reset();
};
