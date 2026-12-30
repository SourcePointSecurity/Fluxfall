#include "ThreadGate.h"
#include "Field.h"
#include "Crossrail.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxThreadGate,"Flux.Arena.ThreadGate",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxThreadGate::RunTest(const FString&)
{
    using namespace ThreadGate;
    for(int Mask=0;Mask<8;++Mask){
        FRun Run;
        for(int Wave=1;Wave<=11;++Wave){
            if(!Run.Move(Wave)||Run.Move(Wave))return TestTrue(TEXT("One action per crossing"),false);
            if((Bit(Run.Kind())&Mask)==0)continue;
            int Steps=0;
            while(Run.Working()&&Steps++<4)Run.Accept(Run.Need(),Wave*10.f+float(Steps));
            if(Run.Need()!=EStep::Done||Steps>3)return TestTrue(TEXT("Resolve challenge"),false);
        }
        if(Run.Wins!=Mask||Run.Settle(false,true,0,300)!=0||Run.Settle(true,true,0,300)!=Value(Tally(Mask))||
           Run.Settle(true,true,0,300))return TestTrue(TEXT("Misses, clear and retry"),false);
        for(bool Real:{false,true}){
            FRun Cap;Cap.Wins=Mask;
            if(Cap.Settle(true,Real,298,300)!=(Real&&Mask?2:0))return TestTrue(TEXT("Spring cap and replay"),false);
        }
    }
    return TestTrue(TEXT("Footprint and non-Expedition isolation"),
        Pass({220,0,110},{-340,18,80},97,false)&&Pass({-22,14,144},{11,18,101},97,true)&&
        !Pass({80,20,412},{-60,0,340},97,true)&&!Pass({80,110,112},{-70,110,80},97,false)&&
        !Offered(0,true,true,true,true,false)&&!Offered(2,true,true,true,true,false)&&!Offered(1,true,true,true,true,true));
}
#endif

#if !UE_BUILD_SHIPPING
void FluxThreadGateTrial(AField& F,float Previous)
{
    using namespace ThreadGate;
    struct FReplay
    {
        TWeakObjectPtr<AField> Owner;
        int Route=1,Phase=0,Pass=0,Views=0,Walks=0,Triggers=0;
        float Start=0;
        FVector Origin{};
        bool Done=false;
    };
    static FReplay S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FReplay{};S.Owner=&F;}
    if(S.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* P=F.P.Get();
    auto& Site=F.Trek.Arch;
    auto Fail=[&](const TCHAR* Why){
        UE_LOG(LogTemp,Error,TEXT("ThreadGate complete FAIL %s route=%d pass=%d phase=%d hits=%d wins=%d clock=%.2f"),
            Why,S.Route,S.Pass,S.Phase,Site.Run.Steps,Site.Run.Wins,F.Clock);
        F.TrialFail=S.Done=true;FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!P||!PC||F.Practice||F.Proof.Active||F.Automation||P->GetOuter()!=GetTransientPackage()||
       F.SaveFail||F.TrialFail||F.Clock>65.f||!FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
       FParse::Param(FCommandLine::Get(),TEXT("FluxResume"))){Fail(TEXT("isolated profile required"));return;}
    const float Elapsed=F.Clock-S.Start;
    auto Next=[&](int Phase){S.Phase=Phase;S.Start=F.Clock;};
    if(Elapsed>7.f){Fail(TEXT("timeout"));return;}
    const auto Pad=FInputDeviceId::CreateFromInternalId(0);
    auto Press=[&](FKey Key,float T){
        const float Was=Previous-S.Start;
        if(Was<T&&Elapsed>=T)PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Key,IE_Pressed,FPlatformTime::Cycles64()));
        if(Was<T+.075f&&Elapsed>=T+.075f)PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Key,IE_Released,FPlatformTime::Cycles64()));
    };
    auto Axis=[&](float Forward,float Trigger){
        for(const FKey& K:{EKeys::Gamepad_LeftY,EKeys::Gamepad_RightTriggerAxis}){
            const float Value=K==EKeys::Gamepad_LeftY?Forward:Trigger;
            PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
        }
    };
    auto View=[&](const TCHAR* What){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
            const auto Name=FString::Printf(TEXT("Gate_%d_%d_%s.png"),S.Route,S.Pass,What);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
        }
        ++S.Views;
    };
    if(S.Phase==0){
        if(S.Route>2){
            if(S.Walks!=4||S.Triggers!=6||S.Views!=6){Fail(TEXT("totals"));return;}
            UE_LOG(LogTemp,Display,TEXT("ThreadGate complete PASS contracts=2 gates=6 walks=4 triggerRuns=6 views=6 replayPay=0"));
            S.Done=true;FPlatformMisc::RequestExit(false);return;
        }
        P->JourneyId=1;P->Wave=1;P->CacheWave=0;P->TrekHall=P->TrekLane=P->TrekSeals=0;P->TrekGun=-1;
        P->CampaignSeed=F.Seed=S.Route==1?757:861;
        P->Equipped=0;P->Owned={0,1};P->PetSlot=0;
        F.Ready=true;F.Menu=F.Chart=F.GateEnabled=false;F.Wait=0;
        F.Sector();
        S.Pass=0;Next(1);return;
    }
    F.Evade=50.f;F.Spawn=90.f;P->PetSlot=0;
    if(S.Phase==1){
        Press(S.Route==1?EKeys::Gamepad_DPad_Left:EKeys::Gamepad_DPad_Right,.29f);
        Press(EKeys::Gamepad_FaceButton_Bottom,.61f);
        if(Elapsed<.96f)return;
        if(F.Trek.Pending||P->TrekLane!=S.Route||!F.BossPending||!F.Opening.Siege.Enabled||F.Bots.IsEmpty()){
            Fail(TEXT("controller sign"));return;
        }
        if(S.Route==2){
            // Mastery visits the second assignment's 34 m through hall. Keep
            // the signed gun. This recreates the sector from the regular deck.
            P->Wave=2;P->CacheWave=0;
            F.Sector();
            if(!Crossrail::Find(F.GetWorld())||F.Trek.Pending||P->TrekLane!=S.Route||F.Bots.IsEmpty()){
                Fail(TEXT("indoor Expedition"));return;
            }
        }
        S.Origin=F.GetActorLocation();F.Nav.Update(S.Origin);F.Opening.Active=false;F.Anomaly=0;
        Next(2);return;
    }
    if(F.Bots.IsEmpty()){Fail(TEXT("target lost"));return;}
    auto& B=F.Bots[0];
    B.Stun=60;B.Attack=80;B.HP=B.Max=80000;
    const auto Stop=[&](){
        Axis(0,0);F.GetCharacterMovement()->StopMovementImmediately();
    };
    if(S.Phase==2){
        Stop();
        F.SetActorLocation(S.Origin,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator::ZeroRotator);
        B.Pos=B.Prev=F.Nav.OnFloor(S.Origin+FVector(990,0,0));
        F.Anim(B,.016f,0);
        F.Opening.Siege.Round=S.Pass==0?3:S.Pass==1?6:8;
        F.Left=F.Opening.Siege.Count=24;
        F.Swap=F.Reload=F.Fire=F.Kick=0;
        F.Ammo=30;F.ToastTime=0;
        Next(3);return;
    }
    if(S.Phase==3){
        if(!Site.Visible||Elapsed<.62f)return;
        if(!Site.Root.IsValid()||Site.Root->GetActorEnableCollision()||Site.Run.Count()!=S.Pass||
           Site.Half<MinWidth||Site.Hint(F).IsEmpty()){Fail(TEXT("active gate"));return;}
        for(int I=0;I<8;++I)if(!Site.Parts[I].IsValid()||!Site.Parts[I]->GetNumSections()||!Site.Lights[I].IsValid()){
            Fail(TEXT("art binding"));return;
        }
        if(S.Route==2&&!S.Pass&&S.Origin.X<3000){
            // The first contact belongs to the outdoor opening. Bring the
            // fight into the hall with one hit banked and no free transition.
            F.Damage(0,10.f,false);
            if(Site.Run.Steps!=1||Site.Run.Count()){Fail(TEXT("first open air hit"));return;}
            Stop();S.Origin=F.Nav.OnFloor(FVector(4500,0,0))+FVector(0,0,98);
            F.SetActorLocation(S.Origin,false,nullptr,ETeleportType::TeleportPhysics);
            B.Pos=B.Prev=F.Nav.OnFloor(S.Origin+FVector(990,0,0));F.Anim(B,.016f,0);
            F.Nav.Update(S.Origin);Next(8);return;
        }
        if(S.Route==2&&(Site.Position.X<4650||Site.Position.X>5300||FMath::Abs(Site.Position.Y)>240)){
            Fail(TEXT("indoor gate footprint"));return;
        }
        View(Site.Run.Need()==EStep::Cross?TEXT("Cross"):TEXT("Volley"));
        Next(S.Pass==2?5:4);return;
    }
    if(S.Phase==8){
        if(!Site.Visible||Site.Position.X<3000)return;
        if(Site.Run.Steps!=1||Site.Run.Count()!=0){Fail(TEXT("relocation credit"));return;}
        Next(3);return;
    }
    if(S.Phase==4){
        if(Site.Run.Need()!=EStep::Hit){
            Stop();++S.Triggers;
            if(F.Ammo>=30){Fail(TEXT("real trigger"));return;}
            Next(S.Pass==1?5:7);return;
        }
        PC->SetControlRotation((Wildhunt::Aim(B)-F.Eye->GetComponentLocation()).Rotation());
        Axis(0,1);return;
    }
    if(S.Phase==5){
        PC->SetControlRotation(Site.Normal.Rotation());
        if(Site.Run.Need()==EStep::Cross){Axis(1,0);return;}
        Stop();++S.Walks;Next(S.Pass==1?7:6);return;
    }
    if(S.Phase==6){
        if(Site.Local(F.GetActorLocation()).X>-185.){Axis(-1,0);return;}
        Stop();Next(4);return;
    }
    if(S.Phase==7){
        if(Elapsed<.44f)return;
        if(Site.Run.Need()!=EStep::Done||Site.Run.Count()!=S.Pass+1||F.Left!=24){Fail(TEXT("single clear"));return;}
        if(++S.Pass<3){Next(2);return;}
        const int Stock=P->Bench.Spares;
        F.Clear=true;F.Opening.Siege.Round=F.Opening.Siege.Total;
        Site.Finish(F);Site.Finish(F);
        if(!Site.Run.Settled||Site.Run.Bank()!=12||P->Bench.Spares!=Stock||Site.Award){Fail(TEXT("simulation paid"));return;}
        F.Clear=false;
        ++S.Route;Next(0);return;
    }
}
#endif

