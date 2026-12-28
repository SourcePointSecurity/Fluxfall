#include "Spillway.h"
#include "Field.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpillwayTimingTest,"Flux.Spillway.Crossings",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FSpillwayTimingTest::RunTest(const FString&)
{
    using namespace Sliprace;
    bool OK=Offered(9632,5)&&Offered(315,6)&&!Offered(9632,4);
    for(int Hz:{20,30,60,90,120,240})for(bool Right:{false,true})for(int Bits=0;Bits<8;++Bits)
    {
        FRun R;
        R.Place(1658,Right);
        FSiteSample P;
        P.Focus=true;
        const double Dt=1./Hz;
        int Awards=0,Releases=0;
        for(int I=0;I<12*Hz;++I)
        {
            const bool Want=(Bits&(1<<R.Beat))!=0;
            const double Remaining=(R.Front()-P.X)*Pace(R.Beat)/(R.Length-103.);
            if(R.Beat==2&&Want&&Remaining<.16&&R.SinceDash>1)R.Dash();
            P.Z=R.Running()&&R.Beat==0&&Want?74.:0.;
            P.Y=R.Beat==1&&Want?P.Y+FMath::Clamp((Right?Hole:-Hole)-P.Y,-200.*Dt,200.*Dt):P.Y;
            const auto Event=R.Advance(Dt,P);
            Awards+=Event==EEvent::Bank;
            Releases+=Event==EEvent::Release;
            if(Event==EEvent::Fail)break;
        }
        OK&=R.Bits==Bits&&Awards==(R.Count()>=2)&&Releases==3;
    }
    TestTrue(TEXT("One award for exactly two or three clean crossings, both gap sides"),OK);
    return OK;
}
#endif

#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Continuity.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UnrealClient.h"

namespace SpillwayTrial
{
struct FBlank final : FFluxStorage
{
    int Writes=0;
    int32 Journey()const override{return 1;}
    EFluxRead Read(int32,TArray<uint8>& Bytes)override{Bytes.Reset();return EFluxRead::Missing;}
    bool Write(int32,const TArray<uint8>&)override{++Writes;return false;}
};

enum class EPlay {Load,Find,Approach,Run,Won,Retry};
struct FProof
{
    TWeakObjectPtr<AField> Owner;
    FBlank Memory;
    EPlay State=EPlay::Load;
    float Entered=0;
    int Round=0,Views=0,Mask=0,Checks=0,Perfect=0,Silver=0;
    bool Finished=false,Jump=false,Dash=false,High=false,Gap=false,Evaded=false;
    void Go(EPlay Next,float At){State=Next;Entered=At;}
    int Sector()const{return 5+Round;}
};

bool Book(AField& F,FProof& S)
{
    F.P=FFluxContinuity::Load(S.Memory);
    if(!F.P||F.P->ReadOnly()||F.P->JourneyId!=1||F.P->SaveRevision())return false;
    F.P->CampaignSeed=F.Seed=S.Round?315:9632;
    F.P->Wave=S.Sector();F.P->Level=3;F.P->Equipped=0;
    F.P->TrekPaid=Driftbound::Hall(S.Sector())-1;
    if(!Driftbound::Book(*F.P,Driftbound::Temper,0))return false;
    F.Ready=true;F.Menu=false;F.Sector();
    F.Nav.Update(F.GetActorLocation());
    return F.Bots.Num()==1&&!F.Trek.Pending&&Sliprace::Offered(F.Seed,F.P->Wave);
}

void Isolate(AField& F)
{
    // Freeze the opening opponent and delay subsequent deployments.
    // The player still uses normal movement, physics and hit tests.
    F.Spawn=120;F.Wait=0;F.ToastTime=0;
    for(auto& B:F.Bots)B.Stun=90;
}
}

void FluxSpillwayTrial(AField& F,float Previous)
{
    using namespace SpillwayTrial;
    using namespace Sliprace;
    static FProof S;
    if(S.Owner.Get()!=&F){S=FProof{};S.Owner=&F;}
    if(S.Finished)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    const auto* Flags=FCommandLine::Get();
    const bool Shots=FParse::Param(Flags,TEXT("FluxShots")),Classic=FParse::Param(Flags,TEXT("ClassicSpillway"));
    const float T=F.Clock,Age=T-S.Entered;
    const auto& A=F.Spillway;const auto& R=A.Run;
    auto End=[&](const TCHAR* Why)
    {
        S.Finished=true;
        if(!Why)
        {
            UE_LOG(LogTemp,Display,TEXT("Spillway PASS classic=%d checks=%d perfect=%d silver=%d views=%d writes=%d t=%.2f"),
                int(Classic),S.Checks,S.Perfect,S.Silver,S.Views,S.Memory.Writes,T);
        }
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Spillway FAIL %s trial=%d round=%d t=%.2f stage=%d beat=%d bits=%d clock=%.2f xyz=%.0f %.0f %.0f starts=%d locks=%d cracks=%d claims=%d stamp=%d aim=%.2f"),
                Why,int(S.State),S.Round,T,int(R.Stage),R.Beat,R.Bits,R.Time,R.Last.X,R.Last.Y,R.Last.Z,A.Starts,A.Locks,A.Cracks,A.Claims,F.P?F.P->SpillwayWave:-1,F.Aim);
        }
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!F.P||!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||!F.Eye||
       !FParse::Param(Flags,TEXT("FluxSpillway"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
       !FParse::Param(Flags,TEXT("RenderOffscreen"))||!FParse::Param(Flags,TEXT("FluxTrial")))
    {End(TEXT("isolated synthetic offscreen controller run required"));return;}
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    float X=0,Y=0;
    bool Aim=false,Jump=false,Dash=false;
    ON_SCOPE_EXIT
    {
        auto Axis=[&](FKey Key,float V)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,S.Finished?0.f:V,T-Previous,1,FPlatformTime::Cycles64()));
        };
        Axis(EKeys::Gamepad_LeftX,X);Axis(EKeys::Gamepad_LeftY,Y);
        Axis(EKeys::Gamepad_LeftTriggerAxis,Aim?1.f:0.f);
        auto Button=[&](FKey Key,bool Want,bool& Held)
        {
            if(Held==(Want&&!S.Finished))return;
            Held=!Held;
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Held?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        };
        Button(EKeys::Gamepad_FaceButton_Bottom,Jump,S.Jump);
        Button(EKeys::Gamepad_FaceButton_Right,Dash,S.Dash);
    };
    if(T<.16f)return;
    if(F.TrialFail||F.Dead||F.Clear||T>60||Age>30){End(TEXT("state or timeout"));return;}
    auto Check=[&](bool OK,const TCHAR* Detail){++S.Checks;if(!OK)End(Detail);return OK;};
    auto Snap=[&](int K,const TCHAR* Label)
    {
        if(!Shots||S.Mask&(1<<K))return;
        S.Mask|=1<<K;++S.Views;
        const auto Name=FString::Printf(TEXT("Sliprace%02d%s.png"),K,Label);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
    };

    if(S.State==EPlay::Load)
    {
        if(!Check(Book(F,S),TEXT("fresh signed profile")))return;
        Isolate(F);S.Go(EPlay::Find,T);return;
    }
    if(S.State==EPlay::Find)
    {
        if(Classic)
        {
            if(Age>2&&Check(!A.Owner.IsValid()&&!A.Starts&&R.Stage==EStage::Absent,TEXT("classic scene")))End(nullptr);
            return;
        }
        if(Age>4){End(TEXT("course missing"));return;}
        if(!A.Owner.IsValid()||R.Stage!=EStage::Rest)return;
        if(!Check(A.Track.Length>=880&&A.Track.Length<=2600&&F.Nav.Connected(A.Track.Grate),TEXT("grate reachability")))return;
        UE_LOG(LogTemp,Display,TEXT("Spillway course wave=%d seed=%d candidate=%d at=%s rise=%.0f length=%.0f right=%d"),
            F.P->Wave,F.Seed,A.Track.Site,*A.Track.Grate.ToString(),A.Track.Rise,A.Track.Length,int(R.Right));
        // Fixture starts just outside the entry circle. All approach, crossings,
        // jump timing and dashes after this point are player-controller events.
        auto* Motion=F.GetCharacterMovement();
        Motion->StopMovementImmediately();
        const FVector Place=A.Track.Feet(F.Nav,-208.)+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3.);
        F.SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
        S.Go(EPlay::Approach,T);return;
    }
    if(S.State==EPlay::Retry)
    {
        if(Age<1.2f)return;
        if(!Check(!A.Owner.IsValid()&&R.Stage==EStage::Absent&&!A.Claims&&!A.Starts&&
            F.P->SpillwayWave==S.Sector(),TEXT("rebuild suppressed")))return;
        if(!S.Round){S.Round=1;S.Go(EPlay::Load,T);return;}
        if(Check(S.Silver&&S.Perfect&&!S.Memory.Writes&&(!Shots||S.Views==8),TEXT("both tiers, shots and no writes")))End(nullptr);
        return;
    }
    if(S.State==EPlay::Won)
    {
        if(Age<.68f)return;
        if(!Check(A.Claims==1&&F.P->SpillwayWave==S.Sector(),TEXT("single award stamp")))return;
        F.Sector();Isolate(F);S.Go(EPlay::Retry,T);return;
    }
    const FVector L=F.GetActorLocation()-A.Track.Grate;
    const double Along=L|A.Track.Along,Across=L|A.Track.Across;
    auto Look=A.Track.Along.Rotation();
    Look.Pitch=(A.Wheel(F)-F.Eye->GetComponentLocation()).Rotation().Pitch;
    if(R.Running())Look.Pitch=FMath::Min(-6.,Look.Pitch-5.);
    PC->SetControlRotation(Look);
    if(S.State==EPlay::Approach)
    {
        Aim=true;
        if(Age<.88f)
        {
            if(Age>.64f&&!Check(!A.Starts&&R.Time==0&&F.Aim>.54f,TEXT("focus outside pad")))return;
            if(Age>.69f)Snap(S.Round?5:0,S.Round?TEXT("Second"):TEXT("Entry"));
            return;
        }
        if(Along< -38.)Y=.62f;
        if(R.Running())S.Go(EPlay::Run,T);
        else if(Age>4)End(TEXT("grate approach"));
        return;
    }
    const bool First=!S.Round&&A.Starts==1;
    if(R.Stage==EStage::Cool)
    {
        if(!Check(First&&!R.Count()&&A.Cracks==3&&!A.Claims&&!F.P->SpillwayWave,TEXT("cooldown nonpayment")))return;
        Snap(1,TEXT("Miss"));return;
    }
    if(R.Stage==EStage::Rest)
    {
        if(!Check(First&&!R.Bits&&A.Cracks==3,TEXT("cooldown reset")))return;
        Aim=true;return;
    }
    if(R.Stage==EStage::Done)
    {
        const int Expected=S.Round?6:7;
        if(!Check(R.Bits==Expected&&A.Claims==1&&A.Cleared==R.Count()&&A.Locks==3*A.Starts&&
            A.Starts==(S.Round?1:2)&&S.Gap&&(S.Round?S.Evaded:S.High),TEXT("controller crossings")))return;
        if(S.Round)++S.Silver;else ++S.Perfect;
        Snap(S.Round?7:4,S.Round?TEXT("Two"):TEXT("Perfect"));
        S.Go(EPlay::Won,T);return;
    }
    if(!R.Running()||First)return;
    const double To=(R.Front()-Along)*Pace(R.Beat)/(R.Length-103.);
    if(R.Beat==1)
    {
        const double Error=(R.Right?Hole:-Hole)-Across;
        if(FMath::Abs(Error)>28.)X=Error>0?.49f:-.49f;
        if(R.Released&&InGap(Across,R.Right))
        {
            S.Gap=true;
            if(!S.Round&&To<.88)Snap(3,TEXT("Window"));
        }
    }
    if(R.Beat!=1&&!R.Judged)
    {
        if(!S.Round)
        {
            Jump=To<.39&&To>.20;
            if(R.Last.Z>52.&&F.GetCharacterMovement()->IsFalling())
            {
                S.High=true;
                if(!R.Beat)Snap(2,TEXT("Over"));
            }
        }
        else if(R.Beat==2)
        {
            if(To<.77)Snap(6,TEXT("Finish"));
            Dash=To<.29&&To>.04;
            if(R.SinceDash<.28&&F.DashCD>0)S.Evaded=true;
        }
    }
}
#endif
