#include "WakeEngines.h"
#include "ConvoyGiants.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "StormWarden.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWakeEngines,"Flux.Arena.WakeEngines",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWakeEngines::RunTest(const FString&)
{
    using namespace WakeEngines;
    using ConvoyGiants::EKind;
    for(int Mode:{1,2})for(unsigned Seed=0;Seed<64;++Seed){
        EKind Prior=EKind::None;
        for(int Sector=1;Sector<=3000;++Sector){
            const bool Here=Sector>=18&&(Sector-18)%(Mode==1?4:3)==0;
            const auto K=ConvoyGiants::Watch(Seed,Mode,Sector);
            if(Here!=ConvoyGiants::LastWatch(K)||SlotNo(0,Sector)>=0)
                return TestTrue(TEXT("Appointment"),false);
            if(!Here)continue;
            if(K==Prior||ConvoyGiants::Survey(Mode,Sector)||ConvoyGiants::Appointment(Mode,Sector)>=0||
               (Mode==1&&(Sector%4==0)))return TestTrue(TEXT("No collision with existing field bosses"),false);
            Prior=K;
            const int Total=Mode==1?FluxSiege::Squad(Sector,6):FluxSiege::Front(Sector);
            if(!Seat(Mode,Mode==1?6:0,5,Total)||Seat(Mode,Mode==1?6:0,4,Total)||
               Seat(Mode,Mode==1?6:0,Total-4,Total))return TestTrue(TEXT("Avoid early surge and escorts"),false);
        }
    }
    for(int Stage=0;Stage<=2;++Stage)for(bool Chain:{false,true}){
        FTravel Run;Run.Fire(Chain,Stage,1236.f);
        for(int N=0;N<Run.Total();++N){
            if(N)Run.Advance(Gap(Stage)+.01f);
            if(Run.Target!=N||Run.Tap(0,true,true)||Run.Tap(.003f,false,false)||
               !Run.Tap(.024f,false,true)||Run.Close(N,false)||Run.Pressure>0.f)
                return TestTrue(TEXT("Old pressure cannot break two shells"),false);
        }
        if(Run.Live||Run.Stopped!=Run.Total()||Run.Lost)return TestTrue(TEXT("Cast closes"),false);
    }
    TestTrue(TEXT("Facing parry"),WithinParry(230.,.95,220.)&&!WithinParry(300.,.95,220.)&&
             !WithinParry(212.,-.70,220.));
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxWakeEnginesTrial(AField& F,float Previous)
{
    using namespace WakeEngines;
    using ConvoyGiants::EKind;
    struct FTest
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<AActor> Cover;
        int Mode=1,Stage=0,Phase=0,Views=0,Shots=0,Parries=0,Blocked=0,Boss=0,Ammo=0,Serial=0,Before=0,Zones=0;
        float Start=0;
        FVector Rest=FVector::ZeroVector;
        bool Done=false;
    };
    static FTest T;
    if(Previous<=0||T.Owner.Get()!=&F){T=FTest{};T.Owner=&F;}
    if(T.Done)return;
    auto Fail=[&](const TCHAR* Why){
        UE_LOG(LogTemp,Error,TEXT("WakeEngines complete FAIL mode=%d stage=%d phase=%d step=%s clock=%.2f"),
               T.Mode,T.Stage,T.Phase,Why,F.Clock);
        if(T.Cover.IsValid())T.Cover->Destroy();
        F.TrialFail=T.Done=true;FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());auto* P=F.P.Get();
    if(!F.Test||!F.TrialMode||!PC||!P||F.Automation||F.Practice||F.Proof.Active||P->GetOuter()!=GetTransientPackage()||
       !F.GetWorld()||F.Clock>100.f||F.TrialFail||F.SaveFail||!FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
       FParse::Param(FCommandLine::Get(),TEXT("FluxResume"))){Fail(TEXT("isolated profile"));return;}
    const bool Crane=T.Mode==1;
    const auto Kind=Crane?EKind::Chainwright:EKind::Heron;
    auto Next=[&](int Phase){T.Phase=Phase;T.Start=F.Clock;};
    auto Shot=[&](const TCHAR* Tag){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
            const auto Name=FString::Printf(TEXT("%s_%d_%s.png"),Crane?TEXT("Chainwright"):TEXT("CinderHeron"),T.Stage,Tag);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
        }
        ++T.Views;
    };
    auto Axis=[&](float Value){
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                     EKeys::Gamepad_RightTriggerAxis,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Edge=[&](bool Pressed){
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                     EKeys::Gamepad_RightShoulder,Pressed?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    if(T.Phase==0){
        if(T.Mode>2){
            if(T.Views!=12||T.Shots!=3||T.Parries!=1||T.Blocked!=2){Fail(TEXT("totals"));return;}
            UE_LOG(LogTemp,Display,TEXT("WakeEngines complete PASS routes=2 stages=6 parts=70 views=12 shots=3 parries=1 blocked=2 replayPay=0"));
            T.Done=true;FPlatformMisc::RequestExit(false);return;
        }
        P->CampaignSeed=F.Seed=757;P->QuickEnabled=false;
        P->JourneyId=T.Mode;P->Wave=18;P->CacheWave=0;P->PetSlot=0;P->Level=18;
        P->Owned={0,1};P->Equipped=0;
        P->TrekHall=Driftbound::Hall(P->Wave);P->TrekPaid=P->TrekHall-1;
        P->TrekLane=Driftbound::Temper;P->TrekSeals=1;P->TrekGun=0;P->SwarmPaidWave=17;
        F.Ready=true;F.Wait=0;F.Menu=F.Chart=F.GateEnabled=false;
        F.Sector();
        if(!F.Opening.Siege.Enabled||!F.BossPending||(Crane?F.Trek.Pending:!FSwarmRun::Active(F))){
            Fail(TEXT("use -FluxTrial -FluxSiege"));return;
        }
        P->Edges.Layout=2;P->Edges.Equip(0);
        F.Opening.Active=false;F.Anomaly=0;F.Spawn=999;F.Evade=20;
        F.Nav.Update(FVector::ZeroVector);
        T.Boss=F.BossType;
        for(auto& C:F.Bots){StormWarden::Silence(C);if(C.Actor)C.Actor->Destroy();}
        F.Bots.Reset();
        auto& Siege=F.Opening.Siege;
        const int Payable=Crane?FluxSiege::Squad(18,6):FluxSiege::Front(18);
        Siege.Round=6;Siege.Count=Payable;
        const int Quota=Crane?Payable:Payable*3;
        F.Left=Quota;
        if(!Crane){
            F.Swarm.Clock.Surge=0;F.Swarm.Clock.Finale=false;F.Swarm.Pending=F.Swarm.Chief=false;
            F.Swarm.Portal=F.Nav.OnFloor(FVector(1110,0,0));F.Swarm.ActorType=0;
        }
        int Keep=INDEX_NONE;
        for(int I=0;I<Payable;++I){
            if(!Crane){F.Swarm.Clock.Issued=I;F.Swarm.Issuing=true;}
            F.AddBot();F.Swarm.Issuing=false;
            if(F.Left!=Quota-I-1||F.Bots.Num()!=I+1){Fail(TEXT("spawn accounting"));return;}
            auto& C=F.Bots.Last();
            if(C.Giant){
                if(!Seat(T.Mode,Crane?6:0,I,Payable)||Keep!=INDEX_NONE||C.Boss()||!C.Giant->Davit||
                   C.Giant->Drive.Kind!=Kind||C.Variant||C.Shell||C.Patrol.Kind||C.Caravan.Kind||
                   C.Court.Kind||C.Chorus||C.Pursuit.Kind||C.Pack.Natural){Fail(TEXT("wrong appointment"));return;}
                Keep=I;
            }
            if(Keep!=INDEX_NONE&&I>=Keep+4)break;
        }
        if(Keep==INDEX_NONE){
            UE_LOG(LogTemp,Display,TEXT("Wake pending=%d room=%d wave=%d district=%d paid=%d hasBoss=%d ready=%d quota=%d"),
                int(F.Trek.Pending),F.Trek.Room,P->Wave,F.Swarm.District,P->TrekPaid,int(F.HasBoss),int(F.Ready),Quota);
            Fail(TEXT("missing appointment"));return;
        }
        for(int I=0;I<F.Bots.Num();++I)if(I!=Keep){
            auto& C=F.Bots[I];StormWarden::Silence(C);if(C.Actor)C.Actor->Destroy();
        }
        F.Bots.Swap(0,Keep);F.Bots.SetNum(1);F.Left=18;
        auto& B=F.Bots[0];
        for(int I=0;I<Parts;++I){
            const auto* M=B.Giant->Part[I].Get();
            if(!M||!M->GetNumSections()||!M->IsRegistered()||M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision){
                Fail(TEXT("model binding"));return;
            }
        }
        if(Wildhunt::SampleCount(B)!=Samples||!Sample(B,3).Critical){Fail(TEXT("lit target"));return;}
        F.SetActorLocation(F.Nav.OnFloor(FVector::ZeroVector)+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        B.Pos=B.Prev=F.Nav.OnFloor(FVector(1160,0,0));B.Door={};
        B.Attack=.20f;B.Stun=B.Wind=B.Strike=B.Flash=0;B.HP=B.Max;
        F.Anim(B,0.f,0.f);
        T.Rest=Wildhunt::Aim(B);
        F.SinceHit=10.f;F.Swap=F.Reload=F.Fire=F.Kick=F.ToastTime=0;F.SavePending=false;P->PetSlot=0;
        PC->SetControlRotation(FRotator(-3,0,0));T.Stage=0;T.Before=0;T.Zones=0;
        Next(1);return;
    }
    if(F.Bots.Num()!=1||!F.Bots[0].Giant||!F.Bots[0].Giant->Davit||!F.BossPending||
       T.Boss!=F.BossType||F.Left!=18||F.Pursuers.Active()||F.Pursuers.Warning()){Fail(TEXT("actor or Warden lost"));return;}
    auto& B=F.Bots[0];auto& R=*B.Giant;auto& D=R.Drive;auto& W=*R.Davit;
    auto& Travel=W.Travel;
    const auto Aim=Wildhunt::Aim(B);
    const float Time=F.Clock-T.Start;
    F.Evade=20;F.Spawn=999;P->PetSlot=0;
    if(Time>8.f){Fail(TEXT("timeout"));return;}
    if(T.Phase==1){
        if(!D.Live||B.Wind>B.WindMax*.47f)return;
        if(Travel.Live||D.WindPhase!=FMath::Min(T.Stage,2)||!W.Armed||!W.Routes[0].Good||
           B.WindMax<Wait(Crane,D.WindPhase)){Fail(TEXT("first warning or roof"));return;}
        T.Ammo=F.Ammo;F.ConfirmCrit=0;T.Serial=F.Blades.Serial;
        if(T.Stage<3)Shot(TEXT("Tell"));
        Next(2);return;
    }
    if(T.Phase==2){
        if(!Travel.Live||Travel.Time<(T.Stage==3?.065f:.255f))return;
        if(T.Stage==3){
            auto* Wall=F.GetWorld()->SpawnActor<AActor>();T.Cover=Wall;
            if(!Wall){Fail(TEXT("cover spawn"));return;}
            auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);
            Box->SetBoxExtent(FVector(8,850,600));Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();
            Wall->SetActorLocation(FVector(505,0,125));
            Next(5);return;
        }
        if(!D.Live||Travel.Target<0||!Sample(B,3).Critical||
           FVector::Distance(Aim,Travel.Target>=0?W.Routes[Travel.Target].Point:T.Rest)>1.||
           FVector::Distance(Aim,T.Rest)<41.){Fail(TEXT("moving target"));return;}
        Shot(TEXT("Flight"));
        Next(T.Stage==1?5:Crane&&T.Stage==2?4:3);return;
    }
    if(T.Phase==3){
        PC->SetControlRotation((Aim-F.Eye->GetComponentLocation()).Rotation());F.Aim=1;
        if(Time<.077f)return;
        if(W.Salvaged==T.Before&&Time<.71f&&Travel.Live){Axis(1);return;}
        Axis(0);F.Aim=0;
        if(W.Salvaged!=T.Before+1||F.Ammo>=T.Ammo||F.ConfirmCrit<=0||D.Mask!=(T.Stage?3:1)){
            UE_LOG(LogTemp,Display,TEXT("Wake critical %.2f sal=%d expected=%d ammo=%d old=%d mask=%d target=%d time=%.2f"),
                   F.ConfirmCrit,W.Salvaged,T.Before+1,F.Ammo,T.Ammo,D.Mask,Travel.Target,Travel.Time);
            Fail(TEXT("trigger interrupt"));return;
        }
        ++T.Shots;
        PC->SetControlRotation(FRotator(-2,0,0));Next(5);return;
    }
    if(T.Phase==4){
        if(!Travel.Live||Travel.Time>Travel.Length){Fail(TEXT("anchor missed"));return;}
        PC->SetControlRotation((Aim-F.Eye->GetComponentLocation()).Rotation());
        if(FVector::Dist2D(Aim,F.GetActorLocation())>442.)return;
        Edge(true);Next(6);return;
    }
    if(T.Phase==6){
        if(Time>.08f&&Previous-T.Start<=.08f)Edge(false);
        if(Travel.Live&&Time<.49f)return;
        if(!W.Deflected||Travel.Live||F.Pulse>0||F.Ammo!=T.Ammo||F.Blades.Serial!=T.Serial+1||D.Mask!=3){
            UE_LOG(LogTemp,Display,TEXT("Wake parry shots=%d deflect=%d serial=%d previous=%d combo=%d time=%.2f"),
                   W.Salvaged,W.Deflected,F.Blades.Serial,T.Serial,F.Blades.Combo,Travel.Time);
            Fail(TEXT("layout 2 parry"));return;
        }
        ++T.Parries;Next(5);return;
    }
    if(T.Phase==5){
        Axis(0);
        if(D.Live||Time<.23f)return;
        if(Travel.Live||B.Wind>0||B.WarningVoice.IsValid()){Fail(TEXT("uncleared cast"));return;}
        if(T.Stage==3){
            if(!T.Cover.IsValid()||!W.Collisions||R.Zones!=T.Zones||D.Exposed>0){Fail(TEXT("wall interception"));return;}
            T.Cover->Destroy();++T.Blocked;
            F.Damage(0,1.e8f,true);
            auto& V=F.Opening.Giants;
            if(!V.Down||!V.Improved()||V.Mask!=3||!F.BossPending||!F.Bots.IsEmpty()){Fail(TEXT("Warden latch"));return;}
            ConvoyGiants::Payout(F);
            if(V.Settled){Fail(TEXT("early settlement"));return;}
            F.Left=0;F.Clear=true;F.BossPending=false;F.Opening.Siege.Round=F.Opening.Siege.Total;
            ConvoyGiants::Payout(F);ConvoyGiants::Payout(F);
            if(!V.Settled||V.Metal||V.XP||V.OtherXP){Fail(TEXT("trial award"));return;}
            F.Clear=false;F.BossPending=true;F.Left=18;F.Spawn=999;
            ++T.Mode;Next(0);return;
        }
        const int Saved=T.Stage==2?2:1;
        const int Zones=Crane?0:T.Stage==0?0:T.Stage==1?2:4;
        if(W.Salvaged!=Saved||D.Strikes!=T.Stage+1||R.Zones!=Zones||(D.Exposed>0)!=(T.Stage!=1)||
           F.Opening.Giants.Mask!=D.Mask||(Crane&&T.Stage==1&&!W.Hits)){
            UE_LOG(LogTemp,Display,TEXT("Wake salvo sal=%d expected=%d shots=%d zones=%d expected=%d blocked=%d hits=%d open=%.2f"),
                W.Salvaged,Saved,D.Strikes,R.Zones,Zones,W.Collisions,W.Hits,D.Exposed);
            Fail(TEXT("release pattern"));return;
        }
        if(T.Stage!=1){
            const float Before=B.HP;F.Damage(0,10.f);
            if(!FMath::IsNearlyEqual(Before-B.HP,10.f*Extra,.1f)){Fail(TEXT("open damage"));return;}
        }
        Next(7);return;
    }
    if(T.Phase==7){
        if(Time<.37f)return;
        ++T.Stage;T.Before=W.Salvaged;T.Zones=R.Zones;
        const float Fraction=T.Stage==1?.59f:.25f;
        B.HP=B.Max*Fraction;B.Stun=B.Disrupt=B.Attack=B.Wind=B.WindMax=0;B.Door={};
        B.Pos=B.Prev=F.Nav.OnFloor(FVector(1160,0,0));
        D.Advance(3.f,Fraction);F.Anim(B,0.f,0.f);
        PC->SetControlRotation(FRotator(-3,0,0));F.Fire=F.Kick=0;
        ConvoyGiants::Begin(F,B);Next(1);return;
    }
}
#endif
