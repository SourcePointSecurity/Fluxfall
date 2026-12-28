#include "Field.h"
#include "Campaign.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThunderTickets,"Flux.Thunder.Schedule",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FThunderTickets::RunTest(const FString&)
{
    for(int Seed=0;Seed<128;++Seed)for(int Base=0;Base<512;Base+=8)
    {
        const int First=FluxRun::NextBoss(Seed,Base+1)-Base;
        for(int Warden:{First,4})
        {
            int Counts[3]{};
            for(int W=Base+1;W<=Base+8;++W)
            {
                const int K=Thunder::Scheduled(Seed,W,Warden);
                if((K<0||K>2)||(K&&(W==1||W==Base+Warden||W==Base+8)))
                    return TestTrue(TEXT("unexpected chapter assignment"),false);
                ++Counts[K];
            }
            if(Counts[1]!=2||Counts[2]!=2)return TestTrue(TEXT("pair missing"),false);
        }
    }
    return TestTrue(TEXT("real warden shifts and signed schedule"),true);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThunderClock,"Flux.Thunder.Counters",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FThunderClock::RunTest(const FString&)
{
    for(int Hz:{20,24,30,45,60,90,120,144,165,240})for(int K:{1,2})for(int P:{1,2,3})for(int W:{2,12,120})
    {
        Thunder::FCycle Run;
        FPursuitState S;S.Kind=K;S.Enraged=W>2;
        const float Dt=1.f/Hz,Span=Thunder::Delay(K,P,S.Enraged,W);
        Run.Start(S,P,W);
        int Frames=0;
        while(!Run.TickTell(S,Dt,Span)&&Frames<Hz*3)
        {
            ++Frames;
            if(Frames==Hz/2)
            {
                auto Other=Run;
                auto Mark=S;
                if(Other.Cut(Mark,0)||Other.Cut(Mark,3-S.Side)||!Other.Cut(Mark,S.Side)||
                   Other.Cut(Mark,S.Side)||Mark.Breaks!=1||Mark.Tell||Other.Winding||Mark.Broken!=1)
                    return TestTrue(TEXT("break must be unique and on the active socket"),false);
                for(int I=0;I<Hz;++I)Other.Advance(Mark,Dt);
                if(!Mark.Broken||Other.Available())return TestTrue(TEXT("full stagger window"),false);
            }
        }
        if(FMath::Abs((Frames+1)*Dt-Span)>Dt+.001f||Run.Cut(S,S.Side))
            return TestTrue(TEXT("release boundary"),false);
        Run.Release(S,W);
        if(Thunder::Rush(K,P))
        {
            float Prev=0;
            for(int I=0;I<Hz&&Run.Crossing>0;++I)
            {
                const float Next=Run.Move(S,Dt);
                if(Next<Prev||Next>1)return TestTrue(TEXT("movement overshoot"),false);
                Prev=Next;
            }
            if(Prev!=1)return TestTrue(TEXT("short lane"),false);
        }
    }
    return TestTrue(TEXT("180 windup and interrupt sequences"),true);
}
#endif

#if !UE_BUILD_SHIPPING
#include "Continuity.h"
#include "FurnacebackVisual.h"
#include "RayvoltVisual.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UnrealClient.h"
#include "UObject/Package.h"

namespace ThunderProof
{
struct FMemory final : FFluxStorage
{
    int Id=0,Writes=0;
    int32 Journey()const override{return Id;}
    EFluxRead Read(int32,TArray<uint8>& Bytes)override{Bytes.Reset();return EFluxRead::Missing;}
    bool Write(int32,const TArray<uint8>&)override{++Writes;return false;}
};
struct FStudy
{
    TWeakObjectPtr<AField> Field;
    TWeakObjectPtr<AActor> Handle;
    FMemory Bank;
    int Round=0,Checks=0,Views=0,Claims=0,Species=0;
    bool Done=false;
    float Start=-1,Completed=-1,Release=-1,Break=-1,Ready=-1;
    bool Wound=false,Motion=false,Flare=false;
    int Queue=0,Kills=0,Main=0,Elite=0,Rank=0,Finds=0,Warden=0;
    float Before=0;
    FVector Place;
    bool Gallery()const{return Round==1||Round==3;}
    bool Repeat()const{return Round==2;}
    int Mode()const{return Round==4?2:Round==3?1:0;}
    int Wave()const{return Round==3?3:2;}
};
}

// The director gets the actual sector map and a staged half-issued wave.
// Empty the earlier slots without a kill. Live controller axes then do all
// firing, dodging and damage. A bounded camera tracks the moving anatomy.
void FluxThunderRunTrial(AField& F,float Previous)
{
    using namespace ThunderProof;
    static FStudy S;
    if(S.Field.Get()!=&F||Previous<=0){S={};S.Field=&F;}
    if(S.Done)return;
    const auto* Cmd=FCommandLine::Get();
    auto* PC=Cast<APlayerController>(F.GetController());
    const float T=F.Clock,Dt=T-Previous;
    const bool Shots=FParse::Param(Cmd,TEXT("FluxShots"));
    bool Aim=false,Fire=false,Send=false;
    float Move=0;
    ON_SCOPE_EXIT
    {
        auto Axis=[&](FKey Key,float Value)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
                         S.Done?0.f:Value,Dt,1,FPlatformTime::Cycles64()));
        };
        if(PC&&Send)
        {
            Axis(EKeys::Gamepad_LeftX,Move);
            Axis(EKeys::Gamepad_LeftTriggerAxis,Aim?1.f:0.f);
            Axis(EKeys::Gamepad_RightTriggerAxis,Fire?1.f:0.f);
        }
    };
    auto& R=F.Pursuers;
    auto Finish=[&](bool Passed,const TCHAR* Why)
    {
        S.Done=true;
        if(Passed)
        {
            UE_LOG(LogTemp,Display,TEXT("ThunderRun PASS checks=%d scenes=5 views=%d claims=%d modes=3 retry=1 reset=1 writes=%d time=%.2f"),
                S.Checks,S.Views,S.Claims,S.Bank.Writes,T);
        }
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("ThunderRun FAIL %s round=%d state=%d t=%.2f wave=%d issued=%d kind=%d queue=%d beats=%d shots=%d hp=%.1f boss=%.1f"),
                Why,S.Round,R.State,T,R.Wave,F.Opening.Issued,R.Kind,F.Left,R.BeatCount,F.Ammo,F.HP,
                F.Bots.Num()?F.Bots.Last().HP:-1.f);
        }
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool OK,const TCHAR* Why){++S.Checks;if(!OK)Finish(false,Why);return OK;};
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&F.P&&PC&&F.Eye&&
        F.P->GetOuter()==GetTransientPackage()&&!F.SaveFail&&!F.TrialFail&&FParse::Param(Cmd,TEXT("FluxThunderRun"))&&
        FParse::Param(Cmd,TEXT("NoGamepad"))&&FParse::Param(Cmd,TEXT("RenderOffscreen"))&&T<125.f,
        TEXT("disposable controller scene required or timeout")))return;
    Send=true;
    if(T<.3f||T<S.Ready)return;
    auto Snap=[&](const TCHAR* Label)
    {
        if(!S.Gallery()||!Shots)return;
        const auto File=FString::Printf(TEXT("Thunder%02d%s.png"),++S.Views,Label);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    if(S.Round==5)
    {
        Finish(S.Claims==3&&(!Shots||S.Views==8)&&S.Bank.Writes==0,TEXT("final evidence"));
        return;
    }
    if(S.Start<0)
    {
        if(!S.Repeat()&&S.Round!=1)
        {
            S.Bank.Id=S.Mode();
            F.P=FFluxContinuity::Load(S.Bank);
        }
        if(!Check(F.P&&!F.P->ReadOnly()&&F.P->GetOuter()==GetTransientPackage()&&F.P->JourneyId==S.Mode(),
            TEXT("isolated profile")))return;
        auto& P=*F.P;
        P.CampaignSeed=F.Seed=757;P.Wave=S.Wave();P.Level=S.Wave()==2?2:4;
        P.Equipped=0;P.PetSlot=0;
        if(S.Mode()==1&&!Check(Driftbound::Book(P,Driftbound::Temper,0),TEXT("signed route")))return;
        F.Menu=false;F.Ready=true;
        F.Sector();F.Nav.Update(F.GetActorLocation());
        if(S.Round==1&&!Check(!S.Handle.IsValid()&&P.PursuitWave==0&&!R.Active()&&!R.Warning()&&F.Zones.IsEmpty(),
            TEXT("no credit, actor or live markers on aborted approach")))return;
        if(!Check(!F.HasBoss&&F.BossPending&&P.Owned.Contains(0)&&!F.BossPact.Main&&!F.Trek.Pending,
            TEXT("expected ordinary district")))return;
        const bool Horde=S.Mode()==2;
        if(Horde)
        {
            F.Swarm.Clock.Surge=1;
            const int Count=Endless::Quota(P.Wave,1);
            F.Swarm.Clock.Issued=Thunder::Window(P.Wave,Count);
            F.Left-=Endless::Quota(P.Wave,0)+F.Swarm.Clock.Issued;
        }
        else
        {
            const int Count=FOpeningRanks::Regulars(P.Wave);
            while(Count-F.Left<Thunder::Window(P.Wave,Count))
            {
                const int Was=F.Left;
                F.Opening.Add(F);
                if(!Check(Was==F.Left+1,TEXT("ordinary arrival sequence")))return;
            }
            for(auto& Unit:F.Bots)if(IsValid(Unit.Actor))Unit.Actor->Destroy();
            F.Bots.Reset();
        }
        F.Spawn=1.5f;
        S.Start=T;S.Completed=S.Release=S.Break=-1;
        S.Wound=S.Motion=S.Flare=false;
        S.Queue=F.Left;S.Main=F.BossType;S.Kills=P.Kills;S.Elite=P.EliteRewardWave;S.Warden=P.BossKills;
        S.Species=Thunder::Scheduled(757,P.Wave,Horde?FluxRun::NextBoss(757,1):4);
        if(!Check(S.Species==(S.Round==3?2:1)&&Thunder::Eligible(F),TEXT("valid mid-wave ticket")))return;
        S.Rank=P.HuntRanks.IsValidIndex(S.Species-1)?P.HuntRanks[S.Species-1]:0;
        S.Finds=P.Findings.Count;
        S.Place=F.GetActorLocation();S.Before=F.HP;
        return;
    }
    auto& P=*F.P;
    if(!Check(T-S.Start<24.f,TEXT("hunt time budget")))return;
    if(!Check(!F.Dead&&!F.Clear&&F.Left==S.Queue&&F.BossPending&&F.BossType==S.Main&&
        P.Kills==S.Kills&&P.EliteRewardWave==S.Elite&&P.BossKills==S.Warden&&!F.BossPact.Main,
        TEXT("unchanged closing boss, arrival budget, kill and reward history")))return;
    if(S.Completed>0)
    {
        if(T-S.Completed<.46f)return;
        ++S.Round;S.Start=-1;
        return;
    }
    if(R.Victory)
    {
        if(!Check(!R.Active()&&F.Bots.IsEmpty()&&S.Break>=0&&R.FinalBreaks>=1&&P.PursuitWave==P.Wave&&
            P.HuntRanks.IsValidIndex(S.Species-1),TEXT("real weapon victory and reward stamp")))return;
        const int Tier=P.HuntRanks[S.Species-1];
        if(S.Repeat())
        {
            if(!Check(S.Rank>0&&S.Rank==Tier&&S.Finds==P.Findings.Count,TEXT("no repeat payout")))return;
        }
        else
        {
            const auto* Prize=P.Findings.At(0);
            if(!Check(Tier>S.Rank&&Tier<=3&&Prize&&Prize->Source==(S.Species==1?
                VaultTrail::ESource::Furnaceback:VaultTrail::ESource::Rayvolt)&&Prize->NewGrade>=((R.FinalBreaks||P.Wave>=16)?3:2),
                TEXT("tracked hunt loot and quality floor")))return;
            ++S.Claims;
        }
        if(S.Gallery()&&!Check(S.Wound&&S.Flare&&S.Motion&&R.BeatCount>0,TEXT("telegraph, release and live dodge")))return;
        UE_LOG(LogTemp,Display,TEXT("ThunderRun kill mode=%d wave=%d level=%d MK=%d side=%d elapsed=%.2f lost=%.1f breaks=%d attacks=%d rank=%d replay=%d"),
            S.Mode(),P.Wave,P.Level,P.GunLevel(0),R.Kind,T-S.Start,S.Before-F.HP,R.FinalBreaks,R.BeatCount,Tier,int(S.Repeat()));
        Snap(TEXT("Claim"));S.Completed=T;
        return;
    }
    if(!R.Active())return;
    if(!Check(F.Bots.Num()==1&&F.Bots[0].Pursuit.Kind==S.Species&&F.Bots[0].Boss()&&!F.Bots[0].Principal(),
        TEXT("sideboss identity")))return;
    auto& B=F.Bots[0];const auto& M=B.Pursuit;
    if(!Check(S.Species==1?FurnacebackVisual::IsBound(B):RayvoltVisual::IsBound(B),TEXT("art binding")))return;
    S.Handle=B.Actor;
    const FVector Point=Wildhunt::Aim(B);
    const auto Look=(Point-F.Eye->GetComponentLocation()).Rotation();
    PC->SetControlRotation(FMath::RInterpConstantTo(F.GetControlRotation(),Look,Dt,225.f));
    if(!S.Round)
    {
        if(M.Tell>.44f)
        {
            if(!Check(!R.Cut(F,B,3-M.Side)&&!R.Cut(F,B,0)&&!M.Breaks,TEXT("inactive and neutral sockets")))return;
            S.Round=1;S.Start=-1;
        }
        return;
    }
    if(S.Gallery()&&S.Release<0)
    {
        if(!S.Wound&&M.Tell>.24f){S.Wound=true;Snap(TEXT("Tell"));}
        if(M.Tell>.56f)Move=.92f;
        if(R.BeatCount>0)
        {
            S.Release=T;
            S.Motion=FVector::Dist2D(S.Place,F.GetActorLocation())>138.;
            if(!Check(M.Strike>0&&S.Motion&&(S.Species==1?F.Zones.Num()>=1:F.Bolts.Num()>=1),
                TEXT("payload and lateral evasion")))return;
            S.Flare=true;Snap(TEXT("Release"));
        }
        return;
    }
    Aim=true;
    if(S.Break<0&&M.Breaks)
    {
        if(!Check(M.Broken>0&&B.Wind<=0&&M.Tell==0,TEXT("aimed cut and penalty window")))return;
        S.Break=T;Snap(TEXT("Break"));
    }
    Fire=S.Break>0?T-S.Break>.29f:M.Tell>.26f;
}
#endif
