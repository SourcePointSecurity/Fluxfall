#include "AtlasRidge.h"
#include "AtlasSlope.h"
#include "SilverLayer.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace AtlasRidge
{
namespace Sediment
{
struct FBank
{
    int32 Index=0;
    FProcMeshSection* Section=nullptr;
    UMaterialInstanceDynamic* Finish=nullptr;
};
static UMaterialInterface* Resolve()
{
    const TCHAR* Args=FCommandLine::Get();
    static const bool Classic=FParse::Param(Args,TEXT("ClassicAtlasFinish"))||
        FParse::Param(Args,TEXT("ClassicAtlas"))||FParse::Param(Args,TEXT("ClassicHorizon"))||
        FParse::Param(Args,TEXT("BasicRailArt"));
    if(Classic||!FluxSilver::Enabled())return nullptr;
    static TWeakObjectPtr<UMaterialInterface> Cached;
    if(auto* Mat=Cached.Get())return Mat;
    if(!LoadObject<UTexture2D>(nullptr,TEXT("/Game/Finish/T_AtlasStrata.T_AtlasStrata"),
                               nullptr,LOAD_NoWarn|LOAD_Quiet))return nullptr;
    Cached=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_AtlasRidge.M_AtlasRidge"),
                                          nullptr,LOAD_NoWarn|LOAD_Quiet);
    return Cached.Get();
}
static AtlasSlope::V Vector(const FVector& P){return {P.X,P.Y,P.Z};}
}

void Shade(UProceduralMeshComponent& Mesh,int32 Climate,bool Mountain)
{
    if(Mesh.IsRegistered()||Climate<0||Climate>3)return;
    auto* Mat=Sediment::Resolve();
    if(!Mat)return;
    const int32 Count=Mesh.GetNumSections();
    if(Count<1||Count>8)return;
    TArray<Sediment::FBank,TInlineAllocator<3>> Banks;
    TMap<FVector,AtlasSlope::FExposure> Cuts;
    Cuts.Reserve(Mountain?1872:3072);
    // All three foreground tones share vertices across section boundaries.
    // Accumulate once per geometric position to keep their lee shading joined.
    for(int32 K=0;K<Count;++K)
    {
        auto* Current=Cast<UMaterialInstanceDynamic>(Mesh.GetMaterial(K));
        auto* Prior=Current?Current->GetBaseMaterial():nullptr;
        if(!Prior)return;
        if(Prior->GetFName()!=TEXT("BasicShapeMaterial"))continue;
        auto* Section=Mesh.GetProcMeshSection(K);
        if(!Section||Section->bEnableCollision)return;
        const auto& V=Section->ProcVertexBuffer;
        const auto& Indices=Section->ProcIndexBuffer;
        if(V.IsEmpty()||V.Num()>40000||Indices.Num()!=V.Num()||V.Num()%3)return;
        for(int32 I=0;I<V.Num();I+=3)
        {
            for(int32 J=0;J<3;++J)
            {
                if(Indices[I+J]!=uint32(I+J))return;
                const FVector P=V[I+J].Position;
                if(P.SizeSquared2D()<15000.*15000.)return;
                const FVector A=V[I+(J+1)%3].Position-P;
                const FVector B=V[I+(J+2)%3].Position-P;
                Cuts.FindOrAdd(P).See(Sediment::Vector(V[I+J].Normal),Sediment::Vector(A),Sediment::Vector(B));
            }
        }
        auto* Ink=UMaterialInstanceDynamic::Create(Mat,&Mesh);
        if(!Ink)return;
        Ink->SetVectorParameterValue(TEXT("Color"),Current->K2_GetVectorParameterValue(TEXT("Color")));
        Banks.Add(Sediment::FBank{K,Section,Ink});
    }
    if(Banks.IsEmpty())return;
    // The original topology, positions, normals, first UV set, material
    // slots and signal sections stay in place. No per-frame updates.
    for(const auto& Bank:Banks)
    {
        auto& V=Bank.Section->ProcVertexBuffer;
        for(int32 I=0;I<V.Num();I+=3)
        {
            const double Anchor=AtlasSlope::Azimuth(Sediment::Vector(V[I].Position));
            for(int32 J=0;J<3;++J)
            {
                auto& Q=V[I+J];
                const auto P=Sediment::Vector(Q.Position)*.01;
                const auto Field=AtlasSlope::Map(P,Anchor,Mountain,Climate,Cuts.FindChecked(Q.Position).Recess());
                Q.UV1=FVector2D(Field.U,Field.Across);
                Q.UV2=FVector2D(Field.Height,Field.Style);
                Q.UV3=FVector2D(Field.Strength,Field.Recess);
            }
        }
        Mesh.SetMaterial(Bank.Index,Bank.Finish);
    }
    Mesh.ComponentTags.Add(Mountain?TEXT("AtlasHills"):TEXT("AtlasTerrace"));
}
}
