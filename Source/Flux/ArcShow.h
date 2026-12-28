#pragma once
#include "CoreMinimal.h"

class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

// Four base schools own two palm and two impact pieces each. Crown keeps
// its moving combat geometry in Tides and uses only two palm pieces each.
struct FArcShow
{
    static constexpr int32 Capacity=24;
    void Begin(int32 School,bool Focused);
    void Contact(int32 School,FVector Point,FVector Normal,bool Focused);
    void Storm(FVector Point,float Radius,float Remaining,bool Focused);
    void Snare(FVector Point,FVector Normal,float Remaining);
    void Summon(FVector Point,bool Focused);
    void Claw(FVector Point,FVector Normal,bool Focused);
    void Tick(AField& Field,float Dt);
    void Suspend(bool Pause);
    void Reset();

    int32 Allocated() const;
    int32 Visible() const;
    int32 PalmSchool() const {return Palm;}
    int32 Builds() const {return Created;}
    bool Showing(int32 School,int32 Layer) const;

private:
    struct FPart
    {
        TWeakObjectPtr<UProceduralMeshComponent> Mesh;
        TWeakObjectPtr<UMaterialInstanceDynamic> Glow;
        int32 Power=INDEX_NONE;
        bool Failed=false, Active=false;
    };
    struct FStamp
    {
        FVector Point=FVector::ZeroVector,Normal=FVector::UpVector;
        float Age=0, Remaining=0, Strength=1;
        int32 Mode=INDEX_NONE;
        bool Focus=false, Fresh=false;
    };
    FPart Parts[Capacity]{};
    FStamp Marks[8]{};
    int32 Palm=INDEX_NONE, Created=0;
    float Elapsed=0;
    bool Charged=false, Suspended=false;
    void Cue(int32 Channel,int32 Mode,FVector Point,FVector Normal,float Duration,float Strength,bool Focus);
    void Place(AField& Field,int32 Index,const FTransform& Pose,float Brightness);
    void Hide(int32 Index);
};

