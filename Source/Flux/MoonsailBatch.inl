// Included at the end of RailArt.cpp to share the bounded decimal reader,
// winding, UV and tangent conventions. No new general-purpose file allowlist.
#include "MoonsailVisual.h"
#include "MoonsailDrive.h"

namespace MoonsailVisual
{
namespace Cache
{
struct FEntry {const TCHAR* Name; int32 Triangles;};
#include "MoonsailParts.inl"
struct FPiece
{
    bool Tried=false,Ready=false;
    FProcMeshSection Shell,Light;
    bool Build(const FEntry& Asset,bool HasLight)
    {
        if(Tried)return Ready;
        Tried=true;
        TArray<RailArt::Detail::FFace> Tri;
        if(!RailArt::Detail::Read(Asset.Name,Tri)||Tri.Num()!=Asset.Triangles)return false;
        const FColor Mark(255,145,72);
        RailArt::Detail::FBatch Body,Glow;
        for(const auto& T:Tri)
        {
            for(const auto& P:T.P)if(P.GetAbsMax()>220.f)return false;
            if(T.Swatch==RailArt::Detail::MovingMark)Glow.Add(T,FColor::White);
            else
            {
                const bool Engraved=T.Swatch==RailArt::Detail::StaticMark;
                FColor RGB=FLinearColor::FromSRGBColor(Engraved?Mark:T.Swatch).ToFColor(false);
                RGB.A=Engraved?157:0;
                Body.Add(T,RGB);
            }
        }
        if(Body.Data.ProcIndexBuffer.IsEmpty()||HasLight==Glow.Data.ProcIndexBuffer.IsEmpty())return false;
        Shell=MoveTemp(Body.Data);Light=MoveTemp(Glow.Data);
        for(auto& V:Shell.ProcVertexBuffer)V.UV0*=2.75;
        Shell.bEnableCollision=Light.bEnableCollision=false;
        Ready=true;
        return true;
    }
};
}
bool Load(FRig& Rig,int32 J,UProceduralMeshComponent& Part,UMaterialInterface* Paint)
{
    static Cache::FPiece Stock[UE_ARRAY_COUNT(Cache::Manifest)];
    const int32 Channel=MoonsailDrive::Lamp(J);
    const bool Lit=Channel>=0;
    int32 Slot=0;
    for(int32 Tier=0;Tier<2;++Tier)
    {
        const int32 K=Cache::Rows[Tier][J];
        const auto& Entry=Cache::Manifest[K];
        auto& Data=Stock[K];
        if(!Data.Build(Entry,Lit))return false;
        auto Use=[&](const FProcMeshSection& Section,UMaterialInterface* Material)
        {
            Part.SetProcMeshSection(Slot,Section);
            Part.SetMaterial(Slot,Material);
            if(Tier)Part.SetMeshSectionVisible(Slot,false);
            ++Slot;++Rig.Sections[Tier];
        };
        Use(Data.Shell,Paint);
        if(Lit)Use(Data.Light,Rig.Lamps[Channel].Get());
        Rig.Triangles[Tier]+=Entry.Triangles;
        if(!Tier)Rig.Near[J]=Slot;
    }
    return true;
}
}
