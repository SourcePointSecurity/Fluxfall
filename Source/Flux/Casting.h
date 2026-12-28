#pragma once

#include "CoreMinimal.h"
#include "SilverLayer.h"
#include "ProceduralMeshComponent.h"

// Static Blender assembly batch. Preserve local coordinates so the soot,
// wear and hot slots stay registered to each assembly at every rotation.
namespace FluxDraft
{
struct FCasting
{
    UMaterialInterface* Finish=nullptr;
    TArray<FVector> V,N;
    TArray<FProcMeshTangent> Tangent;
    TArray<FVector2D> UV,Local,Profile;
    TArray<int32> Tri;
    TArray<FColor> Tint;

    FCasting()
    {
        static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ClassicBrazier"))||
                                 FParse::Param(FCommandLine::Get(),TEXT("ClassicCastings"));
        if(Legacy||!FluxSilver::Enabled())return;
        Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Anneal.M_Anneal"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    }
    void Append(const FTransform& Pose,FVector P,FVector Normal,FColor Paint,int32 Bank,bool Light)
    {
        // The procedural source carries a face normal. Project the grain
        // onto that plane and retain a stable, right-handed tangent frame.
        const FVector Guide=FMath::Abs(Normal.Z)>.84?FVector::RightVector:FVector::UpVector;
        const FVector X=FVector::CrossProduct(Guide,Normal).GetSafeNormal();
        const FVector Y=FVector::CrossProduct(Normal,X);
        Tangent.Emplace(Pose.TransformVectorNoScale(X),false);
        const auto Scale=Bank==0?.0101:.0056;
        UV.Emplace((P|X)*Scale,(P|Y)*Scale);
        Local.Emplace(P.X,P.Y);
        Profile.Emplace(P.Z,double(Bank));
        Paint.A=Light?255:0;
        Tint.Add(Paint);
        Tri.Add(V.Num());
        V.Add(Pose.TransformPosition(P));
        N.Add(Pose.TransformVectorNoScale(Normal));
    }
    void Register(UProceduralMeshComponent* Mesh)const
    {
        if(!Finish||V.IsEmpty())return;
        Mesh->ComponentTags.Add(TEXT("Annealed"));
        Mesh->CreateMeshSection(0,V,Tri,N,UV,Local,Profile,{},Tint,Tangent,false);
        Mesh->SetMaterial(0,Finish);
        Mesh->SetCastShadow(true);
    }
};
}
