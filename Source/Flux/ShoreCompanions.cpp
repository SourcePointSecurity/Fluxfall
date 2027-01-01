#include "ShoreCompanions.h"
#include "ShoreKinematics.h"
#include "EscortMetal.h"
#include "GroundPet.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"

namespace ShoreRig
{
struct FRig
{
    TWeakObjectPtr<AActor> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Pieces[MaxParts];
    TWeakObjectPtr<UMaterialInstanceDynamic> Light[2];
    FLinearColor Tint;
    float Last[2]={-1,-1};
    int32 Id=0;
    bool Low=false;
};
static FVector VectorOf(V Value){return FVector(Value.X,Value.Y,Value.Z);}
void Free(FRig& Rig)
{
    if(!Known(Rig.Id))return;
    for(int J=Shape(Rig.Id).Num-1;J>=0;--J)
    {
        if(auto* Piece=Rig.Pieces[J].Get())Piece->DestroyComponent();
        Rig.Pieces[J].Reset();
    }
    Rig.Owner.Reset();Rig.Light[0].Reset();Rig.Light[1].Reset();Rig.Id=0;
}
void Drive(FRig& Rig,const FEscortPose& Frame,GroundPet::FHeels* Heels)
{
    if(Heels)Heels->Id=Heels->Mask=0;
    if(!Known(Rig.Id)||Frame.Id!=Rig.Id||!Rig.Owner.IsValid())return;
    const FShape& Body=Shape(Rig.Id);
    const auto Step=Solve(Frame);
    if(Frame.Low||Frame.Air>=.08f||!Body.Legs)Heels=nullptr;
    if(Heels)
    {
        Heels->Id=Rig.Id;
        Heels->Speed=Frame.Speed;
        Heels->Pivot=Frame.Pivot;
    }
    for(int J=0;J<2;++J)
    {
        const float Gain=float(J?Step.Glow:Step.Eyes);
        if(FMath::Abs(Rig.Last[J]-Gain)>.009f)if(auto* Glow=Rig.Light[J].Get())
        {
            Glow->SetVectorParameterValue(TEXT("Color"),Rig.Tint*Gain);
            Rig.Last[J]=Gain;
        }
    }
    for(int J=0;J<Body.Num;++J)if(auto* Piece=Rig.Pieces[J].Get())
    {
        const auto& Joint=Step.J[J];
        if(Rig.Low!=Frame.Low)EscortMetal::Detail(*Piece,Frame.Low);
        Piece->SetRelativeTransform(FTransform(FRotator(Joint.Pitch,Joint.Yaw,Joint.Roll),
            VectorOf(Joint.At),VectorOf(Joint.Size)),false,nullptr,ETeleportType::TeleportPhysics);
        if(Heels&&Body.Bone[J].Kind==EPart::Sole&&Piece->IsRegistered())
        {
            // Sample after the terrain tilt and ankle turn have been applied.
            // No extra animation, scene query or random draw is needed here.
            const int Index=Body.Bone[J].Side;
            if(Index<0||Index>=6||!(Step.Planted&(1<<Index)))continue;
            const auto& World=Piece->GetComponentTransform();
            Heels->At[Index]=World.TransformPosition(VectorOf(Tread(Rig.Id)));
            Heels->Yaw[Index]=float(World.GetRotation().Rotator().Yaw);
            Heels->Mask|=1<<Index;
        }
    }
    Rig.Low=Frame.Low;
}
FVector Port(const FRig& Rig)
{
    if(Rig.Owner.IsValid()&&Known(Rig.Id))if(auto* Head=Rig.Pieces[1].Get())
        return Head->GetComponentTransform().TransformPosition(FVector(Rig.Id==16?25.:13.,0,-1.8));
    return FVector::ZeroVector;
}
TSharedPtr<FRig> Assemble(AActor& Host,int32 Id,int32 Tier)
{
    if(!Known(Id)||!IsValid(&Host)||!IsValid(Host.GetRootComponent())||!Host.GetWorld())return {};
    auto* Lamp=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Lamp)return {};
    const auto& Body=Shape(Id);
    auto Rig=MakeShared<FRig>();
    Rig->Owner=&Host;Rig->Id=Id;
    Rig->Tint=FLinearColor::FromSRGBColor(FColor(uint8(Body.Color[0]),uint8(Body.Color[1]),uint8(Body.Color[2])))*1.48f;
    for(auto& L:Rig->Light)
    {
        L=UMaterialInstanceDynamic::Create(Lamp,&Host);
        if(!L.IsValid()){Free(*Rig);return {};}
    }
    // Bind both detail tiers before exposing any part of the animal.
    // Never give visual limbs physics bodies that obstruct sprint or aiming.
    for(int J=0;J<Body.Num;++J)
    {
        const auto& Mount=Body.Bone[J];
        auto* Piece=NewObject<UProceduralMeshComponent>(&Host,NAME_None,RF_Transient);
        Rig->Pieces[J]=Piece;
        Piece->SetMobility(EComponentMobility::Movable);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetGenerateOverlapEvents(false);
        Piece->SetVisibleInRayTracing(false);
        Piece->SetReceivesDecals(false);
        Piece->SetCastShadow(Mount.Kind==EPart::Hull||Mount.Kind==EPart::Head||Mount.Kind==EPart::Wing);
        Piece->SetupAttachment(Mount.Parent<0?Host.GetRootComponent():Rig->Pieces[Mount.Parent].Get());
        const FString Mesh=ANSI_TO_TCHAR(Mount.Key);
        auto* Candle=Mount.Lamp?Rig->Light[Mount.Kind==EPart::Eye?0:1].Get():nullptr;
        if(!EscortMetal::Pair(*Piece,Mesh,Tier,Candle)||Piece->GetNumSections()!=(Candle?4:2))
        {
            UE_LOG(LogTemp,Error,TEXT("Missing companion component %s"),*Mesh);
            Free(*Rig);return {};
        }
    }
    FEscortPose Still;Still.Id=Id;Still.Tier=Tier;
    Drive(*Rig,Still);
    for(int J=0;J<Body.Num;++J)Rig->Pieces[J]->RegisterComponent();
    return Rig;
}
}
