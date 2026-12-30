#include "Crossrail.h"
#include "CrossrailPlots.h"
#include "Causeway.h"
#include "Field.h"
#include "PolarGallery.h"
#include "StormWarden.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCrossrailRules,"Flux.Arena.Crossrail",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxCrossrailRules::RunTest(const FString&)
{
    using namespace Crossrail;
    for(uint32 Seed=0;Seed<256;++Seed)
    {
        const uint32 Base=Seed*0x87145bdeu;
        int Visits=0,Areas=0;
        for(int Wave=1;Wave<=Causeway::Count*2;++Wave)
        {
            const int Plan=Causeway::Card(Base+uint32(Wave)*7919u,Wave);
            if(Plan>=First)
            {
                if(!ValidPlan(Plan-First))return TestTrue(TEXT("Crossrail grid"),false);
                ++Visits;Areas|=1<<((Plan-First)/4);
            }
            if(Wave%16==0)
            {
                if(Visits!=1)return TestTrue(TEXT("One visit in sixteen"),false);
                Visits=0;
            }
            if(Wave%48==0)
            {
                if(Areas!=7)return TestTrue(TEXT("All climates in forty-eight"),false);
                Areas=0;
            }
        }
    }
    FRun Run;
    if(!Run.Ready()||Run.Advance(1,.1,Brake)!=Slowing||Run.Advance(1,.2,Screen)!=Still||
       Run.Pace(false,0.,0.,0.,.1)!=Drag||Run.Pace(true,0.,0.,0.,.1)!=1.f||
       Run.Pace(false,0.,Side+1.,0.,.1)!=1.f||Run.Pace(false,0.,0.,0.,24.1)!=1.f||
       Run.Advance(2,24.2,Screen)!=Refilled||!Run.Ready()||Run.Advance(2,25.,Screen)!=Still||
       Run.Advance(2,25.1,Waiting)!=Still||Run.Advance(2,26.,Screen)!=Protected||
       Run.Block(true,0.,0.,90.,26.)||Run.Block(false,West-1.,0.,90.,26.))
        return TestTrue(TEXT("Pad feet, defense window, boss exclusions"),false);
    for(int I=0;I<Capacity;++I)
        if(!Run.Block(false,0.,0.,90.,27.))return TestTrue(TEXT("Shield charges"),false);
    if(Run.Charges||Run.Ready()||Run.Block(false,0.,0.,90.,27.)||Run.Advance(2,28.,Brake)!=Still)
        return TestTrue(TEXT("No extra shots or pad reuse"),false);
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxCrossrailTrial(AField& F,float Previous)
{
    using namespace Crossrail;
    struct FTrial
    {
        TWeakObjectPtr<AField> Owner;
        int Id=0,Phase=0,Blocks=0,Views=0,Routes=0;
        float Time=0;
        FTransform Initial=FTransform::Identity;
        bool Done=false;
    };
    static FTrial T;
    if(Previous<=0||T.Owner.Get()!=&F){T=FTrial{};T.Owner=&F;}
    if(T.Done)return;
    UWorld* World=F.GetWorld();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* P=F.P.Get();
    auto Fail=[&](const TCHAR* Step)
    {
        UE_LOG(LogTemp,Error,TEXT("Crossrail complete FAIL id=%d phase=%d step=%s"),T.Id,T.Phase,Step);
        F.TrialFail=T.Done=true;FPlatformMisc::RequestExit(false);
    };
    if(!World||!F.Test||!F.TrialMode||!P||!PC||F.Clock>150.f){Fail(TEXT("fixture"));return;}
    auto Shot=[&](const TCHAR* Name)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++T.Views;
    };
    auto Move=[&](FVector At)
    {
        F.SetActorLocation(At+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
    };
    auto Sector=[&](int Wave)
    {
        P->Wave=Wave;
        if(P->JourneyId)
        {
            P->TrekHall=Driftbound::Hall(P->Wave);
            P->TrekSeals=0;P->TrekLane=Driftbound::Collection;P->TrekGun=P->Equipped;
        }
        F.Ready=true;F.Menu=F.Chart=false;F.Wait=0;
        F.Sector();
    };
    if(T.Id==Total)
    {
        Sector(3);
        if(Find(World)||Causeway::Find(World)||T.Views!=5||T.Blocks!=12||T.Routes!=36)
        {Fail(TEXT("sector 3 and totals"));return;}
        UE_LOG(LogTemp,Display,TEXT("Crossrail complete PASS plans=12 routes=36 sweeps=108 choices=24 contacts=12 views=5 legacy=12"));
        T.Done=true;FPlatformMisc::RequestExit(false);return;
    }
    if(T.Phase==0)
    {
        int Seed=757;
        while(Seed<20000&&Causeway::Card(uint32(Seed)+2u*7919u,2)!=First+T.Id)++Seed;
        if(Seed>=20000){Fail(TEXT("find fresh assignment"));return;}
        P->CampaignSeed=F.Seed=Seed;P->JourneyId=T.Id%2;
        P->CacheWave=0;
        if(!T.Id)
        {
            Sector(1);
            if(!Causeway::Find(World)||Find(World)){Fail(TEXT("sector 1"));return;}
        }
        P->Wave=2;
        PolarGallery::Restore44(*P);
        P->ZephyrWave=P->CanopyWave=P->CisternWave=P->SkyvaultWave=P->RailheadWave=
            P->WhitecapWave=P->LongreachWave=P->UndertowWave=2;
        P->CacheMask=5;Sector(2);
        if(P->CacheMask!=5||P->CausewayWave||Find(World)||Causeway::Find(World))
        {Fail(TEXT("1.2 pin"));return;}
        P->CacheWave=0;Sector(2);
        auto* Line=Find(World);
        if(!Line||Line->Sites.Id!=T.Id||P->CausewayWave!=2||P->CacheMask||!Line->Run.Ready())
        {Fail(TEXT("1.3 assignment"));return;}
        const FVector Pad=Line->Sites.Pads[0];
        P->CacheMask=5;Sector(2);
        Line=Find(World);
        if(!Line||Line->Sites.Id!=T.Id||!Line->Sites.Pads[0].Equals(Pad)||P->CacheMask!=5)
        {Fail(TEXT("1.3 pin"));return;}
        if(Line->ArtParts!=3||!Line->Motion.IsValid()||!Line->Motion->GetNumSections())
        {Fail(TEXT("Blender gate"));return;}
        T.Initial=Line->Motion->GetRelativeTransform();
        for(int I=0;I<3;++I)
            if(!Line->Light[I].IsValid()||(I<2&&Line->Light[I]->GetInstanceCount()<36))
            {Fail(TEXT("floor animation"));return;}
        F.Nav.Update(FVector::ZeroVector);
        for(const auto& Goal:{Line->Sites.Pads[0],Line->Sites.Pads[1],FVector(5000.,0.,0.)})
        {
            if(!F.Nav.Walkable(Goal)||!F.Nav.Connected(Goal)){Fail(TEXT("walkable field/hall"));return;}
            ++T.Routes;
        }
        for(auto& Bot:F.Bots){StormWarden::Silence(Bot);if(Bot.Actor)Bot.Actor->Destroy();}
        F.Bots.Reset();F.Left=20;F.BossPending=false;F.Spawn=999;F.Anomaly=0;
        const auto* Capsule=F.GetCapsuleComponent();
        const float Half=Capsule->GetScaledCapsuleHalfHeight();
        const auto Body=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius()+4.f,Half);
        const FCollisionQueryParams Ignore(NAME_None,false,&F);
        auto Open=[&](FVector A,FVector B)
        {
            const FVector H(0,0,Half+8.);
            return !World->SweepTestByChannel(A+H,B+H,FQuat::Identity,ECC_Pawn,Body,Ignore);
        };
        const FVector Fork(1320,0,0),Merge(2180,0,0);
        for(const auto& Landing:Line->Sites.Pads)
            if(!Open(Fork,Landing)||!Open(Landing,Merge)){Fail(TEXT("pad sweep"));return;}
        if(!Open(FVector::ZeroVector,Fork)||!Open(Merge,{3670,0,0})||
           !Open({3670,0,0},{4080,222,0})||!Open({4080,222,0},{4540,222,0})||
           !Open({4540,222,0},{5000,0,0})){Fail(TEXT("hall sweep"));return;}
        F.ToastTime=0;F.GetCharacterMovement()->DisableMovement();
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
        F.Weapon->SetHiddenInGame(true,true);
        Move({631.,0.,0.});
        PC->SetControlRotation(FRotator(8,0,0));
        T.Phase=1;T.Time=F.Clock;return;
    }
    auto* Line=Find(World);
    if(!Line||Line->Sites.Id!=T.Id){Fail(TEXT("lost district"));return;}
    if(T.Phase==1)
    {
        const bool Capture=T.Id%4==0;
        if(F.Clock-T.Time<(Capture?.63f:.105f))return;
        if(T.Initial.Equals(Line->Motion->GetRelativeTransform(),.001f))
        {Fail(TEXT("moving landmark"));return;}
        T.Phase=2;
        if(Capture)
        {
            static const TCHAR* const Images[]={TEXT("CrossrailTram"),TEXT("CrossrailFen"),TEXT("CrossrailRidge")};
            Shot(Images[T.Id/4]);return;
        }
    }
    if(T.Phase==2)
    {
        if(!T.Id)
        {
            F.Age=3.f;F.ToastTime=0;Line->Touch(F);
            if(!Line->Hinted||F.ToastTime<=0){Fail(TEXT("first hint"));return;}
            if(PC->GetHUD())PC->GetHUD()->bShowHUD=true;
            F.Chart=true;T.Phase=3;return;
        }
        T.Phase=4;
    }
    if(T.Phase==3){Shot(TEXT("CrossrailMap"));T.Phase=4;return;}
    if(T.Phase==4)
    {
        F.Chart=false;F.ToastTime=0;
        F.Opening.Siege.Round=1;
        Move(Line->Sites.Pads[0]);Line->Touch(F);
        Move(Line->Sites.Pads[1]);Line->Touch(F);
        if(Line->Run.Mode!=Brake||Line->Run.Pace(false,0.,0.,0.,F.Age)!=Drag||
            Line->Run.Pace(true,0.,0.,0.,F.Age)!=1.f)
        {Fail(TEXT("slow lock"));return;}
        F.Opening.Siege.Round=2;F.Age+=25.f;Line->Touch(F);
        if(!Line->Run.Ready()){Fail(TEXT("no camp"));return;}
        Move(FVector::ZeroVector);Line->Touch(F);
        Move(Line->Sites.Pads[1]);Line->Touch(F);
        if(Line->Run.Mode!=Screen||Line->Run.Charges!=Capacity){Fail(TEXT("screen ready"));return;}
        Move({1283.,0.,0.});Line->Touch(F);
        Line->Advance(World,.05f);
        if(Line->Light[2]->GetInstanceCount()!=76||!Line->Light[2]->IsVisible())
        {Fail(TEXT("active field"));return;}
        if(!T.Id)
        {
            PC->SetControlRotation(FRotator(0,0,0));
            F.ToastTime=0;T.Time=F.Clock;T.Phase=5;return;
        }
        T.Phase=6;
    }
    if(T.Phase==5)
    {
        if(F.Clock-T.Time<.36f)return;
        Shot(TEXT("CrossrailScreen"));T.Phase=6;return;
    }
    if(T.Phase==6)
    {
        const FVector Here=F.GetActorLocation();
        F.Bolt(Here+FVector(80,0,0),Here,1000.f,2.f);
        F.UpdateFX(.05f);
        if(Line->Run.Charges!=Capacity-1||!F.Bolts.IsEmpty())
        {Fail(TEXT("live bolt contact"));return;}
        F.Bolt(Here+FVector(80,0,0),Here,1000.f,2.f);
        F.Bolts.Last().BossStrike=true;
        F.UpdateFX(.05f);
        if(Line->Run.Charges!=Capacity-1||!F.Bolts.IsEmpty())
        {Fail(TEXT("boss contact"));return;}
        ++T.Blocks;++T.Id;T.Phase=0;
    }
}
#endif
