#include "Caravan.h"
#include "Field.h"

#if WITH_DEV_AUTOMATION_TESTS || !UE_BUILD_SHIPPING
#include "CaravanLoot.h"
#include "Continuity.h"
namespace CaravanProbe
{
struct FMemory final : FFluxStorage
{
    TArray<uint8> Data[2];
    int Reads=0,Writes=0;
    int32 Journey()const override{return 1;}
    EFluxRead Read(int32 I,TArray<uint8>& Bytes) override
    {
        ++Reads;
        if(I<0||I>1)return EFluxRead::Unreadable;
        Bytes=Data[I];return Bytes.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
    }
    bool Write(int32 I,const TArray<uint8>& Bytes) override
    {
        if(I<0||I>1)return false;
        Data[I]=Bytes;++Writes;return true;
    }
};
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCaravanSchedule,"Flux.Caravan.Schedule",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FCaravanSchedule::RunTest(const FString&)
{
    using namespace Caravan;
    bool OK=true;
    for(int Seed=0;Seed<96;++Seed)for(int First=5;First<=129;First+=4)
    {
        int Seen=0;
        for(int W=First;W<First+3;++W)
        {
            FRun Run;
            const int Count=FOpeningRanks::Regulars(W);
            OK&=Count==Population(W);
            for(int L=Count;L>0;--L)
            {
                const int K=Run.Request(Seed,W,L);
                if(!K)continue;
                OK&=Valid(K)&&L>=5&&L<=Count-5&&K==KindFor(Seed,W,Run.Offered?1:0);
                if(!Run.Offered)Seen|=1<<K;
                else OK&=K!=KindFor(Seed,W,0);
                Run.Admit(W,L);
            }
            OK&=Run.Offered==3;
        }
        OK&=Seen==14;
    }
    TestTrue(TEXT("No takeover at either end, balanced lead appointments"),OK);
    TestFalse(TEXT("Campaign"),Allowed(0,5,true,true));
    TestFalse(TEXT("No contract"),Allowed(1,5,true,false));
    TestFalse(TEXT("First hall"),Allowed(1,4,true,true));
    TestFalse(TEXT("Swarm"),Allowed(2,5,true,true));
    TestFalse(TEXT("Warden or special trip"),Allowed(1,6,false,true));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCaravanInterrupt,"Flux.Caravan.Interrupt",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FCaravanInterrupt::RunTest(const FString&)
{
    for(int K=1;K<=3;++K)
    {
        Caravan::FUnit U;U.Kind=K;
        TestFalse(TEXT("Outside tell"),U.Contact(400,100,true,false));
        U.Raise();
        TestFalse(TEXT("Graze"),U.Contact(29,100,false,false));
        TestTrue(TEXT("Sustained fire"),U.Contact(1,100,false,false));
        TestFalse(TEXT("Same release"),U.Contact(1,100,true,false));
        U.Raise();
        TestFalse(TEXT("Prior pressure expired"),U.Contact(1,100,false,false));
        TestTrue(TEXT("One crest hit"),U.Contact(1,100,true,false));
        U.Raise();
        TestTrue(TEXT("Stun"),U.Contact(0,100,false,true));
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCaravanPersistence,"Flux.Caravan.Persistence",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FCaravanPersistence::RunTest(const FString&)
{
    CaravanProbe::FMemory Memory;
    auto* P=FFluxContinuity::Load(Memory);
    if(!P||P->ReadOnly())return false;
    P->Wave=5;P->CampaignSeed=757;
    Caravan::FUnit Unit;Unit.Room=5;Unit.Kind=2;
    TestFalse(TEXT("Kill without break"),Caravan::Pay(*P,Unit));
    Unit.Earned=true;
    TestTrue(TEXT("First credit"),Caravan::Pay(*P,Unit));
    TestTrue(TEXT("Memory profile write"),FFluxContinuity::Store(*P,Memory));
    auto* Q=FFluxContinuity::Load(Memory);
    if(!Q)return false;
    TestEqual(TEXT("Cursor preserved"),Q->CaravanPaid,5);
    TestFalse(TEXT("Death or re-entry"),Caravan::Pay(*Q,Unit));
    Q->Wave=6;
    TestFalse(TEXT("Stale actor"),Caravan::Pay(*Q,Unit));
    Unit.Room=6;
    TestTrue(TEXT("Next district"),Caravan::Pay(*Q,Unit));
    Q->JourneyId=0;
    TestEqual(TEXT("No campaign carryover"),Caravan::Restore(Q->JourneyId,Q->Wave,Q->CaravanPaid),0);
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UnrealClient.h"

namespace CaravanProbe
{
struct FCarrierTrial
{
    FMemory Bank;
    TWeakObjectPtr<AField> Field;
    int32 Round=0,Checks=0,Views=0,Credits=0,CountBefore=0;
    int32 NextSector=5,Natural=0,Rejected=0,Rest=0;
    float Began=-1,WindAt=-1,HitAt=-1,ReleaseAt=-1,DoneAt=-1;
    bool Telling=false,Caught=false,Released=false,Ended=false;
    float HP=0;
    FVector Start=FVector::ZeroVector;
    FString Expected;
    int Kind()const{return Round%3+1;}
    bool Shoot()const{return Round>=3;}
    bool Replay()const{return Round==6;}
};
}

// The gallery stages one ordinary lead plus a chosen carrier. No scripted
// damage, HP edits, immunity or forced tell. The camera tracks the seal.
// Input enters through the local PlayerController on a disposable profile.
void FluxCaravanTrial(AField& F,float Previous)
{
    using namespace CaravanProbe;
    static FCarrierTrial S;
    if(S.Field.Get()!=&F){S=FCarrierTrial{};S.Field=&F;}
    if(S.Ended)return;
    const float T=F.Clock;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto Input=[&](float Strafe,bool Aim,bool Fire)
    {
        if(!PC)return;
        auto Axis=[&](FKey Key,float V){
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                Key,V,T-Previous,1,FPlatformTime::Cycles64()));
        };
        Axis(EKeys::Gamepad_LeftX,Strafe);
        Axis(EKeys::Gamepad_LeftTriggerAxis,Aim?1.f:0.f);
        Axis(EKeys::Gamepad_RightTriggerAxis,Fire?1.f:0.f);
    };
    auto End=[&](const TCHAR* Why)
    {
        S.Ended=true;
        if(Why)
        {
            F.TrialFail=true;
            const auto* B=F.Bots.FindByPredicate([](const FHostile& Bot){return Bot.Caravan.Kind>0;});
            UE_LOG(LogTemp,Error,TEXT("Caravan FAIL %s round=%d t=%.2f HP=%.1f bots=%d tell=%.2f hit=%.2f targetHP=%.1f seal=%d paid=%d ammo=%d"),
                Why,S.Round,T,F.HP,F.Bots.Num(),B?B->Wind:0.f,S.HitAt,B?B->HP:0.f,int(B&&B->Caravan.Earned),F.P?F.P->CaravanPaid:-1,F.Ammo);
        }
        else {UE_LOG(LogTemp,Display,TEXT("Caravan PASS scenes=7 checks=%d views=%d credits=%d writes=%d natural=%d rejected=%d t=%.2f"),S.Checks,S.Views,S.Credits,S.Bank.Writes,S.Natural,S.Rejected,T);}
        FPlatformMisc::RequestExit(false);
    };
    const auto* Cmd=FCommandLine::Get();
    if(!PC||!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||!F.P||!F.Eye||
       !FParse::Param(Cmd,TEXT("FluxCaravan"))||!FParse::Param(Cmd,TEXT("NoGamepad"))||
       !FParse::Param(Cmd,TEXT("RenderOffscreen"))||!FParse::Param(Cmd,TEXT("FluxTrial")))
    {End(TEXT("isolated offscreen controller trial required"));return;}
    float MoveX=0;
    bool Aim=false,Fire=false;
    ON_SCOPE_EXIT { Input(MoveX,Aim,Fire); };
    if(T<.15f)return;
    if(F.TrialFail||F.Dead||F.Clear||T>65||(S.Began>=0&&T-S.Began>8.5f))
    {End(TEXT("mission state or timeout"));return;}
    const bool Shots=FParse::Param(Cmd,TEXT("FluxShots"));
    auto Check=[&](bool Condition,const TCHAR* Name){
        ++S.Checks;if(!Condition)End(Name);return Condition;
    };
    auto Snap=[&](const TCHAR* Label)
    {
        if(!Shots)return;
        const auto File=FString::Printf(TEXT("Caravan%02d%s.png"),S.Round+1,Label);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        ++S.Views;
    };
    // Compact scheduling probe before the controller scenes. A sector's
    // real spawn draws, director and admission queries run on the real map.
    // Remove each reinforcement without awarding a kill to test an empty
    // appointment slot. Do not treat the resulting frequency as player data.
    if(S.Rest>0){--S.Rest;F.Wait=.45f;return;}
    if(S.NextSector<=12)
    {
        const int W=S.NextSector++;
        F.P=FFluxContinuity::Load(S.Bank);
        if(!Check(F.P&&!F.P->ReadOnly()&&F.P->JourneyId==1,TEXT("isolated roll roster")))return;
        F.P->CampaignSeed=F.Seed=757;F.P->Wave=W;F.P->Level=7;
        F.P->TrekPaid=Driftbound::Hall(W)-1;
        if(!Check(Driftbound::Book(*F.P,Driftbound::Temper,F.P->Equipped),TEXT("real timetable")))return;
        F.Ready=true;F.Sector();
        F.Nav.Update(F.GetActorLocation());
        const bool Warden=W==8||W==12;
        if(!Check(F.Bots.Num()==1&&F.HasBoss==Warden&&F.BossPending!=Warden&&!F.Trek.Pending&&
           !F.Bots[0].Caravan.Kind&&F.Opening.Active!=Warden,TEXT("director and lead unchanged")))return;
        const int Initial=F.Left;
        if(!Warden)
        {
            // Worst case: every remaining arrival is inside the protected
            // player radius. No appointment may be consumed or queued.
            const TGuardValue<int32> Preserve(F.Left,F.Left);
            FHostile Probe=F.Bots[0];
            for(F.Left=Initial;F.Left>0;--F.Left)
            {
                if(Caravan::Appointment(W,F.Left)<0)continue;
                Probe.Pos=F.GetActorLocation()+FVector(1449.,0,0);
                if(Caravan::Recruit(F,Probe,-1)||F.Convoy.Offered)
                {End(TEXT("no distant pads must skip the hunt"));return;}
                ++S.Rejected;
            }
        }
        int Offers=0,Types=0,Close=0,Disconnected=0;
        for(int Draw=1;Draw<=Initial;++Draw)
        {
            const int Left=F.Left;
            F.Age+=FMath::Max(.05f,F.Spawn);
            if(F.Opening.Active)F.Opening.Add(F);else F.AddBot();
            if(F.Bots.Num()!=2||F.Left!=Left-1){End(TEXT("population changed"));return;}
            const auto& Roll=F.Bots.Last();
            const int K=Roll.Caravan.Kind;
            const double Range=FVector::Dist2D(F.GetActorLocation(),Roll.Pos);
            Close+=Range<1450.;Disconnected+=!F.Nav.Connected(Roll.Pos);
            if(K)
            {
                const int Order=Caravan::Appointment(W,Left);
                if(Warden||Draw<=4||Order<0||K!=Caravan::KindFor(757,W,Order)||!Roll.CaravanRig||
                   Roll.Boss()||Roll.Patrol.Kind||Roll.Variant||Roll.Type!=Caravan::Host(K)||
                   Range<1450.||!F.Nav.Connected(Roll.Pos)||(Types&(1<<K)))
                {End(TEXT("invalid real appointment"));return;}
                Types|=1<<K;++Offers;++S.Natural;
            }
            if(IsValid(Roll.Actor))Roll.Actor->Destroy();
            F.Bots.Pop(EAllowShrinking::No);
        }
        if(!Check(Offers<=2&&(!Warden||(!Offers&&!F.Convoy.Offered))&&F.P->CaravanPaid==0&&F.Left==0,
           TEXT("rolls bounded and unpaid")))return;
        UE_LOG(LogTemp,Display,TEXT("Caravan roll wave=%d warden=%d draws=%d offers=%d kinds=0x%X near=%d disconnected=%d"),
            W,int(Warden),Initial,Offers,uint32(Types),Close,Disconnected);
        if(W==12&&!Check(S.Natural>0&&S.Rejected>0,TEXT("natural and no-pad branches")))return;
        F.Wait=.45f;S.Rest=2;
        return;
    }
    if(S.Round==7)
    {
        if(!Check((!Shots||S.Views==12)&&S.Credits==3&&S.Bank.Writes==0,TEXT("evidence counts")))return;
        End(nullptr);return;
    }
    const int K=S.Kind();
    if(S.Began<0)
    {
        if(S.Round==0)
        {
            F.P=FFluxContinuity::Load(S.Bank);
            if(!Check(F.P&&!F.P->ReadOnly()&&F.P->JourneyId==1,TEXT("fresh Expedition")))return;
            F.P->Level=7;F.P->Wave=5;F.P->CampaignSeed=F.Seed=757;F.P->Equipped=0;
            if(!Check(Driftbound::Book(*F.P,Driftbound::Temper,0),TEXT("contract")))return;
        }
        if(S.Round==4||S.Round==5)++F.P->Wave;
        S.Began=T;S.WindAt=S.HitAt=S.ReleaseAt=S.DoneAt=-1;
        S.Telling=S.Caught=S.Released=false;
        F.Ready=true;F.Sector();
        F.Spawn=95;F.Anomaly=0;
        if(!Check(F.Bots.Num()==1&&!F.Trek.Pending&&F.BossPending&&F.Convoy.Offered==0,TEXT("ordinary encounter")))return;
        auto& Lead=F.Bots[0];Lead.Stun=95;Lead.Pos=Lead.Prev=FVector(2250,-720,0);
        F.AddBot(110+K);
        if(!Check(F.Bots.Num()==2&&F.Bots[1].Caravan.Kind==K&&F.Bots[1].CaravanRig.IsValid(),TEXT("rig and role")))return;
        auto& B=F.Bots[1];
        B.Pos=B.Prev=F.Nav.OnFloor(FVector(K==1?425.:915.,0,0));
        B.Turn=180;B.Attack=.48f;
        F.SinceHit=6;F.ToastTime=0;
        F.Anim(B,.016f,0);
        S.HP=F.HP;S.Start=F.GetActorLocation();S.CountBefore=F.P->CaravanPaid;
        const auto* Item=CaravanLoot::Preview(F,K);
        if(!Check((Item==nullptr)==S.Replay(),TEXT("expected reward availability")))return;
        S.Expected=Item?Item:TEXT("");
        return;
    }
    if(S.DoneAt>=0)
    {
        if(T-S.DoneAt>.45f){++S.Round;S.Began=-1;}
        return;
    }
    auto* Target=F.Bots.FindByPredicate([](const FHostile& B){return B.Caravan.Kind!=0;});
    if(!Target)
    {
        if(!Check(S.Shoot()&&S.Caught&&F.Bots.Num()==1&&F.P->CaravanPaid==F.P->Wave&&
            !CaravanLoot::Preview(F,K),TEXT("real defeat and single payment")))return;
        if(!S.Replay())
        {
            if(!Check(S.CountBefore!=F.P->Wave&&(F.Toast.Contains(S.Expected)||F.Cabinet.DropLine.Contains(S.Expected)),TEXT("preview matched claimed signature")))return;
            ++S.Credits;Snap(TEXT("Claim"));
        }
        else if(!Check(S.CountBefore==F.P->Wave,TEXT("no claim on re-entry")))return;
        S.DoneAt=T;
        return;
    }
    auto& B=*Target;
    PC->SetControlRotation((B.At(S.Shoot()?166.f:114.f)-F.Eye->GetComponentLocation()).Rotation());
    if(B.Wind>0&&S.WindAt<0)S.WindAt=T;
    if(S.WindAt<0)return;
    const float Elapsed=T-S.WindAt;
    if(!S.Shoot())
    {
        // Commit to a lateral dodge after the first cue and before release.
        if(Elapsed>.24f&&Elapsed<1.03f)MoveX=1;
        if(!S.Telling&&B.Caravan.Tell>.16f){Snap(TEXT("Tell"));S.Telling=true;}
        if(!S.Released&&B.Pattern>0)
        {
            if(!Check(B.Caravan.Strike>0&&S.Telling&&((K==2&&F.Bolts.Num()==4)||(K!=2&&F.Zones.Num()==2)),TEXT("natural release payload")))return;
            S.Released=true;S.ReleaseAt=T;Snap(TEXT("Cast"));
        }
        if(S.ReleaseAt>=0&&T-S.ReleaseAt>1.13f)
        {
            if(!Check(!B.Caravan.Earned&&F.P->CaravanPaid==0&&FVector::Dist2D(F.GetActorLocation(),S.Start)>190.,TEXT("stick dodge and no bounty")))return;
            UE_LOG(LogTemp,Display,TEXT("Caravan role=%d dodge=%.0f HP loss=%.1f"),K,FVector::Dist2D(F.GetActorLocation(),S.Start),S.HP-F.HP);
            S.DoneAt=T;
        }
        return;
    }
    if(B.Caravan.Earned&&!S.Caught)
    {
        if(!Check(B.Wind==0&&B.Stun>0&&B.Caravan.Broken>0&&F.P->CaravanPaid==S.CountBefore&&B.Pattern==0,TEXT("interrupt before credit")))return;
        S.Caught=true;S.HitAt=T;
        if(!S.Replay())Snap(TEXT("Break"));
    }
    Aim=true;
    Fire=S.Caught?T-S.HitAt>.24f:Elapsed>.27f;
}
#endif
