#include "Causeway.h"
#include "CausewayPlots.h"
#include "CrossrailPlots.h"
#include "Field.h"
#include "PolarGallery.h"
#include "StormWarden.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCausewayDeck,"Flux.Arena.Causeway",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxCausewayDeck::RunTest(const FString&)
{
    for(uint32 Seed=1;Seed<=128;++Seed)
    for(int Pass=0;Pass<3;++Pass)
    {
        bool Seen[Causeway::Count]={};
        int Prior=Pass*Causeway::First;
        for(int I=0;I<Causeway::Count;++I)
        {
            const int Wave=Pass*Causeway::Count+I+1;
            const uint32 Start=Seed*2642269187u;
            const int Id=Causeway::Card(Start+uint32(Wave)*7919u,Wave);
            if(Id<0||Id>=Causeway::Count||Seen[Id])return TestTrue(TEXT("Complete Causeway deck"),false);
            Seen[Id]=true;
            if(Wave==1&&(Id<Causeway::First||Id>=Crossrail::First))return TestTrue(TEXT("Opening bell"),false);
            if(Wave==2&&Id<Crossrail::First)return TestTrue(TEXT("Foyer choice"),false);
            if(Wave==3&&Id>=Causeway::First)return TestTrue(TEXT("Classic district"),false);
            if(Id<Causeway::First)
            {
                ++Prior;
                if(Id!=Zephyr::Card(Start+uint32(Prior)*7919u,Prior))
                    return TestTrue(TEXT("Prior deck order"),false);
            }
            else if(Id>=Crossrail::First)
            {
                if(!Crossrail::ValidPlan(Id-Crossrail::First))return TestTrue(TEXT("Rail plan"),false);
            }
            else if(!Causeway::ValidPlan(Id-Causeway::First))return TestTrue(TEXT("Authored plan"),false);
        }
    }
    for(int Side:{1,2})
    {
        Causeway::FRun Run;
        if(Run.Enter(Side,0,90,1)||Run.Enter(0,60000,90,1)||Run.Enter(0,0,508,1)||
           !Run.Enter(0,0,90,1)||Run.Enter(0,0,90,1)||!Run.Enter(Side,0,90,1)||
           Run.Enter(Side,0,90,1)||!Run.Enter(3-Side,0,90,101)||Run.Paid()!=3||
           Run.Rearm(130)||!Run.Rearm(131)||!Run.Live(0)||Run.Live(1))
            return TestTrue(TEXT("Bell order, guards, refill"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxCausewayTrial(AField& F,float Previous)
{
    struct FTrial
    {
        TWeakObjectPtr<AField> Owner;
        int Id=0,Phase=0,Charges=0,Old=0,Views=0;
        float Time=0;
        bool Finished=false;
    };
    static FTrial T;
    if(Previous<=0||T.Owner.Get()!=&F){T=FTrial{};T.Owner=&F;}
    if(T.Finished)return;
    auto* World=F.GetWorld();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* P=F.P.Get();
    auto Fail=[&](const TCHAR* Error)
    {
        UE_LOG(LogTemp,Error,TEXT("Causeway complete FAIL id=%d phase=%d %s"),T.Id,T.Phase,Error);
        F.TrialFail=T.Finished=true;FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!World||!P||!PC||F.Clock>180.f){Fail(TEXT("fixture"));return;}
    if(T.Id==Causeway::Total)
    {
        if(T.Charges!=54||T.Views!=3||T.Old!=18){Fail(TEXT("totals"));return;}
        UE_LOG(LogTemp,Display,TEXT("Causeway complete PASS districts=18 charges=54 old=18 views=3"));
        T.Finished=true;FPlatformMisc::RequestExit(false);return;
    }
    if(T.Phase==0)
    {
        F.Ready=true;F.Menu=F.Chart=false;
        P->CampaignSeed=F.Seed=757;
        P->JourneyId=T.Id%2;
        P->Wave=PolarGallery::Sector(F.Seed,Causeway::First+T.Id);
        if(!P->Wave){Fail(TEXT("lookup"));return;}
        if(P->JourneyId)
        {
            P->TrekHall=Driftbound::Hall(P->Wave);
            P->TrekSeals=0;P->TrekLane=Driftbound::Collection;P->TrekGun=P->Equipped;
        }
        PolarGallery::Restore44(*P);
        P->ZephyrWave=P->CanopyWave=P->CisternWave=P->SkyvaultWave=P->RailheadWave=
            P->WhitecapWave=P->LongreachWave=P->UndertowWave=P->Wave;
        P->CacheMask=5;
        F.Sector();
        const auto OldDistrict=FluxDistrictName(F.LayoutSeed,false,false,false,false,false,false,false,
            P->Wave,false,false,false,false,true);
        if(P->CacheMask!=5||P->CausewayWave||F.District!=OldDistrict||Causeway::Find(World))
        {Fail(TEXT("legacy 1.2 pin"));return;}
        ++T.Old;
        P->CacheWave=0;F.Sector();
        auto* Region=Causeway::Find(World);
        if(!Region||Region->Sites.Id!=T.Id||P->CausewayWave!=P->Wave||P->CacheMask)
        {Fail(TEXT("new draw"));return;}
        const auto Character=F.District;
        P->CacheMask=5;F.Sector();
        Region=Causeway::Find(World);
        if(!Region||Region->Sites.Id!=T.Id||Character!=F.District||P->CacheMask!=5)
        {Fail(TEXT("new pin"));return;}
        if(Region->ArtParts!=5){Fail(TEXT("Blender assembly"));return;}
        for(int I=0;I<3;++I)
        {
            if(!Region->Light[I].IsValid()||!Region->Wheels[I].IsValid()||
               !Region->Wheels[I]->GetNumSections()||Region->Light[I]->GetInstanceCount()<37)
            {Fail(TEXT("reactive fixtures"));return;}
        }
        F.Nav.Update(FVector::ZeroVector);
        for(const auto& Node:Region->Sites.Bells)
            if(!F.Nav.Walkable(Node)||!F.Nav.Connected(Node)){Fail(TEXT("node access"));return;}
        for(auto& Bot:F.Bots){StormWarden::Silence(Bot);if(Bot.Actor)Bot.Actor->Destroy();}
        F.Bots.Reset();F.Left=20;F.BossPending=false;F.Spawn=999;
        F.Anomaly=0;F.ToastTime=0;
        F.GetCharacterMovement()->DisableMovement();
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
        F.Weapon->SetHiddenInGame(true,true);
        if(T.Id%6==0)
        {
            const FVector Camera=Region->Sites.Bells[0]+FVector(-1180,-204,98);
            F.SetActorLocation(Camera,false,nullptr,ETeleportType::TeleportPhysics);
            PC->SetControlRotation((Region->Sites.Bells[0]+FVector(0,0,401)-Camera).Rotation());
        }
        T.Time=F.Clock;T.Phase=1;return;
    }
    auto* Region=Causeway::Find(World);
    if(!Region||Region->Sites.Id!=T.Id){Fail(TEXT("lost sector"));return;}
    if(T.Phase==1&&T.Id%6==0)
    {
        if(F.Clock-T.Time<.67f)return;
        const auto Name=FString::Printf(TEXT("Causeway%d"),T.Id/6);
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        ++T.Views;T.Phase=2;return;
    }
    F.HP=F.P->MaxHP()*.45f;F.Magic.Mana=0;F.Shield=0;F.DashCD=3;F.HeroCD=10;
    const int Second=T.Id%2?1:2;
    for(int Index:{0,Second,3-Second})
    {
        F.SetActorLocation(Region->Sites.Bells[Index]+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        const int Before=Region->Run.Paid();
        Region->Touch(F);Region->Touch(F);
        if(Region->Run.Paid()!=Before+1){Fail(TEXT("credit once"));return;}
        ++T.Charges;
    }
    if(Region->Run.Paid()!=3||F.DashCD>0||F.Magic.Mana<F.Magic.MaxMana||F.Shield<=0||
       F.HeroCD>4||F.HP<=.65f*P->MaxHP()){Fail(TEXT("payout"));return;}
    ++T.Id;T.Phase=0;
}
#endif
