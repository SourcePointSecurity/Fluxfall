#include "KilnRender.h"
#include "Field.h"
#include "Finish.h"
#include "Kiln.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace KilnPresentation
{
static_assert(KilnFire::Cadence==30 && KilnFire::Pitch==34 && KilnFire::Count==5);

static FVector Pivot(int32 Id,int32 Side)
{
    const double Z=Id==30?3.68:Id==33?3.71:2.5;
    return FVector(0,Id==32?(Side?2.72:-2.72):0.,Z);
}

static FTransform Phase(int32 Id,int32 Side,float Degrees)
{
    const FVector Anchor=Pivot(Id,Side);
    const FQuat Q=FRotator(0,0,Id==32 && !Side?-Degrees:Degrees).Quaternion();
    const FVector Feed(Id==32?Degrees*(3.61/63.):0.,0,0);
    return FTransform(Q,Anchor-Q.RotateVector(Anchor)+Feed);
}

static float Stroke(int32 Id,float Kick,float Reload)
{
    constexpr float Distances[]={3.6f,4.4f,3.2f,4.7f,4.2f};
    const float Rack=FMath::Sin(PI*FMath::Clamp((Reload-.65f)*4.f,0.f,1.f));
    return Distances[Id-30]*FMath::Max(FMath::Clamp(Kick,0.f,1.f),Rack);
}

static float Turn(int32 Id,const KilnFire::FStroke& K,float Degrees,float Dt,float Pulse,bool InFlight)
{
    switch(Id){
    case 30:
        // The hand sweeps across the cyan sector once per trigger interval.
        return K.Period>0 ? -60.f+120.f*FMath::Clamp(K.Since/(K.Period+K.Late()),0.f,1.f) : -60.f;
    case 31:
        return FMath::Fmod(Degrees+Dt*K.Spin*1370.f,360.f);
    case 32:
        return K.Choke*63.f;
    case 33:
    {
        const float Delta=FMath::FindDeltaAngleDegrees(Degrees,120.f*K.Stage);
        return FMath::UnwindDegrees(Degrees+FMath::Clamp(Delta,-2540.f*Dt,2540.f*Dt));
    }
    case 34:
        return FMath::Fmod(Degrees+Dt*(Pulse*950.f+(InFlight?122.f:0.f)),360.f);
    default:return 0;
    }
}
}

void FKilnRender::Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action)
{
    Drive.Reset();
    for(auto& Lamp:Lamps)Lamp.Reset();
    Ready=false;
    LastIntensity=-1;
    Model=Handles(Id)?Id:INDEX_NONE;
    Slide=Twist=0;
    // Move only the operator pin. Other receivers retain the original origin.
    static constexpr float SideOffset[]={2.f,2.5f,3.3f,1.95f,2.35f};
    F.Badge->SetRelativeLocation(FVector(0,Model==INDEX_NONE?0.f:-SideOffset[Model-30],0));
    if(Model==INDEX_NONE)return;
    const FString Name(Enamel::Model(Model));
    const int32 Required=Model==32?2:1;
    Ready=Action && Action->GetNumSections()>0 && F.Weapon->GetNumSections()>0 &&
        F.ReloadMag->GetNumSections()>0 && F.VectorParts.Num()>=Required;
    for(int32 I=0;Ready && I<Required;++I)
    {
        auto* Rotor=F.VectorParts[I].Get();
        Lamps[I]=FFluxVectorRig::Load(Rotor,Name+(I?TEXT("_cam"):TEXT("_rotor")),Finish);
        Ready=Rotor->GetNumSections()>0;
    }
    if(!Ready)
    {
        if(Action)Action->ClearAllMeshSections();
        F.ReloadMag->ClearAllMeshSections();
        for(auto& Part:F.VectorParts)Part->ClearAllMeshSections();
        FFluxVectorRig::Load(F.Weapon.Get(),Name+TEXT("_preview"),Finish);
        if(!F.Weapon->GetNumSections())FFluxVectorRig::Load(F.Weapon.Get(),Name+TEXT("_frame"),Finish);
        UE_LOG(LogTemp,Warning,TEXT("Kiln fallback assembly for %s"),*Name);
        return;
    }
    Drive=Action;
    F.ReloadMag->SetRelativeTransform(FTransform::Identity);
    Step(F,0,0);
    RestoreVisibility(F);
}

void FKilnRender::RestoreVisibility(AField& F) const
{
    if(!Ready)return;
    for(int32 I=0;I<(Model==32?2:1);++I)
        F.VectorParts[I]->SetVisibility(F.Weapon->IsVisible());
}

void FKilnRender::Step(AField& F,float ReloadT,float Dt)
{
    auto* Action=Drive.Get();
    if(!Ready || !Action)return;
    const FKiln& K=F.Kiln;
    const float Pulse=F.Swap>0?0.f:FMath::Clamp(F.Kick,0.f,1.f);
    Slide=KilnPresentation::Stroke(Model,Pulse,ReloadT);
    Action->SetRelativeLocation(FVector(-Slide,0,0));
    const bool Flight=Model==34 && K.InFlight();
    Twist=KilnPresentation::Turn(Model,K,Twist,Dt,Pulse,Flight);
    for(int32 I=0;I<(Model==32?2:1);++I)
        F.VectorParts[I]->SetRelativeTransform(KilnPresentation::Phase(Model,I,Twist));

    // No MID allocation or mesh loading during simulation.
    const float State=Model==30?K.Beat:Model==31?K.Spin:Model==32?K.Choke:
        Model==33?K.Stage/3.f:Flight?.74f+.24f*FMath::Sin(17.f*F.Clock):0.f;
    const float Light=FMath::RoundToInt(State*24.f)/24.f;
    if(LastIntensity==Light)return;
    LastIntensity=Light;
    const FLinearColor Color=Model==30?(K.Beat>0?FLinearColor(.04f,.89f,1):FLinearColor(1,.155f,.023f)):
        Model==31?FLinearColor(1,.52f,.095f):Model==32?FLinearColor(1,.25f,.03f):
        Model==33?FLinearColor(.12f,.76f,1):FLinearColor(.11f,1,.61f);
    for(auto& Weak:Lamps)if(auto* Lamp=Weak.Get())
        Lamp->SetVectorParameterValue(TEXT("Color"),Color*(2.1f+Light*2.55f));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKilnPoseTest,"Flux.Kiln.Mechanisms",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FKilnPoseTest::RunTest(const FString&)
{
    using namespace KilnPresentation;
    for(int32 Id=30;Id<=34;++Id)
    {
        TestTrue(TEXT("Family eligible"),FKilnRender::Handles(Id));
        TestTrue(TEXT("Action returns home"),Stroke(Id,0,0)==0);
        TestTrue(TEXT("Reload rack and recoil agree"),FMath::IsNearlyEqual(Stroke(Id,1,0),Stroke(Id,0,.775f)));
        for(int32 I=0;I<=(Id==32?1:0);++I)
        {
            const FVector P=Pivot(Id,I);
            for(int32 N=0;N<=120;++N)
            {
                const float A=N/120.f;
                const double Feed=Id==32?3.61*A:0.;
                if(!Phase(Id,I,A*(Id==32?63.f:360.f)).TransformPosition(P).Equals(P+FVector(Feed,0,0),.0001))
                {
                    AddError(TEXT("Mechanism left its bore"));
                    return false;
                }
            }
        }
    }
    KilnFire::FStroke K;
    K.Spin=1;K.Choke=1;K.Stage=1;
    TestTrue(TEXT("Turbine coasting"),Turn(31,K,0,.1f,0,false)>100);
    TestTrue(TEXT("Paired choke"),Turn(32,K,0,0,0,false)==63);
    TestTrue(TEXT("Burst index"),Turn(33,K,0,.1f,0,false)==120);
    TestTrue(TEXT("Flight indicator"),Turn(34,K,0,.1f,0,true)>0);
    return true;
}
#endif
