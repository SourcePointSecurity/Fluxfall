#include "HeirloomMotion.h"
#include "Heirloom.h"
#include "Field.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxHeirloomTest,"Flux.Heirloom.Transit",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxHeirloomTest::RunTest(const FString&)
{
    using namespace HeirloomMotion;
    for(int32 I=0;I<=64;++I)
    {
        const float Approach=float(I)/64;
        const FPose Start=Solve(Approach,-1);
        const FPose Touch=Solve(Approach,0);
        if(Start.Pitch!=Touch.Pitch||Start.Rose!=Touch.Rose||Start.SeedSize!=0)
            return TestTrue(TEXT("Pickup starts from the last pose"),false);
        for(int32 J=0;J<=240;++J)
        {
            const FPose P=Solve(Approach,float(J)*Lifetime/240.f);
            if(!(P.Pitch>=0&&P.Pitch<77&&P.Lock[0]>=-64&&P.Lock[1]>=-64&&P.SeedSize>=0&&P.SeedSize<=1&&
                 P.Scale>0&&P.Scale<=1&&P.Bloom>=0&&P.Bloom<3&&(!P.SeedSize||P.Pitch>39.f)))
                return TestTrue(TEXT("Hinge, clasp, signal and iris ranges"),false);
        }
    }
    TestEqual(TEXT("Soft approach"),Nearness(545.f),0.f);
    TestEqual(TEXT("Ready outside collection"),Nearness(205.f),1.f);
    TestEqual(TEXT("Closed by lifetime"),Solve(1.f,Lifetime).SeedSize,0.f);
    TestEqual(TEXT("Common"),Layer(0),0);
    TestEqual(TEXT("Epic"),Layer(3),399);
    TestEqual(TEXT("Legendary"),Layer(4),398);
    TestEqual(TEXT("Polaris"),Layer(9),398);
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "StormWarden.h"
#include "UnrealClient.h"

void FluxHeirloomTrial(AField& F,float Previous)
{
    struct FVisit
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<AActor> Actor;
        FVector Site=FVector::ZeroVector,Axis=FVector::ForwardVector;
        float Since=0;
        int32 Step=0,Bit=0,Count=0,Prize=INDEX_NONE,Views=0;
        bool Done=false;
    };
    static FVisit R;
    if(Previous<=0||R.Owner.Get()!=&F){R=FVisit{};R.Owner=&F;}
    if(R.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* P=F.P.Get();
    auto* Move=F.GetCharacterMovement();
    const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ClassicChest"));
    auto Finish=[&](const TCHAR* Why)
    {
        R.Done=true;
        if(Why||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Heirloom complete FAIL %s step=%d time=%.3f"),Why?Why:TEXT("prior failure"),R.Step,F.Clock);
        }
        else UE_LOG(LogTemp,Display,TEXT("Heirloom complete PASS classic=%d views=%d gun=%d caches=%d"),int(Legacy),R.Views,R.Prize,R.Count);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Automation||!P||!PC||!Move)
    {Finish(TEXT("requires an isolated FluxTrial"));return;}
    if(F.Clock<.24f)return;
    if(F.Clock>16||F.Dead){Finish(TEXT("timeout"));return;}
    const float T=F.Clock-R.Since;
    const auto Next=[&](int32 Step){R.Since=F.Clock;R.Step=Step;};
    const auto Snap=[&](const TCHAR* Suffix)
    {
        const FString Name=FString(Legacy?TEXT("HeirloomClassic"):TEXT("Heirloom"))+Suffix;
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("Heirloom view %s at %.3f"),*Name,F.Clock);
        ++R.Views;
    };
    const auto Rig=[&](){return F.Valises.Chests.FindByPredicate([](const Heirloom::FBoxRig& Box){return Box.Owner==R.Actor;});};
    const auto Count=[&](){int32 N=0;for(auto& S:F.Supplies)N+=S.Type==4;return N;};
    auto Locate=[&](float D,float Angle,float AimZ)
    {
        FVector Here=R.Site+R.Axis.RotateAngleAxis(Angle,FVector::UpVector)*D+FVector(0,0,96);
        F.SetActorLocation(Here,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((R.Site+FVector(0,0,AimZ)-Here-FVector(0,0,68)).Rotation());
    };
    F.Ready=true;F.Menu=F.Chart=false;F.Evade=2;F.SavePending=false;
    if(R.Step==0)
    {
        F.Seed=P->CampaignSeed=757;P->Wave=1;P->CacheWave=0;F.Sector();
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();F.Left=20;F.Spawn=999;F.BossPending=false;F.Anomaly=0;
        F.ToastTime=0;F.LineOps.Present=false;Move->DisableMovement();
        R.Count=Count();
        if(R.Count<=0||R.Count>8||F.Valises.Chests.Num()!=(Legacy?0:R.Count))
        {Finish(TEXT("incomplete chest bindings"));return;}
        for(const auto& S:F.Supplies)if(S.Type==4&&!R.Bit)
        {
            for(int I=0;I<12;++I)
            {
                const FVector Axis=FVector::ForwardVector.RotateAngleAxis(30*I,FVector::UpVector);
                if(!F.Nav.Walkable(S.Pos+Axis*330.)||!F.Nav.Walkable(S.Pos+Axis*150.))continue;
                R.Axis=Axis;R.Bit=S.CacheBit;R.Site=S.Pos;R.Actor=S.Actor;break;
            }
        }
        if(!R.Bit||!R.Actor.IsValid()||P->CacheMask){Finish(TEXT("missing clear site"));return;}
        const auto* Shell=Cast<UProceduralMeshComponent>(R.Actor->GetRootComponent());
        if(!Shell||!Shell->GetNumSections()||Shell->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)
        {Finish(TEXT("far shell"));return;}
        if(!Legacy)
        {
            const auto* V=Rig();
            if(!V||V->Detail){Finish(TEXT("initial tier"));return;}
            for(auto& Part:V->Part)if(!Part.IsValid()||!Part->IsRegistered()||!Part->GetNumSections()||
                Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision){Finish(TEXT("moving attachment"));return;}
        }
        Locate(330,0,65);Next(1);return;
    }
    if(R.Step==1)
    {
        if(T<.52f)return;
        if(!Legacy&&(!Rig()||!Rig()->Detail||!Rig()->Chimed||Rig()->Approach<.4f))
        {Finish(TEXT("approach"));return;}
        Snap(TEXT("Approach"));Next(2);return;
    }
    if(R.Step==2)
    {
        if(T<.24f)return;
        const float U=HeirloomMotion::Ease(.24f,.84f,T);
        Locate(330-166*U,24*U,67);
        if(T<1.f)return;
        if(!Legacy&&(!Rig()||Rig()->Part[Heirloom::Lid]->GetRelativeRotation().Pitch<4.f||
            Rig()->Part[Heirloom::Right]->GetRelativeRotation().Pitch>-25.f))
        {Finish(TEXT("latch movement"));return;}
        if(Count()!=R.Count||P->CacheMask){Finish(TEXT("early collection outside 155 cm"));return;}
        Snap(TEXT("Latch"));Next(3);return;
    }
    if(R.Step==3)
    {
        if(T<.24f)return;
        // Teleport the player only. AField::Simulate owns the volume and award.
        Locate(148,24,80);
        Next(4);return;
    }
    if(R.Step==4)
    {
        if(T<.14f)return;
        if(P->CacheMask!=R.Bit||Count()!=R.Count-1||F.Trails.IsEmpty())
        {Finish(TEXT("real award and cache bit"));return;}
        R.Prize=F.Trails.Last().Id;
        if(!P->Owned.Contains(R.Prize)||P->LootColor(R.Prize)!=F.Trails.Last().Tint)
        {Finish(TEXT("loot identity"));return;}
        if(!Legacy)
        {
            const auto* V=Rig();
            if(!V||V->Elapsed<=0||V->Tint!=P->LootColor(R.Prize)||!V->Lamp[Heirloom::Case].IsValid()||
               !V->Glow.IsValid()||!V->Beacon.IsValid()||V->Beacon->IsVisible())
            {Finish(TEXT("reward matched rarity and suppressed the beacon"));return;}
            const auto Hue=V->Lamp[Heirloom::Case]->K2_GetVectorParameterValue(TEXT("Color"));
            const auto Expected=V->Tint*HeirloomMotion::Solve(V->AtTouch,V->Elapsed).Bloom;
            if(!Hue.Equals(Expected,.002f)){Finish(TEXT("dynamic rarity lamp"));return;}
        }
        Snap(TEXT("Open"));Next(5);return;
    }
    if(R.Step==5)
    {
        // Keep the typical first-person camera. Let the player back up for the full seal.
        if(T>.09f)Locate(148+70*HeirloomMotion::Ease(.09f,.28f,T),24,75);
        if(T<.36f)return;
        if(!Legacy&&(!Rig()||!Rig()->Part[Heirloom::Seed]->IsVisible()||
            Rig()->Part[Heirloom::Lid]->GetRelativeRotation().Pitch<65))
        {Finish(TEXT("prize seal"));return;}
        Snap(TEXT("Reward"));Next(6);return;
    }
    if(R.Step==6)
    {
        if(T<.86f||FScreenshotRequest::IsScreenshotRequested())return;
        if(R.Actor.IsValid()||P->CacheMask!=R.Bit||Count()!=R.Count-1||
           F.Valises.Chests.Num()!=(Legacy?0:R.Count-1)){Finish(TEXT("release cleanup"));return;}
        Snap(TEXT("Clear"));Next(7);return;
    }
    if(T<.25f||FScreenshotRequest::IsScreenshotRequested())return;
    F.Sector();
    if(P->CacheMask!=R.Bit||Count()!=R.Count-1||F.Supplies.ContainsByPredicate([](const FSupply& S){return S.Type==4&&S.CacheBit==R.Bit;}))
    {Finish(TEXT("no duplicate after sector rebuild"));return;}
    // Exercise a mid-animation reset on another real site where available.
    const int NextSite=F.Supplies.IndexOfByPredicate([](const FSupply& S){return S.Type==4;});
    if(NextSite>=0)
    {
        const TWeakObjectPtr<AActor> Retired=F.Supplies[NextSite].Actor;
        F.Trigger(NextSite);
        F.Sector();
        if(Retired.IsValid()||Count()!=R.Count-2||F.Valises.Chests.Num()!=(Legacy?0:R.Count-2))
        {Finish(TEXT("reset in mid-release"));return;}
    }
    Finish(nullptr);
}
#endif
