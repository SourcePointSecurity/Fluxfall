#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "StageRecovery.h"
#include "SignalPlan.h"
#include "BasinPlan.h"
#include "TheatrePlan.h"
#include "PassagePlan.h"
#include "WatchPlan.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace Waywatch
{
struct FProbe
{
    TWeakObjectPtr<AField> Owner;
    int Step=0,Venue=0,Hidden=0,Warnings=0,Obstructions=0,Anchors=0,Controls=0;
    bool Done=false;
};

// Physical query-only boxes live for one synchronous sample. Never add them
// to the arena flood, which lets a lane obstruct *after* navigation is built.
struct FObstacles
{
    UWorld* World;
    TArray<AActor*> Fixtures;
    explicit FObstacles(UWorld* W):World(W){}
    void Clear()
    {
        for(auto* A:Fixtures)if(IsValid(A)){A->SetActorEnableCollision(false);A->Destroy();}
        Fixtures.Reset();
    }
    ~FObstacles(){Clear();}
    void Box(FVector At,FVector Size,ECollisionChannel Channel=ECC_Pawn)
    {
        AActor* A=World->SpawnActor<AActor>();
        Fixtures.Add(A);
        auto* Part=NewObject<UBoxComponent>(A);
        A->SetRootComponent(Part);
        Part->InitBoxExtent(Size);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Part->SetCollisionResponseToAllChannels(ECR_Ignore);
        Part->SetCollisionResponseToChannel(Channel,ECR_Block);
        Part->SetCanEverAffectNavigation(false);
        Part->SetWorldLocation(At);
        Part->RegisterComponent();
    }
    void Fill(FVector At){Box(At+FVector(0,0,100),FVector(85,85,80));}
    void Screen(FVector At)
    {
        for(int S:{-1,1})
        {
            Box(At+FVector(S*128.,0,0),FVector(5,146,330),ECC_Visibility);
            Box(At+FVector(0,S*128.,0),FVector(146,5,330),ECC_Visibility);
        }
    }
};

static void Release(AField& F)
{
    F.Lantern.Ticket.Frame=-1;
    F.Estuary.Visiting=false;F.Estuary.Area=-1;
    F.Opera.Pass.Show=-1;
    F.Passage.Ticket.Room=0;
    F.Redoubt.Travel=false;
}
static bool Match(const StageRecovery::FPosts& Posts,const FFluxNav& Nav,FVector Actual)
{
    if(!StageRecovery::Footprint(Nav,Actual))return false;
    if(Posts.Flank&&Posts.Flank->Equals(Actual,1.))return true;
    for(int K=0;K<Posts.Count;++K)
    {
        const auto& Spot=Posts.Spot(K);
        if(FMath::Abs(Spot.Z-Actual.Z)<1.&&FVector::Dist(Spot,Actual)<(Posts.LanternRoof?2010.:996.)&&Nav.Line(Spot,Actual))return true;
    }
    return false;
}

static const TCHAR* Case(AField& F,FProbe& R,int Pass)
{
    // One state per editor frame. Cases 0..47 cover all room / variant /
    // entry-lane combinations. The last case is ordinary layered terrain.
    auto* World=F.GetWorld();
    const int Show=Pass<12?Pass/4:-1;
    const int Run=Pass>=12&&Pass<30?(Pass-12)/2:-1;
    const bool Signal=Pass>=30&&Pass<33;
    const bool Grove=Pass>=33&&Pass<36;
    const int Fort=Pass>=36&&Pass<48?(Pass-36)/4:-1;
    const int Sub=Show>=0?Pass%4:Run>=0?1+(Pass%2):Signal?Pass-30:Grove?Pass-33:Pass%4;
    Release(F);
    for(auto& Unit:F.Bots){StormWarden::Silence(Unit);if(Unit.Actor)Unit.Actor->Destroy();}
    F.Bots.Reset();
    BuildArena(World,8663,1,false,false,false,false,false,false,false,1,false,false,false,-1,-1,Signal,Grove,Show,Run,Fort);
    if(Show>=0)TheatrePlan::Set(World,Sub,0,false);
    if(Run>=0)PassagePlan::Set(World,Sub==2?7:0,false,Sub==2,false);
    F.Nav.Init(World);
    F.Doorways.Reset(F);
    FVector At=FVector::ZeroVector;
    const FVector* Anchor=nullptr;
    int Expected=0;
    if(Show>=0)
    {
        const auto* S=TheatrePlan::Read(World);if(!S)return TEXT("theatre");
        At=S->Goal[Sub];Anchor=S->Spawn[Sub];Expected=6;
    }
    else if(Run>=0)
    {
        const auto* S=PassagePlan::Read(World);if(!S)return TEXT("passage");
        At=Sub==1?S->Center:S->Boss;Anchor=Sub==1?S->Spawn:S->FinalSpawn;Expected=6;
    }
    else if(Signal)
    {
        const auto* S=SignalPlan::Read(World);if(!S)return TEXT("lighthouse");
        At=S->Goal[Sub];Anchor=S->Spawn+2*Sub;Expected=2;
    }
    else if(Grove)
    {
        const auto* S=BasinPlan::Read(World);if(!S)return TEXT("ward");
        At=S->Ward[Sub].Start;Anchor=S->Ward[Sub].Spawn;Expected=4;
    }
    else if(Fort>=0)
    {
        const auto* S=WatchPlan::Read(World);if(!S)return TEXT("fort");
        At=S->Player;Anchor=S->Spawn+2*Sub;Expected=2;
    }
    F.SetActorLocation(At+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
    F.Nav.Update(F.GetActorLocation());
    F.AddBot(0);
    if(F.Bots.Num()!=1)return TEXT("spawn");
    auto& B=F.Bots[0];
    auto& D=F.Doorways;
    if(Show>=0){F.Opera.Pass.Show=Show;F.Opera.House=Sub;}
    if(Run>=0){F.Passage.Ticket.Room=Sub;F.Passage.Ticket.Venue=Run;}
    if(Signal){F.Lantern.Ticket.Frame=0;F.Lantern.Ticket.Stage=Sub;}
    if(Grove){F.Estuary.Visiting=true;F.Estuary.Area=Sub;}
    if(Fort>=0){F.Redoubt.Ticket.Site=Fort;F.Redoubt.Area=Fort;F.Redoubt.Travel=true;}
    const float Dt=1.f/60;
    FObstacles Block(World);
    if(!Anchor)
    {
        if(StageRecovery::Staged(F))return TEXT("stale mission");
        B.Blocked=3.f;
        Block.Screen(F.Eye->GetComponentLocation());
        D.Recover(F,B,Dt);
        if(D.Rescues!=1||B.Attack<1.42f||!F.Nav.Connected(B.Pos)||FVector::Dist2D(B.Pos,At)<1800.)return TEXT("district return");
        ++R.Controls;return nullptr;
    }
    B.VaultGuard=0;B.Breach.Door=Sub;
    const auto Posts=StageRecovery::For(F,B);
    if(Posts.Count!=Expected||Posts.At!=Anchor)return TEXT("stage assignment");
    auto Rearm=[&](){
        B.Pos=B.Prev=Anchor[0];B.Blocked=4;B.Attack=.1f;B.Readiness=.5f;
        B.Actor->SetActorLocation(B.At(85));B.Door=DoorPlay::FUnit{};
    };
    Rearm();
    B.Type=33+Pass%3;
    D.Recover(F,B,Dt);
    if(!B.Pos.Equals(Anchor[0])||D.Rescues||D.Announced||B.Blocked>0)return TEXT("anchored boss");
    ++R.Anchors;
    B.Type=0;
    Rearm();
    Block.Fill(B.Pos);
    Block.Screen(F.Eye->GetComponentLocation());
    D.Recover(F,B,Dt);
    if(D.Rescues)
    {
        if(!Match(Posts,F.Nav,B.Pos)||B.Readiness!=0||B.Attack<1.42f||FVector::Dist2D(B.Pos,At)<1800.)return TEXT("hidden arrival");
        ++R.Hidden;
    }
    else if(!D.Announced)return TEXT("hidden fallback");
    // Occupy all normal posts. Any usable offset must be announced,
    // including a return on the small upper lantern floor.
    Block.Clear();
    for(int I=0;I<Posts.Count;++I)Block.Fill(Anchor[I]);
    if(Posts.Flank)Block.Fill(*Posts.Flank);
    Rearm();
    const int Count=D.Rescues;
    D.Recover(F,B,Dt);
    if(B.Door.Warning<1.26f||Count!=D.Rescues||!Match(Posts,F.Nav,B.Door.Arrival))return TEXT("announced offset");
    const FVector Pending=B.Door.Arrival;
    Block.Fill(Pending);
    const float Needed=B.Door.Warning;
    for(int I=0;I<120&&B.Door.Warning>0;++I)D.Recover(F,B,Dt);
    if(Count!=D.Rescues||B.Door.Warning>0||B.Door.Retry<=0)return TEXT("late obstacle");
    ++R.Obstructions;
    Block.Clear();
    for(int I=0;I<Posts.Count;++I)Block.Fill(Anchor[I]);
    if(Posts.Flank)Block.Fill(*Posts.Flank);
    for(int I=0;I<30&&B.Door.Warning<=0;++I)D.Recover(F,B,Dt);
    if(B.Door.Warning<1.26f)return TEXT("re-arm");
    int Elapsed=0;
    while(Elapsed<120&&Count==D.Rescues){D.Recover(F,B,Dt);++Elapsed;}
    if(Count+1!=D.Rescues||B.Attack<1.42f||B.Blocked>0||B.Readiness>0||!Match(Posts,F.Nav,B.Pos)||
       FVector::Dist2D(At,B.Pos)<1800.||Elapsed*Dt+.01f<Needed)return TEXT("announced arrival");
    ++R.Warnings;
    UE_LOG(LogTemp,Display,TEXT("Waywatch stage %d floor %.0f berth %s warning %.2f"),Pass,At.Z,*B.Pos.ToString(),Needed);
    return nullptr;
}
}

void FluxWaywatch(AField& F,float Previous)
{
    static Waywatch::FProbe S;
    if(Previous<=0||S.Owner.Get()!=&F){S=Waywatch::FProbe{};S.Owner=&F;}
    if(S.Done||F.Clock<.28f)return;
    auto Finish=[&](const TCHAR* Why){
        S.Done=true;F.TrialFail=F.TrialFail||Why!=nullptr;
        if(Why){UE_LOG(LogTemp,Error,TEXT("Waywatch FAIL case=%d %s"),S.Step,Why);}
        else {UE_LOG(LogTemp,Display,TEXT("Waywatch complete PASS stages=48 controls=%d announced=%d hidden=%d anchored=%d blocked=%d"),
            S.Controls,S.Warnings,S.Hidden,S.Anchors,S.Obstructions);}
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||F.Automation||!F.P||
        !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Finish(TEXT("isolated offscreen only"));return;}
    F.Menu=true;F.Ready=true;F.P->JourneyId=1;F.SavePending=false;
    F.GetCharacterMovement()->DisableMovement();
    const auto* Why=Waywatch::Case(F,S,S.Step);
    Waywatch::Release(F);
    if(Why){Finish(Why);return;}
    if(++S.Step==49)Finish(S.Controls==1&&S.Warnings==48&&S.Hidden>=24&&S.Anchors==48&&S.Obstructions==48?nullptr:TEXT("coverage"));
}
#endif

