#pragma once

#include "CoreMinimal.h"

class AActor;
class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UProceduralMeshComponent;
struct FMinimalViewInfo;
struct FHostile;
namespace ImpactCue { struct FAttack; }
namespace Outland { struct FBody; struct FState; struct FCoverRoll; }

// A self-contained world-space operator. Squad actors have their own clocks and
// equipment and never borrow the local player's first-person components.
struct FOutlandsRig
{
    void Pose(AField& F,int32 Hero,int32 GunModel,FVector Feet,FRotator Facing,
              FVector Velocity,float Dt,float Duck=0.f,float Aim=0.f,float Reload=0.f,
              float Kick=0.f,float Cast=0.f,bool Squadmate=false,bool Wall=false,const Outland::FCoverRoll* Transfer=nullptr);
    void Hide();
    void Reset();
    bool CanTravel(const AField& F)const;
    void Park();
#if !UE_BUILD_SHIPPING
    bool Gloves(double& MaxGap,bool& Both)const;
    bool RollPose(double& Inversion,double& LegError)const;
#endif
    AActor* Actor() const;
    FVector Muzzle() const;
    double Clearance(FVector From,FVector Focus,FVector Side)const;
    const UProceduralMeshComponent* Weapon(int32 Id) const;
private:
    TSharedPtr<Outland::FBody> Body;
};

struct FOutlands
{
    void Reset(AField& F);
    void Plan(AField& F);
    int32 Card(const AField& F,int32 Normal) const;
    int32 PetLane()const;
    bool Begin(AField& F);
    void Frame(AField& F,APlayerController& PC,float Dt);
    bool Traverse(AField& F,APlayerController& PC,bool Jump);
    bool Move(AField& F,APlayerController& PC,const FVector& Wish,float Dt);
    FVector RangedTarget(const AField& F,const FHostile& Shooter,FVector Center)const;
    bool Protected(AField& F,const ImpactCue::FAttack& From);
    FVector Dodge(const AField& F,FVector Heading)const;
    bool TryRoll(AField& F,FVector Intent);
    bool Rolling()const;
    void CommitDash(bool Transfer);
    bool MapInput(AField& F,APlayerController& PC,float Dt);
    bool Step(AField& F,float Dt);
    void Steer(const AField& F,const FHostile& Bot,bool& Pursuing,FVector& Route,float& Rate)const;
    void Camera(AField& F,FMinimalViewInfo& View);
    const UProceduralMeshComponent* WorldWeapon(const AField& F)const;
    FTransform CaseSocket(const AField& F,const FTransform& First)const;
    FVector FlashSocket(const AField& F,FVector First,double Pair=0.)const;
    bool Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas);
#if !UE_BUILD_SHIPPING
    bool RollTest=false;
    void Trial(AField& F,APlayerController& PC,float Before);
    void SailTrial(AField& F,APlayerController& PC,float Before);
    void KitTrial(AField& F,APlayerController& PC,float Before);
    void ReviewBrace(AField& F,APlayerController& PC);
#endif
private:
    TSharedPtr<Outland::FState> State;
    int32 Arrival=INDEX_NONE;
    int32 LineFrom=INDEX_NONE;
    int32 Track=INDEX_NONE;
    int32 TerrainDraw=1;
    bool FirstPerson=false;
    bool LeftShoulder=false;
};
