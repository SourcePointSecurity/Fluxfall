#include "Outlands.h"
#include "OutlandsPrivate.h"
#include "Field.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraTypes.h"
#include "Docklight.h"
#include "OutlandsYard.h"
#include "FluxShapeData.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);
const FluxShapeData::FParts& FluxModelParts(const FString& Name);

namespace Outland
{
namespace Harbor
{
static AActor* Root(AField& F,FVector P,double Yaw=0.)
{
    auto* A=F.GetWorld()->SpawnActor<AActor>();
    if(!A)return nullptr;
    auto* Base=NewObject<USceneComponent>(A);
    A->SetRootComponent(Base);
    Base->RegisterComponent();
    A->SetActorLocationAndRotation(P,FRotator(0,Yaw,0));
    return A;
}

template <class T> static T* Part(AActor& A)
{
    auto* C=NewObject<T>(&A);
    C->SetupAttachment(A.GetRootComponent());
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetGenerateOverlapEvents(false);
    C->SetCanEverAffectNavigation(false);
    return C;
}

static UProceduralMeshComponent* Mesh(AActor& A,const TCHAR* Asset,FVector P=FVector::ZeroVector,double Scale=1.,double Yaw=0.)
{
    auto* M=Part<UProceduralMeshComponent>(A);
    M->SetRelativeTransform(FTransform(FRotator(0,Yaw,0),P,FVector(Scale)));
    FluxLoadMesh(M,Asset);
    M->RegisterComponent();
    return M;
}

static UStaticMeshComponent* Glow(AField& F,AActor& A,int32 Paint,FVector P,FVector Size,FRotator Rot=FRotator::ZeroRotator)
{
    auto* M=Part<UStaticMeshComponent>(A);
    M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    if(F.Paints.IsValidIndex(Paint))M->SetMaterial(0,F.Paints[Paint]);
    M->SetCastShadow(false);
    M->SetRelativeTransform(FTransform(Rot,P,Size/100.));
    M->RegisterComponent();
    return M;
}

// Search on the same connected component as the starting deck. Prominent
// sights are allowed to sit on a raised promenade if it has a real way up.
static FVector Locate(AField& F,FVector Goal,const TArray<FVector>& Reserved,double Clearance,int32 Way)
{
    // BuildArena creates colliders in this same tick. Its occupancy grid is
    // complete even when freshly registered floor instances cannot be traced.
    // Size a level footprint and a run-up from the connected walkable cells.
    const bool Arch=Way>=0;
    const FVector Inward=Arch?FRotator(0,90.*Opposite(Way),0).Vector():FVector::ZeroVector;
    auto Fits=[&](FVector& P,double Margin)
    {
        if(FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y))>9670.||P.Size2D()<745.)return false;
        for(const FVector& Other:Reserved)
            if(FVector::DistSquared2D(Other,P)<Clearance*Clearance)return false;
        P=F.Nav.OnFloor(P);
        if(!F.Nav.Connected(P)||Highline::Reserved(F.Nav.Spans,P,Margin))return false;
        for(const auto& Delta:{FVector(Margin,0,0),FVector(-Margin,0,0),FVector(0,Margin,0),FVector(0,-Margin,0)})
            if(!F.Nav.Connected(P+Delta))return false;
        if(Arch)for(int32 I=1;I<=9;++I)
            if(!F.Nav.Connected(P+Inward*(I*56.)))return false;
        return true;
    };
    const int32 Attempts=360;
    for(int32 K=0;K<Attempts;++K)
    {
        const double Angle=K*2.399963229728653;
        const double Radius=K<245?181.*FMath::Sqrt(double(K)):2600.+double(K-245)*52.;
        FVector P=Goal+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0);
        if(Fits(P,Arch?210.:143.))return P;
    }
    // Old pocket maps have narrower lanes. Stay close to the original
    // bearing and well clear of every other icon, even in this pass.
    Clearance=FMath::Max(890.,Clearance*.8);
    double Best=MAX_dbl;
    FVector Backup=Goal;
    for(int32 X0=-47;X0<=47;++X0)for(int32 Y0=-47;Y0<=47;++Y0)
    {
        FVector P(X0*192.,Y0*192.,0.);
        const double Cost=FVector::DistSquared2D(P,Goal);
        if(Cost>=Best||!Fits(P,78.))continue;
        Backup=P;
        Best=Cost;
    }
    if(Best==MAX_dbl)
    {
        UE_LOG(LogTemp,Warning,TEXT("Outlands restricted nav at site %d marker %d"),F.P->OutlandsSite,Reserved.Num());
        for(int32 K=0;K<1024;++K)
        {
            const double Angle=K*2.399963229728653;
            const double Radius=860.+275.*FMath::Sqrt(double(K));
            const FVector P=F.Nav.OnFloor(FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0));
            const double Cost=FVector::DistSquared2D(P,Goal);
            if(Cost>=Best||!F.Nav.Connected(P))continue;
            if(Reserved.ContainsByPredicate([&](const FVector& Other){return FVector::DistSquared2D(P,Other)<810.*810.;}))continue;
            Backup=P;
            Best=Cost;
        }
    }
    return F.Nav.OnFloor(Backup);
}

// The same rotating compass identifies lamps, caches and the gates beyond
// them. Its inset core keeps its material so a rival claim can turn it red.
static UProceduralMeshComponent* Signal(AField& F,AActor& A,FMarker& M,int32 Paint,FVector P,double Scale=1.)
{
    auto* Finial=Mesh(A,TEXT("docklight_finial"),P,Scale);
    Finial->SetCastShadow(false);
    auto* Core=Glow(F,A,Paint,P,FVector(13.*Scale),FRotator(0,0,45));
    Core->AttachToComponent(Finial,FAttachmentTransformRules::KeepWorldTransform);
    M.Halo=Core;
    M.Finial=Finial;
    return Finial;
}

static void Dock(AField& F,FState& S)
{
    FMarker& M=S.Marker[Depot];
    auto* A=Root(F,M.Pos);
    M.Actor=A;
    if(!A)return;
    Mesh(*A,TEXT("beacon_key"),FVector(0,0,1),1.55);
    auto* Mast=Mesh(*A,TEXT("relay_stop_lo"),FVector(0,-186,0),.83);
    auto* Flag=Mesh(*A,TEXT("beacon_flag"),FVector(0,-165,228),.5);
    auto* Lamp=Signal(F,*A,M,1,FVector(0,-186,249),1.45);
    Flag->AttachToComponent(Mast,FAttachmentTransformRules::KeepWorldTransform);
    Lamp->AttachToComponent(Mast,FAttachmentTransformRules::KeepWorldTransform);
    S.Mast=Mast;
    for(int32 Side:{-1,1})
        Glow(F,*A,1,FVector(0,Side*128,4.),FVector(104,5,5));
}
static void Arch(AField& F,FMarker& M,int32 Way,bool Boat)
{
    auto* A=Root(F,M.Pos,90.*Way);
    M.Actor=A;
    if(!A)return;
    Mesh(*A,TEXT("beacon_arch"),FVector(0,0,-5),.55);
    Mesh(*A,TEXT("beacon_flag"),FVector(0,-248,195),.47,90.);
    if(Boat)
    {
        // A suspended harbor model and twin blue rails distinguish the five
        // long crossings from the ordinary neighboring district arches.
        Mesh(*A,TEXT("beacon_cutter"),FVector(4,0,302),.30,90.);
        for(int32 Rail:{-1,1})
            Glow(F,*A,1,FVector(0,Rail*135.,4),FVector(365,4,5));
    }
    for(int32 Side:{-1,1})
    {
        Glow(F,*A,1,FVector(0,Side*211,99.),FVector(14,7,198));
        Glow(F,*A,1,FVector(-42,Side*98,3.),FVector(164,8,4),FRotator(0,Side*-22.,0));
    }
    Signal(F,*A,M,1,FVector(0,0,273),1.32);
}
}
#include "Docklight.inl"
#include "OutlandsYard.inl"
namespace Harbor
{
static void Objective(AField& F,FState& S,int32 Index)
{
    auto& M=S.Marker[Index];
    auto* A=Root(F,M.Pos,(-M.Pos).Rotation().Yaw);
    M.Actor=A;
    if(!A)return;
    const bool Done=S.Paid(F.P->OutlandsTaken)||(S.Task&Bit(Index))!=0;
    const int32 Paint=S.ClaimAt(Index)?2:Done?4:S.Kind==EJob::Hunt||S.Kind==EJob::Break?2:0;
    Mesh(*A,TEXT("docklight_foot"));
    if(S.Kind==EJob::Break)
    {
        if(!Done)
        {
            auto* Reactor=Root(F,M.Pos);
            if(Reactor)
            {
                Mesh(*Reactor,TEXT("reactor"));
                F.Supplies.Add({Reactor,M.Pos,2,0});
                S.Goods[Index]=Reactor;
            }
        }
    }
    else if(S.Kind==EJob::Scan)
    {
        Mesh(*A,TEXT("slip_halo"),FVector(0,0,135),.95);
        Mesh(*A,TEXT("beacon_lens"),FVector(0,0,135),1.3);
    }
    else if(S.Kind==EJob::Rescue)
    {
        if(!Done)
        {
            auto* Pod=Root(F,M.Pos+FVector(0,0,16));
            if(Pod)
            {
                Mesh(*Pod,TEXT("beacon_locker"),FVector::ZeroVector,1.35);
                Mesh(*Pod,TEXT("beacon_lamp"),FVector(0,0,88),.8);
                S.Goods[Index]=Pod;
            }
        }
    }
    else if(S.Kind==EJob::Race)
    {
        Mesh(*A,TEXT("slip_halo"),FVector(0,0,135),1.66);
    }
    else if(S.Kind==EJob::Hunt)
    {
        Mesh(*A,TEXT("beacon_flag"),FVector(0,0,2),.52);
    }
    else
    {
        FitLantern(*A,M,Index,Done);
    }
    Signal(F,*A,M,Paint,FVector(0,0,M.Drum.IsValid()?(Done?234.:220.):202.));
    if(S.Kind==EJob::Hold)
    {
        for(int32 I=0;I<20;++I)
        {
            const FRotator Bearing(0,I*18.,0);
            Glow(F,*A,1,Bearing.Vector()*Radius(S.Kind)+FVector(0,0,4.),FVector(6,118,5),Bearing);
        }
    }
}
static void Courier(AField& F,FState& S)
{
    const int32 Next=NextTask(S.Task);
    S.DronePos=Next>0?S.Marker[Next-1].Pos:F.Nav.OnFloor(FVector(360.,0.,0.));
    auto* A=Root(F,S.DronePos+FVector(0,0,145.));
    S.Drone=A;
    if(!A)return;
    Mesh(*A,TEXT("drone_body"),FVector::ZeroVector,.83);
    for(int32 Side:{-1,1})Mesh(*A,TEXT("drone_arm"),FVector(0,Side*42,23),.65);
    Glow(F,*A,1,FVector(-28,0,18),FVector(16,36,12));
}
}

// Hand off the beacon to the storm target. Keep the actual dock floor
// and its lights in place while the mast retracts below the aim line.
void DockAerial(FState& S,float Dt)
{
    const bool Live=S.Dispatch.Started&&S.Dispatch.Phase==EDispatch::Storm;
    const float Goal=Live?1.f:0.f;
    if(S.MastDrop==Goal)return;
    S.MastDrop=FMath::FInterpConstantTo(S.MastDrop,Goal,Dt,3.5f);
    if(auto* Post=S.Mast.Get())
        Post->SetRelativeLocation(FVector(0,-186,-312.*FMath::SmoothStep(0.,1.,double(S.MastDrop))));
}

// A restored dock comes back to work immediately. Keep the cargo below
// knee height beside the existing mast and the service skiff above sight
// lines. All pieces belong to the same marker and leave with the district.
void DockShift(AField& F,FState& S)
{
    if(!S.Paid(F.P->OutlandsTaken))return;
    auto& M=S.Marker[Depot];
    auto* A=M.Actor.Get();
    if(!A)return;
    if(!S.SignalWheel.IsValid())
    {
        const int32 Livery[]={4,1,5,3,7};
        const int32 Color=Livery[S.Site%5];
        auto* Cases=Harbor::Mesh(*A,TEXT("estuary_crate"),FVector(119,-182,1),.33);
        auto* Spools=Harbor::Mesh(*A,TEXT("estuary_barrel"),FVector(-119,-182,1),.33);
        Cases->SetCastShadow(false);
        Spools->SetCastShadow(false);
        // Keep the illuminated trim with the moving post, including when
        // the mast is already screened as its district becomes secure.
        auto OnPost=[&](USceneComponent* Part)
        {
            if(auto* Post=S.Mast.Get())
            {
                Part->AttachToComponent(Post,FAttachmentTransformRules::KeepWorldTransform);
                if(M.CutAway)Part->SetHiddenInGame(true);
            }
        };
        OnPost(Harbor::Glow(F,*A,Color,FVector(0,-186,236),FVector(151,11,6)));
        for(int32 I=0;I<3;++I)
            OnPost(Harbor::Glow(F,*A,Color,FVector(-61+24*I,-176,219+3*I),FVector(19,4,26-6*I)));
        S.SignalWheel=Harbor::Mesh(*A,TEXT("beacon_cog"),FVector(0,-186,244),.224);
        OnPost(S.SignalWheel.Get());
        S.SupplySkiff=Harbor::Mesh(*A,TEXT("estuary_skiff"),FVector(155,0,393),.218);
        S.SignalWheel->SetCastShadow(false);
        S.SupplySkiff->SetCastShadow(false);
    }
    if(FVector::DistSquared2D(F.GetActorLocation(),M.Pos)>5700.*5700.)return;
    const double T=S.TravelAge*.46+S.Site*.81;
    const double Phase=FMath::RadiansToDegrees(T);
    if(auto* Wheel=S.SignalWheel.Get())Wheel->SetRelativeRotation(FRotator(0,-Phase*1.7,0));
    if(auto* Skiff=S.SupplySkiff.Get())
    {
        const FVector Offset(187.*FMath::Cos(T),-68.+187.*FMath::Sin(T),416.+14.*FMath::Sin(T*2.));
        Skiff->SetRelativeLocationAndRotation(Offset,FRotator(2.*FMath::Cos(T*2.),Phase+90.,-7.));
    }
}

void PlaceDistrict(AField& F,FState& S)
{
    F.Nav.Update(F.GetActorLocation());
    TArray<FVector> Used;
    auto Seat=[&](int32 I,FVector Preferred,double Space)
    {
        S.Marker[I].Pos=Harbor::Locate(F,Preferred,Used,Space,I>=Gate?I-Gate:INDEX_NONE);
        Used.Add(S.Marker[I].Pos);
    };

    // Layout choices depend on the atlas card, never the number of kills or
    // the order in which neighboring districts happened to be captured.
    FRandomStream Stream(F.LayoutSeed^0x26b54b2d);
    for(int32 Way=0;Way<4;++Way)
    {
        if(!Valid(Neighbor(S.Site,Way)))continue;
        Seat(Gate+Way,FRotator(0,90.*Way,0).RotateVector(FVector(8590.,Stream.FRandRange(-1150.f,1150.f),0)),1400.);
        Harbor::Arch(F,S.Marker[Gate+Way],Way,Ferry(S.Site,Way));
    }
    Seat(Depot,FVector(1290,-860,0),1120.);
    Harbor::Dock(F,S);
    DockShift(F,S);
    const float Yaw=Stream.FRandRange(0.f,360.f);
    for(int32 I=0;I<3;++I)
    {
        const double Offset=Yaw+I*120.+Stream.FRandRange(-20.f,20.f);
        const double Reach=I==0?Stream.FRandRange(2300.f,3900.f):Stream.FRandRange(4700.f,6900.f);
        const FVector Goal=I==0&&S.Site==Home&&!S.Reach?FVector(1980,65,0):FRotator(0,Offset,0).Vector()*Reach;
        Seat(I,Goal,1150.);
        Harbor::Objective(F,S,I);
    }
    Seat(Cache,FRotator(0,Yaw+53.,0).Vector()*7660.,1300.);
    if(!S.Paid(F.P->OutlandsSalvage))
    {
        auto& M=S.Marker[Cache];
        auto* A=Harbor::Root(F,M.Pos);
        M.Actor=A;
        if(A)
        {
            Harbor::Mesh(*A,TEXT("gear"),FVector::ZeroVector,1.36);
            Harbor::Signal(F,*A,M,3,FVector(0,0,105),.94);
        }
    }
    if(S.Kind==EJob::Courier&&S.Task<7&&!S.Paid(F.P->OutlandsTaken))Harbor::Courier(F,S);
    if(S.EnteredFrom>=0&&S.EnteredFrom<4&&Valid(Neighbor(S.Site,S.EnteredFrom)))
    {
        const FVector Entry=S.Marker[Gate+S.EnteredFrom].Pos;
        const FRotator Heading(0,90.*Opposite(S.EnteredFrom),0);
        const auto Approach=Entry+Heading.Vector()*448.;
        const FVector Landing=F.Nav.Connected(Approach)?F.Nav.OnFloor(Approach):Entry;
        F.SetActorLocationAndRotation(Landing+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),
            Heading,false,nullptr,ETeleportType::TeleportPhysics);
        if(F.GetController())F.GetController()->SetControlRotation(Heading);
        F.Nav.Update(F.GetActorLocation());
    }
    S.Guide=MakeUnique<FFluxNav>(F.Nav);
    PlanFreight(F,S);
    S.MapPin=ActivePin(F,S);
    S.Current=S.MapPin;
    S.Breath=S.Site==Home?3.3f:2.2f;
    Yard::Dress(F,S,Used);
}

void Cleanup(AField& F,FState& S)
{
    ReleaseCover(F,S);
    S.Rig.Reset();
    if(S.HiddenWeapon&&F.Weapon&&!F.Deck.Visible)F.Weapon->SetHiddenInGame(false,true);
    for(auto& M:S.Marker)if(auto* A=M.Actor.Get())A->Destroy();
    // Reactors are in F.Supplies; the caller owns their lifetime until shot.
    if(S.Kind!=EJob::Break)for(auto& G:S.Goods)if(auto* A=G.Get())A->Destroy();
    if(auto* A=S.Drone.Get())A->Destroy();
}

void RouteTo(AField& F,FState& S,int32 Pin)
{
    if(!S.Guide||Pin<0||Pin>=Beacons)return;
    FVector Goal=Destination(F,S,Pin);
    if(S.Kind==EJob::Courier&&Pin<3&&S.Drone.IsValid())Goal=S.Marker[Pin].Pos;
    if(S.LastGoal==Pin&&FVector::DistSquared2D(S.RouteGoal,Goal)<600.*600.)return;
    S.LastGoal=Pin;
    S.RouteGoal=Goal;
    S.Guide->Update(Goal);
}
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOutlandsYard,"Flux.Outlands.Yard",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOutlandsYard::RunTest(const FString&)
{
    namespace Y=Outland::Yard;
    if(!TestNotNull(TEXT("One shared vertex finish"),
        LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"))))return false;
    int32 PeakFaces=0,AboveWater=0;
    for(int32 ReachId=0;ReachId<2;++ReachId)
    for(int32 SiteId=0;SiteId<Outland::Sites;++SiteId)
    {
        const auto Plan=Y::Select(757u,0,3,ReachId,SiteId,7112u);
        const auto Again=Y::Select(757u,0,3,ReachId,SiteId,7112u);
        if(!TestTrue(TEXT("Stable on revisit and distinct across profiles, rotations and reaches"),
            Plan.Seed==Again.Seed&&Plan.QuayY==Again.QuayY&&
            Plan.Seed!=Y::Select(758u,0,3,ReachId,SiteId,7112u).Seed&&
            Plan.Seed!=Y::Select(757u,1,3,ReachId,SiteId,7112u).Seed&&
            Plan.Seed!=Y::Select(757u,0,4,ReachId,SiteId,7112u).Seed&&
            Plan.Seed!=Y::Select(757u,0,3,1-ReachId,SiteId,7112u).Seed))return false;
        Y::FStamp Batch(FVector::ZeroVector);
        const auto Paint=Y::Accent(Plan);
        Batch.Frame(FVector(Plan.QuayX,Plan.QuayY,-146.),ReachId?-FVector::RightVector:FVector::RightVector);
        if(ReachId)
        {
            const auto Key=FString::Printf(TEXT("outlands_yard_%02d"),SiteId);
            if(!TestTrue(*Key,Batch.Model(Key,FVector::ZeroVector,1.)))return false;
            AboveWater+=Batch.Faces();
        }
        else Y::Derrick(Batch,Plan,Paint);
        const auto& Bounds=Batch.Part.SectionLocalBox;
        if(!TestTrue(TEXT("Quay stands beyond the deck, cables and old north marker"),
            Bounds.Min.X>10710.&&Bounds.Max.X<12500.&&
            (Bounds.Min.Y>6440.||Bounds.Max.Y< -6440.)&&Bounds.Min.Z<0.&&
            Bounds.Max.Z>1770.&&Bounds.Max.Z<3940.))return false;

        // Deliberately exceed the normal nine-place allocation. Charge all
        // three independent quotas and the cost of four full gate wheels.
        Batch.Frame(FVector::ZeroVector,FVector::ForwardVector);
        for(int32 J=0;J<Y::WallLimit;++J)
        {
            Y::FSpot P;
            P.Key=Y::Draw(Plan.Seed,uint32(J));
            Y::Rack(Batch,P,Paint);
        }
        for(int32 J=0;J<Y::CargoLimit+Y::EdgeLimit;++J)
        {
            auto P=Y::Edge(Plan,J);
            if(J<Y::CargoLimit)P.Seat=Y::ESeat::Freight;
            Y::Stow(Batch,P,Paint);
        }
        for(int32 J=0;J<4;++J)Batch.Model(TEXT("estuary_wheel"),{0,13,57},.34,FRotator(0,0,90));
        const int32 Faces=Batch.Faces()+4*12*12;
        if(!TestTrue(TEXT("All models loaded, one bounded non-colliding section"),
            Batch.Valid&&Batch.Models>0&&!Batch.Missing&&Faces<=Y::MaxFaces&&
            !Batch.Part.bEnableCollision&&Batch.Part.bSectionVisible&&
            Batch.Part.ProcVertexBuffer.Num()==Batch.Part.ProcIndexBuffer.Num()))return false;
        PeakFaces=FMath::Max(PeakFaces,Faces);
    }
    TestTrue(TEXT("Vaultable rail rejected"),
        Y::Socket({0,0,57,209,52,57,0})==Y::ESeat::Empty);
    TestTrue(TEXT("Only a full, level shipping container qualifies for loose freight"),
        Y::Socket({0,0,126,228,102.5,126,0})==Y::ESeat::Freight&&
        Y::Socket({0,0,212,228,102.5,126,0})==Y::ESeat::Empty);
    TestEqual(TEXT("All fifty exported Blender triangle streams"),AboveWater,103292);
    AddInfo(FString::Printf(TEXT("100 quays, 50 Blender readbacks, %d triangles at peak stress"),PeakFaces));
    return !HasAnyErrors();
}
#endif
