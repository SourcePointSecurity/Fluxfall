// Appended after the RailArt namespace. Reuse its strict decimal reader and
// tangent basis, keeping the filename table independent of map data and saves.
#include "MoonVisual.h"
namespace MoonVisual
{
namespace Batch
{
struct FEntry {const TCHAR* Name;int32 Faces;};
#include "MoonParts.inl"
struct FBake
{
    bool Tried=false,Good=false;
    FProcMeshSection Body,Cue;
    bool Make(const FEntry& E,bool Face)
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
                const bool Friend=Row.Swatch==RailArt::Detail::StaticMark;
                auto Fill=FLinearColor::FromSRGBColor(Friend?FColor(135,255,224):Row.Swatch).ToFColor(false);
                Fill.A=Friend?188:0;
                Solids.Add(Row,Fill);
            }
        }
        if(Solids.Data.ProcIndexBuffer.IsEmpty()||Face!=(!Lights.Data.ProcIndexBuffer.IsEmpty()))return false;
        Body=MoveTemp(Solids.Data);
        Cue=MoveTemp(Lights.Data);
        Body.bEnableCollision=Cue.bEnableCollision=false;
        Good=true;
        return true;
    }
};
}
// Both tiers resident on the same component. Section visibility changes only
// across the hysteresis band. No extra component, asset read or rebuild per tick.
bool Install(FRig& R,int32 K,UProceduralMeshComponent& Mesh,UMaterialInterface* Paint,UMaterialInstanceDynamic* Glow)
{
    if(R.Form<0||R.Form>2||K<0||K>=MoonStride::Count||!Paint||!Glow)return false;
    static Batch::FBake Cache[UE_ARRAY_COUNT(Batch::Manifest)];
    int32 Section=0;
    for(int32 L=0;L<2;++L)
    {
        const int32 Id=Batch::Rows[R.Form][L][K];
        if(Id<0)continue;
        const auto& Src=Batch::Manifest[Id];
        auto& Data=Cache[Id];
        if(!Data.Make(Src,K==3))return false;
        auto Add=[&](const FProcMeshSection& Group,UMaterialInterface* Mat)
        {
            Mesh.SetProcMeshSection(Section,Group);
            Mesh.SetMaterial(Section,Mat);
            if(L)Mesh.SetMeshSectionVisible(Section,false);
            ++Section;++R.Sections[L];
        };
        Add(Data.Body,Paint);
        if(K==3)Add(Data.Cue,Glow);
        R.Triangles[L]+=Src.Faces;
    }
    return Section>0;
}
}
