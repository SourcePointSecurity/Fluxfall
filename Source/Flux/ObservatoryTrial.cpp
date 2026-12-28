#include "SkylineVisual.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "SkylineChecks.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAviaryObservatory,"Flux.Aviary.Observatory",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAviaryObservatory::RunTest(const FString&)
{
    int Checks=0;
    const int Line=MoonsailSky::CheckMotion(Checks);
    if(Line!=0)AddError(FString::Printf(TEXT("SkylineChecks.h line %d after %d checks"),Line,Checks));
    return TestTrue(TEXT("Full and quiet timing, accessibility, particle budgets and phase cues"),Line==0&&Checks>1000000);
}
#endif

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "SkylineMotion.h"
#include "SummitSite.h"
#include "StormWarden.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace MoonsailSky::Tour
{
    struct FRun
    {
        FSkylineVisual Visual;
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UFluxSave> Profile;
        TWeakObjectPtr<UMaterialInstanceDynamic> Sky;
        TWeakObjectPtr<UProceduralMeshComponent> First;
        FLinearColor Original;
        FReadback Stats;
        int32 Step=0,Views=0,Checks=0;
        float Age=0,Still=0;
        double BuildMs=0,TickUs=0;
        int Frames=0;
        bool Done=false;
    };

    static bool Inspect(FRun& R,AActor* Venue)
    {
        FOptions O;
        O.Quiet=R.Stats.Quiet;O.ClearSky=R.Stats.ClearSky;O.Weather=R.Stats.Weather;
        int32 Goal=0;
        for(int I=0;I<Count;++I)if(Wants(EPart(I),O))++Goal;
        if(!Venue||R.Stats.Parts!=Goal||R.Stats.Cues!=1||R.Stats.Stage!=-1||
           R.Stats.Signals<Goal||R.Stats.HasSky!=R.Sky.IsValid()||
           R.Stats.Sections>(O.Quiet?18:38)||R.Stats.Triangles>(O.Quiet?18000:35000)||
           R.Stats.Triangles<9000)return false;
        int32 Actual=0;
        TInlineComponentArray<UProceduralMeshComponent*> Meshes(Venue);
        for(auto* C:Meshes)if(C->ComponentHasTag(TEXT("MoonsailObservatory")))
        {
            if(C->GetGenerateOverlapEvents()||C->IsCollisionEnabled()||C->CanEverAffectNavigation()||
               !C->IsRegistered()||C->CastShadow||!C->GetNumSections())return false;
            if(!R.First.IsValid())R.First=C;
            ++Actual;++R.Checks;
        }
        return Actual==Goal;
    }
}

// A deterministic visual comparison on the real Celestial Loom. Combat and
// progression are tested by the guardian trial. This replay uses no live slot.
void FluxObservatoryTrial(AField& F,float Previous)
{
    using namespace MoonsailSky;
    static Tour::FRun R;
    if(R.Owner.Get()!=&F||Previous<=0)
    {
        R.Visual.Clear();R={};R.Owner=&F;R.Profile=F.P.Get();
    }
    if(R.Done)return;
    auto* World=F.GetWorld();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* Move=F.GetCharacterMovement();
    const auto Check=[&](bool Pass,const TCHAR* Label)
    {
        ++R.Checks;
        if(Pass)return true;
        R.Done=F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Observatory FAIL %s step=%d age=%.3f checks=%d parts=%d sections=%d signals=%d"),
            Label,R.Step,R.Age,R.Checks,R.Stats.Parts,R.Stats.Sections,R.Stats.Signals);
        R.Visual.Clear();
        FPlatformMisc::RequestExit(false);
        return false;
    };
    if(!Check(F.Test&&F.TrialMode&&!F.Practice&&!F.Story&&!F.Proof.Active&&!F.TrialFail&&PC&&Move&&World&&
        F.P&&R.Profile.Get()==F.P.Get()&&F.Clock<35.f&&!F.Dead&&
        FParse::Param(FCommandLine::Get(),TEXT("FluxObservatory"))&&FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")),TEXT("requires a disposable, offscreen journey")))return;
    if(F.Clock<.4f)return;
    F.Ready=true;F.Menu=F.Chart=F.Clear=F.SavePending=false;F.Wait=0;F.Spawn=600;F.Left=14;
    F.Trek.Pending=false;F.HasBoss=F.BossPending=false;F.LineOps.Present=false;F.ToastTime=0;
    if(F.Weapon)F.Weapon->SetHiddenInGame(true,true);
    if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
    if(FScreenshotRequest::IsScreenshotRequested())return;
    auto Go=[&](FVector Foot,FVector Look)
    {
        Move->StopMovementImmediately();
        F.SetActorLocation(Foot+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Look-Foot-FVector(0,0,166)).Rotation());
    };
    auto Snap=[&](const TCHAR* Stem)
    {
        const FString Name=FString::Printf(TEXT("Observatory_%s_%s"),R.Stats.Quiet?TEXT("Quiet"):TEXT("Full"),Stem);
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        ++R.Views;
        UE_LOG(LogTemp,Display,TEXT("Observatory view %s"),*Name);
    };
    if(R.Step==0)
    {
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();
        BuildArena(World,48377,1,false,false,false,false,false,false,false,1,false,false,false,5);
        F.Nav.Init(World);
        auto* Venue=SummitPlan::Find(World);
        auto* Rotor=Venue?Venue->Rotor.Get():nullptr;
        if(!Check(Rotor&&Rotor->GetOwner()&&Venue->Zone==5,TEXT("Celestial Loom")))return;
        auto* Owner=Rotor->GetOwner();
        TInlineComponentArray<UStaticMeshComponent*> Skies(Owner);
        for(auto* S:Skies)if(S->ComponentHasTag(TEXT("NightglassStrata")))
            if(auto* M=Cast<UMaterialInstanceDynamic>(S->GetMaterial(0)))
            {
                R.Sky=M;R.Original=M->K2_GetVectorParameterValue(TEXT("Horizon"));
            }
        F.P->JourneyId=0;
        R.Visual.Bind(F);
        if(!Check(!R.Visual.View.IsValid(),TEXT("campaign remains unchanged")))return;
        F.P->JourneyId=1;
        const double Start=FPlatformTime::Seconds();
        R.Visual.Bind(F);
        R.BuildMs=1000.*(FPlatformTime::Seconds()-Start);
        R.Visual.Bind(F);
        R.Stats=R.Visual.Read();
        if(!Check(Tour::Inspect(R,Owner),TEXT("owner, budget, idempotent bind and collision flags")))return;
        const FCollisionQueryParams Ignore(NAME_None,false,&F);
        const FVector StartPoint=SummitPlan::Center(2)+FVector(0,0,258);
        for(int I=0;I<24;++I)
        {
            auto To=StartPoint+FRotator(0,15.*I,0).Vector()*2090.;
            if(!Check(!World->SweepTestByChannel(StartPoint,To,FQuat::Identity,ECC_Pawn,
                    FCollisionShape::MakeCapsule(249.f,253.f),Ignore),TEXT("arena clearance")))return;
        }
        Go(FVector::ZeroVector,FVector(3200,0,270));
        R.Step=1;return;
    }
    const float Dt=FMath::Clamp(F.Clock-Previous,0.f,.05f);
    R.Age+=Dt;
    const int Phase=R.Age<1.65f?-1:R.Age<2.55f?0:R.Age<4.2f?1:R.Age<7.15f?2:3;
    const bool Rest=R.Step==10;
    {
        TGuardValue<float> Motion(F.Tune[6],Rest?0.f:1.f);
        TGuardValue<int32> Flash(F.OutputCab.Applied.Flash,Rest?0:100);
        const double Start=FPlatformTime::Seconds();
        R.Visual.Tick(F,Dt,Phase,Unit(1.f-FMath::Abs(R.Age-5.55f)));
        R.TickUs+=(FPlatformTime::Seconds()-Start)*1000000.;++R.Frames;
    }
    const auto S=R.Visual.Read();
    const bool Arcs=!S.Quiet&&!S.ClearSky&&(S.Weather==1||S.Weather==2);
    if(!Check(S.Parts==R.Stats.Parts&&S.Stage==Phase&&S.Cues==1+FMath::Max(0,Phase),TEXT("state and one-shot cues")))return;
    if(R.Step==1&&R.Age>.23f){Snap(TEXT("Reveal"));++R.Step;}
    else if(R.Step==2&&R.Age>2.f)
    {
        if(!Check(S.Level==1.f&&(!S.HasSky||!R.Sky->K2_GetVectorParameterValue(TEXT("Horizon")).Equals(R.Original,.0001f)),
            TEXT("fully open and venue-local sky")))return;
        Snap(TEXT("Opening"));++R.Step;
    }
    else if(R.Step==3&&R.Age>2.35f)
    {
        Go(FVector::ZeroVector,FVector(3200,0,680));++R.Step;
    }
    else if(R.Step==4&&R.Age>3.1f)
    {
        if(!Check(Arcs?S.Arc>.83f:S.Arc==0.f,TEXT("first coronal arc")))return;
        Snap(TEXT("Current"));++R.Step;
    }
    else if(R.Step==5&&R.Age>3.34f)
    {
        Go(FVector(1920,610,0),FVector(14500,-9020,5020));++R.Step;
    }
    else if(R.Step==6&&R.Age>3.8f)
    {
        if(!Check(S.Level==2.f&&(S.Quiet||FMath::Abs(S.Roll-R.Stats.Roll)>25.f),TEXT("meridian lock")))return;
        Snap(TEXT("Meridian"));++R.Step;
    }
    else if(R.Step==7&&R.Age>4.11f)
    {
        Go(FVector::ZeroVector,FVector(3200,0,270));++R.Step;
    }
    else if(R.Step==8&&R.Age>4.78f)
    {
        if(!Check(Arcs?S.Arc>.83f:S.Arc==0.f,TEXT("solar coronal arc")))return;
        Snap(TEXT("Solar"));++R.Step;
    }
    else if(R.Step==9&&R.Age>5.61f)
    {
        if(!Check(S.Level==3.f&&(S.Quiet||S.Charge>.4f),TEXT("final lock and windup")))return;
        Snap(TEXT("Final"));R.Still=S.Roll;++R.Step;
    }
    else if(R.Step==10)
    {
        if(!Check(S.Roll==R.Still&&S.Arc==0.f,TEXT("live motion reduction")))return;
        if(R.Age>6.65f){Snap(TEXT("Calm"));++R.Step;}
    }
    else if(R.Step==11&&R.Age>9.14f)
    {
        if(!Check(S.Level==0.f&&S.Cues==4&&(!S.HasSky||R.Sky->K2_GetVectorParameterValue(TEXT("Horizon")).Equals(R.Original,.00001f)),
            TEXT("closed with original horizon")))return;
        Snap(TEXT("Settled"));++R.Step;
    }
    else if(R.Step==12&&R.Age>9.48f)
    {
        R.Visual.Clear();R.Visual.Clear();
        if(!Check(!R.First.IsValid()&&!R.Visual.View.IsValid()&&R.Views==8,TEXT("repeatable cleanup")))return;
        R.Visual.Bind(F);R.Visual.Tick(F,.4f,1,1.f);R.Visual.Clear();
        if(!Check(!R.Sky.IsValid()||R.Sky->K2_GetVectorParameterValue(TEXT("Horizon")).Equals(R.Original,.00001f),
            TEXT("interrupted reveal restores sky")))return;
        BuildArena(World,48377,1,false,false,false,false,false,false,false,1,false,false,false,2);
        F.Nav.Init(World);R.Visual.Bind(F);
        if(!Check(SummitPlan::Venue(World)==2&&!R.Visual.View.IsValid(),TEXT("existing Expedition shrine unaffected")))return;
        R.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Observatory complete PASS quiet=%d parts=%d sections=%d triangles=%d cues=%d views=%d checks=%d bindMs=%.3f tickUs=%.3f"),
            int32(S.Quiet),S.Parts,S.Sections,S.Triangles,S.Cues,R.Views,R.Checks,R.BuildMs,R.TickUs/FMath::Max(1,R.Frames));
        FPlatformMisc::RequestExit(false);
    }
}
#endif
