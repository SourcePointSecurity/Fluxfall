#include "BreakshorePosts.h"
#include "Field.h"
#include "PolarGallery.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxStationDecision,"Flux.Breakshore.Stations",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxStationDecision::RunTest(const FString&)
{
    namespace B=BreakshorePosts;
    unsigned Pairs=0;
    for(int Journey=0;Journey<3;++Journey)for(int Wave=1;Wave<=450;++Wave)for(int Seed=0;Seed<50;++Seed){
        B::FOrder Order,Copy;
        Order.Deal(Seed,Wave,Journey,0);Copy.Deal(Seed,Wave,Journey,0);
        if(Order.Key!=Copy.Key||Order.Type[0]!=Copy.Type[0]||Order.Type[1]!=Copy.Type[1]||Order.Type[0]==Order.Type[1])
            return TestTrue(TEXT("Stable, distinct station cards"),false);
        Pairs|=1u<<(3*int(Order.Type[0])+int(Order.Type[1]));
        if(Journey==2){
            unsigned Dealt=0;
            for(int Surge=0;Surge<3;++Surge){
                Copy.Deal(Seed,Wave,Journey,Surge);
                if(Copy.Type[0]==Copy.Type[1])return TestTrue(TEXT("Distinct surge choices"),false);
                Dealt|=B::Bit(Copy.Type[0]);
            }
            if(Dealt!=7)return TestTrue(TEXT("A new card with every Swarm surge"),false);
        }
    }
    if(Pairs!=0xeeu)return TestTrue(TEXT("Each ordered pair is reachable"),false);
    for(int Rate:{12,18,24,30,48,60,90,120,144,240})for(int Seat=0;Seat<2;++Seat)for(int Path=0;Path<3;++Path){
        const float Dt=1.f/Rate;
        B::FDecision D;
        for(int Frame=0;Frame<2*Rate;++Frame){
            D.Step(Dt,Seat,false,true);D.Step(Dt,Seat,true,false);D.Step(Dt,-1,true,true);
        }
        if(D.Dwell!=0||D.Entered())return TestTrue(TEXT("Steady aimed input only"),false);
        D.Step(.18f,Seat,true,true);D.Step(.21f,1-Seat,true,true);
        if(D.Dwell>.22f||D.Entered())return TestTrue(TEXT("Switching emblems clears partial charge"),false);
        D.Step(Dt,-1,false,true);
        int Steps=0;
        while(D.State==B::EStep::Ready&&Steps<=Rate){D.Step(Dt,Seat,true,true);++Steps;}
        if(!D.Entered()||D.Start!=Seat||Steps*Dt<B::LockTime-.001f||Steps*Dt>B::LockTime+Dt+.001f)
            return TestTrue(TEXT("Rate-independent initial focus"),false);
        if(Path>0){
            if(D.Step(Dt,-1,false,true)!=B::EEvent::Leave)return TestTrue(TEXT("Release to carry"),false);
            for(Steps=0;Steps<Rate;++Steps)D.Step(Dt,Seat,true,true);
            if(D.State!=B::EStep::Carrying)return TestTrue(TEXT("A link needs a different destination"),false);
        }
        if(Path==2){
            for(Steps=0;Steps<17*Rate;++Steps)D.Step(Dt,Seat,true,true);
            if(D.State!=B::EStep::Ready||!D.Lift||D.Start>=0)return TestTrue(TEXT("Expiry is free and cannot rearm on held aim"),false);
            if(D.Step(Dt,-1,false,true)!=B::EEvent::None||D.Lift)return TestTrue(TEXT("A deliberate release permits a retry"),false);
            continue;
        }
        const auto Goal=D.Goal();
        auto Last=B::EEvent::None;
        for(Steps=0;Steps<Rate*2&&D.State!=B::EStep::Spent;++Steps)Last=D.Step(Dt,Seat^Path,true,true);
        if(Last!=(Path?B::EEvent::Pair:B::EEvent::Single)||Steps*Dt<Goal-.001f||Steps*Dt>Goal+Dt+.001f||
           D.Step(.2f,1-Seat,true,true)!=B::EEvent::None)return TestTrue(TEXT("Only one grant per pair"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "ScopeGoals.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace BreakshorePosts
{
namespace TestBay
{
struct FPass
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<AActor> Retiring[2];
    int District=0,Phase=0,Frames=0,Checks=0,Modes=0,Singles=0,Pairs=0,Surges=0,Visible=0,Retired=0,Views=0;
    int Pins=0,Transfers=0,Pad=0,Keyboard=0;
    unsigned Cards=0;
    bool Finished=false;
};
static bool Selected(AField& F,int Seat)
{
    const auto& Guide=F.Guideway;
    const auto& Path=Guide.Path;
    const auto& Station=F.FieldPosts.Site[Seat];
    const auto Goal=Station.Approach();
    if(!Station.Body.IsValid()||!Goal.Equals(Station.Floor+Station.Body->GetActorForwardVector()*StandOff,.1))return false;
    if(Guide.PostPin(F)!=Seat||Guide.Goal!=(Seat?FBreadcrumbs::EGoal::PostB:FBreadcrumbs::EGoal::PostA)||
       !Guide.Destination.Equals(Goal,.01)||Path.Legs.Num()<2||Path.Legs.Num()>48||
       Path.Length+1.<FVector::Dist2D(F.GetActorLocation(),Goal)||
       FVector::DistSquared2D(Path.Legs.Last(),Goal)>1.)return false;
    for(int I=1;I<Path.Legs.Num();++I)
        if(!FBreadcrumbPath::Straight(F.Nav,Path.Legs[I-1],Path.Legs[I]))return false;
    TGuardValue<bool> HideChart(F.Chart,false);
    TGuardValue<bool> HideMenu(F.Menu,false);
    TGuardValue<float> Live(F.Wait,0.f);
    ScopeGoals::FGoals Items;
    ScopeGoals::Gather(F,Items);
    return Items.Num()&&Items[0].Priority&&Items[0].Role==ScopeGoals::ERole::Waypoint&&Items[0].Pos.Equals(Goal,.01);
}
static bool Routes(AField& F,FPass& T,int Seat)
{
    TGuardValue<float> Live(F.Wait,0.f);
    TGuardValue<bool> ShowChart(F.Chart,true);
    TGuardValue<bool> ShowMenu(F.Menu,true);
    auto& Guide=F.Guideway;
    {
        TGuardValue<bool> Old(Guide.Classic,true);
        if(Guide.CyclePost(F)||Guide.CanPinPost(F))return false;
    }
    {
        TGuardValue<bool> Panel(F.Soundings.Panel,true);
        if(Guide.CyclePost(F))return false;
    }
    const auto Random=F.Dice.GetCurrentSeed();
    for(int I=0;I<2;++I){
        if(Guide.NextPost(F)!=I||!Guide.CyclePost(F)||!Selected(F,I))return false;
        ++T.Pins;
    }
    if(Guide.NextPost(F)>=0||!Guide.CyclePost(F)||Guide.TrackingPost())return false;
    if(!Guide.CyclePost(F))return false;
    Guide.Cycle(F);
    if(Guide.TrackingPost()||Guide.Mode!=FBreadcrumbs::EFocus::Auto)return false;
    // A still active leg is free to expire. Stale navigation must not
    // automatically re-arm when the original station becomes available.
    {
        auto& Decision=F.FieldPosts.Decision;
        TGuardValue<FDecision> Restore(Decision,FDecision{});
        Decision.Start=Seat;Decision.State=EStep::Carrying;Decision.Left=.01f;
        if(Guide.NextPost(F)!=1-Seat||!Guide.CyclePost(F)||!Selected(F,1-Seat))return false;
        if(Decision.Step(.03f,-1,false,true)!=EEvent::Expire)return false;
        Guide.Tick(F,0,true);
        if(Guide.TrackingPost())return false;
    }
    if(!Guide.CyclePost(F)||(Seat==1&&!Guide.CyclePost(F)))return false;
    return Selected(F,Seat)&&F.Dice.GetCurrentSeed()==Random;
}
static bool Refresh(AField& F,int Post)
{
    TGuardValue<float> Live(F.Wait,0.f);
    F.Nav.Update(F.GetActorLocation());
    F.Guideway.Tick(F,1.f/60.f,true);
    if(Post<0)return !F.Guideway.TrackingPost()&&F.Guideway.PostPin(F)<0;
    return F.Guideway.LinkedLeg&&Selected(F,Post);
}
static bool Seen(const FStation& Post)
{
    const auto* Live=Post.Body.Get();
    auto* Mesh=Live?Cast<UProceduralMeshComponent>(Live->GetRootComponent()):nullptr;
    if(!Mesh||!Mesh->IsRegistered()||!Mesh->IsVisible()||Mesh->GetNumSections()!=2||
       !Post.Signal.IsValid()||Mesh->GetMaterial(1)!=Post.Signal.Get()||
       Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
       !Mesh->GetComponentLocation().Equals(Post.Floor,.05))return false;
    for(int J=0;J<2;++J){
        auto* Section=Mesh->GetProcMeshSection(J);
        if(!Section||!Section->bSectionVisible||Section->bEnableCollision||
           Section->ProcIndexBuffer.Num()<120||Section->ProcIndexBuffer.Num()>5300)return false;
    }
    return true;
}
static bool Wall(AField& F,int Seat)
{
    const auto Eye=F.Eye->GetComponentLocation();
    const auto Target=F.FieldPosts.Site[Seat].Emblem();
    auto* Cover=F.GetWorld()->SpawnActor<AActor>();
    if(!Cover)return false;
    auto* Box=NewObject<UBoxComponent>(Cover);
    Cover->SetRootComponent(Box);
    Box->SetBoxExtent(FVector(27.,27.,51.));
    Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetGenerateOverlapEvents(false);
    Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Box->SetCanEverAffectNavigation(false);
    Box->SetWorldLocation(.5*(Eye+Target));Box->RegisterComponent();
    const bool Blocked=F.FieldPosts.Focus(F)<0;
    Cover->Destroy();
    return Blocked&&F.FieldPosts.Focus(F)==Seat;
}
static bool Exercise(AField& F)
{
    auto& Posts=F.FieldPosts;
    const auto Here=F.GetActorLocation();
    const auto Forward=F.GetControlRotation().Vector().GetSafeNormal2D();
    if(Posts.Grant.Has(ECard::Guard)){
        if(F.Shield<=0)return false;
        const int Limit=Posts.Grant.Catch;
        for(int J=0;J<Limit+4;++J){
            auto& Shot=F.Bolts.AddDefaulted_GetRef();
            Shot.Life=2.f;Shot.Pos=Here+85.*Forward;Shot.Velocity=Forward*(J==3?910.:-910.);
            Shot.BossStrike=J==0;Shot.StitchProtected=J==1;Shot.Thunder=J==2;
        }
        Posts.Active(F,.01f);
        if(F.Bolts.Num()!=4||Posts.Catches!=Limit||Posts.Grant.Catch)return false;
        for(const auto& Shot:F.Bolts)if(!Shot.BossStrike&&!Shot.StitchProtected&&!Shot.Thunder&&
            (Shot.Velocity|Forward)<0)return false;
        F.Bolts.Reset();
    }
    if(Posts.Grant.Has(ECard::Stride)){
        if(F.DashCD>0||F.Turbo<=0)return false;
        const int Limit=Posts.Grant.Refund;
        for(int J=0;J<=Limit;++J){
            F.Evade=.1f;F.DashCD=2.f;Posts.Active(F,.01f);
            if((F.DashCD<=0)!=(J<Limit))return false;
        }
        F.Evade=F.DashCD=0;
        if(Posts.Refunds!=Limit)return false;
    }
    if(Posts.Grant.Has(ECard::Spotter)){
        if(F.Magic.Mana<=0)return false;
        F.AddBot(1);
        if(F.Bots.Num()!=1)return false;
        auto& B=F.Bots[0];B.Pos=Here+120.*Forward;B.Pos.Z-=F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        B.Marked=0;B.Cloaked=true;Posts.Grant.Pulse=0;Posts.Active(F,.01f);
        if(B.Marked>0)return false;
        B.Cloaked=false;Posts.Grant.Pulse=0;Posts.Active(F,.01f);
        if(B.Marked<=0||Posts.Painted<1)return false;
        if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
    }
    return true;
}
}

void Trial(AField& F,float Previous)
{
    static TestBay::FPass T;
    if(Previous<=0||T.Owner.Get()!=&F){T={};T.Owner=&F;}
    if(T.Finished)return;
    const auto* Command=FCommandLine::Get();
    const bool Screens=FParse::Param(Command,TEXT("FluxShots"));
    auto* PC=Cast<APlayerController>(F.GetController());
    auto& Posts=F.FieldPosts;
    const int N=T.District;
    auto End=[&](bool OK){
        T.Finished=true;F.TrialFail|=!OK;
        UE_LOG(LogTemp,Display,TEXT("StationTrial complete %s districts=%d modes=%d singles=%d pairs=%d surges=%d cards=%u visible=%d retired=%d views=%d checks=%d writes=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),N,T.Modes,T.Singles,T.Pairs,T.Surges,T.Cards,T.Visible,T.Retired,T.Views,T.Checks,F.P?int(F.P->SaveRevision()):-1);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Valid,const TCHAR* Reason){
        ++T.Checks;
        if(!Valid){
            UE_LOG(LogTemp,Error,TEXT("StationTrial FAIL %s district=%d name=%s phase=%d frames=%d live=%d pending=%d attempt=%d state=%d nearby=%d holder=%d charges=%.2f mask=%u"),
                Reason,N,*F.District,T.Phase,T.Frames,int(Posts.Live),int(Posts.Pending),Posts.Attempts,int(Posts.Decision.State),Posts.Nearby,
                Posts.Decision.Start,Posts.Decision.Dwell,Posts.Grant.Mask);
            End(false);
        }
        return Valid;
    };
    if(!Check(F.TrialMode&&F.Test&&!F.Automation&&!F.Practice&&!F.Proof.Active&&F.P&&F.Eye&&PC&&
        F.P->GetOuter()==GetTransientPackage()&&!F.SaveFail&&!F.P->SaveRevision()&&!F.TrialFail&&
        FParse::Param(Command,TEXT("NoGamepad"))&&FParse::Param(Command,TEXT("RenderOffscreen"))&&F.Clock<110.f,
        TEXT("isolated disposable field")))return;
    F.Wait=.45f;
    if(F.Clock<.31f||(Screens&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(N==12){
        UE_LOG(LogTemp,Display,TEXT("StationTrial navigation pins=%d transfers=%d pad=%d keyboard=%d"),
            T.Pins,T.Transfers,T.Pad,T.Keyboard);
        End(T.Modes==7&&T.Singles==6&&T.Pairs==6&&T.Surges==1&&T.Cards==7&&T.Visible==12&&T.Retired==11&&T.Views==12&&
            T.Pins==24&&T.Transfers==6&&T.Pad==2&&T.Keyboard==1);
        return;
    }
    auto& P=*F.P;
    auto* Movement=F.GetCharacterMovement();
    const int Mode=N<6?0:N<9?1:2;
    const int Seat=(N/2)&1;
    const bool Both=(N&1)!=0;
    const bool Map=N==3||N==7||N==11;
    if(!T.Phase){
        static constexpr int Cards[]={0,31,110,241,350,386};
        P.JourneyId=Mode;P.CacheWave=0;P.PetSlot=0;P.Level=25;
        F.Seed=P.CampaignSeed=757;
        P.Wave=Mode?1+(N-6)%3:PolarGallery::Sector(F.Seed,Cards[N]);
        if(!Check(P.Wave>0,TEXT("eligible station wave")))return;
        F.Menu=F.Chart=false;F.Ready=true;
        F.Sector();F.Wait=.45f;
        if(N){
            if(!Check(!T.Retiring[0].IsValid()&&!T.Retiring[1].IsValid(),TEXT("retire both prior posts")))return;
            ++T.Retired;
        }
        if(!Check(Posts.Pending&&!Posts.Live&&Posts.Decision.State==EStep::Ready&&!Posts.Grant.Mask,TEXT("fresh ordinary district")))return;
        F.Trek.Pending=false;
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.ClearHazards();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
        F.Opening.Active=F.HasBoss=F.BossPending=false;F.Left=99;F.Spawn=999;F.Anomaly=0;
        F.HP=P.MaxHP();F.SinceHit=6;F.Evade=F.Hurt=F.ToastTime=F.Bind=F.Fire=F.Swap=F.Reload=0;
        F.Shield=F.Turbo=F.Magic.Mana=0;F.DashCD=2.f;F.Age=4.f;
        Movement->StopMovementImmediately();Movement->DisableMovement();
        F.Nav.Update(FVector::ZeroVector);Posts.Quiet=true;T.Modes|=1<<Mode;
        ++T.Phase;T.Frames=0;return;
    }
    constexpr float Dt=1.f/60.f;
    auto Step=[&](int Steps,bool Held,bool Fire=false){
        TGuardValue<float> LiveTime(F.Wait,0.f);
        Movement->SetMovementMode(MOVE_Walking);
        for(int J=0;J<Steps;++J)Posts.Step(F,Dt,Held,Fire);
        Movement->DisableMovement();
    };
    auto Place=[&](int At){
        const auto& Post=Posts.Site[At];
        const FVector Stand=Post.Approach()+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.);
        F.SetActorLocation(Stand,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Post.Emblem()-F.Eye->GetComponentLocation()).Rotation());
        Movement->StopMovementImmediately();
        return Posts.Focus(F)==At;
    };
    if(T.Phase==1){
        if(++T.Frames<4)return;
        const auto CombatSeed=F.Dice.GetCurrentSeed();
        Step(1,false);
        if(!Posts.Live&&Posts.Pending&&T.Frames<180)return;
        if(!Check(Posts.Live&&!Posts.Pending&&Posts.Order.Type[0]!=Posts.Order.Type[1]&&
           F.Dice.GetCurrentSeed()==CombatSeed,TEXT("paired installation and private deck")))return;
        for(const auto& Post:Posts.Site){
            if(!Check(TestBay::Seen(Post)&&F.Nav.Connected(Post.Floor),TEXT("visible grounded nonblocking post")))return;
            for(const auto& Item:F.Supplies)
                if(!Check(FVector::DistSquared2D(Post.Floor,Item.Pos)>=430.*430.,TEXT("supply reservation")))return;
        }
        if(!Check(TestBay::Routes(F,T,Seat),TEXT("A and B chart routes, minimap pins, expiry and clear")))return;
        if(!Check(Place(1-Seat)&&Place(Seat)&&TestBay::Wall(F,Seat),TEXT("both sight lines, solid cover blocks activation")))return;
        ++T.Visible;
        F.Evade=.4f;Step(45,true);F.Evade=0;
        F.Slide=.4f;Step(45,true);F.Slide=0;
        Step(45,true,true);Step(45,false);
        if(!Check(Posts.Decision.State==EStep::Ready&&!Posts.Grant.Mask,TEXT("crossing, firing and sliding cannot claim")))return;
        Step(16,true);
        if(!Check(Posts.Decision.State==EStep::Ready&&Posts.Decision.Dwell>.2f&&!Posts.Hint(F).IsEmpty(),TEXT("focused progress")))return;
        if(N%3==1)Step(20,true);
        if(N==5||N==9){Step(20,true);Step(1,false);}
        // Opening the map cancels partial focus. Stay on the already
        // charged route when testing the real input interruption path.
        if(Map){
            if(Posts.Decision.State==EStep::Ready)Step(16,true);
            if(Posts.Decision.State==EStep::Charged)Step(1,false);
            if(!Check(TestBay::Refresh(F,1-Seat),TEXT("move the post pin to the other station")))return;
            F.Chart=F.Menu=true;F.Wait=0;
            F.Guideway.Cycle(F);
            if(!Check(!F.Guideway.TrackingPost(),TEXT("clear a timed route")))return;
        }
        F.Chart=Map;
        ++T.Phase;T.Frames=0;return;
    }
    if(T.Phase==2){
        if(Map){
            F.Wait=0;
            if(T.Frames==1||T.Frames==5){
                const auto Device=FInputDeviceId::CreateFromInternalId(0);
                const auto Key=N==7?EKeys::Left:EKeys::Gamepad_DPad_Left;
                PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,T.Frames==1?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
            }
        }
        if(++T.Frames<11)return;
        if(Map){
            if(!Check(F.Menu&&F.Chart&&TestBay::Selected(F,1-Seat)&&Posts.Decision.Left>15.99f,
                TEXT("controller or keyboard pins the remaining leg while the timer is paused")))return;
            if(N==7)++T.Keyboard;else ++T.Pad;
        }
        ++T.Views;
        if(Screens)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Station%02d_%s.png"),N,Map?TEXT("Map"):TEXT("Field")),false,false);
        ++T.Phase;T.Frames=0;return;
    }
    if(++T.Frames<3)return;
    F.Chart=F.Menu=false;
    if(Map)Step(1,false);
    if(Posts.Decision.State==EStep::Ready)Step(16,true);
    if(Both){
        if(Posts.Decision.State==EStep::Charged)Step(1,false);
        if(!Check(Posts.Decision.State==EStep::Carrying&&Posts.Decision.Left>15.f,TEXT("release begins second leg")))return;
        if(!Check(TestBay::Refresh(F,1-Seat),TEXT("carried choice follows an unobstructed path")))return;
        ++T.Transfers;
        Step(45,true);
        if(!Check(Posts.Decision.State==EStep::Carrying&&Place(1-Seat),TEXT("same marker cannot link")))return;
        Step(23,true);++T.Pairs;
    }else{
        if(!Check(Posts.Decision.State==EStep::Charged,TEXT("held aim locks first emblem")))return;
        Step(70,true);++T.Singles;
    }
    const unsigned Mask=Bit(Posts.Order.Type[Seat])|(Both?Bit(Posts.Order.Type[1-Seat]):0u);
    if(!Check(Posts.Decision.State==EStep::Spent&&Posts.Grant.Mask==Mask&&Posts.Grant.Time>(Both?7.f:4.f)&&
        Posts.Site[0].Tone==3&&Posts.Site[1].Tone==3,TEXT("correct temporary gift and visible cooldown")))return;
    if(!Check(TestBay::Refresh(F,-1)&&!F.Guideway.CanPinPost(F),TEXT("spent posts clear navigation")))return;
    T.Cards|=Posts.Grant.Mask;
    if(!Check(TestBay::Exercise(F),TEXT("interception, cloak protection, mark, and dash budgets")))return;
    Step(510,true);
    if(!Check(Posts.Grant.Time<=0&&Posts.Decision.State==EStep::Spent&&Posts.Hint(F).IsEmpty(),TEXT("no re-use after expiry")))return;
    if(N==11){
        const auto Old=Posts.Site[0].Body;
        const auto Key=Posts.Order.Key;
        F.Swarm.Clock.BeginRest();
        Step(1,false);
        if(!Check(Posts.Order.Key==Key&&Posts.Decision.State==EStep::Spent,TEXT("intermission freezes stations")))return;
        if(!Check(F.Swarm.Clock.Advance(6.6f),TEXT("swarm clock exits intermission")))return;
        F.Nav.Update(F.GetActorLocation());
        Step(64,false);
        if(!Check(Posts.Live&&!Old.IsValid()&&Posts.Order.Key!=Key&&Posts.Decision.State==EStep::Ready&&
            !Posts.Grant.Mask,TEXT("surge refresh")))return;
        F.Guideway.Mode=FBreadcrumbs::EFocus::PostA;
        F.Guideway.PostKey=Key;
        if(!Check(TestBay::Refresh(F,-1),TEXT("an old pin cannot refer to a new surge")))return;
        ++T.Surges;
    }
    for(int J=0;J<2;++J)T.Retiring[J]=Posts.Site[J].Body;
    ++T.District;T.Phase=T.Frames=0;
}
}
#endif
