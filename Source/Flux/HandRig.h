#pragma once
#include "CoreMinimal.h"
#include "TandemMark.h"
#include "Spellhand.h"

class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

// Camera-local presentation only. AField holds all components through HandParts.
// Mesh names and anchors remain independent of catalog order and save state.
struct FFluxHandRig
{
    enum EPart : int32
    {
        Right, Trigger, LeftSleeve, RightSleeve, Vertical, Cradle, Pair,
        Box, Load, CastOpen, Cup, Point, Withdraw, Count,
        Meter=Count,CastIndex,CupIndex,PointIndex,Capacity
    };
    static const TCHAR* Asset(int32 Slot);
    static int32 Parent(int32 Slot);
    static bool Supports(int32 ModelId);
    void Bind(AField& Field, int32 ModelId);
    void Tint(int32 HeroId);
    void RestoreVisibility(AField& Field) const;
    void Cue(EPart Pose,int32 Intent=INDEX_NONE);
    void Move(AField& Field, float ReloadFraction, float Dt);
    void Reset(AField& Field);
    // Assigned once while Shape builds the components. Actual ownership stays
    // with the components' material slots. Only operator accents change.
    TWeakObjectPtr<UMaterialInstanceDynamic> Trim, Signal;
    TandemMark::FDisplay Trophy;
    Spellhand::FDisplay Shuttle;
#if !UE_BUILD_SHIPPING
    struct FReport
    {
        bool Valid=false;
        int32 Model=INDEX_NONE, VisibleMeshes=0, Built=0;
        FString LeftMesh;
        FVector Wrist=FVector::ZeroVector;
        double TriggerYaw=0, ContactError=0, MeterAngle=0, FingerAngle=0;
        int32 Style=INDEX_NONE, Extras=0, Fingers=0;
        bool PremiumActive=false;
        bool MeterVisible=false;
    };
    FReport DebugState(const AField& Field) const;
    void DebugPose(AField& Field, float ReloadFraction, float CastRemaining, float Pull);
#endif
private:
    int32 Bound=INDEX_NONE, Active=INDEX_NONE, Hero=INDEX_NONE;
    int32 Outfit=0;
    float Finger=0;
    float Glance=0,Quiet=0;
    bool Premium=false;
    bool SeenReady=false;
    bool PairIsRight=false;
    int32 Style=INDEX_NONE,Requested=INDEX_NONE,SignalStep=INDEX_NONE;
    void Dress(AField& Field,bool OnBind);
    void AnimateGlove(AField& Field,float Remaining);
    bool Shown(int32 Slot)const;
    EPart Gesture=Withdraw;
    void Apply(AField& Field, float T, float SpellRemaining);
};

// Uses the existing procedural-mesh cache without applying a gun finish.
void FluxLoadGlove(UProceduralMeshComponent* Mesh, const TCHAR* Name, FFluxHandRig& Rig);
