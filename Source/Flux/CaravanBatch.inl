// Included at the end of RailArt.cpp to share the bounded decimal reader,
// winding, UV and tangent conventions. No new general-purpose file allowlist.
#include "CaravanVisual.h"
#include "CaravanDrive.h"

namespace CaravanVisual
{
namespace Cache
{
struct FEntry {const TCHAR* Name; int32 Triangles;};
#include "CaravanParts.inl"
struct FPiece
{
    bool Tried=false,Ready=false;
    FProcMeshSection Shell,Light;
    bool Build(const FEntry& Asset,bool HasLight,int32 Kind)
    {
        if(Tried)return Ready;
        Tried=true;
        TArray<RailArt::Detail::FFace> Tri;
        if(!RailArt::Detail::Read(Asset.Name,Tri)||Tri.Num()!=Asset.Triangles)return false;
        static const FColor Mark[]={FColor(255,191,68),FColor(174,148,255),FColor(255,86,44)};
        RailArt::Detail::FBatch Body,Glow;
        for(const auto& T:Tri)
        {
            for(const auto& P:T.P)if(P.GetAbsMax()>104.f)return false;
            if(T.Swatch==RailArt::Detail::MovingMark)Glow.Add(T,FColor::White);
            else
            {
                const bool Engraved=T.Swatch==RailArt::Detail::StaticMark;
                FColor RGB=FLinearColor::FromSRGBColor(Engraved?Mark[Kind-1]:T.Swatch).ToFColor(false);
                RGB.A=Engraved?157:0;
                Body.Add(T,RGB);
            }
        }
        if(Body.Data.ProcIndexBuffer.IsEmpty()||HasLight==Glow.Data.ProcIndexBuffer.IsEmpty())return false;
        Shell=MoveTemp(Body.Data);Light=MoveTemp(Glow.Data);
        for(auto& V:Shell.ProcVertexBuffer)V.UV0*=4.;
        Shell.bEnableCollision=Light.bEnableCollision=false;
        Ready=true;
        return true;
    }
};
}
static Cache::FPiece& PieceAt(int32 Slot)
{
    static Cache::FPiece Stock[UE_ARRAY_COUNT(Cache::Manifest)];
    return Stock[Slot];
}
bool Load(FRig& Rig,int32 J,UProceduralMeshComponent& Part,UMaterialInterface* Paint,
          UMaterialInstanceDynamic* Iris,UMaterialInstanceDynamic* Drive)
{
    const bool Lit=J==2||J==CaravanDrive::Emitter(Rig.Kind,0)||J==CaravanDrive::Emitter(Rig.Kind,1);
    int32 Slot=0;
    for(int32 Tier=0;Tier<2;++Tier)
    {
        const int32 K=Cache::Rows[Rig.Kind-1][Tier][J];
        const auto& Entry=Cache::Manifest[K];
        auto& Data=PieceAt(K);
        if(!Data.Build(Entry,Lit,Rig.Kind))return false;
        auto Use=[&](const FProcMeshSection& Section,UMaterialInterface* Material)
        {
            Part.SetProcMeshSection(Slot,Section);
            Part.SetMaterial(Slot,Material);
            if(Tier)Part.SetMeshSectionVisible(Slot,false);
            ++Slot;++Rig.Sections[Tier];
        };
        Use(Data.Shell,Paint);
        if(Lit)Use(Data.Light,J==2?Iris:Drive);
        Rig.Triangles[Tier]+=Entry.Triangles;
        if(!Tier)Rig.Near[J]=Slot;
    }
    return true;
}
}
