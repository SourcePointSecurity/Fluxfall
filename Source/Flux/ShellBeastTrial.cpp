#include "Field.h"
#include "Camera/CameraComponent.h"
#include "ShellBeasts.h"
#include "StormWarden.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxShellBeasts,"Flux.Arena.ShellBeasts",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxShellBeasts::RunTest(const FString&)
{
    using namespace ShellBeasts;
    for(unsigned Seed=0;Seed<96;++Seed)for(int Mode=0;Mode<=2;++Mode)for(int Wave=1;Wave<=170;++Wave){
        int Count=0,Types=0;
        for(int Round=1;Round<=11;++Round){
            const int K=Feature(Seed,Wave,Mode,Round);
            if(!K)continue;
            if(K>Needletail||K<1||(Round!=2&&Round!=5&&Round!=8))
                return TestTrue(TEXT("Only ordinary second, fifth or eighth reinforcements"),false);
            ++Count;Types|=1<<K;
        }
        if(Count!=(Mode==2?0:Wave<=5?3:1)||(Mode<2&&Wave<=5&&Types!=6))
            return TestTrue(TEXT("Early pairs, sparse later, never Swarm"),false);
    }
    for(int K:{KilnCrab,Needletail}){
        FShell S;
        S.Family=K;
        if(S.Hit(1,true,true,true))return TestTrue(TEXT("No phantom stagger"),false);
        S.Begin();
        if(S.Hit(.13f,false,false,false)||!S.Hit(.01f,true,false,false)||S.Telling||S.Open<=0)
            return TestTrue(TEXT("One lit critical"),false);
        S.End(true);S.Advance(Exposure+.01f);
        if(S.Open>0||S.Releases||S.Cracks!=1)return TestTrue(TEXT("No queued discharge"),false);
        S.Begin();
        if(!S.Hit(.13f,false,true,false))return TestTrue(TEXT("Element or mark assists"),false);
        S.Advance(2.f);S.Begin();
        if(S.Hit(.125f,false,false,false)||!S.Hit(.115f,false,false,false))
            return TestTrue(TEXT("Burst without mark"),false);
        S.Advance(2.f);S.Begin();
        if(!S.Hit(.001f,false,false,true))return TestTrue(TEXT("Disrupt cancels"),false);
        S.Advance(2.f);S.Begin();S.End(false);S.Begin();S.End(true);
        if(S.Open||S.Telling||S.Releases!=1||S.Denied!=1||S.Cracks!=4)return TestTrue(TEXT("Release state"),false);
    }
    return TestTrue(TEXT("Guarded seats"),Seat(0,0,-1,2,0,20,24)&&!Seat(0,1,-1,2,0,20,24)&&
        !Seat(1,0,-1,2,2,20,24)&&!Seat(2,0,1,2,0,20,24)&&!Seat(27,0,-1,2,0,20,24));
}
#endif

#if !UE_BUILD_SHIPPING
void FluxShellTrial(AField& F,float Previous)
{
    using namespace ShellBeasts;
    struct FTest
    {
        TWeakObjectPtr<AField> Owner;
        int Phase=0,Kind=0,Views=0,Seen=0,Shots=0,Hits=0,Seats=0;
        float Start=0;
        FVector Rest=FVector::ZeroVector;
        bool Done=false;
    };
    static FTest T;
    if(Previous<=0||T.Owner.Get()!=&F){T=FTest{};T.Owner=&F;}
    if(T.Done)return;
    auto Fail=[&](const TCHAR* Reason){
        UE_LOG(LogTemp,Error,TEXT("ShellBeasts complete FAIL kind=%d phase=%d step=%s clock=%.2f"),T.Kind,T.Phase,Reason,F.Clock);
        F.TrialFail=T.Done=true;FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* P=F.P.Get();
    if(!F.Test||!F.TrialMode||!PC||!P||!F.GetWorld()||F.Clock>90.f){Fail(TEXT("fixture"));return;}
    auto Shot=[&](const TCHAR* Pose){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
            const auto File=FString(T.Kind==KilnCrab?TEXT("KilnCrab_"):TEXT("Needletail_"))+Pose+TEXT(".png");
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        }
        ++T.Views;
    };
    auto Next=[&](int Step){T.Phase=Step;T.Start=F.Clock;};
    if(!T.Phase){
        if(T.Seen==6){
            if(T.Views!=6||T.Shots!=5||T.Hits!=6||T.Seats!=6){Fail(TEXT("totals"));return;}
            UE_LOG(LogTemp,Display,TEXT("ShellBeasts complete PASS modes=2 seats=6 parts=40 views=6 bolts=5 staggers=6"));
            T.Done=true;FPlatformMisc::RequestExit(false);return;
        }
        P->CampaignSeed=F.Seed=757;
        P->JourneyId=0;P->Wave=1;P->CacheWave=0;P->PetSlot=0;
        F.Ready=true;F.Menu=F.Chart=F.GateEnabled=false;F.Wait=0;
        F.Sector();
        if(!F.Opening.Siege.Enabled||!F.BossPending){Fail(TEXT("use -FluxTrial -FluxSiege"));return;}
        F.Opening.Active=false;F.Anomaly=0;F.Spawn=999;F.Left=24;
        F.Nav.Update(FVector::ZeroVector);
        auto ClearBots=[&](){
            for(auto& C:F.Bots){StormWarden::Silence(C);if(C.Actor)C.Actor->Destroy();}
            F.Bots.Reset();
        };
        ClearBots();
        // Simulate two modes and three normal waves using AddBot's actual roll.
        // Keep the final eligible actor for the choreography below.
        int Keep=INDEX_NONE;
        for(int Mode=1;Mode>=0;--Mode){
            if(Mode&&T.Seen)continue;
            P->JourneyId=Mode;
            for(int Wave:{8,5,2}){
                if(T.Seen&&Wave!=2)continue;
                auto& Siege=F.Opening.Siege;
                Siege.Round=Wave;F.Left=Siege.Count=FluxSiege::Squad(P->Wave,Wave);
                const int Chosen=Feature(uint32(F.LayoutSeed),P->Wave,Mode,Wave);
                const bool Want=!Mode&&Wave==(T.Seen?2:5);
                int Count=0;
                const int Quota=Siege.Count;
                int First=INDEX_NONE;
                for(int I=0;I<Quota;++I){
                    F.AddBot();
                    if(F.Left!=Quota-I-1||F.Bots.Num()!=I+1){Fail(TEXT("seat accounting"));return;}
                    auto& B=F.Bots.Last();
                    if(!B.Shell)continue;
                    if(B.Shell->State.Family!=Chosen||B.Boss()||B.Variant||B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind||
                       B.Chorus||B.Pursuit.Kind||Wildhunt::New(B.Type)){Fail(TEXT("special slot"));return;}
                    ++Count;First=I;
                }
                if(Count!=1){Fail(TEXT("one per reinforcement"));return;}
                ++T.Seats;
                if(Want){
                    Keep=First;T.Kind=Chosen;T.Seen|=1<<Chosen;break;
                }
                ClearBots();
            }
            if(Keep!=INDEX_NONE)break;
        }
        if(!F.Bots.IsValidIndex(Keep)){Fail(TEXT("fixture selection"));return;}
        for(int I=0;I<F.Bots.Num();++I)if(I!=Keep){
            auto& C=F.Bots[I];StormWarden::Silence(C);if(C.Actor)C.Actor->Destroy();
        }
        F.Bots.Swap(0,Keep);F.Bots.SetNum(1);
        F.BossPending=false;F.Left=20;F.Spawn=999;
        auto& B=F.Bots[0];
        for(int I=0;I<Parts(T.Kind);++I){
            const auto* M=B.Shell->Part[I].Get();
            if(!M||!M->GetNumSections()||!M->IsRegistered()){Fail(TEXT("mesh component"));return;}
        }
        if(!B.Shell->Lamp[1].IsValid()||Wildhunt::SampleCount(B)!=6){Fail(TEXT("heart or hit samples"));return;}
        F.SetActorLocation(F.Nav.OnFloor(FVector::ZeroVector)+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        B.Pos=B.Prev=F.Nav.OnFloor(FVector(510,0,0));B.Door={};
        B.Attack=.19f;B.Stun=B.Wind=B.Strike=B.Flash=0;B.HP=B.Max;
        F.Anim(B,0.f,0.f);
        T.Rest=B.Actor->GetActorTransform().InverseTransformPosition(Wildhunt::Aim(B));
        F.SinceHit=10.f;F.Swap=F.Reload=F.Fire=F.Kick=0;F.SavePending=false;P->PetSlot=0;
        PC->SetControlRotation(FRotator(-5,0,0));
        Next(1);return;
    }
    if(F.Bots.Num()!=1||!F.Bots[0].Shell||F.Left!=20){Fail(TEXT("isolated actor lost"));return;}
    auto& B=F.Bots[0];auto& R=B.Shell->State;
    const auto Aim=Wildhunt::Aim(B);
    const float Time=F.Clock-T.Start;
    if(Time>6.f){Fail(TEXT("timeout"));return;}
    if(T.Phase==1){
        if(B.Wind<=0||B.Wind>B.WindMax*.53f)return;
        const auto Local=B.Actor->GetActorTransform().InverseTransformPosition(Aim);
        if(!R.Telling||FVector::Dist(Local,T.Rest)<8||B.WindMax<Tell(T.Kind)||!Sample(B,3).Critical){Fail(TEXT("weak point motion"));return;}
        Shot(TEXT("Wind"));Next(2);return;
    }
    if(T.Phase==2){
        if(Time<.12f)return;
        const float OldHP=B.HP;
        const int Held=F.Ammo;
        PC->SetControlRotation((Aim-F.Eye->GetComponentLocation()).Rotation());
        F.Aim=1;F.ConfirmCrit=0;
        F.Shoot();F.Aim=0;
        if(B.HP>=OldHP||F.ConfirmCrit<=0||F.Ammo!=Held-1||R.Telling||R.Cracks!=1||B.Wind>0||B.Stun<=0||
           R.Open<=0||B.WarningVoice.IsValid()||!F.Bolts.IsEmpty()){Fail(TEXT("live critical failed to cancel"));return;}
        ++T.Hits;
        const float Before=B.HP;
        F.Damage(0,10.f);
        if(!FMath::IsNearlyEqual(Before-B.HP,10.f*Bonus,.02f)){Fail(TEXT("open damage"));return;}
        Next(3);return;
    }
    if(T.Phase==3){
        if(Time<.34f)return;
        if(R.Open<=0||R.Telling||R.Releases||!F.Bolts.IsEmpty()){Fail(TEXT("early discharge"));return;}
        Shot(TEXT("Cracked"));Next(4);return;
    }
    if(T.Phase==4){
        if(Time<.73f)return;
        auto ResetAttack=[&](){
            B.HP=B.Max;B.Stun=B.Strike=B.Wind=B.Disrupt=B.Flash=B.Burn=B.Marked=B.ArcUntil=B.ChilledUntil=B.FresnelUntil=0;
            B.Lock=F.GetActorLocation();B.WindMax=0;
            R.Advance(Exposure+.05f);
            ShellBeasts::Tell(F,B);
        };
        ResetAttack();
        F.Pets.Marked=B.Actor;F.Pets.MarkTime=1.f;
        F.Damage(0,B.Max*.13f);
        F.Pets.MarkTime=0;F.Pets.Marked.Reset();
        if(R.Cracks!=2||R.Telling){Fail(TEXT("pet mark assist"));return;}
        ++T.Hits;
        ResetAttack();
        B.ArcUntil=F.Age+1;
        F.Damage(0,B.Max*.13f);
        if(R.Cracks!=3||R.Telling){Fail(TEXT("element assist"));return;}
        ++T.Hits;
        B.ArcUntil=0;
        B.HP=B.Max;
        B.Pos=B.Prev=F.Nav.OnFloor(FVector(590,0,0));
        F.Anim(B,.016f,0.f);
        B.Attack=Exposure+.15f;F.SinceHit=10.f;
        Next(5);return;
    }
    if(T.Phase==5){
        if(B.Wind<=0)return;
        if(R.Open>0||!R.Telling||R.Releases){Fail(TEXT("next attack timing"));return;}
        Next(6);return;
    }
    if(T.Phase==6){
        if(R.Telling)return;
        const int Shots=T.Kind==KilnCrab?3:2;
        if(R.Releases!=1||R.Denied||B.Shell->Preview!=2||B.Strike<=0||F.Bolts.Num()!=Shots){Fail(TEXT("fan/paired release"));return;}
        for(const auto& ShotBolt:F.Bolts)if(ShotBolt.BossStrike){Fail(TEXT("boss damage flag"));return;}
        T.Shots+=Shots;
        Shot(TEXT("Release"));Next(7);return;
    }
    if(T.Phase==7&&Time>.62f){Next(0);return;}
}
#endif
