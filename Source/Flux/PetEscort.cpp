#include "PetEscort.h"
#include "EscortPrivate.h"
#include "EscortTerrain.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformTime.h"
#include "ProceduralMeshComponent.h"

namespace Escort
{
namespace
{
bool CanShow(const AField& F)
{
    return F.Eye&&F.GetController()&&F.Pets.Playing(F)&&(!F.Story||F.Proof.PowersActive())&&!F.HeroPage&&
        !F.PetDesk.Active&&!F.Deck.Visible&&!F.Showcase&&!F.AirGate.Open;
}

int BondOf(const AField& F,int Id)
{
    return FieldPet::Level(FieldPet::XP(*F.P,Id));
}
int TierOf(int Bond){return Bond>=12?2:Bond>=6?1:0;}

#include "BondDisplay.inl"

static void Hide(FEscortRuntime& R,bool Hidden)
{
    if(R.Hidden==Hidden)return;
    R.Hidden=Hidden;
    if(Hidden)R.Mouth=FVector::ZeroVector;
    if(R.Actor.IsValid())R.Actor->SetActorHiddenInGame(Hidden);
}

static void Free(FEscortRuntime& R)
{
    if(auto* Sign=R.Emblem.Get())Sign->DestroyComponent();
    if(R.Ground)GroundPet::Release(*R.Ground);
    if(R.Air)SkyPet::Release(*R.Air);
    if(R.Shore)ShoreRig::Free(*R.Shore);
    if(R.Actor.IsValid())R.Actor->Destroy();
    R=FEscortRuntime{};
}

static bool Bind(AField& F,FEscortRuntime& R)
{
    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    Params.Owner=&F;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* World=F.GetWorld();
    if(!World||World->bIsTearingDown)return false;
    auto* A=World->SpawnActor<AActor>(Params);
    if(!IsValid(A))return false;
    R.Actor=A;
    A->SetActorHiddenInGame(true);
    A->SetActorEnableCollision(false);
    A->SetActorTickEnabled(false);
    auto* Root=NewObject<USceneComponent>(A);
    Root->SetCanEverAffectNavigation(false);
    A->SetRootComponent(Root);
    Root->RegisterComponent();
    A->SetActorLocation(F.GetActorLocation());
    if(ShoreRig::Known(R.Species))R.Shore=ShoreRig::Assemble(*A,R.Species,R.Tier);
    else if(Sky(R.Species))R.Air=SkyPet::Bind(F,*A,R.Species);
    else R.Ground=GroundPet::Bind(F,*A,R.Species);
    return R.Live();
}

struct FSceneQuery
{
    const AField& F;
    const FFluxNav& Nav;
    FEscortRuntime& Runtime;
    int Id;
    FCollisionQueryParams Tests;
    FVector Eye,View;
    bool ProbeNow=false;
    explicit FSceneQuery(AField& In,FEscortRuntime& R,const FSense& X)
        :F(In),Nav(In.Nav),Runtime(R),Id(R.Species),Tests(SCENE_QUERY_STAT(PetEscort),false,&In),
        Eye(X.Eye),View(X.Look)
    {
        Tests.AddIgnoredActor(R.Actor.Get());
    }
    void Count()
    {
#if !UE_BUILD_SHIPPING
        ++Runtime.Queries;
#endif
    }
    // The pet never participates in these sweeps. The scene is sampled
    // without a physics body, nav registration, impulses or overlap events.
    bool Clear(FVector A,FVector B,double Radius)
    {
        Count();
        return !F.GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(float(Radius)),Tests);
    }
    // The broad sphere is intentionally lifted above a ramp. A second,
    // lower sweep covers paws and the ends of the tail against low boxes.
    // Use the highest supported corner to avoid sweeping into the ramp
    // itself. A flying partner follows its actual spring and bank envelope.
    bool Hull(FVector A,FVector B,double Heading,double FlyingOffset)
    {
        if(!FieldPet::Newcomer(Id))return true;
        if(Sky(Id))return Clear(A+Lift(FlyingOffset),B+Lift(FlyingOffset+.05),Clearance(Id));
        const auto Front=Face(Heading);
        const auto Side=Right(Front);
        const FVector Size=ShoreRig::Known(Id)?FVector(Id==19?57.:48.,Id==15||Id==17?34.:24.,Id==11?27.:25.):Id==FieldPet::Rime?FVector(61,33,50):
            Id==FieldPet::Brim?FVector(62,37,25):FVector(61,33,42);
        const FVector Center=Front*(Id==FieldPet::Brim||Id==19?-11.:0.);
        auto At=[&](FVector Base)
        {
            double Rise=0;
            if(!Nav.Spans.IsEmpty())
                for(int X:{-1,1})for(int Y:{-1,1})
                {
                    const auto Corner=Base+Center+Front*(X*Size.X)+Side*(Y*Size.Y);
                    Rise=FMath::Max(Rise,Bound(Nav.OnFloor(Corner).Z-Base.Z,0.,26.));
                }
            return Base+Center+Lift(Size.Z+3.4+Rise);
        };
        const auto Start=At(A);
        const auto End=FVector::DistSquared(A,B)<.001?Start+Lift(.05):At(B);
        Count();
        return !F.GetWorld()->SweepTestByChannel(Start,End,FRotator(0.,Heading,0.).Quaternion(),
            ECC_Visibility,FCollisionShape::MakeBox(Size),Tests);
    }
    bool LowHull(FVector A,FVector B)
    {
        return Sky(Id)||!FieldPet::Newcomer(Id)||Hull(A,B,Runtime.Motion.Yaw,0);
    }
    bool FloorHit(FVector P,double& Z)
    {
        Count();
        FHitResult Hit;
        if(!F.GetWorld()->LineTraceSingleByChannel(Hit,P+Lift(32.),P-Lift(35.),ECC_Visibility,Tests)||
           Hit.bStartPenetrating||Hit.ImpactNormal.Z<.77)return false;
        Z=Hit.ImpactPoint.Z;
        return true;
    }
    bool Crowded(FVector P)const
    {
        for(const auto& B:F.Bots)
        {
            if(B.HP<=0||B.Cloaked||FMath::Abs(B.Pos.Z-P.Z)>245.)continue;
            const double Reach=B.Boss()?385.:172.;
            if(FVector::DistSquared2D(P,B.Pos)<Reach*Reach)return true;
        }
        return false;
    }
    FVector Avoid(FVector P,FVector V)const
    {
        FVector Push=FVector::ZeroVector;
        const FVector Lead=P+Limit(V*.19,109.);
        for(const auto& B:F.Bots)
        {
            if(B.HP<=0||B.Cloaked||FMath::Abs(B.Pos.Z-P.Z)>245.)continue;
            const double Reach=B.Boss()?325.:143.;
            if(FVector::DistSquared2D(B.Pos,Lead)>=Reach*Reach)continue;
            const auto D=Flat(Lead-B.Pos);
            Push+=D.GetSafeNormal2D()*((Reach-D.Size2D())*4.);
        }
        return Limit(Push,455.);
    }
    bool Obscures(FVector P,double Radius)const
    {
        // Spare the silhouette of any enemy directly behind this companion.
        // No traces per enemy. Off-axis overlap is allowed for parallax.
        const auto D=P-Eye;
        const double Ahead=Dot(D,View);
        if(Ahead<=0||Ahead*1.62<D.Size())return false;
        for(const auto& B:F.Bots)
        {
            if(B.HP<=0||B.Cloaked)continue;
            const auto Body=B.At(112)-Eye;
            const double Frac=Dot(Body,D);
            const double Mag=Body.SizeSquared();
            if(Frac<=0||Frac>=Mag||Mag<1)continue;
            const double Allow=Radius+Bound(B.Scale*45.*Frac/Mag,7.,66.);
            if((D-Body*(Frac/Mag)).SizeSquared()<Allow*Allow)return true;
        }
        return false;
    }

    void Refresh(){Runtime.PendingFoot=true;}
    void Probe(FVector P,double Yaw,double Speed,double Dt)
    {
        Runtime.FloorTimer-=Dt;
        ProbeNow=Runtime.PendingFoot||Runtime.FloorTimer<=0||
            FMath::Abs(Wrap(Yaw-Runtime.ContactYaw))>=19.||
            FVector::DistSquared2D(Runtime.ContactAt,P)>68.*68.;
        if(ProbeNow)
        {
            Runtime.PendingFoot=false;
            Runtime.ContactAt=P;
            Runtime.ContactYaw=Yaw;
            Runtime.FloorTimer=Speed>20?.082:.3;
        }
    }
    double Toe(int I,FVector P)
    {
        const double Surface=Nav.OnFloor(P).Z;
        // Cache only the difference from the mathematical terrain. Walking
        // across a slope between scans never holds an old world-space Z.
        if(ProbeNow)
        {
            double HeightNow;
            Runtime.Heights[I]=FloorHit(P,HeightNow)&&FMath::Abs(HeightNow-Surface)<18.?
                HeightNow-Surface:0.;
        }
        if(FMath::Abs(Surface-P.Z)>24.)return P.Z;
        return Surface+Runtime.Heights[I];
    }
};
}
}

void FPetEscort::Reset(AField&)
{
    if(!State)return;
    Escort::Free(*State);
    State.Reset();
}

void FPetEscort::Tick(AField& F,float Dt)
{
    using namespace Escort;
    if(!F.P||!F.Ready||((F.Practice||F.Proof.Active||F.Story)&&!F.Proof.PowersActive())||F.Dead||F.Clear||F.HP<=0||
       !FieldPet::Valid(F.P->PetSlot))
    {
        Reset(F);return;
    }
    const int Id=F.P->PetSlot;
    const int Bond=BondOf(F,Id),Tier=TierOf(Bond);
    if(State&&State->Species!=Id)Reset(F);
    if(!CanShow(F))
    {
        if(State)
        {
            Hide(*State,true);
            if(auto* Sign=State->Emblem.Get())Sign->SetVisibility(false);
        }
        return;
    }
    if(Dt<=0||!F.GetWorld())return;
    if(!State)
    {
        State=MakeShared<FEscortRuntime>();
        State->Species=Id;State->Tier=Tier;
    }
    auto& R=*State;
    if(!R.Live()||R.Tier!=Tier)
    {
        R.Retry-=Dt;if(R.Retry>0)return;
        // A promotion only changes the fittings. Keep the old position,
        // swing phase and gait history while the new sections are installed.
        const auto Previous=R.Motion;
        Free(R);R.Species=Id;R.Tier=Tier;
        R.Motion=Previous;
        if(!Bind(F,R))
        {
            Free(R);R.Species=Id;R.Tier=Tier;R.Retry=3.f;return;
        }
    }
#if !UE_BUILD_SHIPPING
    const double Start=FPlatformTime::Seconds();
    R.Queries=0;
#endif
    FSense X;
    const auto& Team=F.Pets;
    X.Dt=Bound(Dt,.00001,.05);
    const FVector SolePoint=F.GetActorLocation()-Lift(F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    X.Floor=F.Nav.OnFloor(SolePoint);
    X.Eye=F.Eye->GetComponentLocation();
    X.Look=F.GetControlRotation().Vector();
    X.Yaw=F.GetControlRotation().Yaw;
    X.Travel=Flat(F.GetVelocity());
    X.CameraSide=F.Outlands.PetLane();
    X.Target=Team.Destination;
    X.Focusing=Team.Charge>0||Team.Flash>0;
    X.Armed=F.Aim>.07f||F.Firing||F.Fire>.01f;
    X.Wind=Team.Charge>0?float(Bound(1.-Team.Charge/.33,0,1)):0.f;
    X.Strike=float(Bound(Team.Flash/.32,0,1));
    X.Joy=float(Bound(Team.Joy/.78,0,1));
    X.Reduced=F.Tune[6]<.5f;
    TGround<FSceneQuery> Query(F,R,X);
    auto& M=R.Motion;
    bool Draw=M.Tick(Query,X,Id);
    if(Draw&&FieldPet::Newcomer(Id)&&!Query.Hull(M.Feet,M.Feet,M.Yaw,M.Offset))
    {
        // Check the end of the turn, including a stationary turn against a
        // moving shutter. No stale muzzle or heel is emitted while stowed.
        M.Depart(.12);
        Draw=false;
    }
    if(M.Placed)
    {
        auto& P=M.Pose;
        P.Bond=Bond;P.Tier=Tier;
        P.LinkLeft=Team.AnswerTime>0?Team.ChargeAtHit:Team.Link.Live(Id)?Team.Link.Left:0;
        P.AnswerLeft=Team.AnswerTime;
        const auto& Art=Team.Art;
        P.ArtLoad=Art.Active()?float(Bound(Art.Time/FieldPet::Arts::Wind,0,1)*
            Bound(1.-(Art.Time-FieldPet::Arts::Wind)/.24,0,1)):0.f;
        P.ArtPulse=float(Bound(Art.Cue/.32,0,1));
        P.Flash=float(Bound(F.OutputCab.Applied.Flash*.01,0,1));
        R.Actor->SetActorLocationAndRotation(M.Root,FRotator(M.Pitch,M.Yaw,M.Roll));
        if(R.Shore)ShoreRig::Drive(*R.Shore,P,Draw?&F.Weatherline.Heels:nullptr);
        else if(R.Air)SkyPet::Pose(*R.Air,P);
        else GroundPet::Pose(*R.Ground,P,Draw?&F.Weatherline.Heels:nullptr);
        if(Draw)R.Mouth=R.Shore?ShoreRig::Port(*R.Shore):R.Air?SkyPet::Muzzle(*R.Air):GroundPet::Muzzle(*R.Ground);
    }
    Hide(R,!Draw);
    // The first-sighting cue gets time on screen even after a long sprint,
    // early ADS or a deployment behind cover. No extra trace is needed.
    if(Draw&&F.Aim<.1f&&F.Shock<=0&&!Team.Art.Active()&&!Team.Art.Meter.Ready()&&
        Team.LabelTime<6.5f&&((R.Mouth-X.Eye)|X.Look)>155.)
        F.Pets.LabelTime+=float(X.Dt);
    if(!ShowArt(F,R)&&R.Emblem.IsValid())R.Emblem->SetVisibility(false);
#if !UE_BUILD_SHIPPING
    R.PeakQueries=FMath::Max(R.PeakQueries,R.Queries);
    R.TickUs+=(FPlatformTime::Seconds()-Start)*1.e6;
    ++R.Samples;
#endif
}

FVector FPetEscort::Source(const AField& F)const
{
    if(!State||State->Hidden||!State->Live()||!Escort::CanShow(F)||State->Species!=F.Pets.Id)
        return FVector::ZeroVector;
    if(!F.GetWorld())return FVector::ZeroVector;
    const FVector At=State->Mouth;
    const FVector Eye=F.Eye->GetComponentLocation();
    if(At.ContainsNaN()||At.IsNearlyZero()||FVector::DistSquared(Eye,At)>950.*950.)
        return FVector::ZeroVector;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(PetMuzzle),false,&F);
    Q.AddIgnoredActor(State->Actor.Get());
    if(F.GetWorld()->LineTraceTestByChannel(Eye,At,ECC_Visibility,Q))return FVector::ZeroVector;
    return At;
}

#if !UE_BUILD_SHIPPING
bool FluxPartnerRoom(AField& F,FEscortRuntime& R)
{
    Escort::FSense X;
    Escort::FSceneQuery Query(F,R,X);
    const auto& M=R.Motion;
    return Query.Hull(M.Feet,M.Feet,M.Yaw,M.Offset);
}
#endif
