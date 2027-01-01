#include "BreakshoreSignals.h"

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Breakshore.h"
#include "BreadcrumbPath.h"
#include "BreakshoreSignalsRules.h"
#include "Campaign.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace BreakshoreSignals
{
namespace TestLane
{
struct FRun
{
    TWeakObjectPtr<AField> Owner;
    int Mode=0,Case=0,Phase=0,Frame=0,Tests=0,Closed=0,Guards=0,Support=0;
    int Blinks=0,Occupied=0,Criticals=0,Lines=0,Cuts=0;
    int Peak=0;
    float Age=0,Tell=0;
    FVector Stand{},Origin{},Target{},Facing{};
    FProbe Mark;
    bool Done=false,First=false,Hit=false;
    int Host()const{return Case<3?Specter:Sapper;}
    void Enter(int To){Phase=To;Frame=0;}
};

static bool Ready(AField& F,FRun& T)
{
    const auto& Route=Samples::Routes[T.Mode];
    F.P=NewObject<UFluxSave>(GetTransientPackage());
    auto& P=*F.P;
    P.ProfileSlot=INDEX_NONE;
    P.CampaignSeed=F.Seed=Route.Seed;
    P.Wave=Route.Wave;P.JourneyId=T.Mode;
    P.Hero=P.PetSlot=0;P.Level=24;
    F.Ready=true;F.Menu=F.Chart=F.Dead=F.Clear=false;F.Wait=0;
    F.Sector();
    F.Wait=.5f;
    if(F.HasBoss||P.BreakshoreWave!=Route.Wave||P.Wave!=Route.Wave||
        Breakshore::Card(uint32(F.LayoutSeed),P.Wave)!=Route.Plan||
        FSwarmRun::Active(F)!=(T.Mode==2))return false;
    F.Trek.Pending=false;
    F.Age=3.f;
    F.Tune[6]=T.Mode==1?0.f:1.f;
    F.GetCharacterMovement()->StopMovementImmediately();
    F.GetCharacterMovement()->DisableMovement();
    T.Origin=F.Nav.OnFloor(FVector::ZeroVector);
    T.Stand=T.Origin+FVector(0.,0.,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+7.);
    return true;
}

// Take a real card from the requested mode. Isolate the unmodified host by
// switching off optional body substitutions in this disposable fixture only.
static bool Spawn(AField& F,FRun& T)
{
    const int K=T.Host()-Specter;
    for(auto& Bot:F.Bots){
        Drop(Bot);
        if(IsValid(Bot.Actor))Bot.Actor->Destroy();
    }
    F.Bots.Reset();F.ClearHazards();F.Squad.Reset();F.Orders.Reset(F);
    F.SupportLine.Reset(F);F.Packs.Reset();
    F.Opening.Active=F.BossPending=false;
    F.Left=1;F.Spawn=999.f;F.Anomaly=0;
    F.HP=F.P->MaxHP();F.SinceHit=6.f;
    F.Hurt=F.Fire=F.Evade=F.ToastTime=F.Bind=F.Swap=F.Aim=0;
    F.EnemyMotion.Active=false;
    F.GetCharacterMovement()->StopMovementImmediately();
    F.SetActorLocation(T.Stand,false,nullptr,ETeleportType::TeleportPhysics);
    F.Nav.Update(T.Stand);F.Flow=.15f;
    F.Dice.Initialize(Samples::Roll[K]);
    if(T.Mode==2){
        auto& S=F.Swarm;
        const int Seat=Samples::Seat[K];
        S.Clock.Surge=Seat/100;S.Clock.Issued=Seat%100;
        S.Emitted=S.Clock.Issued+(S.Clock.Surge?Endless::Quota(F.P->Wave,0):0);
        S.ActorType=Endless::Role(uint32(F.Seed),F.P->Wave,S.Clock.Surge,S.Clock.Issued,false,{});
        if(S.ActorType!=T.Host()||S.Emitted<5||S.Clock.Issued>=Endless::Quota(F.P->Wave,S.Clock.Surge))return false;
        S.Portal=F.Nav.OnFloor(T.Origin+FVector(1110.,0.,0.));
        S.Issuing=true;
    }
    F.AddBot();
    F.Swarm.Issuing=false;
    F.Left=99;
    if(F.Bots.Num()!=1)return false;
    const auto& B=F.Bots[0];
    return B.Pack.Natural&&B.Type==T.Host()&&!B.Boss()&&IsValid(B.Actor)&&!B.Patrol.Kind&&
        !B.Court.Kind&&!B.Caravan.Kind&&!B.Maneuver.Custom()&&!B.Maneuver.Standard&&!B.Giant&&!B.Shell;
}

static FVector Velocity(const FRun& T)
{
    // On the earlier beach use a stationary target. In both later modes
    // the player is moving, so the support controller can grant three rings.
    return T.Mode==0?FVector::ZeroVector:T.Facing*345.;
}

static bool Park(AField& F,FRun& T,APlayerController& PC)
{
    auto& B=F.Bots[0];
    B.Lock=F.GetActorLocation();
    B.Attack=B.Stun=B.Readiness=B.Strike=0.f;
    // Show the landing stripes on the open side of the first-person view.
    // The next casts keep the opposite lane and their original framing.
    B.Pattern=0;B.Lane=T.Case==0?-1:1;
    B.Wind=B.WindMax=.86f;
    for(int J=0;J<36;++J){
        const auto Direction=FRotator(0.,(J%18)*20.,0.).Vector();
        const auto Foot=F.Nav.OnFloor(T.Origin+Direction*(J<18?1150.:910.));
        if(!F.Nav.Connected(Foot)||!CloseLayer(Foot,T.Origin,8.))continue;
        B.Pos=B.Prev=T.Target=Foot;
        B.Door=DoorPlay::FUnit{};
        if(F.Doorways.Active&&DoorPlay::Scan(B.Door,F.Doorways.Gates,Foot,.5f))continue;
        T.Facing=Direction;
        B.Turn=float((T.Origin-Foot).Rotation().Yaw);
        B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
        PC.SetControlRotation(FRotator(-4.,Direction.Rotation().Yaw,0.));
        F.GetCharacterMovement()->Velocity=Velocity(T);
        Begin(F,B);
        if(!B.Ambush)continue;
        FProbe Test;
        const bool Good=Inspect(F,B,Test)&&Test.Safe&&Test.Draws==1;
        Drop(B);
        if(Good)return true;
    }
    return false;
}

// None of the negative controls is a bypass in shipping code. Every attempt
// passes through the same admission and physical checks as an ordinary tell.
static bool Boundaries(AField& F,FRun& T)
{
    auto& B=F.Bots[0];
    auto Refused=[&](){
        Begin(F,B);
        if(B.Ambush){Drop(B);return false;}
        ++T.Guards;
        return true;
    };
    {TGuardValue<bool> Hold(B.Pack.Natural,false);if(!Refused())return false;}
    {TGuardValue<bool> Hold(B.RearTell,true);if(!Refused())return false;}
    {TGuardValue<bool> Hold(F.HasBoss,true);if(!Refused())return false;}
    {TGuardValue<bool> Hold(B.OrderWind,true);if(!Refused())return false;}
    {TGuardValue<int32> Hold(F.P->BreakshoreWave,0);if(!Refused())return false;}
    {TGuardValue<int32> Hold(B.Pattern,1);if(!Refused())return false;}
    {TGuardValue<float> Hold(B.Stun,.1f);if(!Refused())return false;}
    if(B.Type==Sapper){
        TGuardValue<FFlankAction> Hold(B.Signals,FFlankAction{});
        B.Signals.Forecast=B.Signals.Seen=true;
        for(int Count:{1,2}){B.Signals.Marks=Count;if(!Refused())return false;}
    }
    auto* Fixture=F.GetWorld()->SpawnActor<AActor>();
    if(!Fixture)return false;
    auto* Wall=NewObject<UBoxComponent>(Fixture);
    Fixture->SetRootComponent(Wall);
    Wall->SetBoxExtent(FVector(12.,530.,295.));
    Wall->SetCanEverAffectNavigation(false);
    Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
    Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Wall->SetWorldLocationAndRotation((T.Target+T.Origin)*.5+FVector(0,0,112.),T.Facing.Rotation());
    Wall->RegisterComponent();
    const bool Covered=Refused();
    Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fixture->Destroy();
    if(!Covered)return false;
    Begin(F,B);
    FProbe Held;
    if(!Inspect(F,B,Held))return false;
    B.Stun=.3f;
    Step(F,B);
    B.Stun=0.f;
    if(B.Ambush||B.Wind>0||B.Pattern!=1||!F.Zones.IsEmpty()||!F.Bolts.IsEmpty())return false;
    if(Held.Mesh.IsValid()&&Held.Mesh->IsRegistered())return false;
    ++T.Guards;
    return true;
}

static bool Prepare(AField& F,FRun& T,APlayerController& PC)
{
    if(!Park(F,T,PC))return false;
    if((T.Case==0||T.Case==3)&&!Boundaries(F,T))return false;
    auto& B=F.Bots[0];
    B.Pattern=0;B.Stun=B.Wind=B.Readiness=0;
    B.Attack=-.1f;B.WindMax=1.f;
    F.SupportLine.Reset(F);
    F.GetCharacterMovement()->StopMovementImmediately();
    T.Mark={};T.Age=T.Tell=0;
    T.First=T.Hit=false;
    return true;
}
}


void Trial(AField& F,float Previous)
{
    static TestLane::FRun T;
    if(Previous<=0||T.Owner.Get()!=&F){T={};T.Owner=&F;}
    if(T.Done)return;
    const TCHAR* Command=FCommandLine::Get();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* Move=F.GetCharacterMovement();
    auto Require=[&](bool OK,const TCHAR* Why){
        ++T.Tests;
        if(OK)return true;
        T.Done=F.TrialFail=true;
        const auto* Bot=F.Bots.IsEmpty()?nullptr:&F.Bots[0];
        UE_LOG(LogTemp,Error,TEXT("SignalsTrial FAIL mode=%d case=%d phase=%d frame=%d clock=%.3f age=%.3f stage=%s fixtures=%d enemies=%d host=%d wind=%.3f pose=%d pattern=%d blinded=%d shots=%d zones=%d gate=%d marked=%d reason=%s"),
            T.Mode,T.Case,T.Phase,T.Frame,F.Clock,T.Age,*F.District,T.Guards,F.Bots.Num(),Bot?Bot->Type:-1,
            Bot?Bot->Wind:0.f,Bot?int(Bot->Ambush.IsValid()):0,Bot?Bot->Pattern:-1,int(F.Calling.Hidden()),
            F.Bolts.Num(),F.Zones.Num(),int(F.SupportLine.Working),F.SupportLine.Marked,Why);
        FPlatformMisc::RequestExit(false);
        return false;
    };
    if(!Require(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&F.P&&PC&&
        F.Eye&&Move&&F.GetWorld()&&F.Clock<90.f&&!F.TrialFail&&!F.SaveFail&&F.P->GetOuter()==GetTransientPackage()&&
        !F.P->ReadOnly()&&!F.P->SaveRevision()&&FParse::Param(Command,TEXT("NoGamepad"))&&
        FParse::Param(Command,TEXT("RenderOffscreen"))&&Enabled(Command),
        TEXT("isolated disposable field")))return;
    const bool Shots=FParse::Param(Command,TEXT("FluxShots"));
    // AField::Input decrements Wait and opens a fresh sector at zero.
    // Hold the fixture through the whole cast, including screenshot frames.
    // Input still updates the effects and projectiles once each frame.
    if(T.Phase||T.Mode)F.Wait=.5f;
    if(F.Clock<.38f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    const int N=T.Case;
    auto Snap=[&](const TCHAR* Frame){
        if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Signals%d%s.png"),T.Mode,Frame),false,false);
    };
    if(T.Mode==3){
        if(!Require(T.Closed==15&&T.Blinks==3&&T.Occupied==3&&T.Criticals==3&&T.Lines==3&&T.Cuts==3&&
                    T.Guards==60&&T.Support==4,TEXT("all releases and negative controls")))return;
        T.Done=true;
        UE_LOG(LogTemp,Display,TEXT("SignalsTrial complete PASS modes=3 tactics=2 blinks=%d occupied=%d interrupted=%d lines=%d cuts=%d writes=0 casts=%d guards=%d support=%d peakTriangles=%d tests=%d elapsed=%.3f"),
            T.Blinks,T.Occupied,T.Criticals,T.Lines,T.Cuts,T.Closed,T.Guards,T.Support,T.Peak,T.Tests,F.Clock);
        FPlatformMisc::RequestExit(false);return;
    }
    ++T.Frame;
    if(T.Phase==0){
        if(!Require(Enabled(TEXT("-FluxTrial -FluxTest"))&&!Enabled(TEXT("-NoSound -ClassicSignals")),
                    TEXT("classic launch switch")))return;
        if(!Require(TestLane::Ready(F,T),TEXT("selected nonboss district")))return;
        T.Enter(1);return;
    }
    if(!Require(F.P->ProfileSlot==INDEX_NONE&&F.P->JourneyId==T.Mode,TEXT("isolated mode and profile")))return;
    if(T.Phase==1&&T.Frame<7)return;
    if(T.Phase<=2){
        if(!Require(TestLane::Spawn(F,T),TEXT("stock actor from current roster")))return;
        if(!Require(TestLane::Prepare(F,T,*PC),TEXT("seat, marker, cover and pressure constraints")))return;
        T.Enter(3);
    }
    if(!Require(F.Bots.Num()==1&&F.Bots[0].Type==T.Host()&&T.Frame<160&&T.Age<2.2f,
                TEXT("one scheduled host retained across frames")))return;
    auto& B=F.Bots[0];
    constexpr float Dt=1.f/60.f;
    auto Tick=[&](){
        F.Age+=Dt;F.SinceHit+=Dt;
        TGuardValue<float> Live(F.Wait,0.f);
        F.UpdateEnemies(Dt);
    };
    if(T.Phase==3){
        Move->Velocity=TestLane::Velocity(T);
        Tick();
        Move->StopMovementImmediately();
        if(!Require(F.Bots.Num()==1&&B.Type==T.Host()&&B.Pack.Natural,TEXT("one scheduled host")))return;
        if(B.Wind<=0&&T.Frame<18)return;
        if(!Require(B.Ambush.IsValid()&&B.WindMax==Duration(T.Host())&&B.Wind==B.WindMax&&
                    Inspect(F,B,T.Mark)&&T.Mark.Safe&&T.Mark.Draws==1&&T.Mark.Triangles>0&&
                    T.Mark.Triangles<=1200&&!T.Mark.Cut,TEXT("natural tell, safe exit and single projected draw")))return;
        const bool Supported=T.Mode>0&&N>=3;
        if(!Require(B.Signals.Forecast==Supported&&(!Supported||
                    (B.Signals.Marks==3&&F.SupportLine.Gate.Danger>F.Age+B.WindMax+1.3f)),
                    TEXT("preserved support-line reservation")))return;
        if(Supported)++T.Support;
        T.Peak=FMath::Max(T.Peak,T.Mark.Triangles);
        T.Tell=B.WindMax;
        T.Enter(4);
        return;
    }
    if(!Require(B.Ambush.IsValid()&&B.Wind>0&&T.Mark.Mesh.IsValid()&&
                T.Mark.Mesh->IsRegistered()&&T.Mark.Mesh->IsVisible()&&
                F.Zones.IsEmpty()&&F.Bolts.IsEmpty(),TEXT("no damage during lead time")))return;
    T.Age+=Dt;
    if(N==0)PC->SetControlRotation(FRotator(-11.,T.Facing.Rotation().Yaw,0.));
    if(N==1&&T.Age>.22f){
        // Walk at normal speed with the real capsule sweep. Entering the
        // inner stripes must counter before the end of the warning.
        const auto StepTo=(T.Mark.Pad-T.Origin).GetSafeNormal2D()*(625.f*Dt);
        FHitResult Contact;
        F.AddActorWorldOffset(StepTo,true,&Contact);
        if(!Require(!Contact.bBlockingHit,TEXT("unblocked path to the pad")))return;
    }
    if(N>=3&&T.Age<.58f){
        // Change direction after the line has locked. No impact may
        // reacquire us, even on a cut that leaves just the central shell.
        F.AddActorWorldOffset(-T.Facing*(590.f*Dt),true);
        PC->SetControlRotation(FRotator(-11.,T.Facing.Rotation().Yaw,0.));
    }
    if(!T.Hit&&(N==2||N==4)&&T.Age>.51f){
        const float Health=B.HP;
        F.Damage(0,0.f,true);
        F.Damage(0,.25f,false);
        if(!Require(B.HP<Health&&B.Ambush.IsValid()&&B.Wind>0&&
                    !FString(Hint(B)).Contains(TEXT("CENTER")),TEXT("zero and ordinary damage cannot disarm")))return;
        F.Damage(0,.5f,true);
        T.Hit=true;
        if(N==4){
            FProbe After;
            if(!Require(Inspect(F,B,After)&&After.Cut&&After.Draws==1&&After.Mesh==T.Mark.Mesh&&
                        After.Triangles<T.Mark.Triangles&&After.Ring[0].Equals(T.Mark.Ring[0],.1)&&
                        FString(Hint(B)).Contains(TEXT("CENTER")),TEXT("only center remains after critical hit")))return;
            F.Damage(0,.25f,true);
            if(!Require(B.Wind>0&&B.Stun<=0,TEXT("repeated critical hits preserve one center")))return;
        }
    }
    if(B.Ambush)Tick();
    if(!Require(F.Bots.Num()==1&&B.HP>0&&F.HP==F.P->MaxHP(),TEXT("surviving host and undamaged operator")))return;
    if(B.Ambush){
        if(!T.First&&T.Age>.4f&&N==0){Snap(TEXT("Echo"));T.First=true;}
        if(!T.First&&T.Age>.82f&&N==3){Snap(TEXT("Line"));T.First=true;}
        if(!T.First&&T.Age>.82f&&N==4){Snap(TEXT("Cut"));T.First=true;}
        return;
    }

    const int Rings=N==0?2:N==3?3:N==4?1:0;
    const bool Counter=N==1||N==2;
    const bool Blinks=N==0&&B.Pos.Equals(T.Mark.Pad,.1);
    const bool Live=T.Mark.Mesh.IsValid()&&T.Mark.Mesh->IsRegistered();
    const bool Stunned=B.Stun>0&&B.Marked>0;
    const bool Support=T.Mode>0&&N>=3;
    if(!Require(!Live&&B.Pattern==1&&B.Wind<=0&&B.Attack>2.f&&
                (N==0?Blinks:B.Pos.Equals(T.Target,.1))&&Stunned==Counter&&
                F.Zones.Num()==Rings&&F.Bolts.Num()==(N==0?1:0)&&
                (!Support||F.SupportLine.Hazards==Rings)&&
                (Counter?T.Age<T.Tell:(T.Age+.001f>=T.Tell&&T.Age<=T.Tell+.0334f)),
                TEXT("one release, timing, no stray marker or extra shot")))return;
    if(N==0){
        if(!Require(F.Bolts[0].Power==13.f&&FMath::Abs(F.Bolts[0].Velocity.Size()-1040.)<.1&&
                    !F.Bolts[0].BossStrike,TEXT("ordinary bolt budget")))return;
        Snap(TEXT("Blink"));
    }
    for(int I=0;I<Rings;++I){
        const auto& Zone=F.Zones[I];
        if(!Require(FVector::Dist2D(Zone.Pos,T.Mark.Ring[I])<.1&&Zone.Power==RingPower(T.Host())&&
            Zone.Radius==(B.Type==Specter?181.f:215.f)&&FMath::Abs(Zone.Life-RingDelay(T.Host(),I))<.001f&&
            !Zone.BossStrike&&FVector::Dist2D(Zone.Pos,T.Mark.Exit)>Zone.Radius+80.,TEXT("no retarget or overlap")))return;
    }
    ++T.Closed;
    if(Blinks)++T.Blinks;
    if(N==1)++T.Occupied;
    if(N==2)++T.Criticals;
    if(N==3)++T.Lines;
    if(N==4)++T.Cuts;
    UE_LOG(LogTemp,Display,TEXT("SignalsTrial result mode=%d case=%d host=%d occupied=%d critical=%d zones=%d bolts=%d blink=%d stun=%d triangles=%d draws=%d live=%d tell=%.4f age=%.4f safe=%d writes=%d support=%d plan=%d"),
        T.Mode,N,B.Type,int(N==1),int(T.Hit),F.Zones.Num(),F.Bolts.Num(),int(Blinks),int(Stunned),
        T.Mark.Triangles,T.Mark.Draws,int(Live),T.Tell,T.Age,int(T.Mark.Safe),int(F.P->SaveRevision()!=0),
        int(Support),Samples::Routes[T.Mode].Plan);
    if(++T.Case==5){T.Case=0;++T.Mode;T.Enter(0);}
    else T.Enter(2);
}
}
#endif
