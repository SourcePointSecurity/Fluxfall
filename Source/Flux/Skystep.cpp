#include "Skystep.h"
#include "SkystepCorridors.h"
#include "Field.h"
#include "Rainfront.h"
#include "Breakshore.h"
#include "Wildcoast.h"
#include "Causeway.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);
UMaterialInstanceDynamic* FluxLoadTread(UProceduralMeshComponent* Mesh);

namespace Skystep
{
static const TCHAR* const Files[]={TEXT("skystep_alloy"),TEXT("skystep_weapon"),TEXT("skystep_tome")};
const TCHAR* FTrail::Title(int K)
{
    static const TCHAR* const Labels[]={TEXT("12 ALLOY"),TEXT("WEAPON CASE"),TEXT("SPELL TOME")};
    return Labels[K];
}
FLinearColor FTrail::Color(int K)
{
    return K==0?FLinearColor(1,.65f,.17f):K==1?FLinearColor(.21f,1,.86f):FLinearColor(.81f,.57f,1);
}
bool FFlight::Claimed(const UFluxSave& P)const
{
    return P.SkystepWave==P.Wave&&(P.SkystepMask&(1<<Prize))!=0;
}

void FFlight::Signal(const AField& F,int Step,bool Nearby)
{
    if(!Chevron[0].IsValid())return;
    const int Power=FMath::Clamp(F.OutputCab.Applied.Flash,0,100);
    const bool Paid=F.Proof.Active?Step>=Steps:Claimed(*F.P);
    if(Paid)Step=-2;
    // Only the upcoming tread breathes. Static in reduced motion or at zero
    // flash, and no animation work on distant structures or spent climbs.
    const bool Live=!Paid&&Step>=0&&Step<Steps&&Nearby&&F.Tune[6]>0&&Power>0;
    const int Phase=Live?FMath::RoundToInt32(7.5+7.5*FMath::Cos(F.Age*4.6)):0;
    const int Stamp=(Step+3)*2048+Power*16+Phase;
    if(Stamp==LastTone)return;
    LastTone=Stamp;
    const FLinearColor Dyes[]={FLinearColor(1.f,.44f,.052f),FLinearColor(.056f,1.f,.78f),FLinearColor(.6f,.29f,1.f)};
    const float Scale=FluxOutput::Signal(Power);
    for(int N=0;N<Steps;++N)if(auto* Lamp=Chevron[N].Get())
    {
        const float Energy=N==Step?3.1f+.065f*Phase*FluxOutput::Lamp(Power):N<Step?.6f:Step>=0?1.04f:2.25f;
        const auto Hue=Paid?FLinearColor(.21f,.37f,.43f):Dyes[Prize]*Energy;
        Lamp->SetVectorParameterValue(TEXT("Color"),Hue*Scale);
    }
}

void FFlight::Build(AField& F)
{
    auto* Body=F.GetWorld()->SpawnActor<AActor>();
    if(!Body)return;
    Owner=Body;
    auto* Mount=NewObject<USceneComponent>(Body);
    Body->SetRootComponent(Mount);
    Mount->SetCanEverAffectNavigation(false);
    Mount->RegisterComponent();
    Body->SetActorLocation(Foot);
    const FRotator Yaw=Direction.Rotation();
    auto Art=[&](const TCHAR* Name,FVector Point,FRotator Angle,int Tread=-1)
    {
        auto* Piece=NewObject<UProceduralMeshComponent>(Body);
        Piece->SetupAttachment(Mount);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetGenerateOverlapEvents(false);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetRelativeLocationAndRotation(Point-Foot,Angle);
        if(Tread>=0)Chevron[Tread]=FluxLoadTread(Piece);
        else FluxLoadMesh(Piece,Name);
        Piece->RegisterComponent();
        return Piece;
    };
    for(int N=0;N<Steps;++N)
    {
        const auto Spot=At(N);
        // A single sealed physics shape per planted stack. The tread stays
        // flat up to the edge even over bolts, seams and recessed latches.
        auto* Pad=NewObject<UBoxComponent>(Body);
        Pad->SetupAttachment(Mount);
        Pad->SetCanEverAffectNavigation(false);
        Pad->SetGenerateOverlapEvents(false);
        Pad->InitBoxExtent(FVector(Run*.5,HalfWidth,Spot.Z*.5));
        Pad->SetRelativeLocationAndRotation(Spot-Foot-FVector(0,0,Spot.Z*.5),Yaw);
        Pad->SetCollisionObjectType(ECC_WorldStatic);
        Pad->SetCollisionResponseToAllChannels(ECR_Block);
        Pad->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Pad->SetCanEverAffectNavigation(false);
        Pad->CanCharacterStepUpOn=ECB_Yes;
        Pad->RegisterComponent();
        Block[N]=Pad;
        if(FApp::CanEverRender())
        {
            for(int J=0;J<=N;++J)
                Art(TEXT("skystep_hull"),Spot-FVector(0,0,(J+1)*Riser),Yaw);
            Art(TEXT("skystep_tread"),Spot-FVector(0,0,Riser),Yaw,N);
        }
    }
    Signal(F,-1,false);
    if(FApp::CanEverRender()&&!F.Proof.Active&&!Claimed(*F.P))
    {
        auto* M=Art(Files[Prize],PrizeAt(),Yaw+FRotator(0,90,0));
        M->SetCastShadow(false);
        Badge=M;
    }
}

void ClearWorld(UWorld* World)
{
    if(!World)return;
    // Each platform has its own collision owner. Clear the route and its
    // boxes together even on the direct range and venue replacement paths.
    for(TActorIterator<AField> It(World);It;++It)It->SkySteps.Reset();
}

void FTrail::Reset()
{
    for(auto& R:Routes)if(auto* Owner=R.Owner.Get())Owner->Destroy();
    Routes.Reset();
    Lesson=Direct=false;Targets=Contacts=0;FinishAt=0;
    Last=Active=Focus=-1;
    Next=0;
    Time=Held=0;
    Notice.Reset();
}

void FTrail::Range(AField& F)
{
    if(!F.Proof.Active||!F.Practice||!F.P||F.P==F.Story||!Routes.IsEmpty()||
       F.Proof.Setup.Lane!=0||F.Proof.Setup.Wing||F.Proof.GardenActive()||
       F.Proof.ClassLabActive()||F.Proof.Exercise.Enabled||FParse::Param(FCommandLine::Get(),TEXT("ClassicSkystep")))return;
    // Use only the rear walkway. Leave the firing line, bank and all three
    // plate distances unchanged so an ordinary damage comparison is valid.
    FFlight Air;
    Air.Foot=FVector(-393,-180,0);Air.Direction=FVector::RightVector;
    Air.Prize=1;Air.Steps=3;
    Air.Build(F);
    if(!Air.Owner.IsValid())return;
    Routes.Add(Air);
    Lesson=true;
    Contacts=F.Proof.Current.Hits;
}

int32 FTrail::Plant(const AField& F) const
{
    if(Lesson&&Routes.Num()==1&&F.GetCharacterMovement()->IsMovingOnGround())
    {
        const auto* Ground=F.GetMovementBaseObject();
        const auto& R=Routes[0];
        if(Ground)for(int I=0;I<R.Steps;++I)if(Ground==R.Block[I].Get())return I;
    }
    return INDEX_NONE;
}
int32 FTrail::Release(const AField& F) const
{
    return Targets==Plant(F)?Targets:INDEX_NONE;
}
void FTrail::Contact(const AField& F,int32 Tread)
{
    if(Lesson&&F.Proof.Active&&F.Proof.Current.Live()&&Tread==Targets&&Targets<3)Direct=true;
}

void FTrail::Score(AField& F)
{
    if(!Lesson||!F.Proof.Active||!F.Practice||!F.P||F.P==F.Story||Routes.Num()!=1)return;
    const auto& Clock=F.Proof.Current;
    // Release stamps the planted tread before the projectile travels.
    // Only a direct gun contact can cash it, independently of splash DPS.
    const bool Hit=Direct;
    Direct=false;
    Contacts=Clock.Hits;
    if(!F.Ready||F.Menu||F.Dead||F.Proof.Console||Clock.Interrupted||F.Proof.Pending)return;
    auto& R=Routes[0];
    const int32 Touch=Plant(F);
    if(Touch==Targets&&Last!=Touch&&!Clock.Done)
    {
        FluxSoundAtGain(F.GetWorld(),11,.20f);
        F.LineOps.Feedback(F,.08f,.035f,false);
    }
    Last=Touch;
    if(Hit&&Clock.Started&&Targets<R.Steps)
    {
        ++Targets;
        const bool Clear=Targets==R.Steps;
        if(Clear)FinishAt=Clock.Elapsed;
        FluxSoundAtGain(F.GetWorld(),Clear?16:13,Clear?.49f:.32f);
        F.LineOps.Feedback(F,Clear?.16f:.11f,Clear?.06f:.04f,Clear);
        const float Strength=FluxOutput::Lamp(F.OutputCab.Applied.Flash);
        if(Strength>0&&F.Tune[6]>0&&FApp::CanEverRender())
        {
            const auto Start=R.At(Targets-1)+FVector(0,0,6);
            for(int S:{-1,1})
            {
                const auto Rim=Start+FVector(S*145.,0,0);
                F.TraceLight(Rim-FVector(0,100,0),Rim+FVector(0,100,0),1,2.2f*Strength,.22f);
            }
        }
    }
    R.Signal(F,Targets,!Clock.Done);
}

void FTrail::Plan(AField& F)
{
    Reset();
    UWorld* W=F.GetWorld();
    if(!W||!F.P||F.Practice||F.Proof.Active||F.Nav.Layered()||FParse::Param(FCommandLine::Get(),TEXT("ClassicSkystep")))return;
    auto& Nav=F.Nav;
    // Candidate selection uses a private stream. Checkpoints and cleared
    // cache bits never change the candidate sites or the combat RNG.
    FRandomStream Rand(uint32(F.LayoutSeed)^0x6ac1e956u);
    const int Order=Rand.RandRange(0,Styles-1);
    const int Cycle=Rand.RandRange(0,1)?1:2;
    TArray<FVector> Protected=FluxObjectiveSites(W);
    Protected.Append(FluxSurveySites(W));
    for(int N=0;N<24;++N)Protected.Add(FluxSpawn(W,N));
    for(const auto& Item:F.Supplies)if(Item.Type!=4)Protected.Add(Item.Pos);
    for(const auto& Rect:FluxMap(W))if(Rect.Kind==2)Protected.Add(Rect.Center);
    // Pools and ward sites have no blocking volume of their own.
    TArray<FVector,TInlineAllocator<12>> Waters;
    if(const auto* Tide=Rainfront::Find(W);Tide&&Tide->Sites.Ready())
        for(const auto& Lake:Tide->Sites.Lake)Waters.Add(Lake);
    if(const auto* Coast=Wildcoast::Find(W);Coast&&Coast->SitesPlan.Active())
        for(const auto& Well:Coast->SitesPlan.Wells)Waters.Add(Well);
    if(const auto* Bells=Causeway::Find(W);Bells&&Bells->Sites.Active())
        for(const auto& Bell:Bells->Sites.Bells)Waters.Add(Bell);
    // A relay needs a clear entrance as well as an unoccupied centre. The
    // additional reservations only exist in newly generated wide districts.
    if(const auto* Shore=Breakshore::Find(W))
        for(int I=0;I<Shore->Sites.Num;++I)Waters.Add(Shore->Sites.Pad[I]);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(SkystepSite),false,&F);
    const auto Clear=[&](FVector Center,FVector Half)
    {
        const auto Box=FCollisionShape::MakeBox(Half);
        return !W->OverlapBlockingTestByChannel(Center,FQuat::Identity,ECC_Visibility,Box,Query)&&
               !W->OverlapBlockingTestByChannel(Center,FQuat::Identity,ECC_Pawn,Box,Query);
    };
    auto Try=[&](FFlight R)
    {
        if(Routes.Num()>=Styles)return false;
        R.Prize=(Order+Cycle*Routes.Num())%Styles;
        const auto Launch=R.Launch();
        if(!Nav.Walkable(Launch)||Launch.Size2D()<1800.||!Clear(Launch+FVector(0,0,240),FVector(225,225,225)))return false;
        FBox Extents(ForceInit);
        for(int J=0;J<R.Steps;++J)
        {
            const auto Top=R.At(J);
            if(Top.Size2D()<1950.||FMath::Max(FMath::Abs(Top.X),FMath::Abs(Top.Y))>9340.||
               (FMath::Abs(Top.Y)<650.&&Top.X>-700.&&Top.X<3480.))return false;
            if(Protected.ContainsByPredicate([&](FVector P){return FVector::DistSquared2D(Top,P)<765.*765.;}))return false;
            for(const auto& Route:Routes)if(FVector::DistSquared2D(Top,Route.At(Route.Steps/2))<2480.*2480.)return false;
            if(Waters.ContainsByPredicate([&](FVector P){return FVector::DistSquared2D(Top,P)<975.*975.;}))return false;
            if(!Nav.Walkable(Top)||(!R.Bridge&&Highline::Reserved(Nav.Spans,Top,490.)))return false;
            const FVector Ground(Top.X,Top.Y,0);
            for(const auto& Rect:FluxMap(W))
                if(Rect.Kind==2&&FMath::Abs(Ground.X-Rect.Center.X)<Rect.Half.X+340.&&
                   FMath::Abs(Ground.Y-Rect.Center.Y)<Rect.Half.Y+340.)return false;
            Extents+=Ground;
        }
        // Keep wide aisles on either flank and clear the full jump arc.
        // Only a bridge's far face is allowed to meet a low parapet.
        const FVector Center=Extents.GetCenter()+FVector(0,0,390.)-R.Direction*(R.Bridge?110.:0.);
        const FVector Wide=R.Direction.GetAbs()*(R.Bridge?286.:392.)+
            FVector(R.Direction.Y,R.Direction.X,0).GetAbs()*378.+FVector(0,0,375.);
        const FVector Reach=Extents.GetExtent()+Wide;
        if(!Clear(Center,Reach))return false;
        if(R.Bridge&&!Clear(R.At(R.Steps-1)+R.Direction*291.+FVector(0,0,291),FVector(174,174,157)))return false;

        // Reject a site if its collision would disconnect even one previously
        // reachable, unobstructed cell from the district's ground network.
        if(!KeepsLanes(F,R))return false;
        FFluxNav Probe=Nav;
        Probe.Update(FVector::ZeroVector);
        if(!Probe.Connected(Launch))return false;
        TArray<int32> Prior=Probe.Next;
        for(int J=0;J<R.Steps;++J)
        {
            const auto Top=R.At(J);
            const FVector Half=R.Direction.GetAbs()*(Run*.5)+FVector(R.Direction.Y,R.Direction.X,0).GetAbs()*HalfWidth;
            Probe.MarkCover(FTransform(FQuat::Identity,Top-FVector(0,0,Top.Z*.5),FVector(Half.X/50.,Half.Y/50.,Top.Z/100.)));
        }
        Probe.CachedStart=INDEX_NONE;
        Probe.Update(FVector::ZeroVector);
        if(!Probe.Connected(Launch))return false;
        for(int I=0;I<Prior.Num();++I)if(Prior[I]!=INDEX_NONE&&!Probe.Blocked[I]&&Probe.Next[I]==INDEX_NONE)return false;
        R.Build(F);
        if(!R.Owner.IsValid())return false;
        Nav=MoveTemp(Probe);
        Routes.Add(R);
        return true;
    };
    const int Shift=Nav.Spans.IsEmpty()?0:Rand.RandRange(0,Nav.Spans.Num()-1);
    // The open shoulder alternates with the solid firebreak on each end.
    // The last jump clears the 71 cm low rail onto an existing 3.6 m deck.
    for(int I=0;I<Nav.Spans.Num()&&Routes.Num()<2;++I)
    {
        const auto& Bridge=Nav.Spans[(Shift+I)%Nav.Spans.Num()];
        const int Which=Rand.RandRange(0,1)?1:-1;
        for(int Side:{Which,-Which})
        {
            FFlight R;R.Bridge=true;R.Steps=4;
            const double X=-Side*Bridge.HalfDeck()*.5;
            R.Foot=Bridge.At(X,Side*(Highline::Lane+80.+Run*3.5),0);
            R.Direction=Bridge.Vertical?FVector(Side,0,0):FVector(0,-Side,0);
            R.Bend=Rand.RandRange(-1,1)*64;
            if(Try(R))break;
        }
    }
    const int Initial=Rand.RandRange(0,3);
    constexpr int DX[]={1,0,-1,0}, DY[]={0,1,0,-1};
    for(int Attempt=0;Attempt<188&&Routes.Num()<Styles;++Attempt)
    {
        const int D=(Initial+Attempt)%4;
        FFlight R;
        R.Direction=FVector(DX[D],DY[D],0);
        R.Steps=Attempt<107?3:2;
        R.Bend=Rand.RandRange(-1,1)*84;
        const int Distance=Attempt<40?5200:8580;
        R.Foot=FVector(20*Rand.RandRange(-Distance/20,Distance/20),20*Rand.RandRange(-Distance/20,Distance/20),0);
        Try(R);
    }
    UE_LOG(LogTemp,Display,TEXT("Skystep flights=%d seed=%d"),Routes.Num(),F.LayoutSeed);
}
void FTrail::Land(AField& F,int Index,int Step)
{
    if(!F.P||F.Practice||F.Proof.Active||!Routes.IsValidIndex(Index)||F.Menu||F.Dead||F.Clear||!F.Ready||F.HP<=0)return;
    auto& R=Routes[Index];
    if(Step<0||Step>=R.Steps)return;
    // A dash can carry us onto a spent flight without touching the
    // ground between them. Disarm the old run even on a paid step.
    if(R.Claimed(*F.P)){Active=INDEX_NONE;Next=0;Time=0;return;}
    if(Step==0)
    {
        Active=Index;Next=1;Time=0;
    }
    else if(Index!=Active||Step!=Next)
    {
        Active=INDEX_NONE;Next=0;Time=0;Held=1.7f;
        Notice=TEXT("START AT THE LOW ARROW");
        Tint=Color(R.Prize);
        return;
    }
    else ++Next;
    const auto Touch=R.At(Step);
    Tint=Color(R.Prize);
    const auto Spark=FluxOutput::Lamp(F.OutputCab.Applied.Flash);
    const bool Won=Next>=R.Steps;
    if(Spark>.05f&&FApp::CanEverRender())
    {
        for(int S:{-1,1})
        {
            const FVector Edge=Touch+FVector(-R.Direction.Y,R.Direction.X,0)*(S*142.)+FVector(0,0,5);
            F.TraceLight(Edge-R.Direction*108,Edge+R.Direction*108,R.Prize==2?3:1,2.2f*Spark,.24f);
            if(Won)F.Flare(Edge,Tint*Spark,120,.37f,2,1.4f);
        }
    }
    F.LineOps.Feedback(F,Won?.18f:.085f,Won?.073f:.036f,Won);
    if(!Won)
    {
        FluxSoundAtGain(F.GetWorld(),Step==0?11:13,.29f);
        Held=0;Notice.Reset();
        return;
    }
    auto& P=*F.P;
    const bool Swift=Time<=R.Par();
    if(P.SkystepWave!=P.Wave) { P.SkystepWave=P.Wave;P.SkystepMask=0; }
    P.SkystepMask|=1<<R.Prize;
    if(auto* M=R.Badge.Get())M->DestroyComponent();
    R.Badge.Reset();
    R.Signal(F,-1,false);
    if(Swift)P.GrantAlloy(5);
    // Reward IDs have their own claim bits. They do not count towards
    // the indoor-cache bounty or use up a real cache on the minimap.
    if(R.Prize==0)P.GrantAlloy(12);
    else if(R.Prize==1)F.Prize(P.RollLoot(true,VaultTrail::ESource::Elite),Touch+FVector(0,0,110));
    else F.GrantTome(Touch+FVector(0,0,110),true);
    FluxSoundAtGain(F.GetWorld(),16,.51f);
    Notice=FString::Printf(TEXT("%s   /   %s%s"),Swift?TEXT("SWIFT"):TEXT("ASCENT"),Title(R.Prize),Swift?TEXT("   +5 ALLOY"):TEXT(""));
    F.SavePending=true;
    Held=2.7f;
    Active=INDEX_NONE;Next=0;Time=0;
}
void FTrail::Tick(AField& F,float Dt)
{
    if(Lesson||Routes.IsEmpty()||!F.Ready||F.Menu||F.Dead||F.Clear||F.Wait>0||!F.P||F.HP<=0||F.Practice||F.Proof.Active||Dt<=0)return;
    if(Active>=0)Time+=Dt;
    Held=FMath::Max(0.f,Held-Dt);
    const auto Eye=F.Eye->GetComponentLocation();
    const auto Forward=F.GetControlRotation().Vector();
    const auto* Ground=F.GetCharacterMovement()->IsMovingOnGround()?F.GetMovementBaseObject():nullptr;
    const bool Move=F.Tune[6]>0;
    int Touch=-1;
    double Best=-1.;
    const int PreviousFocus=Focus;
    Focus=-1;
    for(int I=0;I<Routes.Num();++I)
    {
        auto& R=Routes[I];
        if(!R.Owner.IsValid())continue;
        if(Ground)for(int N=0;N<R.Steps;++N)
            if(Ground==R.Block[N].Get())Touch=I*MaxPads+N;
        const bool Pin=F.Guideway.Mode==FBreadcrumbs::EFocus::Ascent&&F.Guideway.Climb==I;
        R.Signal(F,Active==I?Next:Pin||PreviousFocus==I?0:-1,FVector::DistSquared2D(Eye,R.Foot)<2400.*2400.);
        if(R.Claimed(*F.P))continue;
        if(auto* Badge=R.Badge.Get())
        {
            const FVector Offset=Eye-R.PrizeAt();
            if(Offset.SizeSquared()<FMath::Square(6400.))
            {
                const double Phase=Move?F.Age*2.9+I*3.1:0.;
                const double Yaw=Offset.Rotation().Yaw+90.+FMath::Sin(Phase*.49)*21.;
                Badge->SetWorldLocationAndRotation(R.PrizeAt()+FVector(0,0,11.*FMath::Sin(Phase)),
                    FRotator(0,Yaw,Move?4.*FMath::Sin(Phase*1.42):0.));
            }
        }
        if(Active>=0||Held>0||F.Aim>.27f)continue;
        if(F.Guideway.Mode==FBreadcrumbs::EFocus::Ascent&&!Pin)continue;
        const auto Look=R.At(0)+FVector(0,0,94);
        const auto To=Look-Eye;
        const double Range=To.Size();
        if(Range>2700||Range<142)continue;
        const double Dot=(To|Forward)/Range;
        const double Score=Dot-.00007*Range;
        if(Dot>.78&&Score>Best&&!F.GetWorld()->LineTraceTestByChannel(Eye,Look,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
        {
            Focus=I;Best=Score;
        }
    }
    // Use the actual supporting primitive, never XY or a passing jump.
    // Airborne frames keep the previous step. Landing elsewhere disarms it.
    if(Ground&&Touch!=Last)
    {
        Last=Touch;
        if(Touch>=0)Land(F,Touch/MaxPads,Touch%MaxPads);
        else { Active=-1;Next=0;Time=0; }
    }
}
}
