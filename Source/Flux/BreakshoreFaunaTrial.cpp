#include "Breakshore.h"
#include "BreakshoreFauna.h"
#include "Field.h"
#include "FieldContacts.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBreakshoreFauna,"Flux.Breakshore.Fauna",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBreakshoreFauna::RunTest(const FString&)
{
    namespace B=BreakshoreFauna;
    int Sea=0,Land=0,Seats[4]{};
    for(int Seed=1;Seed<=96;++Seed)for(int Wave=1;Wave<=30;++Wave)for(int Seat=0;Seat<33;++Seat){
        const int Last=11+(Seat%4);
        const int A=B::Invite(Seed,Wave,1,Seat,Seat/3,Last,true);
        const int C=B::Invite(Seed,Wave,1,Seat,Seat/3,Last,false);
        if((Wave<3&&(A||C))||(C&&A!=C)||(A&&(!B::Valid(A)||A==Last)))
            return TestTrue(TEXT("Stable eligible seats, coast bias and prior identity"),false);
        if(A){++Sea;++Seats[A-11];}
        if(C)++Land;
    }
    if(!TestTrue(TEXT("Coastal recruitment increases without replacing all contacts"),
        Land>17500&&Land<27000&&Sea>Land*1.5&&Sea<49000))return false;
    int Pools=0,Darts=0,Rams=0;
    for(int Id=B::Slipfin;Id<=B::Forkfin;++Id){
        const auto K=static_cast<FluxLife::EKind>(Id);
        FluxLife::FUnit U;U.Kind=K;
        if(!TestTrue(TEXT("Four distinct named profiles independent of legacy chassis"),
            Seats[Id-11]>8000&&FluxLife::MechIndex(K)==0&&U.Aerial()==B::Flying(Id)&&
            FluxLife::Winged(K)==B::Flying(Id)&&FluxLife::Health(K)==B::Health(Id)&&
            !FString(FluxLife::Name(K)).IsEmpty()&&FString(FluxLife::Read(K,0))!=FluxLife::Read(K,1)))return false;
        for(int Beat=0;Beat<2;++Beat){
            const auto V=B::Pattern(Id,Beat);
            if(V.Num<1||V.Num>4||FluxLife::Windup(K,Beat)<.8f||FluxLife::Reload(K,Beat)<1.7f)
                return TestTrue(TEXT("Counter window and rest"),false);
            for(int J=0;J<V.Num;++J){
                const auto& S=V.Paths[J];
                if(S.Power<=0||S.Power>18)return TestTrue(TEXT("Bounded hit"),false);
                if(S.Type==B::EStrike::Shot&&S.Speed>=800)++Darts;
                if(S.Type==B::EStrike::Pool&&S.Delay>=.74f&&S.Radius>110)++Pools;
                if(S.Type==B::EStrike::Ram&&S.Radius==123&&S.Speed<=1150)++Rams;
            }
        }
    }
    return TestTrue(TEXT("Eight alternating patterns"),Pools==12&&Darts==9&&Rams==1);
}
#endif

#if !UE_BUILD_SHIPPING
#include "FluxWeakspot.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace FluxContact { bool Path(AField*,FVector,FVector); }
namespace BreakshoreFauna::Probe
{
static bool Park(AField& F,FHostile& B)
{
    const auto Here=F.GetActorLocation();
    const auto Seat=F.Nav.OnFloor(Here);
    for(int I=0;I<24;++I){
        const auto Axis=FRotator(0,I*15.,0).Vector();
        const auto Candidate=F.Nav.OnFloor(Here+Axis*(B.Flying()?745.:620.));
        if(!F.Nav.Walkable(Candidate)||FMath::Abs(Seat.Z-Candidate.Z)>12||
           !FluxContact::Path(&F,Candidate+FVector(0,0,45),Here)||
           !FluxContact::Path(&F,Candidate+FVector(0,0,180+B.Lift),Here))continue;
        B.Pos=B.Prev=Candidate;B.Lock=Here;B.Turn=float((Here-Candidate).Rotation().Yaw);
        FluxLife::Flight(F,B,0.f,0.f);
        if(FluxContact::Path(&F,Lens(B),Here)&&FluxContact::Path(&F,Port(B,0),Here))return true;
    }
    return false;
}
static bool Rig(AField& F,const FHostile& B)
{
    const auto& R=*B.Maneuver.Coastal;
    if(R.Triangles<490||Wildhunt::SampleCount(B)!=Parts||
       !Wildhunt::Body(B).Equals(Body(B),.01)||!Wildhunt::Aim(B).Equals(Lens(B),.01)||
       !Wildhunt::Muzzle(B).Equals(Port(B,0),.01))return false;
    for(int I=0;I<Parts;++I){
        const auto* M=R.Mesh[I].Get();
        const auto S=Wildhunt::Sample(B,I);
        if(!M||!M->IsRegistered()||M->GetNumSections()<1||M->GetOwner()!=B.Actor||
           M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||S.Critical!=(I==3)||
           S.Center.ContainsNaN()||S.Radius<5||S.Radius>70)return false;
    }
    const auto EyePos=Sample(B,3);
    const auto Ahead=FRotator(0,B.Turn,0).Vector();
    const auto From=EyePos.Center+Ahead*(EyePos.Radius+6.);
    const auto Contact=FluxWeakspot::Trace(F,B,From,-Ahead,EyePos.Radius+8.);
    return Contact.Critical&&Contact.Slot==3;
}
static bool Cover(AField& F,FHostile& B)
{
    auto& R=*B.Maneuver.Coastal;
    FluxLife::Tell(F,B);
    if(!R.Armed||!R.Mask)return false;
    auto* Fixture=F.GetWorld()->SpawnActor<AActor>();
    if(!Fixture)return false;
    auto* Wall=NewObject<UBoxComponent>(Fixture);
    Fixture->SetRootComponent(Wall);
    Wall->InitBoxExtent(FVector(11,730,436));
    Wall->SetCanEverAffectNavigation(false);
    Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
    Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Wall->SetWorldLocationAndRotation(B.Pos+R.Axis*212.+FVector(0,0,105),R.Axis.Rotation());
    Wall->RegisterComponent();
    const float Before=B.Wind;
    B.Wind*=.45f;
    FluxLife::AimLine(F,B,Before);
    const bool Gone=R.Mask==0;
    Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fixture->Destroy();
    const int Missiles=F.Bolts.Num(),Markers=F.Zones.Num();
    B.Wind=0;FluxLife::Attack(F,B);
    return Gone&&!R.Releases&&F.Bolts.Num()==Missiles&&F.Zones.Num()==Markers&&!B.Pattern&&!B.Maneuver.Busy();
}
static bool Counter(AField& F,FHostile& B)
{
    auto& R=*B.Maneuver.Coastal;
    FluxLife::Tell(F,B);
    if(!R.Armed||!R.Mask)return false;
    const float Start=B.HP;
    F.Damage(0,7.f,true);
    if(B.HP>=Start||B.Stun<=0||B.Wind>0||R.Armed||R.Breaks!=1||B.Pattern!=0)return false;
    B.Attack=.33f;B.Stun=B.Disrupt=B.Readiness=0;B.Phase=0;
    return true;
}
}
void FluxBreakshoreFaunaTrial(AField& F,float Previous)
{
    namespace B=BreakshoreFauna;
    struct FRun {
        TWeakObjectPtr<AField> Owner;
        FVector Stand=FVector::ZeroVector,Pin=FVector::ZeroVector;
        int Id=B::Slipfin,Checks=0,Rigs=0,Covers=0,Counters=0,Releases=0,Views=0,Deaths=0;
        int Pattern=0,Told=-1,Hits=0,Triangles=0,Telegraphs=0;
        bool Ready=false,Placed=false,Done=false,Viewed=false,Strike=false;
        float Elapsed=0;
    };
    static FRun T;
    if(Previous<=0||T.Owner.Get()!=&F){T={};T.Owner=&F;}
    if(T.Done)return;
    const auto* Args=FCommandLine::Get();
    const bool Film=FReel::Filming(),Screens=!Film&&FParse::Param(Args,TEXT("FluxShots"));
    auto* PC=Cast<APlayerController>(F.GetController());
    auto End=[&](bool Good){
        T.Done=true;F.TrialFail|=!Good;
        UE_LOG(LogTemp,Display,TEXT("BreakshoreFauna complete %s species=%d covers=%d counters=%d tells=%d attacks=%d deaths=%d views=%d hits=%d triangles=%d checks=%d writes=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),T.Rigs,T.Covers,T.Counters,T.Telegraphs,T.Releases,T.Deaths,T.Views,
            T.Hits,T.Triangles,T.Checks,F.P?int(F.P->SaveRevision()):-1);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool OK,const TCHAR* Why){
        ++T.Checks;
        if(!OK){
            UE_LOG(LogTemp,Error,TEXT("BreakshoreFauna FAIL %s kind=%d elapsed=%.2f beat=%d bots=%d"),
                Why,T.Id,T.Elapsed,T.Pattern,F.Bots.Num());
            End(false);
        }
        return OK;
    };
    auto View=[&](const TCHAR* Label){
        ++T.Views;
        if(Screens)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("BreakshoreFauna%02d_%s.png"),T.Id,Label),false,false);
    };
    if(!Check(F.TrialMode&&F.Test&&!F.Automation&&!F.Practice&&!F.Proof.Active&&F.P&&PC&&F.Eye&&
        F.P->GetOuter()==GetTransientPackage()&&!F.SaveFail&&!F.P->SaveRevision()&&!F.TrialFail&&
        FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&F.Clock<128.f,
        TEXT("isolated disposable field")))return;
    F.Ready=true;F.Menu=false;F.Wait=.45f;
    if(F.Clock<.32f||(Screens&&FScreenshotRequest::IsScreenshotRequested()))return;
    auto& P=*F.P;
    if(!T.Ready){
        P.Wave=3;F.Seed=P.CampaignSeed=757;F.Sector();F.Wait=.45f;
        for(auto& Old:F.Bots)if(IsValid(Old.Actor))Old.Actor->Destroy();
        F.Bots.Reset();F.Opening.Active=false;F.Left=100;F.Spawn=999;F.HasBoss=F.BossPending=false;
        F.Shield=F.Evade=F.ToastTime=F.Bind=F.Fire=F.Reload=F.Swap=0;F.HP=P.MaxHP();F.SinceHit=6;
        F.GetCharacterMovement()->StopMovementImmediately();F.GetCharacterMovement()->DisableMovement();
        T.Stand=F.GetActorLocation();F.Nav.Update(T.Stand);
        F.Aim=1;F.Eye->SetFieldOfView(54);T.Ready=true;
        if(!Check(F.EnemyMotion.Active,TEXT("siege active")))return;
        return;
    }
    const float Dt=FMath::Clamp(F.Clock-Previous,.001f,.05f);
    if(T.Id>B::Forkfin){
        End(T.Rigs==4&&T.Counters==4&&T.Covers==4&&T.Releases==8&&T.Telegraphs==8&&T.Views==8&&T.Deaths==4&&
            T.Hits>0&&F.EnemyMotion.Bounds>0&&F.EnemyMotion.Bombs>=3&&F.EnemyMotion.Darts>=4);return;
    }
    if(!T.Placed){
        F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();F.ClearHazards();
        F.SetActorLocation(T.Stand);F.EnemyMotion.Pending=T.Id;
        static constexpr int Host[]={3,8,2,1};
        F.AddBot(Host[T.Id-B::Slipfin]);
        if(!Check(F.Bots.Num()==1&&F.Bots[0].Maneuver.Coastal&&F.EnemyMotion.Pending==0,TEXT("ordinary seat")))return;
        auto& Bot=F.Bots[0];
        if(!Check(Bot.Maneuver.Enabled&&Bot.Flying()==B::Flying(T.Id)&&!Bot.Boss()&&
            !Bot.Wildlife&&!Bot.Walker&&!Bot.Pack.Natural&&int(Bot.Maneuver.Kind)==T.Id,TEXT("species identity")))return;
        Bot.Scale=1;Bot.Actor->SetActorScale3D(FVector(1.));
        Bot.HP=Bot.Max=100000.f;Bot.Pattern=0;Bot.Maneuver.Elapsed=Bot.Maneuver.Grace=0;
        if(!Check(B::Probe::Park(F,Bot),TEXT("clear stage")))return;
        if(!Check(B::Probe::Rig(F,Bot),TEXT("articulated geometry and eye trace")))return;
        ++T.Rigs;T.Triangles+=Bot.Maneuver.Coastal->Triangles;
        if(!Check(B::Probe::Cover(F,Bot),TEXT("cover cancels previously advertised paths")))return;
        ++T.Covers;
        if(!Check(B::Probe::Counter(F,Bot),TEXT("eye interrupt")))return;
        ++T.Counters;T.Placed=true;T.Elapsed=0;T.Pattern=0;T.Told=-1;
        T.Viewed=T.Strike=false;F.SinceHit=5;
    }
    T.Elapsed+=Dt;F.Age+=Dt;F.SinceHit+=Dt;
    F.HP=P.MaxHP();F.Wait=0;F.UpdateEnemies(Dt);F.Wait=.45f;
    if(F.HP<P.MaxHP())++T.Hits;
    if(!Check(F.Bots.Num()==1&&T.Elapsed<21.f,TEXT("live attack timeout")))return;
    auto& Bot=F.Bots[0];
    const auto& R=*Bot.Maneuver.Coastal;
    if(!Check(F.Nav.Walkable(Bot.Pos)&&Bot.Actor->GetActorLocation().Equals(Bot.At(85),.15),TEXT("walkable and attached")))return;
    const auto Focus=FMath::Lerp(B::Body(Bot),B::Lens(Bot),.31);
    const auto EyePos=F.Eye->GetComponentLocation();
    PC->SetControlRotation((Focus-EyePos).Rotation());
    const float Fov=FMath::Clamp(24000.f/FMath::Max(304.f,float(FVector::Dist(Focus,EyePos))),36.f,86.f);
    F.Eye->SetFieldOfView(FMath::FInterpTo(F.Eye->FieldOfView,Fov,Dt,7.f));
    if(Film)FReel::Capture(F,FReel::Foe(5+T.Id-B::Slipfin),T.Elapsed-.19f,88,18,Bot.Pattern>=1);
    if(R.Armed&&Bot.Wind>0&&R.Mask){
        if(T.Told!=Bot.Pattern){++T.Telegraphs;T.Told=Bot.Pattern;T.Pin=R.Pin[0];}
        else if(!Check(T.Pin.Equals(R.Pin[0],.01),TEXT("stable targeting")))return;
        if(!T.Viewed&&Bot.Wind<Bot.WindMax*.51f){View(TEXT("Tell"));T.Viewed=true;}
    }
    if(Bot.Pattern!=T.Pattern){
        if(!Check(Bot.Pattern==T.Pattern+1&&R.Releases==Bot.Pattern&&Bot.Pattern<=2,TEXT("single release")))return;
        ++T.Releases;T.Pattern=Bot.Pattern;
        Bot.Attack=Film&&Bot.Pattern==2?8.f:FMath::Min(Bot.Attack,.95f);
    }
    if(!T.Strike&&Bot.Pattern==2&&Bot.Maneuver.Shot>.55f){View(TEXT("Strike"));T.Strike=true;return;}
    if(Bot.Pattern==2&&!Bot.Maneuver.Busy()){
        if(Film&&T.Elapsed<5.28f)return;
        if(!Check(T.Strike&&T.Viewed&&R.Hits<=1,TEXT("both visible attacks and single-contact charge")))return;
        F.Damage(0,Bot.Max*4,true);
        if(!Check(F.Bots.IsEmpty(),TEXT("teardown")))return;
        ++T.Deaths;++T.Id;T.Placed=false;
    }
}
#endif
