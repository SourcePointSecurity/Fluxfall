#include "Field.h"
#include "AviaryLoot.h"
#include "MoonsailVisual.h"
#include "SummitPlan.h"

#if WITH_DEV_AUTOMATION_TESTS || !UE_BUILD_SHIPPING
#include "Continuity.h"
namespace MoonProof
{
struct FBank final:FFluxStorage
{
    TArray<uint8> Memory[2];
    int Writes=0;
    int32 Journey()const override{return 1;}
    EFluxRead Read(int32 I,TArray<uint8>& Data)override
    {
        if(I<0||I>=2)return EFluxRead::Unreadable;
        Data=Memory[I];return Data.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
    }
    bool Write(int32 I,const TArray<uint8>& Data)override
    {
        if(I<0||I>=2)return false;
        ++Writes;Memory[I]=Data;return true;
    }
};
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonClockTest,"Flux.Moonsail.Counter",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FMoonClockTest::RunTest(const FString&)
{
    using namespace Moonsail;
    TestTrue(TEXT("Bonus boundary"),Bonus(25,0)&&!Bonus(25.01f,3)&&Bonus(180,4));
    for(int RateHz:{20,24,30,48,60,90,120,165,240})
    for(int Phase=0;Phase<3;++Phase)
    for(int Act=1;Act<=3;++Act)
    {
        FRigState M;M.Active=true;M.Phase=Phase;
        FDance D;
        const auto HealthNow=Phase==0?90.f:Phase==1?61.f:27.f;
        while(D.Index<Length(Phase)&&Next(Phase,D.Index)!=Act)++D.Index;
        const float Dt=1.f/RateHz;
        TestTrue(TEXT("Notice"),D.Advance(M,Dt,HealthNow,100,true,false)==EEvent::Warn&&M.Action==Act);
        int Frames=0;
        while(!D.Locked&&Frames++<RateHz*3)D.Advance(M,Dt,HealthNow,100,true,false);
        TestTrue(TEXT("Last lock"),D.Locked&&D.Elapsed<=Tell(Act,Phase)-Follow+Dt+.001f);
        auto Guard=D;auto Twin=M;
        TestFalse(TEXT("Wrong joint"),D.Hit(M,(M.Side+1)%3));
        TestTrue(TEXT("Precision"),D.Hit(M,M.Side));
        if(Act==Toll)TestTrue(TEXT("Second contact"),D.Breaks==0&&D.Hit(M,M.Side));
        TestTrue(TEXT("One break"),D.Breaks==1&&M.Stagger>0&&!D.Hit(M,M.Side));
        for(int I=0;I<RateHz;++I)
        {
            D.Advance(M,Dt,HealthNow,100,true,false);
            Guard.Advance(Twin,Dt,HealthNow,100,false,false);
        }
        TestTrue(TEXT("Stagger or cover prevents payload"),D.Casts==0&&Guard.Casts==0);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonTicketTest,"Flux.Moonsail.Ticket",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FMoonTicketTest::RunTest(const FString&)
{
    MoonProof::FBank Bank;
    auto* P=FFluxContinuity::Load(Bank);
    if(!P||P->JourneyId!=1||P->ReadOnly())return false;
    TestFalse(TEXT("Fresh"),Moonsail::Card(P->JourneyId,P->Wave));
    P->Wave=8;P->CampaignSeed=757;P->Level=10;P->TrekPaid=1;
    if(!Driftbound::Book(*P,Driftbound::Temper,0))return false;
    P->TrekSeals=7;
    if(!FFluxContinuity::Store(*P,Bank))return false;
    const auto* Q=FFluxContinuity::Load(Bank);
    TestTrue(TEXT("Unclaimed signed warden survives a reload"),
        Q&&Q->Wave==8&&Q->TrekPaid==1&&Q->TrekSeals==7&&Q->MoonsailWave==0&&Driftbound::Signed(*Q));
    TestTrue(TEXT("Route boundaries"),Moonsail::Card(1,8)&&Moonsail::Card(1,12)&&
        !Moonsail::Card(1,4)&&!Moonsail::Card(0,8)&&!Moonsail::Card(2,12)&&!Moonsail::Card(1,9));
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UnrealClient.h"

namespace MoonProof
{
struct FPad
{
    float X=0,Y=0,Turn=0,Tilt=0,ADS=0,Fire=0;
    void Send(APlayerController& PC,float Dt)const
    {
        auto Axis=[&](FKey K,float V)
        {
            PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                K,V,Dt,1,FPlatformTime::Cycles64()));
        };
        Axis(EKeys::Gamepad_LeftX,X);Axis(EKeys::Gamepad_LeftY,Y);
        Axis(EKeys::Gamepad_RightX,Turn);Axis(EKeys::Gamepad_RightY,Tilt);
        Axis(EKeys::Gamepad_LeftTriggerAxis,ADS);Axis(EKeys::Gamepad_RightTriggerAxis,Fire);
    }
};

enum EPass {Prepare,Withdraw,Unopposed,Reenter,Fight,Verify,Settled};
struct FRun
{
    FBank Bank;
    TWeakObjectPtr<AField> Owner;
    EPass Pass=Prepare;
    int32 Boss=-1,Lane=-1,Seed=757,Map=0,Phases=0,Tells=0,Views=0,Attempts=0;
    int32 ShotsSeen=0,OldAmmo=-1,Breaks=0,Checks=0,Losses=0,Sent=0,Storms=0;
    bool Complete=false,Done=false,SaveFrames=false;
    float Last=-1,Death=0,Elapsed=0,Report=0,Played=0;
    double Travel=0;
    FString District;
    void Snap(int Index,const TCHAR* S,float Now)
    {
        if(!SaveFrames||(Views&(1<<Index))||Now-Last<.2f)return;
        const auto File=FString::Printf(TEXT("Moonsail%02d%s.png"),Index+1,S);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        Views|=1<<Index;Last=Now;
    }
    bool Same(const AField& F)const
    {
        return F.P&&F.P->CampaignSeed==Seed&&F.P->Wave==8&&F.P->TrekPaid==1&&
          F.P->TrekLane==Lane&&F.P->TrekSeals==7&&Driftbound::Signed(*F.P)&&
          F.HasBoss&&!F.BossPending&&!F.Trek.Pending&&F.BossType==Boss&&F.P->BossKills==0;
    }
    bool Normal(const AField& F)const
    {
        return Same(F)&&!F.Aviary.Active()&&F.District==District&&F.LayoutSeed==Map&&
            F.Bots.Num()==1&&!F.Bots[0].Moon.Active&&F.Bots[0].Type==Boss&&
            F.Left>0&&F.HP>0&&SummitPlan::Venue(F.GetWorld())!=5;
    }
    void Stop(AField& F,const TCHAR* Why)
    {
        Done=true;
        if(Why)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Moonsail FAIL %s pass=%d t=%.3f HP=%.2f foes=%d boss=%d fire=%d ammo=%d phaseMask=%d attackMask=%d breaks=%d stamp=%d"),
                Why,int(Pass),F.Clock,F.HP,F.Bots.Num(),F.BossType,ShotsSeen,F.Ammo,Phases,Tells,Breaks,F.P?F.P->MoonsailWave:-1);
        }
        else UE_LOG(LogTemp,Display,TEXT("Moonsail PASS checks=%d boss=%d losses=%d payloads=%d phases=%d shots=%d moved=%.1f breaks=%d fight=%.3f paid=%d writes=%d viewMask=0x%X t=%.2f"),
            Checks,Boss,Losses,Sent,Phases,ShotsSeen,Travel,Breaks,Elapsed,F.P->MoonsailWave,Bank.Writes,Views,F.Clock);
        FPlatformMisc::RequestExit(false);
    }
};

static void Drive(FPad& Pad,AField& F,FRun& S,const FHostile& B,float Dt)
{
    const auto& M=B.Moon;
    const FVector Target=FAviary::Sample(B,M.Target<0?0:M.Target).Center;
    const FVector Vector=Target-F.Eye->GetComponentLocation();
    const auto Look=F.GetControlRotation();
    const auto Need=Vector.Rotation();
    auto Stick=[&](double Angle,double Speed)
    {
        const double Error=FRotator::NormalizeAxis(Angle);
        const double Scale=FMath::Max(3.,Speed*Dt*2.25)*(1.-.4*F.Aim);
        return FMath::Abs(Error)<.14?0.f:float(FMath::Sign(Error)*(.31+.69*FMath::Min(1.,FMath::Abs(Error)/Scale)));
    };
    Pad.Turn=Stick(Need.Yaw-Look.Yaw,225.);Pad.Tilt=Stick(Need.Pitch-Look.Pitch,165.);
    const double Dot=Need.Vector()|Look.Vector();
    const FVector Here=F.GetActorLocation();
    S.Travel=FMath::Max(S.Travel,Here.Size2D());
    if(Here.X<1070)Pad.Y=.96f;
    else if(Here.X<1430)Pad.Y=.46f;
    // Give each signal time to read. After four deliberate interrupts
    // finish with live trigger fire. Empty magazines reload normally.
    if(F.Aviary.Solar>0){
        Pad.Y=M.Phase==1?.94f:-.94f;
        Pad.X=.40f;
    }
    const bool Intent=S.Breaks>=Moonsail::BreakGoal||F.Aviary.Beat.Seconds>30.f;
    const bool Mark=M.Target>=0&&M.Raise>.19f;
    Pad.ADS=(Here.X>615.&&Dot>.94&&F.Aviary.Solar<=0)?1.f:0.f;
    const bool Hold=Moonsail::Stage(B.HP,B.Max)>M.Phase;
    Pad.Fire=(!Hold&&M.Phase>=0&&F.Aim>.72f&&Dot>.99975&&(Intent||Mark))?1.f:0.f;
}
}

// Disposable test save, live damage, native launcher and return hooks. The launcher and title exit are
// called directly. No forced aim, input via OS, director edits or HP cheats.
void FluxMoonsailTrial(AField& F,float Previous)
{
    using namespace MoonProof;
    static FRun S;
    if(S.Owner.Get()!=&F){S=FRun{};S.Owner=&F;}
    if(S.Done)return;
    const float T=F.Clock,Dt=T-Previous;
    auto* PC=Cast<APlayerController>(F.GetController());
    const auto* Cmd=FCommandLine::Get();
    FPad Pad;
    ON_SCOPE_EXIT{if(PC)(S.Done?FPad{}:Pad).Send(*PC,Dt);};
    if(!PC||!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||!F.P||!F.Eye||
        !FParse::Param(Cmd,TEXT("FluxMoonsail"))||!FParse::Param(Cmd,TEXT("FluxTrial"))||
        !FParse::Param(Cmd,TEXT("NoGamepad"))||!FParse::Param(Cmd,TEXT("RenderOffscreen")))
    {S.Stop(F,TEXT("isolated trial required"));return;}
    if(F.TrialFail||T>145||F.Dead||F.Clear){S.Stop(F,TEXT("campaign transition or timeout"));return;}
    if(T<.15f)return;
    auto Check=[&](bool Ok,const TCHAR* Tag){++S.Checks;if(!Ok)S.Stop(F,Tag);return Ok;};
    auto Start=[&]()
    {
        ++S.Attempts;
        return F.Aviary.Eligible(F)&&F.Aviary.Enter(F)&&F.Aviary.Active()&&F.Aviary.Ready&&
            !F.Aviary.Eligible(F)&&F.Bots.Num()==1&&F.Bots[0].Moon.Active&&
            MoonsailVisual::IsBound(F.Bots[0])&&SummitPlan::Venue(F.GetWorld())==5&&
            S.Same(F)&&F.Left==0&&F.HP==F.P->MaxHP();
    };
    if(S.Pass==Prepare)
    {
        S.SaveFrames=FParse::Param(Cmd,TEXT("FluxShots"));
        F.P=FFluxContinuity::Load(S.Bank);
        if(!Check(F.P&&F.P->JourneyId==1&&!F.P->ReadOnly(),TEXT("fresh expedition")))return;
        F.P->CampaignSeed=F.Seed=S.Seed;F.P->Wave=8;F.P->Level=10;F.P->Equipped=0;F.P->TrekPaid=1;
        if(!Check(Driftbound::Book(*F.P,Driftbound::Temper,0),TEXT("signed")))return;
        F.P->TrekSeals=7;
        F.Ready=true;F.Sector();
        S.Boss=F.BossType;S.Lane=F.P->TrekLane;S.Map=F.LayoutSeed;S.District=F.District;
        if(!Check(S.Normal(F)&&F.Aviary.Eligible(F)&&FFluxContinuity::Store(*F.P,S.Bank),TEXT("ordinary warden and save")))return;
        S.Pass=Withdraw;
        return;
    }
    if(S.Pass==Withdraw)
    {
        if(!F.Aviary.Active()){if(!Check(Start(),TEXT("first travel")))return;return;}
        if(F.Age<.55f)return;
        F.ReturnHome();
        if(!Check(!F.Aviary.Active()&&!F.Ready&&S.Same(F)&&!AviaryLoot::Claimed(F),TEXT("clean title abort")))return;
        F.P=FFluxContinuity::Load(S.Bank);
        if(!Check(F.P&&F.P->MoonsailWave==0,TEXT("reload interrupted run")))return;
        F.Ready=true;F.Sector();
        if(!Check(S.Normal(F),TEXT("no change to promised fight")))return;
        S.Pass=Unopposed;return;
    }
    if(S.Pass==Unopposed)
    {
        if(!F.Aviary.Active())
        {
            if(S.Attempts<2){if(!Check(Start(),TEXT("unopposed challenge")))return;return;}
            if(!Check(S.Normal(F)&&S.Sent>0&&(S.Tells&14)==14&&!AviaryLoot::Claimed(F)&&F.Aviary.Eligible(F),
                TEXT("lethal return without reward")))return;
            ++S.Losses;S.Pass=Reenter;return;
        }
        S.Sent=F.Aviary.Sent;
        if(!Check(S.Same(F)&&F.Bots.Num()==1,TEXT("exclusive duel")))return;
        const auto& M=F.Bots[0].Moon;
        if(M.Phase==-1&&M.Entrance>.62f)S.Snap(0,TEXT("Arrival"),T);
        if(M.Target>=0)
        {
            S.Tells|=1<<M.Action;
            if(M.Raise>.76f)S.Snap(M.Action,M.Action==1?TEXT("Fan"):M.Action==2?TEXT("Rain"):TEXT("Toll"),T);
        }
        if(!F.Zones.IsEmpty()&&F.Zones[0].Wave&&F.Zones[0].Life<1.87f)S.Snap(4,TEXT("Ring"),T);
        return;
    }
    if(S.Pass==Reenter)
    {
        if(!Check(Start(),TEXT("retry")))return;
        S.Pass=Fight;return;
    }
    if(S.Pass==Fight)
    {
        if(!F.Aviary.Active())
        {
            if(!Check(S.Storms==4&&S.Complete&&S.Normal(F)&&S.Phases==7&&S.Breaks>=1&&S.ShotsSeen>8&&S.Travel>800&&
                AviaryLoot::Claimed(F)&&!F.Aviary.Eligible(F)&&F.P->MoonsailWave==8,TEXT("win and restoration")))return;
            S.Pass=Verify;return;
        }
        S.Breaks=F.Aviary.Beat.Breaks;
        S.Storms=F.Aviary.SolarWarnings;
        if(F.Aviary.Solar>.6f&&F.Aviary.Solar<1.2f)S.Snap(9,TEXT("Solar"),T);
        if(F.Aviary.Won)
        {
            S.Complete=true;S.Elapsed=F.Aviary.Completion;
            if(S.Death==0)S.Death=T;
            if(T-S.Death>.67f)S.Snap(7,TEXT("Fall"),T);
            return;
        }
        if(!Check(S.Same(F)&&F.Bots.Num()==1,TEXT("one live crane")))return;
        const auto& B=F.Bots[0];
        if(B.Moon.Phase>=0)S.Phases|=1<<B.Moon.Phase;
        if(F.Ammo<S.OldAmmo)++S.ShotsSeen;
        S.OldAmmo=F.Ammo;
        if(B.Moon.Stagger>.35f&&B.Moon.Stagger<.85f)S.Snap(5,TEXT("Break"),T);
        if(B.Moon.Phase==2)S.Snap(6,TEXT("Crescent"),T);
        Drive(Pad,F,S,B,Dt);
        if(T>S.Report)
        {
            S.Report=T+5;
            UE_LOG(LogTemp,Display,TEXT("Moonsail track t=%.2f HP %.1f crane %.1f phase=%d marks=%d breaks=%d shots=%d move=%.0f"),
                T,F.HP,B.HP,B.Moon.Phase,F.Aviary.Beat.Marks,S.Breaks,S.ShotsSeen,S.Travel);
        }
        return;
    }
    if(S.Pass==Verify)
    {
        S.Snap(8,TEXT("Warden"),T);
        if(!Check(FFluxContinuity::Store(*F.P,S.Bank),TEXT("store reward")))return;
        F.P=FFluxContinuity::Load(S.Bank);
        if(!Check(F.P&&F.P->MoonsailWave==8,TEXT("claim persisted")))return;
        F.Sector();S.Pass=Settled;S.Played=T;return;
    }
    if(T-S.Played<.35f)return;
    if(!Check(S.Normal(F)&&!F.Aviary.Enter(F)&&S.Bank.Writes==2&&(!S.SaveFrames||S.Views==1023),
        TEXT("restart rejects second claim")))return;
    S.Stop(F,nullptr);
}
#endif
