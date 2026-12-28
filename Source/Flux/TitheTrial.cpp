#include "SkyTithe.h"
#include "Field.h"

#if WITH_DEV_AUTOMATION_TESTS || !UE_BUILD_SHIPPING
#include "Continuity.h"
namespace SkyTithe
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSkyTithe,"Flux.Expedition.SkyTithe",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSkyTithe::RunTest(const FString&)
{
    using namespace SkyTithe;
    for(int Seed=1;Seed<=128;++Seed)for(int Hall=0;Hall<80;++Hall){
        int Count=0;
        for(int Wave=4*Hall+1;Wave<=4*Hall+4;++Wave){
            if(Visit(Seed,Wave)!=Wave)continue;
            ++Count;
            if(Wave%4==0||DeadLetter::Post(Seed,Wave)==Wave)return TestTrue(TEXT("Separate from escort and warden"),false);
        }
        if(Count!=1)return TestTrue(TEXT("One tithe per hall"),false);
    }
    for(auto Choice:{EPath::Cash,EPath::Race,EPath::Duel}){
        auto* P=Blank();
        P->Wave=3;P->CampaignSeed=757;
        if(Pay(*P,3,Choice))return TestTrue(TEXT("Regular excluded"),false);
        P->JourneyId=2;
        if(Pay(*P,3,Choice))return TestTrue(TEXT("Swarm excluded"),false);
        P->JourneyId=1;
        const int Stock=P->Alloy,XP=P->GunXP[P->Equipped];
        if(!Pay(*P,3,Choice)||Pay(*P,3,Choice))return TestTrue(TEXT("One settlement per district"),false);
        TestEqual(TEXT("Metal"),P->Alloy,Stock+Metal(Choice));
        TestEqual(TEXT("Mastery"),P->GunXP[P->Equipped],XP+Weapon(Choice));
        TArray<uint8> Data;
        if(!UGameplayStatics::SaveGameToMemory(P,Data))return false;
        auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
        TestTrue(TEXT("Persisted high-water stamp"),Q&&Q->TithePaidWave==3&&!Pay(*Q,3,EPath::Duel));
    }
    for(int Hz:{20,30,60,144,240})for(int Route=0;Route<5;++Route){
        FRun R;R.Stage=EStage::Drift;
        for(int J=0;J<Hz*30&&!R.Terminal();++J){
            FSample S;
            if(R.Stage==EStage::Drift)S.Tap=EMark::Core;
            if(R.Stage==EStage::Bid)S.Tap=Route==0?EMark::None:Route<3?EMark::Fork:EMark::Gun;
            if(R.Stage==EStage::Fly)S.Gate=R.Since>4.&&(Route==1||R.Wins==0);
            S.Line=true;
            if(R.Stage==EStage::Tell&&R.Since>1.7)S.Tap=Route==3?R.Vent():EMark::Fork;
            R.Step(1./Hz,S);
        }
        const EPath Want=Route==1?EPath::Race:Route==3?EPath::Duel:EPath::Cash;
        if(R.Stage!=EStage::Paid||R.Payoff!=Want||(Route==4&&R.Slips!=3))return TestTrue(TEXT("Both paths, missed vent and timeout"),false);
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

void FluxTitheTrial(AField& F,float Previous)
{
    using namespace SkyTithe;
    struct FFixture
    {
        TWeakObjectPtr<AField> Owner;
        int32 Branch=0,Checks=0,Views=0,Stock=0,XP=0;
        bool Done=false,Started=false,Retried=false,Via=false;
        float Begin=0,SettledAt=0;
        EStage Prior=EStage::Absent;
    };
    static FFixture J;
    if(Previous<=0||J.Owner.Get()!=&F){J=FFixture{};J.Owner=&F;}
    if(J.Done)return;
    const float T=F.Clock,Dt=T-Previous;
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto& D=F.Skiff;auto& R=D.Run;
    auto End=[&](bool OK){
        J.Done=true;
        if(!OK||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("TitheTrial complete FAIL t=%.3f branch=%d state=%d checks=%d shots=%d pos=%s contact=%d fired=%d wins=%d misses=%d"),
                T,J.Branch,int(R.Stage),J.Checks,J.Views,*F.GetActorLocation().ToString(),D.Hits,int(F.Firing),R.Wins,R.Slips);
        }
        else {UE_LOG(LogTemp,Display,TEXT("TitheTrial complete PASS t=%.3f checks=%d shots=%d"),T,J.Checks,J.Views);}
        FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.TrialMode||FParse::Param(FCommandLine::Get(),TEXT("FluxResume"))||!F.Test||!F.P||F.Practice||F.Proof.Active||F.Story||T>94.f||F.TrialFail||
       !FParse::Param(FCommandLine::Get(),TEXT("FluxTithe"))||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){End(false);return;}
    auto Need=[&](bool OK,const TCHAR* Name){
        ++J.Checks;
        UE_LOG(LogTemp,Display,TEXT("TitheTrial %s %s"),OK?TEXT("OK"):TEXT("FAIL"),Name);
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
        F.P=Blank();
        F.Seed=F.P->CampaignSeed=757;F.P->JourneyId=1;F.P->Wave=3;
        if(!Need(Driftbound::Book(*F.P,Driftbound::Temper,F.P->Equipped),TEXT("Expedition booked")))return;
        F.Ready=true;F.Sector();F.Spawn=95;F.Evade=0;F.ToastTime=0;
        if(!Need(F.Trek.Mode(F)&&!F.Trek.Pending&&F.BossPending&&F.Bots.Num()==1,TEXT("ordinary third district")))return;
        // Keep the ordinary encounter open. No player teleport, no fabricated
        // damage, contacts, shots, pickups, movement speeds or rewards.
        F.Bots[0].Pos=FVector(2480,0,0);F.Bots[0].Stun=95;
        J.Started=true;J.Via=false;J.Begin=T;J.Prior=EStage::Absent;
        J.Stock=F.P->Alloy;J.XP=F.P->GunXP[F.P->Equipped];
        Input(0,0,false,false);return;
    }
    const auto& P=*F.P;
    if(J.Retried){
        Input(0,0,false,false);
        if(T-J.Begin<.85f)return;
        if(!Need(!D.Owner.IsValid()&&R.Stage==EStage::Absent&&P.TithePaidWave==3&&P.Alloy==J.Stock&&
           P.GunXP[P.Equipped]==J.XP,TEXT("same-wave redeploy suppressed")))return;
        J.Retried=false;J.Started=false;
        if(++J.Branch==4)End(!Shots||J.Views==10);
        return;
    }
    if(R.Stage!=J.Prior){
        UE_LOG(LogTemp,Display,TEXT("TitheTrial branch=%d stage=%d time=%.3f actor=%s ray=%s box=%s wins=%d misses=%d"),
           J.Branch,int(R.Stage),T,*F.GetActorLocation().ToString(),*D.At.ToString(),*D.Lane.B.ToString(),R.Wins,R.Slips);
        if(R.Stage==EStage::Drift&&!Need(D.Owner.IsValid()&&!D.Owner->GetActorEnableCollision()&&D.VisibleEvent()&&!D.IsRunning(),
            TEXT("visible non-solid patrol")))return;
        if(R.Stage==EStage::Lower&&!Need(D.IsRunning()&&F.BossPending,TEXT("weapon linked while boss pending")))return;
        if(R.Stage==EStage::Bid&&!Need(FVector::Dist(D.Box,D.Lane.B)<1.,TEXT("cargo landed")))return;
        if(R.Stage==EStage::Fly&&!Need(J.Branch==1,TEXT("fork route")))return;
        if(R.Stage==EStage::Tell&&!Need(J.Branch>=2&&D.Warnings>0,TEXT("telegraphed vent")))return;
        if(R.Terminal())J.SettledAt=T;
        J.Prior=R.Stage;
    }
    if(T-J.Begin>25.f||(R.Stage==EStage::Absent&&T-J.Begin>2.f)||F.Dead||F.Clear){End(false);return;}
    if(R.Terminal()){
        Input(0,0,false,false);
        if(R.Since>.36&&R.Since<.8){
            if(J.Branch==1)Take(5,TEXT("TitheWard"));
            if(J.Branch==2)Take(8,TEXT("TithePrize"));
        }
        // The display timer stops when the airship despawns at 1.52 s.
        // Check after that deadline using the independent trial clock.
        if(T-J.SettledAt<1.65f)return;
        const EPath Want=J.Branch==1?EPath::Race:J.Branch==2?EPath::Duel:EPath::Cash;
        if(!Need(!D.IsRunning()&&!D.Owner.IsValid()&&R.Stage==EStage::Paid&&R.Payoff==Want&&P.TithePaidWave==3&&
           P.Alloy==J.Stock+Metal(Want)&&P.GunXP[P.Equipped]==J.XP+Weapon(Want),TEXT("exact bank and cleanup")))return;
        if(J.Branch==0&&!Need(FVector::Dist2D(F.GetActorLocation(),D.Lane.B)<300.,TEXT("walk-up collection")))return;
        if(J.Branch==1&&!Need(R.Wins==2&&F.Shield>0,TEXT("two physical gates grant ward")))return;
        if(J.Branch==2&&!Need(D.Hits==1&&R.Slips==1&&D.Interrupted==2,TEXT("miss then both moving vents interrupted")))return;
        if(J.Branch==3&&!Need(!D.Hits&&R.Slips==3&&!R.Wins,TEXT("three physical dodges retain base reward")))return;
        J.Stock=P.Alloy;J.XP=P.GunXP[P.Equipped];J.Retried=true;J.Begin=T;
        F.Sector();F.Spawn=95;return;
    }
    const FVector Here=F.GetActorLocation(),Eye=F.Eye->GetComponentLocation();
    FVector LookAt=D.Core,WalkTo=Here;
    bool Shoot=false;
    if(R.Stage==EStage::Drift){
        if(!J.Branch&&R.Since>.4)Take(0,TEXT("TitheArrival"));
        Shoot=R.Since>1.1;
    }else if(R.Stage==EStage::Lower){
        LookAt=.5*(D.At+D.Box);
    }else if(R.Stage==EStage::Bid){
        if(!J.Branch){
            if(R.Since>.38)Take(1,TEXT("TitheOffer"));
            if(R.Since>1.1){
                WalkTo=D.Lane.B;LookAt=WalkTo+FVector(0,0,54);
                if(FVector::Dist2D(Here,WalkTo)<480.)Take(2,TEXT("TitheChest"));
            }
        }else{
            LookAt=J.Branch==1?D.Left:D.Right;
            Shoot=R.Since>.72;
        }
    }else if(R.Stage==EStage::Fly){
        if(R.Wins&&R.Since==0.)J.Via=false;
        if(FVector::Dist2D(Here,D.Lane.B)<134.)J.Via=true;
        WalkTo=J.Via?D.Goal():D.Lane.B;
        LookAt=WalkTo+FVector(0,0,114);
        if(R.Since>.38)Take(3+R.Wins,R.Wins?TEXT("TitheRunB"):TEXT("TitheRunA"));
    }else if(R.Stage==EStage::Tell){
        if(J.Branch==2){
            if(!R.Slips){
                LookAt=D.Pulse+FVector(190,0,8);
                if(R.Since>.66)Take(6,TEXT("TitheSignal"));
            }else{
                LookAt=D.Vent();Shoot=R.Since>.91;
                if(R.Wins&&R.Since>.46)Take(7,TEXT("TitheInterrupt"));
            }
        }else{
            WalkTo=R.Slips%2?FVector::ZeroVector:FVector(530,0,0);
            LookAt=D.Pulse+FVector(0,0,12);
            if(R.Since>.88)Take(9,TEXT("TitheDodge"));
        }
    }else if(R.Stage==EStage::Break){
        LookAt=D.Lane.B+FVector(0,0,80);
    }
    const FRotator Look=(LookAt-Eye).Rotation();
    PC->SetControlRotation(Look);
    const FVector Offset=WalkTo-Here;
    const FVector Walk=FRotator(0,Look.Yaw,0).UnrotateVector(Offset.GetSafeNormal2D()*FMath::Clamp(Offset.Size2D()/110.,0.,.96));
    Input(float(Walk.X),float(Walk.Y),false,Shoot);
}
#endif
