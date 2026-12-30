#include "Mech.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "FieldContacts.h"
#include "FluxWeakspot.h"
#include "SilverLayer.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

namespace FluxContact
{
bool Path(AField*,FVector,FVector);
}
namespace Mech::Probe
{
struct FRun
{
    int Kind=1,Binds=0,Checks=0,Frames=0,Walls=0,Interrupts=0,Releases=0,Deaths=0;
    int Pattern=0,Telegraphs=0,OldWind=-1,Views=0,Hits=0,Loose=0,Steps=0;
    float Elapsed=0,Pause=0,Hold=0;
    bool Ready=false,Done=false,Placed=false,Waiting=false,TellShot=false,FireShot=false,TravelShot=false;
    TWeakObjectPtr<AActor> Shard;
    FVector Previous=FVector::ZeroVector,Locked=FVector::ZeroVector,Stand=FVector::ZeroVector;
};
static bool Surface()
{
    if(!FApp::CanEverRender()||!FluxSilver::Enabled())return true;
    auto* T=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Finish/T_MechPlate.T_MechPlate"),nullptr,LOAD_Quiet|LOAD_NoWarn);
#if WITH_EDITOR
    if(T)T->BlockOnAnyAsyncBuild();
#endif
    return T&&T->GetSizeX()==4096&&T->GetSizeY()==4096&&!T->SRGB&&!T->VirtualTextureStreaming;
}
static bool Park(AField& F,FHostile& B)
{
    const int K=B.Maneuver.MachineRig->Kind;
    const double Distance[]={503,785,726,689,315};
    const auto Here=F.GetActorLocation();
    for(int I=0;I<24;++I){
        const auto Axis=FVector::ForwardVector.RotateAngleAxis((I%2?1.:-1.)*((I+1)/2)*15.,FVector::UpVector);
        const auto Candidate=F.Nav.OnFloor(Here+Axis*Distance[K-1]);
        if(!Room(F,B,Candidate)||FMath::Abs(Candidate.Z-F.Nav.OnFloor(Here).Z)>17.||
           !FluxContact::Path(&F,Candidate+FVector(0,0,65),Here)||
           !FluxContact::Path(&F,Candidate+FVector(0,0,173+B.Lift),Here))continue;
        B.Prev=B.Pos=Candidate;
        B.Turn=float((Here-B.Pos).Rotation().Yaw);
        B.Lock=Here;
        Flight(F,B,0,0);
        if(FluxContact::Path(&F,Lens(B),Here)&&FluxContact::Path(&F,Muzzle(B),Here))return true;
    }
    return false;
}
static bool Contacts(AField& F,FHostile& B)
{
    const auto& R=*B.Maneuver.MachineRig;
    if(!Inspect(B)||!Wildhunt::Aim(B).Equals(Lens(B),.05)||!Wildhunt::Body(B).Equals(Body(B),.05)||
       !Wildhunt::Muzzle(B).Equals(Muzzle(B),.05)||Wildhunt::SampleCount(B)!=R.Count)return false;
    for(int I=0;I<R.Count;++I){
        const auto P=Wildhunt::Sample(B,I);
        if(P.Center.ContainsNaN()||P.Critical!=(I==3)||P.Radius<5.f||P.Radius>85.f)return false;
    }
    // Use an actual component trace from a point just outside the iris.
    const auto Sight=Wildhunt::Sample(B,3);
    const auto Ahead=FRotator(0,B.Turn,0).Vector();
    const FVector Start=Sight.Center+Ahead*(Sight.Radius+6.f);
    FHitResult Hit;
    auto* Shape=R.Contact[3].Get();
    if(!Shape||!Shape->LineTraceComponent(Hit,Start,Sight.Center,FCollisionQueryParams::DefaultQueryParam))return false;
    if(!Confirm(B,3,Start,Sight.Center,2.f)||Confirm(B,3,Start,Start+Ahead*120.,0.f))return false;
    const auto Pick=FluxWeakspot::Trace(F,B,Start,-Ahead,Sight.Radius+7.f);
    const auto Here=F.GetActorLocation();
    return Pick.Slot==3&&Pick.Critical&&PlayerContact(F,Here+Ahead*141.,Here-Ahead*141.,11.f)&&
           !PlayerContact(F,Here+Ahead*216.,Here+Ahead*341.,9.f);
}
static bool Barrier(AField& F,FHostile& B)
{
    auto& R=*B.Maneuver.MachineRig;
    B.Pattern=0;B.Lock=F.GetActorLocation();
    FluxLife::Tell(F,B);
    if(!R.Lock.Armed||!R.Lock.Has(0))return false;
    const auto Start=B.Pos;
    const auto End=F.Nav.OnFloor(F.GetActorLocation());
    const auto Axis=(End-Start).GetSafeNormal2D();
    const auto Delta=(End-Start)*.77;
    // A sight and pawn blocker appears after commitment. It must block
    // physical movement, cancel damage, and stay canceled once removed.
    auto* Fixture=F.GetWorld()->SpawnActor<AActor>();
    if(!Fixture)return false;
    auto* Wall=NewObject<UBoxComponent>(Fixture);
    Fixture->SetRootComponent(Wall);
    Wall->InitBoxExtent(FVector(17,760,479));
    Wall->SetCanEverAffectNavigation(false);
    Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
    Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Wall->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    Wall->SetWorldLocationAndRotation(FMath::Lerp(Start,End,.5)+FVector(0,0,149),Axis.Rotation());
    Wall->RegisterComponent();
    const bool Blocked=!FluxContact::Path(&F,Lens(B),F.GetActorLocation())&&Step(F,B,Delta,false).IsNearlyZero();
    const float HP=F.HP,Before=B.Wind;
    const int Bolts=F.Bolts.Num(),Rings=F.Zones.Num();
    B.Wind*=.49f;
    FluxLife::AimLine(F,B,Before);
    const bool Hidden=!R.Lock.Active;
    Wall->SetBoxExtent(FVector(350,350,11));
    Wall->SetWorldLocationAndRotation(Start+FVector(0,0,364),FRotator::ZeroRotator);
    const float Ceiling=Headroom(F,B,Start);
    Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fixture->Destroy();
    B.Wind=0;
    FluxLife::Attack(F,B);
    return Blocked&&Hidden&&Ceiling<360.f&&FluxContact::Path(&F,Lens(B),F.GetActorLocation())&&
           R.Denied==1&&F.HP==HP&&F.Bolts.Num()==Bolts&&F.Zones.Num()==Rings&&
           !B.Maneuver.Busy()&&B.Pattern==0&&B.Pos.Equals(Start,.02);
}
static bool Counter(AField& F,FHostile& B)
{
    auto& R=*B.Maneuver.MachineRig;
    B.Pattern=2;B.Lock=F.GetActorLocation();
    FluxLife::Tell(F,B);
    if(!R.Lock.Armed||!R.Lock.Active)return false;
    const int Count=Required(R.Kind,B.Pattern);
    const float Before=B.HP;
    for(int I=0;I<Count;++I){
        F.Damage(0,4.f,true);
        if(F.Bots.Num()!=1||(I+1<Count&&(!R.Lock.Armed||B.Wind<=0)))return false;
    }
    if(R.Shattered!=1||R.Lock.Armed||R.Lock.Active||B.Wind>0||B.Stun<=0||B.HP>=Before||R.Exposed<=0)return false;
    B.Pattern=0;B.Stun=B.Disrupt=B.Readiness=B.Flash=0;B.Attack=.61f;
    B.Maneuver.Recovery=B.Maneuver.HoldOpen=R.Exposed=0;
    return true;
}
}

void FluxMechTrial(AField& F,float Before)
{
    using namespace Mech;
    static Probe::FRun Run;
    if(Before<=0)Run={};
    if(Run.Done)return;
    const auto* Args=FCommandLine::Get();
    const bool Quiet=FParse::Param(Args,TEXT("FluxQuietContacts"));
    const bool Shots=FParse::Param(Args,TEXT("FluxShots"));
    auto Finish=[&](bool Good,const TCHAR* Why){
        Run.Done=true;F.TrialFail|=!Good;
        if(!Good){
            const auto* B=F.Bots.IsEmpty()?nullptr:&F.Bots[0];
            UE_LOG(LogTemp,Error,TEXT("Mech FAIL %s kind=%d elapsed=%.3f frame=%d bots=%d attack=%.3f wind=%.3f count=%d range=%.1f"),
               Why,Run.Kind,Run.Elapsed,Run.Frames,F.Bots.Num(),B?B->Attack:0.f,B?B->Wind:0.f,B?B->Pattern:-1,
               B?FVector::Dist2D(B->Pos,F.GetActorLocation()):0.);
        }
        UE_LOG(LogTemp,Display,TEXT("Mech complete %s binds=%d walls=%d interrupts=%d telegraphs=%d attacks=%d deaths=%d debris=%d hits=%d frames=%d checks=%d views=%d quiet=%d"),
           Good?TEXT("PASS"):TEXT("FAIL"),Run.Binds,Run.Walls,Run.Interrupts,Run.Telegraphs,Run.Releases,
           Run.Deaths,Run.Loose,Run.Hits,Run.Frames,Run.Checks,Run.Views,int(Quiet));
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool OK,const TCHAR* Why){++Run.Checks;if(!OK)Finish(false,Why);return OK;};
    auto View=[&](const TCHAR* Title){
        ++Run.Views;
        if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Mech_%02d_%s.png"),Run.Kind,Title),false,false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!Check(F.Test&&F.TrialMode&&F.P&&F.P->GetOuter()==GetTransientPackage()&&PC&&F.Eye&&
        !F.Automation&&!F.TrialFail&&!F.Practice&&!F.SaveFail&&!F.P->SaveRevision()&&
        FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("NoGamepad"))&&
        FParse::Param(Args,TEXT("FluxSiege"))&&F.Clock<107.f,TEXT("isolated trial")))return;
    F.Ready=true;F.Menu=false;F.Wait=.45f;
    if(F.Clock<.29f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    auto& P=*F.P;
    if(!Run.Ready){
        Run.Ready=true;P.Wave=3;F.Seed=P.CampaignSeed=757;F.Sector();F.Wait=.45f;
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
        F.Opening.Active=false;F.Left=100;F.Spawn=999;F.HasBoss=F.BossPending=false;F.Anomaly=0;
        F.Shield=F.Evade=F.ToastTime=F.Bind=F.Fire=F.Reload=F.Swap=0;F.HP=P.MaxHP();F.SinceHit=6;
        F.GetCharacterMovement()->StopMovementImmediately();F.GetCharacterMovement()->DisableMovement();
        F.Tune[6]=Quiet?0.f:1.f;F.Aim=1;F.Eye->SetFieldOfView(64);
        Run.Stand=F.GetActorLocation();
        if(!Check(F.EnemyMotion.Active&&Probe::Surface(),TEXT("4K surface or encounter setup")))return;
    }
    const float Dt=FMath::Clamp(F.Clock-Before,.001f,.05f);
    if(Run.Waiting){
        Run.Pause-=Dt;
        if(Run.Pause>0)return;
        if(Run.Shard.IsValid()){
            if(!Check(!Run.Shard->GetActorLocation().Equals(Run.Previous,.3),TEXT("simulated debris movement")))return;
            ++Run.Loose;Run.Shard.Reset();
        }
        ++Run.Kind;
        Run.Elapsed=Run.Hold=0;Run.Pattern=0;Run.OldWind=-1;
        Run.Waiting=Run.Placed=Run.TellShot=Run.FireShot=Run.TravelShot=false;
    }
    if(Run.Kind>Last){
        if(!Check(Run.Binds==5&&Run.Interrupts==5&&Run.Walls==5&&Run.Releases==15&&
           Run.Deaths==5&&Run.Telegraphs>=15&&Run.Hits>0&&F.EnemyMotion.Bounds>0&&
           F.EnemyMotion.Bombs>=3&&F.EnemyMotion.Darts>=3,TEXT("coverage")))return;
        Finish(true,TEXT("verified"));return;
    }
    if(!Run.Placed){
        if(!Check(F.Bots.IsEmpty(),TEXT("clean arena")))return;
        F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
        F.SetActorLocation(Run.Stand);
        F.EnemyMotion.Pending=5+Run.Kind;
        F.AddBot(1);
        if(!Check(F.Bots.Num()==1&&F.Bots[0].Maneuver.MachineRig&&F.EnemyMotion.Pending==0,TEXT("scheduled rig")))return;
        auto& B=F.Bots[0];
        if(!Check(B.Maneuver.Enabled&&FluxLife::MechIndex(B.Maneuver.Kind)==Run.Kind&&
           B.Flying()==Air(Run.Kind)&&!B.Wildlife&&!B.Walker&&!B.Boss()&&!B.Pack.Natural,TEXT("seat retained")))return;
        B.Scale=1.f;B.Actor->SetActorScale3D(FVector(B.Scale));
        B.HP=B.Max=100000.f;B.Phase=0;B.Maneuver.Elapsed=B.Maneuver.Grace=0;
        if(!Check(Probe::Park(F,B),TEXT("clear staging lane")))return;
        if(!Check(Probe::Contacts(F,B),TEXT("live Chaos shapes and weakspot")))return;
        ++Run.Binds;
        if(!Check(Probe::Barrier(F,B),TEXT("collision, ceiling or committed cover")))return;
        ++Run.Walls;
        if(!Check(Probe::Counter(F,B),TEXT("super interrupt")))return;
        ++Run.Interrupts;
        F.SinceHit=4;Run.Placed=true;
    }
    ++Run.Frames;Run.Elapsed+=Dt;
    F.Age+=Dt;F.SinceHit+=Dt;
    F.HP=P.MaxHP();F.Wait=0;
    F.UpdateEnemies(Dt);
    F.Wait=.45f;
    if(F.HP<P.MaxHP())++Run.Hits;
    if(!Check(F.Bots.Num()==1&&Run.Elapsed<18.f,TEXT("live attack timeout")))return;
    auto& B=F.Bots[0];
    auto& U=B.Maneuver;
    auto& R=*U.MachineRig;
    if(!Check(Inspect(B)&&F.Nav.Walkable(B.Pos)&&B.Actor->GetActorLocation().Equals(B.At(85),.1),TEXT("attached hit geometry")))return;
    const auto Focus=FMath::Lerp(Mech::Body(B),Mech::Lens(B),.47);
    const auto Eye=F.Eye->GetComponentLocation();
    PC->SetControlRotation((Focus-Eye).Rotation());
    const float Wide=FMath::Clamp(23100.f/FMath::Max(301.f,float(FVector::Dist(Focus,Eye))),39.f,86.f);
    F.Eye->SetFieldOfView(FMath::FInterpTo(F.Eye->FieldOfView,Wide,Dt,6.f));
    if(B.Wind>0&&R.Lock.Armed){
        if(Run.OldWind!=B.Pattern){
            ++Run.Telegraphs;Run.OldWind=B.Pattern;
            Run.Locked=R.AimPoint[0];
        }else if(!Check(R.AimPoint[0].Equals(Run.Locked,.02),TEXT("aim moved after commitment")))return;
    }
    if(B.Pattern!=Run.Pattern){
        if(!Check(B.Pattern==Run.Pattern+1&&R.Releases==B.Pattern&&B.Pattern<=3,TEXT("single release")))return;
        ++Run.Releases;Run.Pattern=B.Pattern;
        // Shorten the rest between demonstration beats. Wind timing, enemy
        // selection, strikes, armor break, physics and contact remain live.
        B.Attack=FMath::Min(B.Attack,.71f);
    }
    if(!Run.TravelShot&&Run.Elapsed>.26f){Run.TravelShot=true;View(TEXT("Approach"));}
    else if(!Run.TellShot&&B.Pattern==2&&B.Wind>0&&B.Wind<B.WindMax*.31f){Run.TellShot=true;View(TEXT("Super"));}
    else if(!Run.FireShot&&B.Pattern==3&&U.Shot>.74f){Run.FireShot=true;View(TEXT("Strike"));}
    if(B.Pattern==3&&!U.Busy()){
        Run.Hold+=Dt;
        if(Run.Hold<.25f)return;
        if(!Check(Run.TravelShot&&Run.FireShot&&Run.TellShot,TEXT("demonstration frames")))return;
        const auto Keep=U.MachineRig;
        const bool Physics=FApp::CanEverRender()&&!Quiet&&!F.OutputCab.Applied.Compact;
        F.Damage(0,B.Max*4,true);
        if(!Check(F.Bots.IsEmpty()&&!F.Wrecks.IsEmpty(),TEXT("death and cleanup")))return;
        for(int I=0;I<Keep->Count;++I)if(auto* Shape=Keep->Contact[I].Get())
            if(!Check(!Shape->IsCollisionEnabled(),TEXT("dead hit bodies disabled")))return;
        if(Physics){
            Run.Shard=Keep->LastDebris;
            auto* Root=Run.Shard.IsValid()?Cast<UBoxComponent>(Run.Shard->GetRootComponent()):nullptr;
            if(!Check(Root&&Root->IsSimulatingPhysics()&&Root->GetCollisionEnabled()==ECollisionEnabled::PhysicsOnly&&
               Root->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Ignore,TEXT("detached armor physics")))return;
            Run.Previous=Run.Shard->GetActorLocation();
        }
        ++Run.Deaths;View(TEXT("Wreck"));
        Run.Waiting=true;Run.Pause=.49f;
    }
}
#endif
