#pragma once
#include "CoreMinimal.h"
#include "WildcoastPlan.h"
#include "CoastRunKinetics.h"

class AActor;
class AField;
class UWorld;
class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMesh;
class UMaterialInterface;

namespace CoastRun
{
// The region actor owns every component, including the two independently
// hinged ray fins. Handles are weak so destroying the district retires all
// visual state with no jobs, timers, actor searches or audio loops to stop.
struct FMountRig
{
    TWeakObjectPtr<UProceduralMeshComponent> Body,Port,Starboard;
    FTransform Base=FTransform::Identity;
    double Phase=0.;
    void Place(int Kind,const FPose& Frame)const;
};

struct FChannel
{
    TWeakObjectPtr<UProceduralMeshComponent> StripeMesh,Audience;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Gauges,Particles;
    TWeakObjectPtr<UPointLightComponent> Light;
    TArray<FMountRig> Rigs;
    TArray<FTransform> GaugeBatch,ParticleBatch;
    FCourse Course;
    FLimits Budget;
    int Kind=INDEX_NONE,LastKey=INDEX_NONE;
    bool Rich=false,Hinted=false;
    double Visual=0.,UntilUpdate=0.,NextQuality=0.;
    bool HighFX=false;

    void Begin(AActor* Owner,int PlanId,const TArray<Wildcoast::FMount>& Fords,
               const TArray<Wildcoast::FMount>& Peaks,UStaticMesh* Cube,UMaterialInterface* Signal,bool Full);
    void Visit(AField& Player,float Dt);
    void Tick(UWorld* World,float Dt);
    void Drive(FLimits Settings,double Dt);
    void ShowGauges();
    void Atmosphere();
    void Illuminate();
    bool Open()const{return Course.Route.Built==Routes&&StripeMesh.IsValid()&&Gauges.IsValid();}
    bool AllowSpray()const{return Budget.Particles;}
    template<class DrawBox>
    void Mark(float CenterX,float CenterY,float Scale,const DrawBox& Box)const
    {
        if(!Open())return;
        Course.Plot(CenterX,CenterY,Scale,[&](float X,float Y,float W,float H,bool Ready){
            Box(X-W-1.6f,Y-H-1.6f,W*2+3.2f,H*2+3.2f,FLinearColor(.006f,.014f,.031f));
            Box(X-W,Y-H,W*2,H*2,Ready?FLinearColor(.16f,1.f,.91f):FLinearColor(.31f,.44f,.52f));
        });
    }
#if !UE_BUILD_SHIPPING
    const TCHAR* Inspect(AField& Player,int Expected,int& Paid);
#endif
private:
    void Sample(AField& Player,const FVector& At,float Dt);
};
}
