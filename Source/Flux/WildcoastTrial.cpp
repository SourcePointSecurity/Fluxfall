#include "Wildcoast.h"
#if !UE_BUILD_SHIPPING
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

void Wildcoast::Trial(AField& F,float Before)
{
    struct FProbe
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UProceduralMeshComponent> LastStripe;
        int Crossed=0,Retired=0,InPvE=0;
        int Id=0,Phase=0,Wells=0,Legacy=0,Views=0,Bridges=0,Hits=0,Maps=0;
        float Since=0;
        bool Complete=false;
    };
    static FProbe T;
    if(Before<=0||T.Owner.Get()!=&F){T=FProbe{};T.Owner=&F;}
    if(T.Complete)return;
    auto* World=F.GetWorld();
    auto* P=F.P.Get();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto Fail=[&](const TCHAR* Reason){
        T.Complete=F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Wildcoast complete FAIL id=%d phase=%d %s"),T.Id,T.Phase,Reason);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!P||!PC||!World||F.Clock>180.f){Fail(TEXT("fixture"));return;}
    if(T.Id==Count)
    {
        if(T.Legacy!=Count||T.Wells!=Count*Sites||T.Hits!=Count||T.Views!=Regions*2||T.Bridges<Count*2||T.Maps!=Regions){
            Fail(TEXT("totals"));return;
        }
        if(T.Crossed!=Count*CoastRun::Routes*2||T.InPvE!=Count/2||T.Retired!=Count*2-1)
        {Fail(TEXT("crossing totals"));return;}
        UE_LOG(LogTemp,Display,TEXT("CoastRun complete PASS maps=%d pve=%d routes=%d rewards=%d retired=%d"),
            T.Id,T.InPvE,T.Id*CoastRun::Routes,T.Crossed,T.Retired);
        T.Complete=true;
        UE_LOG(LogTemp,Display,TEXT("Wildcoast complete PASS districts=%d wells=%d pins=%d drains=%d views=%d maps=%d bridges=%d"),
            T.Id,T.Wells,T.Legacy,T.Hits,T.Views,T.Maps,T.Bridges);
        FPlatformMisc::RequestExit(false);return;
    }
    const int R=Region(T.Id),District=Board[R][T.Id%Charts];
    if(!T.Phase)
    {
        F.Ready=true;F.Menu=F.Chart=false;
        P->CampaignSeed=F.Seed=757;
        P->JourneyId=T.Id%2;
        P->Wave=PolarGallery::Sector(F.Seed,District,true);
        if(!P->Wave){Fail(TEXT("regular sector lookup"));return;}
        if(P->JourneyId){
            P->TrekHall=Driftbound::Hall(P->Wave);P->TrekSeals=0;
            P->TrekLane=Driftbound::Collection;P->TrekGun=P->Equipped;
        }
        PolarGallery::Restore44(*P);
        P->CausewayWave=P->ZephyrWave=P->CanopyWave=P->CisternWave=P->SkyvaultWave=P->RailheadWave=
            P->WhitecapWave=P->LongreachWave=P->UndertowWave=P->Wave;
        P->WildcoastWave=0;P->CacheMask=5;
        F.Sector();
        const FString Name=F.District;
        if(P->WildcoastWave||P->CacheMask!=5||Find(World)){Fail(TEXT("legacy pin"));return;}
        if(T.Id)
        {
            if(T.LastStripe.IsValid()&&T.LastStripe->IsRegistered()){Fail(TEXT("crossing leaked to legacy"));return;}
            ++T.Retired;
        }
        ++T.Legacy;
        // Find the same place on the expanded deck. A wave number identifies
        // different districts in old and current progressions.
        P->Wave=PolarGallery::Sector(F.Seed,District);
        if(!P->Wave){Fail(TEXT("fresh sector lookup"));return;}
        if(P->JourneyId)P->TrekHall=Driftbound::Hall(P->Wave);
        P->CacheWave=0;F.Sector();
        auto* Local=Find(World);
        if(!Local||Local->SitesPlan.Id!=T.Id||P->WildcoastWave!=P->Wave||P->CacheMask||
           F.District!=Name||F.BiomeLabel!=ANSI_TO_TCHAR(Names[R])){Fail(TEXT("draw"));return;}
        const FVector TrialWell=Local->SitesPlan.Wells[0];
        if(!Local->Crossings.Open()){Fail(TEXT("fresh crossing set"));return;}
        T.LastStripe=Local->Crossings.StripeMesh;
        P->CacheMask=5;F.Sector();
        Local=Find(World);
        if(!Local||!TrialWell.Equals(Local->SitesPlan.Wells[0],.01)||P->CacheMask!=5||F.District!=Name)
        {Fail(TEXT("resume"));return;}
        if(T.LastStripe.IsValid()&&T.LastStripe->IsRegistered()){Fail(TEXT("crossing leaked on resume"));return;}
        ++T.Retired;
        if(!Local->Crossings.Open()||Local->Crossings.Course.LastRoute!=-1||
            Local->Crossings.Course.Clock!=0.){Fail(TEXT("crossing resume state"));return;}
        T.LastStripe=Local->Crossings.StripeMesh;
        const auto& PlanData=Local->SitesPlan;
        const int Batches=(PlanData.Peaks.Num()+5)/6+(PlanData.Stands.Num()+11)/12+(PlanData.Shores.Num()+13)/14;
        if(Local->Parts!=Batches||Batches<2){Fail(TEXT("Blender batches"));return;}
        if(R<=Island&&(!Local->Sheets.IsValid()||!Local->Sheets->GetNumSections())){Fail(TEXT("water or lava"));return;}
        if(F.Nav.Spans.Num()<2||!ValidPlan(T.Id)){Fail(TEXT("route manifest"));return;}
        F.Nav.Update(FVector::ZeroVector);
        for(const auto& Span:F.Nav.Spans){
            const auto Top=Span.At(0,0,Highline::Rise);
            if(!F.Nav.Walkable(Top)||!F.Nav.Connected(Top)){Fail(TEXT("climb"));return;}
            ++T.Bridges;
        }
        for(int I=0;I<Sites;++I){
            const FVector Site=PlanData.Wells[I];
            if(!F.Nav.Walkable(Site)||!F.Nav.Connected(Site)||!Local->Rings[I].IsValid()||
               Local->Rings[I]->GetInstanceCount()!=51){Fail(TEXT("well access"));return;}
        }
        for(auto& Bot:F.Bots){StormWarden::Silence(Bot);if(Bot.Actor)Bot.Actor->Destroy();}
        F.Bots.Reset();F.Left=20;F.BossPending=false;F.Spawn=999;
        F.Anomaly=0;F.ToastTime=F.Wait=0;F.Ready=true;
        F.GetCharacterMovement()->DisableMovement();
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
        F.Weapon->SetHiddenInGame(true,true);
        const FVector Origin=PlanData.Peaks[0].At;
        const FVector Camera=Origin+FVector(-1104,-757,619);
        F.SetActorLocation(Camera,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Origin+FVector(0,0,444)-Camera).Rotation());
        T.Since=F.Clock;T.Phase=1;return;
    }
    auto* Local=Find(World);
    if(!Local||Local->SitesPlan.Id!=T.Id){Fail(TEXT("lost sector"));return;}
    if(T.Id%Charts==0&&T.Phase<4)
    {
        if(F.Clock-T.Since<.43f)return;
        auto Shot=[&](const TCHAR* Kind){
            const FString Name=FString::Printf(TEXT("Wildcoast%d%s.png"),R,Kind);
            if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
        };
        if(T.Phase==1){Shot(TEXT("Peak"));++T.Views;}
        if(T.Phase==2){
            const FVector Camera(-3912,-3079,3226);
            F.SetActorLocation(Camera,false,nullptr,ETeleportType::TeleportPhysics);
            PC->SetControlRotation(FRotator(-28,33,0));
        }
        if(T.Phase==3){Shot(TEXT("View"));++T.Views;}
        ++T.Phase;T.Since=F.Clock;return;
    }
    if(T.Id%Charts==0&&T.Phase<=5)
    {
        if(F.Clock-T.Since<.24f)return;
        if(T.Phase==4){F.Chart=true;if(PC->GetHUD())PC->GetHUD()->bShowHUD=true;}
        else
        {
            if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                    FString::Printf(TEXT("Wildcoast%dMap.png"),R),false,false);
            ++T.Maps;
        }
        ++T.Phase;T.Since=F.Clock;return;
    }
    F.Menu=F.Chart=false;F.Ready=true;F.Wait=0;F.Shield=F.Evade=0;
    F.Magic.Mana=0;
    Local->Run={};
    auto Go=[&](int I,double At){
        F.SetActorLocation(Local->SitesPlan.Wells[I]+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        Local->Time=At;
        Local->Touch(F,.01f);Local->Touch(F,.01f);
    };
    for(int I=0;I<Sites;++I){
        Go(I,Period-Shift(I)+Period*I);
        if(Local->Run.Paid()!=I+1){Fail(TEXT("credit once"));return;}
        ++T.Wells;
    }
    if(F.Shield<=0||F.Magic.Mana<=12){Fail(TEXT("circuit bonus"));return;}
    const float Full=F.Magic.Mana;
    Go(0,Period*3+Quiet+.2);
    if(F.Magic.Mana!=Full){Fail(TEXT("early pulse"));return;}
    Go(0,Period*3+Quiet+Tell+.1);
    if(!FMath::IsNearlyEqual(F.Magic.Mana,Full-12.f)){Fail(TEXT("single pulse"));return;}
    ++T.Hits;
    F.Evade=.1f;
    Go(0,Period*4+Quiet+Tell+.1);
    if(!FMath::IsNearlyEqual(F.Magic.Mana,Full-12.f)){Fail(TEXT("dodge"));return;}
    if(const auto* Reason=Local->Crossings.Inspect(F,R,T.Crossed)){Fail(Reason);return;}
    T.InPvE+=int(P->JourneyId==1);
    ++T.Id;T.Phase=0;
}
#endif


#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWildcoastChart,"Flux.Arena.Wildcoast",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWildcoastChart::RunTest(const FString&)
{
    using namespace Wildcoast;
    for(int Id=0;Id<Count;++Id)
    {
        if(!ValidPlan(Id)||Plan(Board[Region(Id)][Id%Charts])!=Id)
            return TestTrue(TEXT("Wildcoast map IDs, ramps, sites and double lots"),false);
        for(int Other=0;Other<Id;++Other)
        {
            int Different=0;
            for(int Y=0;Y<9;++Y)for(int X=0;X<9;++X)
                Different+=int(Lots[Other][Y][X]!=Lots[Id][Y][X]);
            if(Different<6)return TestTrue(TEXT("Distinct floor plans"),false);
        }
    }
    for(int W=1;W<200;++W)
        if(!Enabled(true,W,0)||!Enabled(false,W,W)||Enabled(false,W,0)||Enabled(false,W,W-1))
            return TestTrue(TEXT("Preserve active legacy runs"),false);
    for(int I=0;I<Sites;++I)for(int Hz:{24,30,60,90,120,144,240})
        for(bool Evading:{false,true})
        {
            FRun TestRun;
            int Drained=0,Warns=0,Dodges=0;
            double Cued=0;
            for(int Frame=0;Frame<Hz*60;++Frame)
            {
                const double At=Period-Shift(I)+double(Frame)/Hz;
                const auto Event=TestRun.Advance(I,At,10,Evading);
                if(Event==Alarm){Cued=At;++Warns;}
                if(Event==Drain||Event==Avoid)
                {
                    Drained+=int(Event==Drain);Dodges+=int(Event==Avoid);
                    if(At-Cued<Tell-1.01/Hz||At-Cued>Tell+1.01/Hz)
                        return TestTrue(TEXT("Well warning before hazard"),false);
                }
                if(TestRun.Advance(I,At,10,Evading)!=Wildcoast::None)
                    return TestTrue(TEXT("Overlapping capsule samples pay once"),false);
            }
            if(Drained!=(Evading?0:4)||Dodges!=(Evading?4:0)||Warns!=4||TestRun.Paid()!=1)
                return TestTrue(TEXT("One pulse per cycle and well"),false);
        }
    for(int Start=0;Start<Sites;++Start)for(int Step:{1,2}){
        FRun TestRun;
        for(int I=0;I<Sites;++I){
            const int Index=(Start+I*Step)%Sites;
            const auto Event=TestRun.Advance(Index,(I+1)*Period-Shift(Index)+.2,101,false);
            if(Event!=(I==2?Circuit:Arrived)||TestRun.Paid()!=I+1)
                return TestTrue(TEXT("All six visit orders"),false);
        }
        TestRun.Advance(-1,52.,125,false);
        if(!TestRun.Done()||TestRun.Need(125)!=1)return TestTrue(TEXT("No early rearm"),false);
        TestRun.Advance(-1,53.,126,false);
        if(TestRun.Paid()!=0)return TestTrue(TEXT("Rearm after 25 kills"),false);
    }
    return true;
}
#endif

