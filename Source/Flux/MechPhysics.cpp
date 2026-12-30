#include "Mech.h"
#include "Field.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"

namespace FluxContact
{
bool Path(AField*,FVector,FVector);
bool GroundPath(AField*,FVector,FVector);
}
namespace Mech
{
namespace Physics
{
struct FVolume
{
    FVector Offset;
    FCollisionShape Shape;
};
static FVolume Shell(int K,float Size,float Lift)
{
    // Each dynamic chassis has its own swept volume. Armored projections,
    // wing tips and the halo also have their individual weapon shapes.
    const float Breadth[]={41,66,54,53,46};
    const float Top[]={101,214,141,172,219};
    const float Low[]={9,12,21,2,10};
    const float Height=(Top[K-1]-Low[K-1])*.5f*Size;
    const float Width=FMath::Min(Height,Breadth[K-1]*Size);
    return {FVector(0,0,Lift+Height+Low[K-1]*Size),FCollisionShape::MakeCapsule(Width,Height)};
}
static bool FitsAt(const AField& F,int K,float Scale,float Lift,const FVector& At)
{
    const auto Hull=Shell(K,Scale,Lift);
    if(!F.Nav.Walkable(At)||!F.GetWorld())return false;
    return !F.GetWorld()->OverlapBlockingTestByChannel(At+Hull.Offset,FQuat::Identity,ECC_Pawn,
        Hull.Shape,FCollisionQueryParams(NAME_None,false,&F));
}
static bool Sweep(const AField& F,const FHostile& B,const FVector& Delta,FVector& Normal)
{
    const int K=B.Maneuver.MachineRig->Kind;
    const auto P=F.Nav.OnFloor(B.Pos+Delta);
    if(!F.Nav.Walkable(P)||FMath::Abs(P.Z-B.Pos.Z)>31.)return false;
    const auto Hull=Shell(K,B.Scale,B.Lift);
    FCollisionQueryParams Query(NAME_None,false,&F);
    Query.AddIgnoredActor(B.Actor);
    FHitResult Wall;
    if(F.GetWorld()->SweepSingleByChannel(Wall,B.Pos+Hull.Offset,P+Hull.Offset,FQuat::Identity,
        ECC_Pawn,Hull.Shape,Query)){
        Normal=Wall.Normal.GetSafeNormal2D();
        return false;
    }
    // Moving shutters are sight blockers. Check the leading chassis as
    // well as the pawn channel used by static walls, rails and open doors.
    const float Radius=FMath::Min(22.f,Hull.Shape.GetCapsuleRadius()*.61f);
    if(F.GetWorld()->SweepSingleByChannel(Wall,B.Pos+Hull.Offset,P+Hull.Offset,FQuat::Identity,
        ECC_Visibility,FCollisionShape::MakeSphere(Radius),Query)){
        Normal=Wall.Normal.GetSafeNormal2D();
        return false;
    }
    return true;
}
static void Shed(AField& F,const FHostile& B,int Link,int Side)
{
    // A small, finite set of cosmetic Chaos bodies. The world can deflect
    // them. They ignore player sweeps, weapon traces, other wrecks and AI.
    auto& R=*B.Maneuver.MachineRig;
    auto* Source=R.Skin[Link].Get();
    if(!Source||!Source->IsRegistered())return;
    const int Layer=Source->GetNumSections()/2;
    auto* Section=Source->GetProcMeshSection(Layer);
    if(!Section||Section->ProcIndexBuffer.IsEmpty())return;
    auto* Actor=F.GetWorld()->SpawnActor<AActor>();
    if(!IsValid(Actor))return;
    auto* Root=NewObject<UBoxComponent>(Actor);
    Actor->SetRootComponent(Root);
    const auto& Bounds=Section->SectionLocalBox;
    const FVector Centre=Bounds.GetCenter();
    const FVector At=Source->GetComponentTransform().TransformPosition(Centre);
    const FVector Extent=Bounds.GetExtent()*double(B.Scale)*.83;
    Root->SetMobility(EComponentMobility::Movable);
    Root->InitBoxExtent(FVector(FMath::Max(Extent.X,4.),FMath::Max(Extent.Y,4.),FMath::Max(Extent.Z,4.)));
    Root->SetCanEverAffectNavigation(false);
    Root->SetGenerateOverlapEvents(false);
    Root->SetCollisionObjectType(ECC_PhysicsBody);
    Root->SetCollisionResponseToAllChannels(ECR_Ignore);
    Root->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
    Root->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
    Root->SetWorldLocationAndRotation(At,Source->GetComponentQuat());
    Root->RegisterComponent();
    if(!Root->IsRegistered()){Actor->Destroy();return;}
    auto* Skin=NewObject<UProceduralMeshComponent>(Actor);
    Skin->SetupAttachment(Root);
    Skin->SetCanEverAffectNavigation(false);
    Skin->SetGenerateOverlapEvents(false);
    Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Skin->SetCastShadow(false);
    Skin->SetRelativeScale3D(FVector(B.Scale));
    Skin->SetRelativeLocation(-Centre*B.Scale);
    Skin->SetProcMeshSection(0,*Section);
    Skin->SetMeshSectionVisible(0,true);
    Skin->SetMaterial(0,Source->GetMaterial(Layer));
    Skin->RegisterComponent();
    Root->SetLinearDamping(1.39f);
    Root->SetAngularDamping(1.61f);
    Root->SetEnableGravity(true);
    Root->SetSimulatePhysics(true);
    if(!Root->IsSimulatingPhysics()){Actor->Destroy();return;}
    const auto Kick=FRotator(0,B.Turn,0).RotateVector(FVector(-83.,Side*159.,174.+(Link%3)*37.));
    Root->AddImpulse(Kick,NAME_None,true);
    Root->AddAngularImpulseInRadians(FVector(Side*4.6,6.3,Side*3.1),NAME_None,true);
    Source->SetHiddenInGame(true);
    Actor->SetLifeSpan(1.27f+.09f*(Link%3));
#if !UE_BUILD_SHIPPING
    R.LastDebris=Actor;
#endif
}
}

bool Fits(const AField& F,int K,float Scale,const FVector& Point)
{
    return Valid(K)&&Physics::FitsAt(F,K,Scale,Spec(K).Altitude,Point);
}
bool Room(const AField& F,const FHostile& B,const FVector& Point)
{
    return B.Maneuver.MachineRig&&Physics::FitsAt(F,B.Maneuver.MachineRig->Kind,B.Scale,B.Lift,Point);
}
float RoomHeight(const FHostile& B)
{
    const int K=B.Maneuver.MachineRig->Kind;
    return K==Headsman&&B.Wind>0?347.f:Spec(K).High;
}
float Headroom(const AField& F,const FHostile& B,const FVector& Point)
{
    FCollisionQueryParams Q(NAME_None,false,&F);
    Q.AddIgnoredActor(B.Actor);
    const float Width=32.f*B.Scale;
    const auto Begin=Point+FVector(0,0,Width+13.f),End=Point+FVector(0,0,580);
    FHitResult Hit;
    if(F.GetWorld()->SweepSingleByChannel(Hit,Begin,End,FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeSphere(Width),Q))
        return Hit.bStartPenetrating?0.f:float(Hit.ImpactPoint.Z-Point.Z);
    return 580.f;
}
FVector Step(AField& F,FHostile& B,const FVector& Delta,bool Slide)
{
    if(!B.Maneuver.MachineRig||Delta.IsNearlyZero())return Delta;
    auto& R=*B.Maneuver.MachineRig;
    FVector Wall=FVector::ZeroVector;
    if(Physics::Sweep(F,B,Delta,Wall))return Delta;
    ++R.Stops;
    if(!Slide||Wall.IsNearlyZero())return FVector::ZeroVector;
    const auto Tangent=Delta-Wall*FVector::DotProduct(Wall,Delta);
    if(Tangent.SizeSquared2D()<.05)return FVector::ZeroVector;
    const auto P=F.Nav.OnFloor(B.Pos+Tangent);
    if(Physics::Sweep(F,B,Tangent,Wall)&&FluxContact::GroundPath(&F,B.Pos,P))return Tangent;
    return FVector::ZeroVector;
}
bool PlayerContact(AField& F,const FVector& A,const FVector& Z,float Radius)
{
    auto* Capsule=F.GetCapsuleComponent();
    if(!Capsule||!Capsule->IsPhysicsStateCreated()||Radius<=0.f)return false;
    const auto Shape=FCollisionShape::MakeSphere(Radius);
    FHitResult Hit;
    return Capsule->OverlapComponent(A,FQuat::Identity,Shape)||
      (!A.Equals(Z,.01)&&Capsule->SweepComponent(Hit,A,Z,FQuat::Identity,Shape,false))||
      Capsule->OverlapComponent(Z,FQuat::Identity,Shape);
}
void Scatter(AField& F,const FHostile& B)
{
    if(!B.Maneuver.MachineRig)return;
    for(auto& Shape:B.Maneuver.MachineRig->Contact)if(Shape.IsValid())Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sound(F,B,Wreck);
    if(!FApp::CanEverRender()||F.Tune[6]<.5f||F.OutputCab.Applied.Compact!=0||
       FVector::DistSquared(F.GetActorLocation(),B.Pos)>2480.*2480.)return;
    const int K=B.Maneuver.MachineRig->Kind;
    const int Detached[Last][2]={{2,3},{20,21},{4,5},{2,5},{10,11}};
    for(int I=0;I<2;++I)Physics::Shed(F,B,Detached[K-1][I],I?1:-1);
    if(F.OutputCab.Applied.Flash>0){
        F.Burst(Lens(B),6,Air(K));
        F.Flare(Body(B),Air(K)?FLinearColor(.12f,1.31f,1.64f):FLinearColor(1.76f,.31f,.07f),66,.21f,1,1.77f);
    }
}
}
