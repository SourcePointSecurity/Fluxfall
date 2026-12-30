#include "ConvoyGiants.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "StormWarden.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxConvoyGiants,"Flux.Arena.ConvoyGiants",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxConvoyGiants::RunTest(const FString&)
{
    using namespace ConvoyGiants;
    for(int Mode=1;Mode<3;++Mode)for(unsigned Seed=0;Seed<128;++Seed){
        EKind Last=EKind::None;
        for(int Wave=1;Wave<501;++Wave){
            const bool Called=Wave==2||(Wave>=5&&(Wave-5)%(Mode==1?4:3)==0);
            const auto Kind=Pick(Seed,Mode,Wave);
            if((Kind!=EKind::None)!=Called||Pick(Seed,0,Wave)!=EKind::None)
                return TestTrue(TEXT("Routes and rotation"),false);
            if(!Called)continue;
            if(Kind==Last)return TestTrue(TEXT("Alternate on successive assignments"),false);
            Last=Kind;
            FVisit V;
            V.Kind=Kind;V.Mode=Mode;V.Sector=Wave;
            if(V.Claim(Wave,Mode,true,true))return TestTrue(TEXT("Must defeat the field boss"),false);
            V.Down=true;
            if(V.Claim(Wave,Mode,false,true)||V.Claim(Wave+1,Mode,true,true)||V.Claim(Wave,3-Mode,true,true))
                return TestTrue(TEXT("No partial or cross-route payout"),false);
            auto Fake=V;
            if(Fake.Claim(Wave,Mode,true,false)||Fake.Claim(Wave,Mode,true,true)||
               !V.Claim(Wave,Mode,true,true)||V.Claim(Wave,Mode,true,true))return TestTrue(TEXT("Pay once"),false);
        }
    }
    for(const auto Kind:{EKind::Ferry,EKind::Ray}){
        FDrive Drive;
        Drive.Kind=Kind;
        for(int Band=0;Band<3;++Band){
            Drive.Advance(3.f,1.f-.34f*Band);
            Drive.Start();
            if(Drive.Phase!=Band||Drive.Contact(.001f,false,false)||!Drive.Contact(.002f,true,false)||Drive.End())
                return TestTrue(TEXT("Break an active aperture"),false);
            Drive.Advance(3.f,1.f);
            Drive.Start();
            if(!Drive.Contact(.036f,false,true)||Stars(Drive.Mask)!=Band+1)
                return TestTrue(TEXT("A repeated break counts once"),false);
            Drive.Advance(3.f,1.f);Drive.Start();
            if(!Drive.End()||Drive.End()||Drive.Strikes!=Band+1)return TestTrue(TEXT("One attack per tell"),false);
        }
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxConvoyGiantTrial(AField& F,float Previous)
{
    using namespace ConvoyGiants;
    struct FTest
    {
        TWeakObjectPtr<AField> Owner;
        int Mode=1,Phase=0,Views=0,Breaks=0,Released=0,Seen=0,Boss=0,Ammo=0;
        float Start=0;
        FVector Rest=FVector::ZeroVector;
        bool Done=false;
    };
    static FTest T;
    if(Previous<=0||T.Owner.Get()!=&F){T=FTest{};T.Owner=&F;}
    if(T.Done)return;
    auto Fail=[&](const TCHAR* Why){
        UE_LOG(LogTemp,Error,TEXT("ConvoyGiants complete FAIL mode=%d phase=%d step=%s clock=%.2f"),T.Mode,T.Phase,Why,F.Clock);
        F.TrialFail=T.Done=true;FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* P=F.P.Get();
    if(!F.Test||!F.TrialMode||!PC||!P||F.Automation||F.Practice||F.Proof.Active||
       P->GetOuter()!=GetTransientPackage()||!F.GetWorld()||F.Clock>90.f||F.TrialFail||F.SaveFail||
       !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
       FParse::Param(FCommandLine::Get(),TEXT("FluxResume"))){Fail(TEXT("isolated profile"));return;}
    auto Shot=[&](const TCHAR* Pose){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
            const auto File=FString(T.Mode==1?TEXT("CoalFerry_"):TEXT("StormRay_"))+Pose+TEXT(".png");
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        }
        ++T.Views;
    };
    auto Next=[&](int Phase){T.Phase=Phase;T.Start=F.Clock;};
    auto Pull=[&](float Depth){
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                     EKeys::Gamepad_RightTriggerAxis,Depth,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    const bool Boat=T.Mode==1;
    const auto Kind=Boat?EKind::Ferry:EKind::Ray;
    if(!T.Phase){
        if(T.Mode>2){
            if(T.Views!=6||T.Breaks!=4||T.Released!=2||T.Seen!=6){Fail(TEXT("totals"));return;}
            UE_LOG(LogTemp,Display,TEXT("ConvoyGiants complete PASS routes=2 parts=42 views=6 breaks=4 releases=2 replayPay=0"));
            T.Done=true;FPlatformMisc::RequestExit(false);return;
        }
        P->CampaignSeed=F.Seed=757;
        P->JourneyId=T.Mode;P->Wave=2;P->CacheWave=0;P->PetSlot=0;
        P->Equipped=0;P->Owned={0,1};
        P->TrekHall=1;P->TrekLane=Driftbound::Temper;P->TrekGun=0;
        P->TrekSeals=P->TrekPaid=P->SwarmPaidWave=0;
        F.Ready=true;F.Wait=0;F.Menu=F.Chart=F.GateEnabled=false;
        F.Sector();
        if(!F.Opening.Siege.Enabled||!F.BossPending||(Boat?F.Trek.Pending:!FSwarmRun::Active(F))){
            Fail(TEXT("use -FluxTrial -FluxSiege"));return;
        }
        T.Boss=F.BossType;
        F.Opening.Active=false;F.Anomaly=0;F.Spawn=999;F.Evade=20;
        F.Nav.Update(FVector::ZeroVector);
        for(auto& C:F.Bots){StormWarden::Silence(C);if(C.Actor)C.Actor->Destroy();}
        F.Bots.Reset();
        auto& Siege=F.Opening.Siege;
        const int CountInFront=Boat?FluxSiege::Squad(2,7):FluxSiege::Front(2);
        Siege.Round=7;Siege.Count=CountInFront;
        const int Quota=Boat?CountInFront:CountInFront*2;
        F.Left=Quota;
        if(!Boat){
            F.Swarm.Clock.Surge=1;F.Swarm.Clock.Finale=false;F.Swarm.Pending=F.Swarm.Chief=false;
            F.Swarm.Portal=F.Nav.OnFloor(FVector(950,0,0));F.Swarm.ActorType=0;
        }
        int Keep=INDEX_NONE;
        for(int I=0;I<CountInFront;++I){
            if(!Boat){F.Swarm.Clock.Issued=I;F.Swarm.Issuing=true;}
            F.AddBot();F.Swarm.Issuing=false;
            if(F.Left!=Quota-I-1||F.Bots.Num()!=I+1){Fail(TEXT("spawn accounting"));return;}
            auto& C=F.Bots.Last();
            if(C.Giant){
                if(Keep!=INDEX_NONE||C.Boss()||C.Giant->Drive.Kind!=Kind||C.Variant||C.Shell||
                   C.Patrol.Kind||C.Caravan.Kind||C.Court.Kind||C.Chorus||C.Pursuit.Kind||C.Pack.Natural){
                    Fail(TEXT("wrong appointment"));return;
                }
                Keep=I;
            }
            if(Keep!=INDEX_NONE&&I>=Keep+4)break;
        }
        if(Keep==INDEX_NONE){
            UE_LOG(LogTemp,Display,TEXT("Convoy route pending=%d room=%d wave=%d district=%d paid=%d hasBoss=%d ready=%d quota=%d"),
                int(F.Trek.Pending),F.Trek.Room,P->Wave,F.Swarm.District,P->TrekPaid,int(F.HasBoss),int(F.Ready),Quota);
            Fail(TEXT("missing appointment"));return;
        }
        T.Seen|=1<<int(Kind);
        for(int I=0;I<F.Bots.Num();++I)if(I!=Keep){
            auto& C=F.Bots[I];StormWarden::Silence(C);if(C.Actor)C.Actor->Destroy();
        }
        F.Bots.Swap(0,Keep);F.Bots.SetNum(1);F.Left=18;
        auto& B=F.Bots[0];
        for(int I=0;I<Pieces(Kind);++I){
            const auto* M=B.Giant->Part[I].Get();
            if(!M||!M->GetNumSections()||!M->IsRegistered()){Fail(TEXT("mesh component"));return;}
        }
        if(!B.Giant->Lamp[2].IsValid()||Wildhunt::SampleCount(B)!=6){Fail(TEXT("lit targets"));return;}
        F.SetActorLocation(F.Nav.OnFloor(FVector::ZeroVector)+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        B.Pos=B.Prev=F.Nav.OnFloor(FVector(805,0,0));B.Door={};
        B.Attack=.19f;B.Stun=B.Wind=B.Strike=B.Flash=0;B.HP=B.Max;
        F.Anim(B,0.f,0.f);
        T.Rest=B.Actor->GetActorTransform().InverseTransformPosition(Wildhunt::Aim(B));
        F.SinceHit=10.f;F.Swap=F.Reload=F.Fire=F.Kick=0;F.SavePending=false;P->PetSlot=0;
        PC->SetControlRotation(FRotator(-5,0,0));
        Next(1);return;
    }
    if(T.Phase==8){
        // Seed 757 schedules an independent hunt in surge two. The first
        // live ray must finish before this ticket starts, without losing it.
        F.Spawn=999;F.Evade=20;
        if(F.Clock-T.Start>5.f){Fail(TEXT("delayed pursuit"));return;}
        if(!F.Pursuers.Active())return;
        if(!F.Pursuers.Announced||!F.BossPending||T.Boss!=F.BossType||F.Left!=18||
           F.Bots.Num()!=1||!F.Bots[0].Pursuit.Kind||F.Bots[0].Giant){
            Fail(TEXT("independent hunt grant"));return;
        }
        F.Pursuers.Retire(F,0);
        ++T.Mode;Next(0);return;
    }
    if(F.Bots.Num()!=1||!F.Bots[0].Giant||!F.BossPending||T.Boss!=F.BossType||F.Left!=18||
       F.Pursuers.Active()||F.Pursuers.Warning()){
        UE_LOG(LogTemp,Display,TEXT("Convoy count=%d left=%d boss=%d expected=%d pending=%d pursuit=%d"),
            F.Bots.Num(),F.Left,F.BossType,T.Boss,int(F.BossPending),F.Pursuers.State);
        Fail(TEXT("actor or Warden lost"));return;
    }
    auto& B=F.Bots[0];auto& R=*B.Giant;auto& D=R.Drive;
    const auto Aim=Wildhunt::Aim(B);
    const float Time=F.Clock-T.Start;
    F.Evade=20;F.Spawn=999;P->PetSlot=0;
    if(Time>7.f){Fail(TEXT("timeout"));return;}
    if(T.Phase==1){
        if(B.Wind<=0||B.Wind>B.WindMax*.54f)return;
        const auto Local=B.Actor->GetActorTransform().InverseTransformPosition(Aim);
        if(!D.Live||FVector::Dist(Local,T.Rest)<8||B.WindMax<Tell(Kind,0)||
           !Sample(B,3).Critical||!R.Lanes[0].Present){Fail(TEXT("wind and moving critical"));return;}
        T.Ammo=F.Ammo;F.ConfirmCrit=0;Shot(TEXT("Wind"));Next(2);return;
    }
    if(T.Phase==2){
        PC->SetControlRotation((Aim-F.Eye->GetComponentLocation()).Rotation());
        F.Aim=1;
        if(Time<.09f)return;
        if(D.Live&&Time<.53f){Pull(1.f);return;}
        Pull(0.f);F.Aim=0;
        if(F.ConfirmCrit<=0||F.Ammo>=T.Ammo||D.Mask!=1||B.Wind>0||B.Stun<=0||
           D.Exposed<=0||D.Strikes||R.Zones!=(Boat?1:0)||B.WarningVoice.IsValid()){
            UE_LOG(LogTemp,Display,TEXT("Convoy critical crit=%.2f ammo=%d initial=%d mask=%d zones=%d wind=%.2f exposed=%.2f"),
                F.ConfirmCrit,F.Ammo,T.Ammo,D.Mask,R.Zones,B.Wind,D.Exposed);
            Fail(TEXT("trigger interrupt"));return;
        }
        ++T.Breaks;
        const float Before=B.HP;
        F.Damage(0,10.f);
        if(!FMath::IsNearlyEqual(Before-B.HP,10.f*Bonus,.1f)){Fail(TEXT("open damage"));return;}
        Next(3);return;
    }
    if(T.Phase==3){
        Pull(0.f);
        if(Time<.32f)return;
        if(D.Live||D.Strikes||D.Exposed<=0){Fail(TEXT("early discharge"));return;}
        Shot(TEXT("Open"));Next(4);return;
    }
    if(T.Phase==4){
        if(Time<.45f)return;
        B.HP=B.Max*.56f;B.Stun=B.Disrupt=B.Attack=B.Wind=B.WindMax=0;
        D.Advance(3.f,.56f);
        ConvoyGiants::Begin(F,B);
        F.Damage(0,B.Max*.055f);
        if(D.Mask!=3||D.Interrupted!=2||D.Live||D.Strikes){Fail(TEXT("second band burst"));return;}
        ++T.Breaks;
        B.HP=B.Max*.24f;B.Stun=B.Disrupt=0;B.Attack=.32f;
        B.Pos=B.Prev=F.Nav.OnFloor(FVector(925,0,0));B.Door={};
        F.Anim(B,0.f,0.f);D.Advance(3.f,.24f);
        PC->SetControlRotation(FRotator(-7,0,0));
        Next(5);return;
    }
    if(T.Phase==5){
        if(!D.Live)return;
        if(D.Phase!=2||D.WindPhase!=2||!R.Lanes[0].Present){Fail(TEXT("third stage"));return;}
        Next(6);return;
    }
    if(T.Phase==6){
        if(D.Live)return;
        if(D.Strikes!=1||R.Preview!=2||B.Strike<=0||R.Zones<(Boat?4:2)){Fail(TEXT("area discharge"));return;}
        Shot(TEXT("Release"));++T.Released;Next(7);return;
    }
    if(T.Phase==7&&Time>.44f){
        F.Damage(0,1.e8f,true);
        auto& V=F.Opening.Giants;
        if(!V.Down||!V.Improved()||V.Mask!=3||!F.BossPending||!F.Bots.IsEmpty()){Fail(TEXT("Warden latch"));return;}
        Payout(F);
        if(V.Settled){Fail(TEXT("early settlement"));return;}
        F.Left=0;F.Clear=true;F.BossPending=false;
        Payout(F);Payout(F);
        if(!V.Settled||V.Metal||V.XP||V.OtherXP){Fail(TEXT("trial award"));return;}
        F.Clear=false;F.BossPending=true;F.Left=18;F.Spawn=999;
        if(!Boat){Next(8);return;}
        ++T.Mode;Next(0);return;
    }
}
#endif
