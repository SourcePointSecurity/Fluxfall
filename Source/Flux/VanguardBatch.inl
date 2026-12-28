// Appended after the RailArt namespace. Reuse its strict decimal reader and
// tangent basis, keeping the filename table independent of map data and saves.
#include "VanguardVisual.h"
namespace VanguardVisual
{
namespace Batch
{
struct FEntry {const TCHAR* Name;int32 Faces;};
#include "VanguardParts.inl"
#include "AetherParts.inl"
#include "WitnessParts.inl"
struct FBake
{
    bool Tried=false,Good=false;
    FProcMeshSection Body,Cue;
    bool Make(const FEntry& E,bool Face,int32 Style)
    {
        if(Tried)return Good;
        Tried=true;
        TArray<RailArt::Detail::FFace> Triangles;
        if(!RailArt::Detail::Read(E.Name,Triangles)||Triangles.Num()!=E.Faces)return false;
        RailArt::Detail::FBatch Solids,Lights;
        for(const auto& Row:Triangles)
        {
            for(const auto& P:Row.P)if(P.GetAbsMax()>100)return false;
            if(Row.Swatch==RailArt::Detail::MovingMark)Lights.Add(Row,FColor::White);
            else
            {
                static const FColor Tints[]={FColor(208,153,255),FColor(255,173,73),FColor(81,245,178),FColor(255,112,92),
                    FColor(65,244,222),FColor(255,176,52),FColor(206,139,255)};
                const bool Friend=Row.Swatch==RailArt::Detail::StaticMark;
                auto Fill=FLinearColor::FromSRGBColor(Friend?Tints[Style-1]:Row.Swatch).ToFColor(false);
                Fill.A=Friend?164:0;
                Solids.Add(Row,Fill);
            }
        }
        if(Solids.Data.ProcIndexBuffer.IsEmpty()||Face!=(!Lights.Data.ProcIndexBuffer.IsEmpty()))return false;
        Body=MoveTemp(Solids.Data);
        for(auto& Vtx:Body.ProcVertexBuffer)Vtx.UV0*=4.;
        Cue=MoveTemp(Lights.Data);
        Body.bEnableCollision=Cue.bEnableCollision=false;
        Good=true;
        return true;
    }
};
static FBake* Optics(int32 Style)
{
    static FBake Cache[7][3];
    return Cache[Style];
}
}
bool PrepareWitness(FRig& R,UProceduralMeshComponent& Upper,UProceduralMeshComponent& Lower,UMaterialInterface* Paint)
{
    const int32 Style=WitnessOptic::Index(R.Style,R.Rank);
    if(Style<0||Style>=7)return false;
    auto* Data=Batch::Optics(Style);
    const auto& Parts=Batch::WitnessRows[Style];
    for(int32 K=0;K<3;++K)
        if(!Data[K].Make(Parts[K],K!=1,Style+1))return false;
    for(auto* M:{&Upper,&Lower})
    {
        M->SetProcMeshSection(0,Data[1].Body);
        M->SetMaterial(0,Paint);
    }
    return true;
}
// Both tiers resident on the same component. Section visibility changes only
// across the hysteresis band. No extra component, asset read or rebuild per tick.
bool Install(FRig& R,int32 K,UProceduralMeshComponent& Mesh,UMaterialInterface* Paint,UMaterialInstanceDynamic* Iris,UMaterialInstanceDynamic* Arms)
{
    if(R.Style<1||R.Style>4||K<0||K>=VanguardVisual::Count||!Paint||!Iris||!Arms)return false;
    if(R.Rank<0||R.Rank>3)return false;
    static Batch::FBake Cache[UE_ARRAY_COUNT(Batch::Manifest)];
    static Batch::FBake GiltCache[UE_ARRAY_COUNT(Batch::GiltManifest)];
    int32 Section=0;
    for(int32 L=0;L<2;++L)
    {
        const int32 Id=R.Rank?Batch::GiltRows[R.Rank-1][L][K]:Batch::Rows[R.Style-1][L][K];
        if(Id<0)continue;
        const int32 Style=WitnessOptic::Index(R.Style,R.Rank);
        const int32 Replacement=(L==0&&K==3)?0:(L==1&&K==2)?2:-1;
        const bool Alternate=R.Witness&&Replacement>=0;
        const auto& Src=Alternate?Batch::WitnessRows[Style][Replacement]:
            R.Rank?Batch::GiltManifest[Id]:Batch::Manifest[Id];
        auto& Data=Alternate?Batch::Optics(Style)[Replacement]:
            R.Rank?GiltCache[Id]:Cache[Id];
        const bool Eye=L?K==2:K==3;
        const bool Flash=Eye||(L?(K==1||(R.Rank?(K==15||K==16):(K==13||K==14))):(K==4||K==15||K==16));
        if(!Data.Make(Src,Flash,R.Rank?4+R.Rank:R.Style))return false;
        auto Add=[&](const FProcMeshSection& Group,UMaterialInterface* Mat)
        {
            Mesh.SetProcMeshSection(Section,Group);
            Mesh.SetMaterial(Section,Mat);
            if(L)Mesh.SetMeshSectionVisible(Section,false);
            ++Section;++R.Sections[L];
        };
        Add(Data.Body,Paint);
        if(Flash)Add(Data.Cue,Eye?Iris:Arms);
        R.Triangles[L]+=Src.Faces;
    }
    return Section>0;
}
}
