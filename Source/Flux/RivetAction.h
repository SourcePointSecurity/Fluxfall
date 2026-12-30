#pragma once
#include "CoreMinimal.h"
#include "RivetCycle.h"
#include "ReceiverMotion.h"
class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

struct FRivetAction
{
    static bool Classic();
    static bool Machined(int32 Id);
#if !UE_BUILD_SHIPPING
    bool HasMachined()const{return Fitted;}
#endif
    void Reset();
    void Bind(AField& F,int32 Family,UProceduralMeshComponent* Action);
    void Press(int32 Family,float Interval,int32 Hand=0,int32 Units=1);
    void Carry(AField& F,float Reload,float Dt);
    const ReceiverMotion::FPose& Support()const{return Handling;}
    void Step(AField& F,float Reload,float Dt);
    bool Replaces(int32 Family)const{return Family==Model&&Ready;}
    bool Port(const AField& F,FVector& At,FVector& Direction)const;
#if !UE_BUILD_SHIPPING
    int32 Live()const;
    int32 Peak=0,Reports=0,Launches=0,Bounces=0,Pumps=0;
#endif
private:
    using FMesh=TWeakObjectPtr<UProceduralMeshComponent>;
    struct FSpent
    {
        FMesh Part;
        Rivet::FBody Body;
        Rivet::EDie Die=Rivet::EDie::Short;
        FVector Velocity=FVector::ZeroVector;
        FVector Axis=FVector::ForwardVector;
        FQuat Rest=FQuat::Identity;
        float Radius=0,Size=0,AngularSpeed=0;
        bool Settling=false;
    };
    FSpent Casings[Rivet::PoolSize];
    FMesh Track,Slide,Valve,Mist,Existing,Jacket,Dial;
    TWeakObjectPtr<UMaterialInstanceDynamic> JacketInk,DialInk;
    bool Fitted=false;
    TWeakObjectPtr<UMaterialInstanceDynamic> MistInk,ValveInk,RailInk,SlideInk;
    Rivet::FCycle Cycle;
    ReceiverMotion::FArm Shoulder;
    ReceiverMotion::FPose Handling;
    uint32 Sequence=0;
    int32 Model=INDEX_NONE,HandIndex=0,Count=1,Shade=-1,Released=0,BoundGun=INDEX_NONE;
    float Quiet=0;
    bool Ready=false,Reed=false;
    FSpent* Acquire(AField& F,Rivet::EDie Die);
    void Eject(AField& F,bool Link,int32 J);
    void Update(AField& F,FSpent& Shell,float Dt);
    void Show(AField& F,float Reload);
};
#if !UE_BUILD_SHIPPING
void FluxRivetArtTrial(AField& F,float Previous);
#endif
