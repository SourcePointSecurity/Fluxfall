#include "Field.h"

#if !UE_BUILD_SHIPPING
#include "Campaign.h"
#include "Swarm.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/ScopeExit.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxEndlessSchedule,"Flux.Outrider.Swarm",
 EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FFluxEndlessSchedule::RunTest(const FString&)
{
    using namespace Endless;
    for(int W=1;W<=4096;++W)
    {
        int Count=0,Mask=0;
        for(int I=0;I<3;++I)
        {
            const int K=Front(757,W,I);
            if(K<0||K>=Kinds||(Mask&(1<<K))||Cap(W,I,false)>16||Cap(W,I,true)>6)
                return TestTrue(TEXT("Pressure cap, distinct fronts"),false);
            Mask|=1<<K;Count+=Quota(W,I);
            for(int N=0;N<Quota(W,I);++N)
            {
                const int T=Role(757,W,I,N,false,{});
                FHostile Opponent;Opponent.Type=T;
                if(Opponent.Boss()||T<0||T>=30||Cadence(W,K,N,false)<.24f)
                    return TestTrue(TEXT("No accidental boss or unbounded burst"),false);
            }
        }
        if(Count!=Horde(W)||Count<25||Count>77||Quota(W,2)<=Escort(W,true)||
           Eligible(W,W)||!Eligible(W,W-1))
            return TestTrue(TEXT("Bounded distribution and one reward"),false);
    }
    for(int Hz:{20,30,60,120,240})
    {
        FClock Span;
        Span.BeginRest();
        int Ticks=0;
        while(Span.Rest&&Ticks<7*Hz){++Ticks;Span.Advance(1.f/Hz);}
        TestTrue(TEXT("Single automatic handoff"),Span.Surge==1&&!Span.Rest&&
            FMath::Abs(float(Ticks)/Hz-6.5f)<1.1f/Hz);
    }
    TestEqual(TEXT("First district including the boss"),Horde(1)+1,26);
    TestEqual(TEXT("Saturation before arithmetic overflow"),Horde(MAX_int32),77);
    return !HasAnyErrors();
}
#endif

namespace SwarmTrial
{
struct FStory
{
    TWeakObjectPtr<AField> Owner;
    int Phase=0,Photos=0,LossKills=0,LossXP=0,LossRank=0,LossAlloy=0,LossGuns=0;
    int FirstMode=0,Elite=0;
    float Mark=0,Hold=0,Cool=0,StartBoss=0,Trip=0;
    FVector Prior=FVector::ZeroVector;
    bool Done=false,Shots=false,Triggered=false,Loss=false,Screened=false;
    void End(AField& F,const TCHAR* Why)
    {
        Done=true;F.Wait=.3f;
        if(Why)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("SwarmRun FAIL %s phase=%d clock=%.3f wave=%d surge=%d waiting=%d actors=%d marked=%d pad=%d"),
                Why,Phase,F.Clock,F.Swarm.District,F.Swarm.Clock.Surge,F.Left,F.Bots.Num(),int(F.Swarm.Pending),F.Swarm.Choice);
        }
        else UE_LOG(LogTemp,Display,TEXT("SwarmRun complete PASS view_mask=%d peak=%d controller=%.0fcm paid=%d warden=%d"),
            Photos,F.Swarm.Peak,Trip,F.P->SwarmPaidWave,Elite);
        FPlatformMisc::RequestExit(false);
    }
    void Photo(int Index,const TCHAR* Name)
    {
        if(!Shots||(Photos&(1<<Index)))return;
        Photos|=1<<Index;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            (FString(Name)+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("SwarmRun capture %s"),Name);
    }
};
static bool Saved(UFluxSave& Live)
{
    TArray<uint8> Bytes;
    if(!UGameplayStatics::SaveGameToMemory(&Live,Bytes))return false;
    const auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    return Copy&&Copy->JourneyId==2&&Copy->Wave==Live.Wave&&Copy->Kills==Live.Kills&&
        Copy->Owned==Live.Owned&&Copy->GunXP==Live.GunXP&&Copy->XP==Live.XP&&Copy->Level==Live.Level&&
        Copy->SwarmBest==Live.SwarmBest&&Copy->SwarmPaidWave==Live.SwarmPaidWave&&Copy->Alloy==Live.Alloy;
}
}

// Real encounter actor creation, floor, AI, pressure, controller travel,
// reward and sector transitions. Damage fixtures shorten later combat.
void FluxSwarmRunTrial(AField& F,float Previous)
{
    static SwarmTrial::FStory J;
    if(J.Owner.Get()!=&F){J=SwarmTrial::FStory{};J.Owner=&F;}
    if(J.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!F.Test||!F.TrialMode||!F.P||!PC||F.Practice||F.Proof.Active||F.Story||F.Automation||F.TrialFail||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {J.End(F,TEXT("requires isolated offscreen trial"));return;}
    const float Time=F.Clock,Dt=FMath::Clamp(Time-Previous,.0001f,.05f);
    if(Time>156.f){J.End(F,TEXT("timeout"));return;}
    if(Time<.16f)return;
    auto& S=F.Swarm;
    auto& P=*F.P;
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,Dt,1,FPlatformTime::Cycles64()));};
    FVector Move=FVector::ZeroVector;
    float Trigger=0;
    ON_SCOPE_EXIT
    {
        Axis(EKeys::Gamepad_LeftY,float(Move.X));Axis(EKeys::Gamepad_LeftX,float(Move.Y));
        Axis(EKeys::Gamepad_RightTriggerAxis,Trigger);
    };
    auto Aim=[&](FVector Where)
    {
        auto Angle=(Where-F.Eye->GetComponentLocation()).Rotation();
        Angle.Roll=0;PC->SetControlRotation(Angle);
    };
    if(!J.Phase)
    {
        J.Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
        if(P.Wave!=1||P.JourneyId!=2||!S.Active(F)||P.SwarmBest||P.SwarmPaidWave)
        {J.End(F,TEXT("fresh swarm profile"));return;}
        for(int Id:{0,1})
        {
            P.JourneyId=Id;
            if(S.Active(F)){J.End(F,TEXT("journey isolation"));return;}
        }
        P.JourneyId=2;
        F.Ready=true;F.Sector();
        F.Tune[5]=F.Tune[6]=F.Tune[7]=0;
        J.Phase=1;
        if(S.Clock.Rest||F.Left!=25||!F.BossPending||!F.Bots.IsEmpty()||F.HasBoss)
        {J.End(F,TEXT("protected first spawn"));return;}
        UE_LOG(LogTemp,Display,TEXT("SwarmRun starting seed=%d district=%s"),F.Seed,*F.District);
    }
    if(S.Peak>16||F.Left<0){J.End(F,TEXT("population cap"));return;}
    if(F.Clear)
    {
        if(J.Phase==1||J.Phase==5)
        {
            const int Finished=J.Phase==1?1:8;
            const int Bank=P.Alloy;
            if(P.Wave!=Finished+1||!S.Clock.Finale||!S.Clock.Done||P.SwarmBest!=Finished||
               P.SwarmPaidWave!=Finished||S.Gift!=Endless::Pay(Finished,F.HasBoss)||!SwarmTrial::Saved(P))
            {J.End(F,TEXT("clear receipt or save roundtrip"));return;}
            S.Award(F);if(P.Alloy!=Bank){J.End(F,TEXT("duplicate bonus"));return;}
            UE_LOG(LogTemp,Display,TEXT("SwarmRun cleared=%d kills=%d level=%d alloy=%d owned=%d peak=%d claims=%d"),
                Finished,P.Kills,P.Level,Bank,P.Owned.Num(),S.Peak,S.Claims);
            if(J.Phase==1)
            {
                if(S.Claims!=2||!J.Triggered||J.Trip<155.f||P.Kills<12||P.Level<2)
                {J.End(F,TEXT("movement, fire, kills or supplies"));return;}
                J.Photo(4,TEXT("SwarmClear"));J.Phase=2;
            }
            else
            {
                if(!J.Screened||!F.HasBoss||P.LastRewardedBossWave!=8||!P.BossKills)
                {J.End(F,TEXT("warden payout or screen"));return;}
                J.Photo(8,TEXT("SwarmVictory"));J.Phase=6;J.Mark=Time;
            }
        }
        else if(J.Phase==6&&Time>J.Mark+.4f)
            J.End(F,J.Shots&&J.Photos!=511?TEXT("missing captures"):nullptr);
        return;
    }
    if(F.Dead)
    {
        if(J.Phase!=3){J.End(F,TEXT("unexpected death"));return;}
        J.Loss=true;J.Photo(5,TEXT("SwarmRetry"));return;
    }
    if(J.Phase==3&&J.Loss)
    {
        if(P.Wave!=2||P.Kills!=J.LossKills||P.Alloy!=J.LossAlloy||P.Owned.Num()!=J.LossGuns||
           P.XP!=J.LossXP||P.Level!=J.LossRank||P.SwarmBest!=1||P.SwarmPaidWave!=1||
           S.Clock.Surge||S.Pending||S.Linked||S.Claims||S.Emitted||!SwarmTrial::Saved(P))
        {J.End(F,TEXT("death retention"));return;}
        UE_LOG(LogTemp,Display,TEXT("SwarmRun retry PASS wave=%d kills=%d alloy=%d"),P.Wave,P.Kills,P.Alloy);
        // Jump in this disposable profile to a guaranteed warden chapter.
        P.Wave=8;F.Sector();J.Phase=5;J.StartBoss=0;
        J.Elite=F.BossType;
        if(!F.HasBoss||!F.BossPending||!F.Bots.IsEmpty())
        {J.End(F,TEXT("warden deployment order"));return;}
    }
    if(J.Phase==2&&!F.Bots.IsEmpty())
    {
        F.Damage(0,100000.f);
        J.LossKills=P.Kills;J.LossXP=P.XP;J.LossRank=P.Level;J.LossAlloy=P.Alloy;J.LossGuns=P.Owned.Num();
        F.Evade=0;F.SinceHit=8;F.Shield=0;F.TakeHit(100000.f);J.Phase=3;
        return;
    }

    if(J.Phase!=1&&J.Phase!=5)return;
    F.Evade=.8f; // allow a low-level fixture to inspect the later boss safely
    J.Cool-=Dt;
    if(S.Clock.Rest)
    {
        if(J.Hold>0)J.Trip+=float(FVector::Dist2D(J.Prior,F.GetActorLocation()));
        J.Prior=F.GetActorLocation();
        J.Hold+=Dt;
        if(!F.Bots.IsEmpty()||!F.BossPending){J.End(F,TEXT("intermission latch"));return;}
        if(J.Phase==5)return; // prove automatic handoff without a choice
        if(!S.Placed||S.Choice)return;
        const int Pick=S.Clock.Surge;
        if(Pick>1){J.End(F,TEXT("unexpected third resupply"));return;}
        if(J.Hold<.28f)
        {
            if(!Pick){F.HP=P.MaxHP()*.52f;F.Shield=0;}
            else {F.Magic.Mana=9;F.Magic.Cooldown[0]=12;}
        }
        if(J.Hold<1.08f)
        {
            Aim((S.Pad[0]+S.Pad[1])*.5+FVector(0,0,88));
            if(J.Hold>.61f)J.Photo(Pick+1,Pick?TEXT("SwarmCharge"):TEXT("SwarmDressing"));
        }
        else
        {
            const auto Delta=S.Pad[Pick]-F.GetActorLocation();
            if(!J.FirstMode)J.FirstMode=Pick+1;
            Aim(S.Pad[Pick]+FVector(0,0,94));
            Move=FRotator(0,F.GetControlRotation().Yaw,0).UnrotateVector(Delta.GetSafeNormal2D());
        }
        return;
    }
    if(J.Hold>0)
    {
        if(J.Phase==1&&(!J.FirstMode||J.FirstMode!=S.Clock.Surge||S.Claims!=S.Clock.Surge||
            (S.Claims==1&&(F.HP<.8f*P.MaxHP()||F.Shield<=0))||
            (S.Claims==2&&(F.Magic.Mana<99.f||F.Magic.Cooldown[0]>5.f))))
        {J.End(F,TEXT("physical choice not applied"));return;}
        if(J.Phase==5&&S.Claims!=0){J.End(F,TEXT("skipped choice consumed"));return;}
        J.FirstMode=0;J.Hold=0;
    }
    if(J.Phase==5&&!S.Pending&&!S.Clock.Finale)F.Spawn=FMath::Min(F.Spawn,.22f);
    if(S.Pending&&S.Chief)Aim(S.Portal+FVector(0,0,160));
    if(F.Bots.IsEmpty())return;
    int Boss=F.Bots.IndexOfByPredicate([](const FHostile& Bot){return Bot.Boss();});
    if(Boss!=INDEX_NONE)
    {
        auto& Chief=F.Bots[Boss];
        if(!S.Clock.Finale||F.BossPending||S.Clock.Surge!=2){J.End(F,TEXT("premature boss"));return;}
        if(!J.StartBoss)J.StartBoss=Time;
        if(J.Phase==5&&S.Linked&&!J.Screened)
        {
            const auto* Ward=F.Bots.FindByPredicate([&](const FHostile& B){return B.Actor==S.Guard.Get();});
            if(!Ward||!S.Tether.IsValid()){J.End(F,TEXT("missing screen source"));return;}
            const auto A=Ward->At(110),B=Chief.At(94);
            Aim((A+B)*.5);
            if(!J.Mark){J.Mark=Time;return;}
            if(Time-J.Mark>.07f)J.Photo(7,TEXT("SwarmTether"));
            if(Time-J.Mark<.17f)return;
            const bool Lit=S.Screen(F,Chief,100)==80;
            auto* Wall=F.GetWorld()->SpawnActor<AActor>();
            if(!Wall){J.End(F,TEXT("cover spawn"));return;}
            auto* Box=NewObject<UBoxComponent>(Wall);
            Wall->SetRootComponent(Box);
            Box->SetGenerateOverlapEvents(false);
            Box->SetCanEverAffectNavigation(false);
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->SetCollisionResponseToAllChannels(ECR_Ignore);
            Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Box->SetBoxExtent(FVector(14,14,14));Box->RegisterComponent();
            Box->SetWorldLocation((A+B)*.5);
            const bool Gone=S.Screen(F,Chief,100)==100&&!S.Linked&&!S.Tether.IsValid();
            Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);Wall->Destroy();
            if(!Lit||!Gone||S.Screen(F,Chief,100)!=100){J.End(F,TEXT("screen occlusion"));return;}
            J.Screened=true;J.Mark=0;
        }
        Aim(Chief.At(110));
        if(Time-J.StartBoss>.41f)
        {
            if(J.Phase==5)J.Photo(6,TEXT("SwarmWarden"));
            else J.Photo(3,TEXT("SwarmDistrictBoss"));
        }
        if(F.Left>0||Time-J.StartBoss<1.25f)
        {
            if(!S.Linked&&F.Bots.Num()>1&&J.Cool<=0)
            {
                const int Other=Boss?0:1;
                F.Damage(Other,100000.f);J.Cool=.28f;
            }
            return;
        }
        F.Damage(Boss,100000.f);
        return;
    }
    if(J.Phase==1&&!J.Triggered)
    {
        Aim(F.Bots[0].At(100));
        Trigger=1.f;
        if(F.Ammo<P.Magazine())J.Triggered=true;
        if(F.Age>9&&!J.Triggered){J.End(F,TEXT("controller trigger"));return;}
    }
    if(J.Phase==1&&F.Age<4.28f)
    {
        Aim(F.Bots[0].At(96));
        if(F.Age>3.15f)J.Photo(0,TEXT("SwarmFront"));
        return;
    }
    if(J.Cool<=0&&!S.Pending)
    {
        J.Cool=.24f;
        F.Damage(0,100000.f);
    }
}
#endif
