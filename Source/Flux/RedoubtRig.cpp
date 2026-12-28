#include "RedoubtRig.h"
#include "RedoubtArt.h"
#include "Field.h"
#include "RailArt.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace RedoubtRig
{
static_assert(int(EUnit::Chest)==RedoubtMotion::Coffer);
bool FMachine::Alive()const
{
    const auto* Actor=Owner.Get();
    return Actor&&!Actor->IsActorBeingDestroyed()&&Body[0].IsValid();
}
void FMachine::Clear()
{
    if(auto* Actor=Owner.Get())Actor->Destroy();
    Owner.Reset();
    for(int J=0;J<RedoubtMotion::Capacity;++J){Body[J].Reset();Signal[J].Reset();}
    Family=PreviousColor=INDEX_NONE;
    Home=0;
}
bool FMachine::Bind(AField& F,EUnit Kind,FVector At,float Yaw)
{
    Clear();
    const int K=int(Kind),N=RedoubtMotion::Count(K);
    UWorld* World=F.GetWorld();
    if(N<1||!IsValid(World)||At.ContainsNaN()||!FMath::IsFinite(Yaw))return false;
    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* Actor=World->SpawnActor<AActor>(Params);
    if(!IsValid(Actor))return false;
    Actor->SetActorEnableCollision(false);
    Owner=Actor;
    Family=K;Home=RedoubtMotion::Turn(Yaw);
    const FColor Colors[]={FColor(85,246,215),FColor(255,202,88),FColor(60,208,255),
                           FColor(211,148,255),FColor(114,255,227),FColor(255,199,117)};
    const FLinearColor Accent=FLinearColor::FromSRGBColor(Colors[K])*1.4f;
    for(int J=0;J<N;++J)
    {
        auto* PartMesh=NewObject<UProceduralMeshComponent>(Actor);
        if(!PartMesh){Clear();return false;}
        Body[J]=PartMesh;
        if(J)PartMesh->SetupAttachment(Body[RedoubtMotion::Parent(K,J)].Get());
        else{
            Actor->SetRootComponent(PartMesh);
            PartMesh->SetWorldLocationAndRotation(At,FRotator(0,Home,0));
        }
        const TCHAR* Key=RedoubtArt::Key(K,J);
        Signal[J]=RailArt::Load(PartMesh,Key,Accent,0.f,true);
        if(!PartMesh->GetNumSections()){
            UE_LOG(LogTemp,Warning,TEXT("Redoubt machine missing %s"),Key);
            Clear();return false;
        }
        PartMesh->SetCastShadow(RedoubtMotion::Shadow(K,J));
        PartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        PartMesh->SetCanEverAffectNavigation(false);
        PartMesh->SetGenerateOverlapEvents(false);
    }
    Update(0,0,FRotator(0,Home,0),0,1,Kind==EUnit::Generator?1.f:0.f);
    for(int J=0;J<N;++J)Body[J]->RegisterComponent();
    return true;
}
void FMachine::Update(float Time,int32 Rank,FRotator WorldAim,float Fire,float Health,float Active)
{
    if(!Alive())return;
    const auto Frame=RedoubtMotion::Pose(Family,Time,Rank,float(WorldAim.Pitch),
        float(WorldAim.Yaw)-Home,Fire,Health,Active);
    const int N=RedoubtMotion::Count(Family);
    const int Key=Frame.Tint*64+Frame.Power;
    const bool Paint=Key!=PreviousColor;
    FLinearColor Tint=FLinearColor::White;
    if(Paint){
        const FColor Tones[]={FColor(89,255,198),FColor(255,209,91),FColor(77,212,255),
            FColor(221,143,255),FColor(255,149,57),FColor(255,64,36),FColor(219,255,255)};
        Tint=FLinearColor::FromSRGBColor(Tones[Frame.Tint])*(Frame.Power/9.f);
    }
    for(int J=0;J<N;++J){
        auto* M=Body[J].Get();
        if(!M)continue;
        if(Paint)if(auto* Lamp=Signal[J].Get())Lamp->SetVectorParameterValue(TEXT("Color"),Tint);
        if(J){
            const bool Show=RedoubtMotion::Grade(Family,J)<=Frame.Rank;
            if(M->IsVisible()!=Show)M->SetVisibility(Show);
            if(!Show)continue;
            const auto& V=Frame.Joint[J];
            M->SetRelativeLocationAndRotation(FVector(V.X,V.Y,V.Z),FRotator(V.Pitch,V.Yaw,V.Roll));
        }
    }
    PreviousColor=Key;
}
FVector FMachine::Muzzle()const
{
    if(!Alive())return FVector::ZeroVector;
    const auto T=RedoubtMotion::Tip(Family);
    const auto* Emitter=Body[T.Bone].Get();
    if(Emitter&&Emitter->IsVisible())
        return Emitter->GetComponentTransform().TransformPosition(FVector(T.X,T.Y,T.Z));
    return Body[0]->GetComponentLocation();
}
#if !UE_BUILD_SHIPPING
UProceduralMeshComponent* FMachine::Part(int32 Index)const
{
    return Index>=0&&Index<Count()?Body[Index].Get():nullptr;
}
#endif
}
