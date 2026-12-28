#include "Breakaway.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBreakawayAttention,"Flux.Packs.Breakaway.Pressure",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FBreakawayAttention::RunTest(const FString&)
{
    for(int Hz:{20,30,60,90,120,240})
    {
        Breakaway::FMember Member;
        const float Dt=1.f/Hz;
        Member.Observe(5.f,100);
        Member.Observe(5.f+Dt,93);
        Member.Observe(5.f+Dt,78);
        Member.Observe(5.f+Dt,72);
        Member.Observe(5.f+Dt*2,84);
        if(Member.Pressed>0)return TestTrue(TEXT("a pellet group isn't a second contact"),false);
        Member.Observe(5.19f,71);
        if(Member.Pressed<5.9f||Member.Pressed>=6.1f)return TestTrue(TEXT("separate contacts open a short window"),false);
        Member.Observe(7,69);
        if(Member.Pressed>=7)return TestTrue(TEXT("stale pressure expires"),false);
    }
    for(int W=1;W<=16;++W)for(int T=0;T<8;++T)
    {
        if(Breakaway::Natural(1,false,W,0,T)||Breakaway::Natural(-1,true,W,0,T)!=(W>10||T>=5)||
           !Breakaway::Natural(-1,true,W,1,T)||!Breakaway::Natural(-1,false,W,0,T))
            return TestTrue(TEXT("scripted and guided slots retain formation"),false);
    }
    for(int T=0;T<=35;++T)
    {
        if(Breakaway::Tail(T)!=(T==0||T==2)||
           Breakaway::Line(T)!=(T==1||T==3||T==9||T==18||T==19))
            return TestTrue(TEXT("role boundaries"),false);
    }
    return TestTrue(TEXT("one visible cue and time to reacquire"),Breakaway::Warn>=.4f&&Breakaway::Reacquire>=.3f);
}
#endif

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Continuity.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

namespace PackProof
{
struct FScratch final:FFluxStorage
{
    int32 Writes=0;
    int32 Journey()const override{return 1;}
    EFluxRead Read(int32,TArray<uint8>& Data)override{Data.Reset();return EFluxRead::Missing;}
    bool Write(int32,const TArray<uint8>&)override{++Writes;return false;}
};
struct FHistory
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<AActor> Subject;
    FScratch Memory;
    int Room=0,Views=0,Checks=0,Magazine=0;
    bool Done=false,Begun=false,Placed=false,Warned=false,Ran=false;
    float Start=0,StartHP=0;
    FVector Initial=FVector::ZeroVector;
};
}

void FluxBreakawayTrial(AField& F,float Previous)
{
    static PackProof::FHistory S;
    if(Previous<=0||S.Owner.Get()!=&F){S={};S.Owner=&F;}
    if(S.Done)return;
    const auto* Args=FCommandLine::Get();
    const bool Classic=FParse::Param(Args,TEXT("ClassicPacks"));
    const bool Photos=FParse::Param(Args,TEXT("FluxShots"));
    auto* PC=Cast<APlayerController>(F.GetController());
    auto& Team=F.Packs;
    const auto& A=Team.Audit;
    const float Dt=F.Clock-Previous;
    bool Input=false,Fire=false,Aim=false;
    float Stick=0;
    ON_SCOPE_EXIT
    {
        if(PC&&Input)
        {
            auto Axis=[&](FKey Key,float Value)
            {
                PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
                    S.Done?0.f:Value,Dt,1,FPlatformTime::Cycles64()));
            };
            Axis(EKeys::Gamepad_LeftX,Stick);
            Axis(EKeys::Gamepad_LeftTriggerAxis,Aim?1.f:0.f);
            Axis(EKeys::Gamepad_RightTriggerAxis,Fire?1.f:0.f);
        }
    };
    auto Finish=[&](bool Pass,const TCHAR* Reason)
    {
        S.Done=true;
        if(Pass)
        {
            UE_LOG(LogTemp,Display,TEXT("Breakaway PASS classic=%d cases=%d checks=%d views=%d writes=%d t=%.2f"),
                int(Classic),S.Room,S.Checks,S.Views,S.Memory.Writes,F.Clock);
        }
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Breakaway FAIL %s case=%d age=%.2f shots=%d pool=%d attempts=%d guards=%d pairs=%d paths=%d moves=%d ends=%d/%d/%d/%d/%d/%d"),
                Reason,S.Room,F.Age,S.Magazine-F.Ammo,F.Bots.Num(),A.Searches,A.Candidates,A.Clear,A.Paths,A.Launches,
                A.Ends[0],A.Ends[1],A.Ends[2],A.Ends[3],A.Ends[4],A.Ends[5]);
        }
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Good,const TCHAR* Reason){++S.Checks;if(!Good)Finish(false,Reason);return Good;};
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&PC&&F.Eye&&F.P&&!F.Practice&&!F.Story&&!F.Proof.Active&&
        !F.SaveFail&&!F.TrialFail&&F.Clock<35.f&&F.P->GetOuter()==GetTransientPackage()&&
        FParse::Param(Args,TEXT("FluxBreakaway"))&&FParse::Param(Args,TEXT("NoGamepad"))&&
        FParse::Param(Args,TEXT("RenderOffscreen")),TEXT("disposable offscreen setup or timeout")))return;
    Input=true;
    if(F.Clock<.32f)return;
    auto Photo=[&](const TCHAR* Name)
    {
        if(!Photos)return;
        const auto File=FString::Printf(TEXT("%sBreakaway%02d%s.png"),Classic?TEXT("Classic"):TEXT(""),++S.Views,Name);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    if(!S.Begun)
    {
        if(S.Room==(Classic?1:3))
        {
            F.ReturnHome();
            Finish(!Team.Live&&!S.Memory.Writes&&(!Photos||S.Views==(Classic?2:6)),TEXT("cleanup"));
            return;
        }
        F.P=FFluxContinuity::Load(S.Memory);
        if(!Check(F.P&&F.P->JourneyId==1&&!F.P->ReadOnly()&&F.P->GetOuter()==GetTransientPackage(),TEXT("isolated journey")))return;
        F.Seed=F.P->CampaignSeed=757;
        F.P->Wave=14;F.P->Level=11;F.P->Equipped=0;F.P->PetSlot=0;
        if(!Check(Driftbound::Book(*F.P,Driftbound::Temper,0),TEXT("signed route")))return;
        F.Menu=false;F.Ready=true;
        F.Sector();F.Nav.Update(F.GetActorLocation());
        if(!Check(!F.HasBoss&&F.BossPending&&!F.Trek.Pending&&!Team.Live&&!A.Launches&&Team.Enabled!=Classic,
            TEXT("fresh pack director")))return;
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();
        F.Spawn=12.f;
        PC->SetControlRotation(FRotator(0,0,0));
        S.Begun=true;S.Placed=S.Warned=S.Ran=false;
        return;
    }
    if(!Check(!F.Dead&&!F.Clear&&!F.HasBoss&&F.BossPending&&!S.Memory.Writes&&!F.Pursuers.Active()&&
        A.PeakRays<=Breakaway::MaxRays&&A.PeakShapes<=Breakaway::MaxShapes,TEXT("quiet director and bounded work")))return;
    if(!S.Placed)
    {
        if(F.Age<4.1f)return;
        // Recreate the pair to isolate their call. Explicit override normally
        // excludes scripted actors, so opt just these two into natural roles.
        const bool Peel=S.Room==2;
        const int Side=Peel?1:-1;
        auto Spawn=[&](int Type,double X,double Y,bool Free,float First)
        {
            F.AddBot(Type);
            auto& B=F.Bots.Last();
            B.Pos=B.Prev=F.Nav.OnFloor(FVector(X,Y,0));
            B.Attack=First;B.Pack.Natural=Free;
            B.Actor->SetActorLocation(B.At(85));
        };
        Spawn(1,1380,-186*Side,true,.40f);
        Spawn(Peel?1:0,1540,127*Side,true,1.44f);
        Spawn(2,2120,0,false,1.2f);
        Spawn(2,2370,0,false,1.2f);
        for(const auto& B:F.Bots)if(!Check(F.Nav.Connected(B.Pos),TEXT("walkable fixture")))return;
        S.Initial=F.Bots[1].Pos;S.Subject=F.Bots[1].Actor;S.StartHP=F.Bots[1].HP;
        S.Magazine=F.Ammo;S.Start=F.Age;S.Placed=true;
        return;
    }
    if(!Check(F.Age-S.Start<4.8f&&F.Bots.Num()==4&&F.Bots[1].Actor==S.Subject.Get(),TEXT("pair survived or formation stalled")))return;
    auto& B=F.Bots[1];
    const auto Travel=FVector::Dist2D(B.Pos,S.Initial);
    const double T=F.Age-S.Start;
    auto Next=[&]()
    {
        UE_LOG(LogTemp,Display,TEXT("Breakaway case=%d searches=%d guards=%d pairs=%d paths=%d rays=%d marks=%d travel=%.1f rounds=%d elapsed=%.2f"),
            S.Room,A.Searches,A.Candidates,A.Clear,A.Paths,A.PeakRays,A.Marks,Travel,S.Magazine-F.Ammo,T);
        S.Begun=false;++S.Room;
    };
    if(Classic)
    {
        if(!Check(!Team.Live&&!A.Searches&&!A.Marks,TEXT("fallback does not reserve")))return;
        if(T>.22&&!S.Warned){Photo(TEXT("Before"));S.Warned=true;}
        if(T>1.38){if(!Check(Travel>280.,TEXT("ordinary close")))return;Photo(TEXT("Approach"));Next();}
        return;
    }
    if(S.Room)
    {
        const auto Look=(B.At(83)-F.Eye->GetComponentLocation()).Rotation();
        PC->SetControlRotation(FMath::RInterpConstantTo(F.GetControlRotation(),Look,Dt,230.f));
        Aim=true;
        if(S.Room==2&&T>.12&&S.Magazine-F.Ammo<2)Fire=true;
    }
    else if(Team.Live&&F.Age-Team.Called>.87f&&F.GetActorLocation().Y<155.)Stick=.82f;
    if(!A.Launches)return;
    if(!Check(A.Launches==1&&A.Peels==(S.Room==2?1:0)&&A.Marks>0,TEXT("single marked runner")))return;
    if(Team.Live)
    {
        if(!Check(Team.Runner.Get()==B.Actor&&!B.Wind&&Team.Holds(B,F.Age),TEXT("runner cannot shoot")))return;
        const float Elapsed=F.Age-Team.Called;
        if(!S.Warned&&Elapsed>.13f)
        {
            if(!Check(Travel<170.,TEXT("no charge before mark")))return;
            Photo(S.Room==2?TEXT("Peel"):S.Room==1?TEXT("Target"):TEXT("Call"));
            S.Warned=true;
        }
        if(S.Room==1&&Elapsed>.68f&&F.Ammo==S.Magazine)Fire=true;
        if(Elapsed>.55f&&Travel>44.)S.Ran=true;
        return;
    }
    Fire=false;Aim=false;
    if(!Check(S.Warned&&S.Ran&&Team.Holds(B,F.Age),TEXT("movement then reacquire")))return;
    if(S.Room==1)
    {
        if(!Check(A.Ends[int(Breakaway::EStop::Hit)]==1&&B.HP<S.StartHP,TEXT("live shot interrupted runner")))return;
        Photo(TEXT("Interrupted"));
    }
    else
    {
        if(!Check(A.Ends[int(Breakaway::EStop::Finish)]==1&&FVector::Dist2D(B.Pos,Team.Track.Post)<64.&&
            (S.Room==2?(S.Magazine-F.Ammo==2&&B.HP<S.StartHP):F.GetActorLocation().Y>100.),TEXT("angle gained")))return;
        Photo(S.Room==2?TEXT("Return"):TEXT("Flank"));
    }
    Next();
}
#endif
