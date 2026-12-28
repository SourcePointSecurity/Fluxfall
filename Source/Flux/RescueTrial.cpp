#include "Rescue.h"
#include "Field.h"

#if WITH_DEV_AUTOMATION_TESTS || !UE_BUILD_SHIPPING
#include "Continuity.h"
namespace DeadLetter
{
static UFluxSave* Blank()
{
    struct FNoSlots final : FFluxStorage
    {
        EFluxRead Read(int32,TArray<uint8>& Bytes)override{Bytes.Reset();return EFluxRead::Missing;}
        bool Write(int32,const TArray<uint8>&)override{return false;}
    } Backend;
    return FFluxContinuity::Load(Backend);
}
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxDeadLetter,"Flux.Expedition.DeadLetter",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxDeadLetter::RunTest(const FString&)
{
    using namespace DeadLetter;
    for(int Seed=1;Seed<90;++Seed)for(int Block=0;Block<100;++Block)
    {
        int Count=0;
        for(int Postcard=1;Postcard<=4;++Postcard)
        {
            const int W=Block*4+Postcard;
            if(Post(Seed,W)==W){++Count;if(Postcard==4)return TestTrue(TEXT("No warden"),false);}
        }
        if(Count!=1)return TestTrue(TEXT("Single schedule"),false);
    }
    for(int Hz:{20,30,60,144,240})for(int Route=0;Route<5;++Route)
    {
        FRun R;R.State=EState::Asleep;
        for(int K=0;K<40*Hz&&!R.Finished();++K)
        {
            const bool Window=R.State==EState::Window;
            const bool Zoom=Route==0?R.Leg>.6:Window&&R.Since>=(Route==1?4.3:.45);
            R.Tick(1./Hz,{true,true,true,Zoom,true,true});
            if(R.State==EState::Heroic&&R.Since>2.)
            {
                if(R.Record(false))return TestTrue(TEXT("Radio link required"),false);
                if(Route==2||(Route==3&&R.Kills==0))R.Record(true);
            }
        }
        if((R.State==EState::Paid)!=(Route<=2)||R.Kills!=(Route==2?2:Route==3?1:0))
            return TestTrue(TEXT("Old ADS, late ADS, confirmed, missed kills"),false);
    }
    for(bool Hard:{false,true})
    {
        auto* P=Blank();
        P->CampaignSeed=757;P->Wave=2;
        if(Credit(*P,2,Hard))return TestTrue(TEXT("Regular campaign excluded"),false);
        P->JourneyId=2;
        if(Credit(*P,2,Hard))return TestTrue(TEXT("Swarm excluded"),false);
        P->JourneyId=1;
        const int Stock=P->Alloy,XP=P->GunXP[P->Equipped];
        if(!Credit(*P,2,Hard)||Credit(*P,2,!Hard))return TestTrue(TEXT("Exactly once"),false);
        TestEqual(TEXT("Metal"),P->Alloy,Stock+Alloy(Hard));
        TestEqual(TEXT("Mastery"),P->GunXP[P->Equipped],XP+Mastery(Hard));
        TArray<uint8> Data;
        if(!UGameplayStatics::SaveGameToMemory(P,Data))return false;
        auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
        TestTrue(TEXT("Restart retains paid stamp"),Q&&Q->RescuePaidWave==2&&!Credit(*Q,2,!Hard));
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void FluxRescueTrial(AField& F,float Previous)
{
    using namespace DeadLetter;
    struct FFixture
    {
        TWeakObjectPtr<AField> Owner;
        int32 Branch=0,Checks=0,Views=0,Stock=0,XP=0,Relays=0;
        bool Done=false,Started=false,Retried=false,Zoomed=false;
        float Begin=0;
        EState Prior=EState::Absent;
    };
    static FFixture J;
    if(Previous<=0||J.Owner.Get()!=&F){J=FFixture{};J.Owner=&F;}
    if(J.Done)return;
    const float T=F.Clock,Dt=T-Previous;
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto& D=F.Rescue;auto& R=D.Run;
    auto End=[&](bool OK){
        J.Done=true;
        if(!OK||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("RescueTrial complete FAIL t=%.3f branch=%d state=%d checks=%d shots=%d pos=%s link=%d aim=%.2f hold=%.3f kills=%d bots=%d"),
                T,J.Branch,int(R.State),J.Checks,J.Views,*F.GetActorLocation().ToString(),int(D.Linked),F.Aim,R.Hold,R.Kills,F.Bots.Num());
        }
        else {UE_LOG(LogTemp,Display,TEXT("RescueTrial complete PASS t=%.3f checks=%d shots=%d"),T,J.Checks,J.Views);}
        FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.TrialMode||!F.Test||!F.P||F.Practice||F.Proof.Active||F.Story||T>84.f||F.TrialFail||
       !FParse::Param(FCommandLine::Get(),TEXT("FluxRescue"))||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){End(false);return;}
    auto Need=[&](bool OK,const TCHAR* Name){
        ++J.Checks;
        UE_LOG(LogTemp,Display,TEXT("RescueTrial %s %s"),OK?TEXT("OK"):TEXT("FAIL"),Name);
        if(!OK)End(false);
        return OK;
    };
    auto Take=[&](int Index,const TCHAR* Name){
        if(!Shots||J.Views!=Index||FScreenshotRequest::IsScreenshotRequested())return;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++J.Views;
    };
    auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,V,Dt,1,FPlatformTime::Cycles64()));};
    auto Input=[&](float Forward,float Side,bool ADS,bool Fire){
        Axis(EKeys::Gamepad_LeftY,Forward);Axis(EKeys::Gamepad_LeftX,Side);
        Axis(EKeys::Gamepad_LeftTriggerAxis,ADS?1.f:0.f);
        Axis(EKeys::Gamepad_RightTriggerAxis,Fire?1.f:0.f);
    };
    if(T<.14f){Input(0,0,false,false);return;}
    if(!J.Started)
    {
        // Three independent disposable careers. Only the replay below
        // reuses an existing paid profile, never lowering any save stamp.
        F.P=Blank();
        F.Seed=F.P->CampaignSeed=757;F.P->JourneyId=1;F.P->Wave=2;
        if(!Need(Driftbound::Book(*F.P,Driftbound::Temper,F.P->Equipped),TEXT("Expedition contract")))return;
        F.Ready=true;F.Sector();
        F.Spawn=95;F.Evade=2.f;
        if(!Need(F.Trek.Mode(F)&&!F.Trek.Pending&&F.BossPending&&F.Bots.Num()==1,TEXT("ordinary district")))return;
        F.AddBot(0);
        if(!Need(F.Bots.Num()==2,TEXT("two physical targets")))return;
        for(int I=0;I<2;++I)
        {
            auto& B=F.Bots[I];B.Pos=FVector(2150,I?84.:-84.,0);B.Stun=70;B.HP=1;
        }
        J.Started=true;J.Zoomed=false;J.Prior=EState::Absent;J.Begin=T;
        Input(0,0,false,false);return;
    }
    const auto& P=*F.P;
    if(J.Retried)
    {
        Input(0,0,false,false);F.Spawn=95;
        if(T-J.Begin<.65f)return;
        if(!Need(!D.Body.IsValid()&&R.State==EState::Absent&&P.RescuePaidWave==2&&P.BeaconCount==J.Relays&&P.Alloy==J.Stock&&P.GunXP[P.Equipped]==J.XP,TEXT("same-wave redeploy does not repeat payment")))return;
        J.Retried=false;J.Started=false;++J.Branch;return;
    }
    if(R.State!=J.Prior)
    {
        UE_LOG(LogTemp,Display,TEXT("RescueTrial branch=%d state=%d t=%.2f anchor=%s linked=%d kills=%d"),
           J.Branch,int(R.State),T,*D.At.ToString(),int(D.Linked),R.Kills);
        if(R.State==EState::Asleep&&
           !Need(D.Body.IsValid()&&!D.Body->GetActorEnableCollision(),TEXT("courier has no actor collision")))return;
        if(R.State==EState::Window&&!Need(F.GetActorLocation().Size2D()>630,TEXT("travel by gamepad from spawn")))return;
        if(R.State==EState::Heroic&&!Need(J.Branch>0&&J.Zoomed,TEXT("fresh LT committed heroic")))return;
        if(R.State==EState::Normal&&!Need(J.Branch==0&&J.Zoomed,TEXT("late LT missed stop, normal delivery kept")))return;
        J.Prior=R.State;
    }
    if(R.State==EState::Absent&&T-J.Begin>1.8f){End(false);return;}
    if(R.Finished())
    {
        Input(0,0,false,false);
        if(J.Branch==2&&R.Since>.76)Take(5,TEXT("LetterOffline"));
        if(R.Since<1.4)return;
        if(!Need(!D.Body.IsValid()&&!F.Dead&&!F.Clear&&F.BossPending,TEXT("released without blocking district")))return;
        // The escort path crosses an independent relay's capture radius.
        // Only count its reward when the actual sector receipt was written.
        const int32 Relays=P.BeaconCount-J.Relays;
        if(!Need(Relays==0||(Relays==1&&P.BeaconWave==P.Wave),TEXT("at most one new relay receipt")))return;
        const int32 Stock=J.Stock+25*Relays,XP=J.XP+100*Relays;
        if(J.Branch==2)
        {
            if(!Need(R.State==EState::Gone&&!P.RescuePaidWave&&P.Alloy==Stock&&P.GunXP[P.Equipped]==XP,TEXT("missed heroic stays optional, unpaid")))return;
            End(!Shots||J.Views==6);return;
        }
        const bool Hero=J.Branch==1;
        UE_LOG(LogTemp,Display,TEXT("RescueTrial receipt=%d heroic=%d relays=%d stock=%d->%d expected=%d xp=%d->%d expected=%d"),
            P.RescuePaidWave,int(Hero),Relays,J.Stock,P.Alloy,Stock+Alloy(Hero),J.XP,P.GunXP[P.Equipped],XP+Mastery(Hero));
        if(!Need(R.State==EState::Paid&&P.RescuePaidWave==2&&R.Kills==(Hero?2:0)&&
          P.Alloy==Stock+Alloy(Hero)&&P.GunXP[P.Equipped]==XP+Mastery(Hero),TEXT("exact incremental earnings")))return;
        J.Stock=P.Alloy;J.XP=P.GunXP[P.Equipped];J.Relays=P.BeaconCount;J.Retried=true;J.Begin=T;F.Sector();F.Spawn=95;
        return;
    }
    if(R.State==EState::Absent){Input(0,0,false,false);return;}
    const FVector Eye=F.Eye->GetComponentLocation(),To=D.At-F.GetActorLocation();
    const double Range=To.Size2D();
    const bool Window=R.State==EState::Window,HeroicRush=R.State==EState::Heroic;
    const bool WantLT=Window&&R.Since>(J.Branch==0?4.19:1.15);
    if(Window&&F.Aim>.55f)J.Zoomed=true;
    // Movement, ADS and damage all go through PC. The camera tracks a
    // scripted target. Wait a beat to show raised flags before firing.
    const bool Fighting=HeroicRush&&J.Branch==1&&F.Bots.Num()&&R.Since>1.05;
    const FVector Target=Fighting?F.Bots[0].At(112):D.Dish();
    const FRotator Look=(Target-Eye).Rotation();
    PC->SetControlRotation(Look);
    if(!Fighting){J.Stock=P.Alloy;J.XP=P.GunXP[P.Equipped];J.Relays=P.BeaconCount;}
    const float Move=FMath::Clamp(float((Range-245.)/160.),0.f,.93f);
    const FVector Walk=FRotator(0,Look.Yaw,0).UnrotateVector(To.GetSafeNormal2D()*Move);
    Input(float(Walk.X),float(Walk.Y),WantLT,Fighting);
    if(!J.Branch)
    {
        if(R.State==EState::Asleep&&Range<370.)Take(0,TEXT("LetterCourier"));
        if(Window&&R.Since>1.)Take(1,TEXT("LetterStop"));
        if(R.State==EState::Normal&&R.Since>1.8)Take(2,TEXT("LetterStandard"));
    }
    if(J.Branch==1)
    {
        if(Window&&R.Hold>.31)Take(3,TEXT("LetterLock"));
        if(HeroicRush&&R.Since>.46)Take(4,TEXT("LetterRush"));
    }
}
#endif
