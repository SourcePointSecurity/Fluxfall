#include "Breakshore.h"
#include "BreakshoreBanks.h"
#include "SurfContact.h"
#include "BreakshorePlans.h"
#include "BreakshoreVistas.h"
#include "BreakshoreCrest.h"
#include "BreakshoreLandmarks.h"
#include "Field.h"
#include "PolarGallery.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBreakshoreDeck,"Flux.Breakshore.Districts",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBreakshoreDeck::RunTest(const FString&)
{
    namespace B=Breakshore;
    TSet<FString> Titles;
    for(uint32 Seed=0;Seed<128;++Seed){
        const uint32 Campaign=Seed*0x98b452d7u;
        for(int Lap=0;Lap<4;++Lap){
            bool Seen[B::Count]{};
            int Earlier=Lap*B::First,Visits=0,Zones=0,Gap=0;
            for(int At=0;At<B::Count;++At){
                const int Wave=Lap*B::Count+At+1;
                const auto Key=Campaign+uint32(Wave)*7919u;
                const int Id=B::Card(Key,Wave);
                if(Id<0||Id>=B::Count||Seen[Id])return TestTrue(TEXT("Duplicate before the full draw"),false);
                Seen[Id]=true;
                if(!Seed&&!Lap)Titles.Add(FluxFreshDistrictName(int32(Campaign),Wave).ToLower());
                if(B::Present(Id)){
                    if(!B::Atlas[Id-B::First].Name[0]||B::Guild(Id)<1||B::Guild(Id)>4||Gap>6)
                        return TestTrue(TEXT("Illegal plan, guild or delay"),false);
                    ++Visits;Gap=0;
                    Zones|=1<<B::Region(Id);
                    if(Visits%10==0){
                        if(Zones!=1023)return TestTrue(TEXT("All ten regions before another repeat"),false);
                        Zones=0;
                    }
                }else{
                    ++Earlier;++Gap;
                    if(Id!=Rainfront::Card(Campaign+uint32(Earlier)*7919u,Earlier))
                        return TestTrue(TEXT("Previous districts in the original shuffled order"),false);
                }
            }
            if(Visits!=B::Extra||Earlier!=(Lap+1)*B::First)return TestTrue(TEXT("Incomplete census"),false);
        }
    }
    for(int Wave:{1,2,3,4,450,451,2147483646,2147483647}){
        const auto Key=0xfffffffdu+uint32(Wave)*7919u;
        const int Id=B::Card(Key,Wave);
        if(Id<0||Id>=B::Count||(Wave<=3&&Id!=Rainfront::Card(Key,Wave)))
            return TestTrue(TEXT("First three visits and signed integer limits"),false);
    }
    return TestEqual(TEXT("All current titles are unique"),Titles.Num(),B::Count);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBreakshoreMovement,"Flux.Breakshore.WindRelays",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBreakshoreMovement::RunTest(const FString&)
{
    namespace B=Breakshore;
    using Pass=B::EPass;
    B::FSite Layout;
    for(int J=0;J<5;++J)Layout.Add(FVector(1900.*J,0.,0.),90.*J);
    if(!TestTrue(TEXT("Four pads with a hard height and radius limit"),Layout.Num==4&&
        Layout.At(FVector(B::Radius,0.,98.))==0&&Layout.At(FVector(B::Radius+.1,0.,98.))<0&&
        Layout.At(FVector(0.,0.,146.))<0&&Layout.At(FVector(1900.,0.,98.))==1))return false;
    B::FRun Run;
    if(!TestTrue(TEXT("No activation while stationary or outside the atlas"),
        Run.Enter(1,1.,0.)==Pass::None&&Run.Enter(8,1.,901.)==Pass::None&&
        Run.Enter(1,1.,B::MinSpeed)==Pass::Ride&&Run.Enter(1,18.,600.)==Pass::None))return false;
    Run.Enter(-1,18.,0.);
    if(!TestTrue(TEXT("A new crossing can start a second circuit"),
        Run.Enter(1,18.,600.)==Pass::Ride&&Run.Enter(2,32.,600.)==Pass::Pair&&
        Run.Pairs==1&&Run.Rides==3&&Run.Last<0))return false;
    Run.Enter(-1,32.,0.);
    if(!TestTrue(TEXT("Each relay is independently latched"),Run.Enter(2,32.1,600.)==Pass::None&&
        Run.Enter(3,33.,600.)==Pass::Ride&&Run.Enter(0,47.01,600.)==Pass::Ride&&Run.Pairs==1))return false;
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBreakshoreTides,"Flux.Breakshore.Tides",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBreakshoreTides::RunTest(const FString&)
{
    namespace B=Breakshore;
    int Visited[4]{};
    for(int Id=0;Id<B::Count;++Id){
        const int Type=B::Coast(Id);
        ++Visited[Type];
        if(!Type)continue;
        if(B::ShoreCard(Type,B::Course(Id))!=Id)return TestTrue(TEXT("shoreline plan round trip"),false);
        for(int Seat=0;Seat<32;++Seat)for(int I=-10;I<=10;++I){
            const double X=I*100.,Y=B::Bank(Type,X,Seat);
            if(Y<300.||Y>860.||!B::InShallows(X,Y,98.,Y)||B::InShallows(X,Y+1.,98.,Y)||
                B::InShallows(X,Y,198.,Y))return TestTrue(TEXT("wading line and upper floor rejection"),false);
        }
    }
    if(Visited[0]!=420||Visited[1]!=10||Visited[2]!=10||Visited[3]!=10)
        return TestTrue(TEXT("ten beach, ten offshore, ten tidal stages"),false);
    for(int Rate:{12,24,30,60,120,144,240})for(int Type=1;Type<=3;++Type){
        B::FTideRun Run;
        for(int I=0;I<=Rate*16;++I){
            const double At=double(I)/Rate,Phase=B::TideAt(Type,At,0);
            const double X=Type==B::Strand?B::Breaker(Phase):0.;
            if(Run.Attempt(Type,0,At,X,530.,530.)&&Run.Catches!=1)
                return TestTrue(TEXT("standing on a single channel cannot farm charges"),false);
        }
        if(Run.Catches!=1)return TestTrue(TEXT("a valid pass triggers the tide"),false);
        Run.Attempt(Type,-1,16.,0.,0.,0.);
        if(!Run.Attempt(Type,0,4.*B::TidePeriod(Type)+16.-std::fmod(16.,B::TidePeriod(Type)),
           Type==B::Strand?B::Breaker(.167):0.,530.,530.)||Run.Catches!=2)
            return TestTrue(TEXT("leave and return to regain a tide"),false);
    }
    TestFalse(TEXT("cross current"),B::CatchTide(B::Delta,.2,0.,550.,225.));
    TestFalse(TEXT("unlit buoy"),B::CatchTide(B::Offshore,.57,0.,550.,550.));
    TestFalse(TEXT("outside the breaker"),B::CatchTide(B::Strand,.23,-530.,550.,550.));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBreakshorePins,"Flux.Breakshore.SavePins",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBreakshorePins::RunTest(const FString&)
{
    for(int Stamp:{0,37}){
        auto* Save=NewObject<UFluxSave>(GetTransientPackage());
        Save->Wave=37;Save->CampaignSeed=757;
        PolarGallery::Restore192(*Save);
        Save->CacheMask=5;Save->RainfrontWave=37;Save->BreakshoreWave=Stamp;
        TArray<uint8> Bytes;
        if(!UGameplayStatics::SaveGameToMemory(Save,Bytes))return false;
        const auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if(!TestTrue(TEXT("Old and current layout stamps round trip independently of cache bits"),
            Copy&&Copy->RainfrontWave==37&&Copy->BreakshoreWave==Stamp&&Copy->CacheMask==5&&Copy->CacheWave==37))return false;
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace Breakshore { bool CheckSea(const FStage& Stage); bool CheckShoreContact(FStage& Stage,int Seat); }
void FluxBreakshoreTrial(AField& F,float Previous)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxSaltprintTrial"))){
        extern void FluxSaltprintTrial(AField&,float);
        FluxSaltprintTrial(F,Previous);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxBanksTrial"))){
        Breakshore::Banks::Trial(F,Previous);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxSignalsTrial"))){
        BreakshoreSignals::Trial(F,Previous);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxMeritTrial"))){
        extern void FluxMeritTrial(AField&,float);
        FluxMeritTrial(F,Previous);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxCrossingTrial"))){
        extern void FluxCrossingTrial(AField&,float);
        FluxCrossingTrial(F,Previous);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxSpray"))){
        Breakshore::SprayTrial(F,Previous);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxLandmarkTrial"))){
        BreakshoreLandmarks::Trial(F,Previous);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxReadTrial"))){
        BreakshoreReads::Trial(F,Previous);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxStationTrial"))){
        BreakshorePosts::Trial(F,Previous);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxCrestTrial"))){
        BreakshoreCrest::Trial(F,Previous);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxVistaRoute"))){
        BreakshoreVista::Trial(F,Previous);
        return;
    }
    namespace B=Breakshore;
    struct FTrial
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UProceduralMeshComponent> Retired;
        int Sample=0,Step=0,Frame=0,Relays=0,Pairs=0,Old=0,Retries=0,Checks=0,Shots=0,Tides=0;
        FRotator Rest=FRotator::ZeroRotator;
        FString Name;
        bool Finished=false;
    };
    static FTrial T;
    if(Previous<=0||T.Owner.Get()!=&F){T={};T.Owner=&F;}
    if(T.Finished)return;
    const auto* Command=FCommandLine::Get();
    const bool Screens=FParse::Param(Command,TEXT("FluxShots"));
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* World=F.GetWorld();
    const int N=T.Sample;
    auto End=[&](bool Good){
        F.TrialFail|=!Good;T.Finished=true;
        UE_LOG(LogTemp,Display,TEXT("Breakshore complete %s plans=%d relays=%d links=%d legacy=%d retries=%d views=%d checks=%d writes=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),N,T.Relays,T.Pairs,T.Old,T.Retries,T.Shots,T.Checks,F.P?int(F.P->SaveRevision()):-1);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Result,const TCHAR* Reason){
        ++T.Checks;
        if(!Result){
            UE_LOG(LogTemp,Error,TEXT("Breakshore FAIL %s sample=%d step=%d frame=%d district=%s"),Reason,N,T.Step,T.Frame,*F.District);
            End(false);
        }
        return Result;
    };
    if(!Check(F.TrialMode&&F.Test&&!F.Automation&&!F.Practice&&!F.Proof.Active&&F.P&&World&&PC&&
        F.P->GetOuter()==GetTransientPackage()&&!F.SaveFail&&!F.P->SaveRevision()&&!F.TrialFail&&
        FParse::Param(Command,TEXT("NoGamepad"))&&FParse::Param(Command,TEXT("RenderOffscreen"))&&F.Clock<180.f,
        TEXT("isolated disposable field")))return;
    if(F.Clock<.21f||(Screens&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(N==14){End(T.Relays==56&&T.Pairs==14&&T.Old==14&&T.Retries==14&&T.Shots==14&&T.Tides==3);return;}
    static constexpr int Past[]={0,31,110,241};
    const int Card=N<10?B::First+11*N:Past[N-10];
    auto& P=*F.P;
    auto* Movement=F.GetCharacterMovement();
    auto Quiet=[&]{
        for(auto& Enemy:F.Bots)if(IsValid(Enemy.Actor))Enemy.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
        F.Opening.Active=F.HasBoss=F.BossPending=false;F.Left=99;F.Spawn=999;F.Anomaly=0;
        F.HP=P.MaxHP();F.SinceHit=6;F.Evade=F.Hurt=F.ToastTime=F.Turbo=F.Bind=0;
        Movement->StopMovementImmediately();
    };
    if(!T.Step){
        F.Menu=F.Chart=false;F.Ready=true;P.JourneyId=0;P.PetSlot=0;P.Level=25;
        P.CampaignSeed=F.Seed=757;
        P.Wave=PolarGallery::Sector(F.Seed,Card);
        if(!Check(P.Wave>0,TEXT("playable draw outside a Summit")))return;
        PolarGallery::Restore192(P);P.RainfrontWave=P.Wave;P.CacheMask=5;
        F.Sector();Quiet();
        const auto Legacy=FluxDistrictName(F.LayoutSeed,false,false,false,false,false,false,false,P.Wave,
            false,false,false,false,false,true,false);
        if(!Check(!B::Find(World)&&F.District==Legacy&&P.BreakshoreWave==0&&P.CacheMask==5,
            TEXT("a pinned Rainfront district retains its physical plan")))return;
        ++T.Old;++T.Step;return;
    }
    if(T.Step==1){
        P.CacheWave=0;F.Sector();Quiet();
        const auto* Stage=B::Find(World);
        if(!Check(Stage&&Stage->Sites.District==Card&&Stage->Sites.Num==B::Pads&&P.BreakshoreWave==P.Wave&&
            F.District==FluxFreshDistrictName(F.Seed,P.Wave),TEXT("fresh layout, stamps and visible pads")))return;
        if(N<10&&!Check(F.BiomeLabel==ANSI_TO_TCHAR(B::Names[N])&&F.Nav.Spans.Num()==3,
            TEXT("regional label and three traversable overlooks")))return;
        T.Name=F.District;T.Retired=Stage->Dial[0];++T.Step;return;
    }
    if(T.Step==2){
        P.CacheMask=5;F.Sector();Quiet();
        const auto* Stage=B::Find(World);
        if(!Check(Stage&&Stage->Sites.Num==B::Pads&&F.District==T.Name&&P.CacheMask==5&&P.BreakshoreWave==P.Wave&&
            (!T.Retired.IsValid()||!T.Retired->IsRegistered()),TEXT("cache-preserving retry and retired art")))return;
        ++T.Retries;
        F.Nav.Update(FVector::ZeroVector);
        for(int I=0;I<B::Pads;++I){
            const auto& Site=Stage->Sites.Pad[I];
            const auto* Disc=Stage->Dial[I].Get();
            const bool Live=Disc&&Disc->IsRegistered()&&Disc->GetNumSections()==1&&
                Disc->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
            const bool Reachable=F.Nav.Connected(Site);
            const int Found=Stage->Sites.At(Site);
            if(!Live||!Reachable||Found!=I){
                double Nearest=99999.;
                for(const auto& Flight:F.SkySteps.Routes)for(int J=0;J<Flight.Steps;++J)
                    Nearest=FMath::Min(Nearest,FVector::Dist2D(Flight.At(J),Site));
                UE_LOG(LogTemp,Error,TEXT("Breakshore probe pad=%d center=%s live=%d found=%d walkable=%d connected=%d spawn=%d flight=%.1f"),
                    I,*Site.ToString(),int(Live),Found,int(F.Nav.Walkable(Site)),int(Reachable),
                    int(F.Nav.Connected(FVector::ZeroVector)),Nearest);
            }
            if(!Check(Live&&Reachable&&Found==I,TEXT("registered nonblocking dial on the connected floor")))return;
            for(int J=0;J<12;++J){
                const auto Rim=Site+FRotator(0.,J*30.,0.).Vector()*(B::Radius-1.);
                if(!Check(F.Nav.Connected(Rim),TEXT("connected relay rim after stair construction")))return;
            }
            ++T.Relays;
        }
        T.Rest=Stage->Dial[0]->GetRelativeRotation();
        Movement->DisableMovement();
        const auto Pad=Stage->Sites.Pad[0];
        const int Water=B::Coast(Card);
        if(!Check(B::CheckSea(*Stage),TEXT("wading and horizon meshes, material and collision")))return;
        F.SetActorLocation(Water?FVector(6210.,-173.,267.):Pad+FVector(-303.,0.,226.),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(Water?FRotator(-12.,10.,0.):FRotator(-32.,0.,0.));
        T.Frame=0;++T.Step;return;
    }
    auto* Stage=B::Find(World);
    if(!Check(Stage&&Stage->Dial[0].IsValid(),TEXT("live stage and visual")))return;
    ++T.Frame;
    if(T.Frame<15)return;
    if(T.Frame==15){
        ++T.Shots;
        if(Screens)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Breakshore%02d.png"),N),false,false);
        return;
    }
    if(T.Frame<20)return;
    if(!Check(!Stage->Dial[0]->GetRelativeRotation().Equals(T.Rest,1.),TEXT("time-driven wind vanes")))return;
    auto Place=[&](int I,double Z){
        F.SetActorLocation(Stage->Sites.Pad[I]+FVector(0,0,Z),false,nullptr,ETeleportType::TeleportPhysics);
        Movement->Velocity=FVector(658.,0.,0.);
        Stage->Touch(F);
    };
    Place(0,295.);
    if(!Check(!Stage->Run.Rides,TEXT("no benefit in the air")))return;
    Movement->SetMovementMode(MOVE_Walking);
    if(const int Water=B::Coast(Card)){
        int Seat=-1;
        for(int J=0;J<Stage->Sites.Channels.Num();++J)
            if(Stage->Sites.Channels[J].Origin.Equals(FVector(4000.,0.,0.),1.))Seat=J;
        if(!Check(Seat>=0&&B::CheckSea(*Stage),TEXT("open route through animated inlet")))return;
        const auto& Lane=Stage->Sites.Channels[Seat];
        if(Water==B::Offshore)for(int J=0;J<22&&!B::BeaconHigh(B::TideAt(Water,Stage->Time,Seat));++J)
            Stage->Advance(.25f);
        const double Phase=B::TideAt(Water,Stage->Time,Seat);
        const auto Feet=Lane.At(Water==B::Strand?B::Breaker(Phase):0.,0.);
        F.Shield=F.Turbo=0.f;F.DashCD=5.f;
        F.SetActorLocation(Feet+FVector(0,0,98.),false,nullptr,ETeleportType::TeleportPhysics);
        Movement->Velocity=Lane.Forward*575.;
        Stage->Touch(F);Stage->Touch(F);
        if(!Check(Stage->Tide.Catches==1&&(Water==B::Strand?F.DashCD==0:
            Water==B::Delta?F.Turbo>=2.f:F.Shield>=.119f*P.MaxHP()),TEXT("one tide benefit for the matching route")))return;
        if(!Check(B::CheckShoreContact(*Stage,Seat),TEXT("moving caustics, crest, wake and a solid floor")))return;
        ++T.Tides;
        UE_LOG(LogTemp,Display,TEXT("Breakshore coast PASS kind=%d district=%d channels=%d"),Water,Card,Stage->Sites.Channels.Num());
    }
    F.DashCD=5;F.HeroCD=6;F.Magic.Mana=0;F.Magic.MaxMana=90;F.Shield=0;
    Place(0,98.);Place(0,98.);
    if(!Check(Stage->Run.Rides==1&&Stage->Run.Last==0&&F.Turbo>2.f,TEXT("one use per crossing")))return;
    F.AddBot(1);
    if(!Check(F.Bots.Num()==1&&IsValid(F.Bots[0].Actor),TEXT("live contact")))return;
    auto& Enemy=F.Bots[0];
    Enemy.Pos=Enemy.Prev=Stage->Sites.Pad[1]+FVector(197.,0.,0.);
    Enemy.Actor->SetActorLocation(Enemy.At(85));Enemy.Attack=900;Enemy.Stun=0;
    Place(1,98.);
    const auto Mode=B::Wind(Card);
    if(!Check(Stage->Run.Rides==2&&Stage->Run.Pairs==1&&F.Turbo>3.f&&
        (Mode==B::EWind::Spray?F.DashCD==0&&Enemy.SoakedUntil>F.Age:
         Mode==B::EWind::Heat?F.HeroCD<3.2f&&Enemy.Marked>1.6f:
         Mode==B::EWind::Frost?F.Shield>0&&Enemy.ChilledUntil>F.Age:
         F.Magic.Mana==23&&Enemy.ArcUntil>F.Age),TEXT("paired traversal primes a foe and grants regional recovery")))return;
    ++T.Pairs;Quiet();++T.Sample;T.Step=T.Frame=0;
}
#endif
