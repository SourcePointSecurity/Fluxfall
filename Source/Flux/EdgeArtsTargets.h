#pragma once
#include "CoreMinimal.h"
#include "EdgeArtsBook.h"
class AActor;
class AField;

namespace EdgeArts
{
struct FCandidate
{
    TWeakObjectPtr<AActor> Actor;
    double Score=0.,Dist=0.;
    FVector At=FVector::ZeroVector;
    double Side=0.;
    bool Lead=false,Used=false;
};

// Capture actors, not mutable bot indices. A relay may change its anchor
// only after a confirmed hit. A completely shielded target cannot start it.
struct FQueue
{
    TArray<FCandidate,TInlineAllocator<16>> Entries;
    FShape Shape;
    FVector Anchor=FVector::ZeroVector;
    TWeakObjectPtr<AActor> Last;
    bool HasFront=false;
    float Width=0.f;
    FQueue(AField& F,const FStroke& Strike,const EdgeLaw::FStats& Stats,const FVector& Origin,const FVector& Dir,int Kind=-1);
    bool Next(AField& F,int Count,FCandidate& Result);
    void Confirm(const FCandidate& Target,int Count);
};
}
