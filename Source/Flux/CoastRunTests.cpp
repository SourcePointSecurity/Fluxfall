#include "CoastRun.h"

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"

const TCHAR* CoastRun::FChannel::Inspect(AField& Player,int Expected,int& Paid)
{
    if(!Player.Test||!Player.TrialMode||!Open()||Kind!=Expected||Rigs.Num()!=MountCount(Kind,Rich))
        return TEXT("crossing plan or regional mount count");
    const auto* Owner=StripeMesh->GetOwner();
    auto Check=[&](const UPrimitiveComponent* Item){
        return IsValid(Item)&&Item->GetOwner()==Owner&&Item->IsRegistered()&&!Item->CastShadow&&
            !Item->IsCollisionEnabled()&&!Item->CanEverAffectNavigation()&&!Item->GetGenerateOverlapEvents()&&
            !Item->GetRelativeTransform().ContainsNaN();
    };
    auto Geometry=[&](UProceduralMeshComponent* Item){
        if(!Check(Item)||!Item->GetNumSections())return false;
        int Tris=0;
        for(int I=0;I<Item->GetNumSections();++I)
        {
            const auto* Section=Item->GetProcMeshSection(I);
            if(!Section||Section->bEnableCollision||!Item->GetMaterial(I))return false;
            Tris+=Section->ProcIndexBuffer.Num()/3;
        }
        return Tris>0&&Tris<=32768;
    };
    if(!Geometry(StripeMesh.Get())||!Check(Gauges.Get())||Gauges->GetInstanceCount()!=Routes*8)
        return TEXT("crossing mesh or lane charges");
    if((Kind==Wildcoast::Stadium)!=Geometry(Audience.Get()))return TEXT("crossing audience");
    if(Rich&&(!Check(Particles.Get())||!Light.IsValid()||!Light->IsRegistered()||Light->CastShadows))
        return TEXT("crossing quality assets");
    if(!Rich&&(Particles.IsValid()||Light.IsValid()))return TEXT("crossing low detail budget");
    for(const auto& Rig:Rigs)
    {
        if(!Geometry(Rig.Body.Get()))return TEXT("crossing body");
        if(Kind==Wildcoast::Island&&(!Geometry(Rig.Port.Get())||!Geometry(Rig.Starboard.Get())))
            return TEXT("crossing ray hinge meshes");
    }

    // Use the same detector and payment code as the actual capsule. These
    // are isolated trials with HUD and audio feedback suppressed. Never
    // teleport the player through pickups or alter the well circuit.
    TGuardValue<float> ToastHold(Player.ToastTime,7.f),DashHold(Player.DashCD,1.5f),
        TurboHold(Player.Turbo,0.f);
    TGuardValue<bool> HintHold(Hinted,true);
    FCourse Blank;
    Blank.Route=Course.Route;
    TGuardValue<FCourse> Restore(Course,Blank);
    Player.Nav.Update(FVector::ZeroVector);
    for(int I=0;I<Routes;++I)
    {
        const auto& P=Course.Route.Sites[I];
        for(int U=-680;U<=680;U+=68)for(int V:{-296,0,296})
        {
            const FVector At(P.WorldX(U,V),P.WorldY(U,V),0.);
            if(!Player.Nav.Walkable(At)||!Player.Nav.Connected(At))return TEXT("crossing navigation");
        }
        for(int Sign:{-1,1})
        {
            auto Pass=[&](int Direction)
            {
                for(int Frame=0;Frame<=18;++Frame)
                {
                    const double U=Direction*(Frame*70.-630.);
                    const FVector At(P.WorldX(U,0.),P.WorldY(U,0.),96.);
                    Sample(Player,At,.067f);
                }
            };
            Course=Blank;
            Player.DashCD=2.5f;
            Player.Turbo=Sign<0?0.f:12.f;
            Pass(Sign);
            if(Course.LastRoute!=I||Course.ExitSign!=Sign||Player.DashCD!=0.f||
               Player.Turbo!=(Sign<0?Boost:12.f))return TEXT("crossing reward");
            ++Paid;
            const double Stamp=Course.Finish;
            Player.DashCD=1.8f;
            Pass(-Sign);
            if(Course.Finish!=Stamp||Player.DashCD!=1.8f)return TEXT("crossing reverse cooldown");
        }
    }
    const auto Full=Limits(Rich,true,true,true,false);
    const auto Start=Rigs[0].Body->GetRelativeTransform();
    for(int I=0;I<8;++I)Drive(Full,.091);
    if(Rigs[0].Body->GetRelativeTransform().Equals(Start,.00001))
        return TEXT("crossing frozen sculpture");
    if(Kind==Wildcoast::Island)
    {
        for(const auto& Rig:Rigs)
        {
            const auto Body=Rig.Body->GetRelativeTransform();
            if(!Body.TransformPosition(FVector(0,-64.,0)).Equals(Rig.Port->GetRelativeLocation(),.01)||
               !Body.TransformPosition(FVector(0,64.,0)).Equals(Rig.Starboard->GetRelativeLocation(),.01))
                return TEXT("crossing separated fin");
        }
    }
    const int ExpectedFX=Wake+(Kind==Wildcoast::Stadium?Sections*Seats:Rigs.Num()*Fragments);
    if(Rich&&(!Particles->IsVisible()||Particles->GetInstanceCount()!=ExpectedFX||
       ExpectedFX>MaxParticles||Light->Intensity<=0.f))return TEXT("crossing active signals");
    for(int Mode=0;Mode<5;++Mode)
    {
        const auto Quiet=Limits(Rich&&Mode!=4,Mode!=0,Mode!=1,Mode!=2,Mode==3);
        const auto Before=Rigs[0].Body->GetRelativeTransform();
        const double Time=Visual;
        Drive(Quiet,.001);
        if(AllowSpray()||(Rich&&(Particles->IsVisible()||Light->Intensity!=0.f))||
           !Gauges->IsVisible()||!StripeMesh->IsVisible())return TEXT("crossing visibility guard");
        Drive(Quiet,.081);
        if(!Quiet.Animate&&(Visual!=Time||!Before.Equals(Rigs[0].Body->GetRelativeTransform(),.00001)))
            return TEXT("crossing motion guard");
        Drive(Full,.001);
        if(Rich&&(!Particles->IsVisible()||Light->Intensity<=0.f))return TEXT("crossing effects restore");
    }
    return nullptr;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "CoastRunProof.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCoastCrossings,"Flux.Arena.CoastRun",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxCoastCrossings::RunTest(const FString&)
{
    CoastRun::Audit::FTally Counts;
    if(const char* Issue=CoastRun::Audit::Exercise(Counts))
        return TestTrue(ANSI_TO_TCHAR(Issue),false);
    AddInfo(FString::Printf(TEXT("CoastRun maps=%d crossings=%d passes=%d rejections=%d poses=%d"),
        Counts.Maps,Counts.Crossings,Counts.Sweeps,Counts.Refusals,Counts.Poses));
    return TestTrue(TEXT("All district mirrors, both directions, reactions and motion guards"),
        Counts.Maps==Wildcoast::Count*2&&Counts.Crossings==Counts.Maps*CoastRun::Routes&&
        Counts.Sweeps==30720&&Counts.Refusals==28416&&Counts.Poses==43200);
}
#endif
