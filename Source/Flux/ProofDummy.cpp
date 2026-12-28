#include "ProofDummy.h"
#include "Field.h"
#include "ArcCombat.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

namespace ProofDummy
{
namespace
{
UProceduralMeshComponent* Plate(FHostile& B,USceneComponent* Parent,const TCHAR* File,FVector P,
                                UProceduralMeshComponent* Reuse=nullptr)
{
    auto* Item=NewObject<UProceduralMeshComponent>(B.Actor);
    Item->SetupAttachment(Parent);
    Item->SetRelativeLocation(P);
    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Item->SetCanEverAffectNavigation(false);
    Item->SetGenerateOverlapEvents(false);
    Item->SetCastShadow(Parent==B.Actor->GetRootComponent());
    if(Reuse)
    {
        for(int32 I=0;I<Reuse->GetNumSections();++I)
        {
            if(auto* Section=Reuse->GetProcMeshSection(I))
            {
                Item->SetProcMeshSection(I,*Section);
                Item->SetMaterial(I,Reuse->GetMaterial(I));
            }
        }
    }
    else FluxLoadMesh(Item,FString(File));
    if(!Item->GetNumSections())UE_LOG(LogTemp,Warning,TEXT("Missing proof range part %s"),File);
    Item->RegisterComponent();
    return Item;
}
}

void Create(AField& F,FHostile& B)
{
    if(IsValid(B.Actor))return;
    B.Actor=F.GetWorld()->SpawnActor<AActor>();
    if(!B.Actor)return;
    B.Core=nullptr;
    auto* Root=NewObject<USceneComponent>(B.Actor);
    B.Actor->SetRootComponent(Root);
    Root->RegisterComponent();
    B.Actor->SetActorLocationAndRotation(B.Pos,FRotator(0,180,0));
    B.Actor->SetActorScale3D(FVector(B.Scale));
    Plate(B,Root,TEXT("proof_base"),FVector::ZeroVector);
    B.Limb[0]=Plate(B,Root,TEXT("proof_chest"),FVector(0,0,67));
    B.Limb[1]=Plate(B,B.Limb[0],TEXT("proof_head"),FVector(0,0,97));
    auto* Left=Plate(B,B.Limb[0],TEXT("proof_arm"),FVector(-3,-40,56));
    B.Limb[2]=Left;
    B.Limb[3]=Plate(B,B.Limb[0],TEXT("proof_arm"),FVector(-3,40,56),Left);
    Pose(B,0);
}

void Pose(FHostile& B,float Dt)
{
    if(!IsValid(B.Actor)||!B.Limb[0])return;
    B.Actor->SetActorLocation(B.Pos);
    const float U=FMath::Clamp(1.f-B.Flash/.13f,0.f,1.f);
    const float Kick=FMath::Sin(PI*U)*FMath::Pow(1-U,.52f)*1.36f;
    const float Return=FMath::Sin(2*PI*U)*(1-U)*1.71f;
    // The 0.13 s hit drives a compliant joint. Keep the sight plate near
    // the standard hostile samples, then ease into the mechanical stop.
    const float Alpha=Dt<=0?1.f:1.f-FMath::Exp(-Dt*(U<1?78.f:23.f));
    auto Aim=[&](int32 I,double Pitch,double Roll)
    {
        auto* Part=B.Limb[I];
        const FRotator Rest(Pitch,0,Roll);
        const FRotator Before=Part->GetRelativeRotation();
        if(Before.Equals(Rest,.005))return;
        Part->SetRelativeRotation(FQuat::Slerp(Before.Quaternion(),Rest.Quaternion(),double(Alpha)));
    };
    Aim(0,4.6f*Kick,1.5f*Return);
    Aim(1,9.5f*Kick,18.f*Return);
    Aim(2,4+22*Kick,6+26*Kick);
    Aim(3,4+22*Kick,-6-26*Kick);
}
}
