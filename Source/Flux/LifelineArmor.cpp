#include "LifelineArmor.h"
#include "FluxShapeData.h"
#include "Lacquer.h"
#include "OperatorModels.h"
#include "SurfaceFinish.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "ProceduralMeshComponent.h"

const FluxShapeData::FParts& FluxModelParts(const FString& Name);

namespace LifelineArmor
{
namespace
{
TWeakObjectPtr<UMaterialInstanceDynamic> Shared;
UMaterialInstanceDynamic* Wear()
{
    static const bool Original=FParse::Param(FCommandLine::Get(),TEXT("ClassicLifelineArmor"));
    static bool Missing=false;
    if(Original||Missing)return nullptr;
    if(Shared.IsValid())return Shared.Get();
    if(!FluxLacquer::Detail())return nullptr;
    auto* Shader=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_LifelineWear.M_LifelineWear"),
        nullptr,LOAD_Quiet|LOAD_NoWarn);
    if(!Shader){Missing=true;return nullptr;}
    auto* Coating=UMaterialInstanceDynamic::Create(Shader,GetTransientPackage());
    if(!Coating)return nullptr;
    if(auto* Weave=OperatorModels::Cloth())Coating->SetTextureParameterValue(TEXT("LacquerTile"),Weave);
    // Only the live components keep the shared instance alive between binds.
    Shared=Coating;
    return Coating;
}
}

bool Bind(UProceduralMeshComponent& Part,const FString& Name,int32 Hero)
{
    // The reserve operators also use the full original socket hierarchy.
    // Cairn predates the newer wardrobe and has a dedicated lamp swatch.
    if(Hero!=17&&!OperatorModels::Has(Hero))return false;
    auto* Material=Wear();
    if(!Material)return false;
    const auto& Parts=FluxModelParts(Name);
    int32 Count=0;
    for(const auto& Piece:Parts)Count+=Piece.Value.V.Num();
    if(Count<=0)return false;
    FProcMeshSection Surface;
    Surface.ProcIndexBuffer.Reserve(Count);
    Surface.ProcVertexBuffer.Reserve(Count);
    for(const auto& Piece:Parts)
    {
        const auto& Source=Piece.Value;
        const FColor Tint=Piece.Key;
        const bool Lamp=Hero==17?Tint==FColor(150,255,224):OperatorModels::Signal(Hero,Tint);
        const auto Color=FLinearColor::FromSRGBColor(Tint);
        const auto Cut=FluxLacquer::Coating(Tint);
        // UV0 and its tangent frame are identical to the regular finish.
        // Store color and finish as per-face constants on the spare UVs.
        // Vertex alpha selects a fourfold unlit signal on the same section.
        for(int32 Face=0;Face<Source.Faces.Num();++Face)
        {
            const auto N=Source.Faces[Face];
            FProcMeshTangent T;
            if(!FluxSurfaceFinish::FSurface::Tangent(N,T))return false;
            const auto A=N.GetAbs();
            const bool XY=A.Z>FMath::Max(A.X,A.Y),YZ=!XY&&A.X>A.Y;
            for(int32 Corner=0;Corner<3;++Corner)
            {
                const auto P=Source.V[3*Face+Corner];
                Surface.ProcIndexBuffer.Add(Surface.ProcVertexBuffer.Num());
                auto& V=Surface.ProcVertexBuffer.AddDefaulted_GetRef();
                V.Position=P;V.Normal=N;V.Tangent=T;
                V.Color=Tint;V.Color.A=Lamp?255:0;
                V.UV0=FVector2D(YZ?P.Y:P.X,XY?P.Y:P.Z)/25.;
                V.UV1=FVector2D(Color.R,Color.G);
                V.UV2=FVector2D(Color.B,Cut.X);
                V.UV3=FVector2D(Cut.Y,Cut.Z);
                Surface.SectionLocalBox+=P;
            }
        }
    }
    if(Surface.ProcVertexBuffer.Num()!=Count)return false;
    Surface.bEnableCollision=false;
    if(Part.GetNumSections()>1)Part.ClearAllMeshSections();
    Part.SetProcMeshSection(0,Surface);
    Part.SetMaterial(0,Material);
    return true;
}

#if !UE_BUILD_SHIPPING
bool Batched(const UProceduralMeshComponent& Part)
{
    return Shared.IsValid()&&Part.GetNumSections()==1&&Part.GetMaterial(0)==Shared.Get();
}
#endif
}
