// Held instrument castings and the compact shoulder stock are immutable after
// baking. The three wrist meshes are shared by designs with the same livery.
#include "RivetArmature.h"
namespace RivetArms
{
namespace Foundry
{
struct FBase{const TCHAR* Name;int32 Triangles;bool Glow;};
#include "RivetArmsParts.inl"
static_assert(UE_ARRAY_COUNT(Designs)==3+3*UE_ARRAY_COUNT(PaintCodes));
struct FStamp
{
    FProcMeshSection Hull,Lamp;
    bool Tried=false,Good=false;
    bool Load(int32 Index,int32 Role)
    {
        if(Tried)return Good;
        Tried=true;
        const auto& Model=Designs[Index];
        TArray<RailArt::Detail::FFace> Pack;
        if(!RailArt::Detail::Read(Model.Name,Pack,true)||Pack.Num()!=Model.Triangles)return false;
        RailArt::Detail::FBatch Base,Glow;
        for(const auto& Face:Pack)
        {
            for(const auto& Point:Face.P)if(Point.GetAbsMax()>140.f)return false;
            auto C=Face.Swatch;
            uint32 Color=(uint32(C.R)<<16)|(uint32(C.G)<<8)|uint32(C.B);
            if(Color==0xFC6A5B){Glow.Add(Face,FColor::White);continue;}
            if(Color==0x7AB193)Color=PaintCodes[Role];
            Base.Add(Face,RivetGuard::Workshop::Linear(Color));
        }
        if(Base.Data.ProcIndexBuffer.IsEmpty()||Model.Glow==Glow.Data.ProcIndexBuffer.IsEmpty())return false;
        Hull=MoveTemp(Base.Data);Lamp=MoveTemp(Glow.Data);
        Hull.bEnableCollision=Lamp.bEnableCollision=false;
        for(auto& V:Hull.ProcVertexBuffer)V.UV0*=4.6875;
        Good=true;
        return true;
    }
    void Emit(UProceduralMeshComponent& M,UMaterialInterface* Surface,UMaterialInstanceDynamic* Signal)const
    {
        M.SetProcMeshSection(0,Hull);M.SetMaterial(0,Surface);
        if(!Lamp.ProcIndexBuffer.IsEmpty()){M.SetProcMeshSection(1,Lamp);M.SetMaterial(1,Signal);}
    }
};
static FStamp Sleeves[UE_ARRAY_COUNT(PaintCodes)],Tools[UE_ARRAY_COUNT(PaintCodes)][3];
}
bool Ready(int32 Type,int32 Tier)
{
    check(IsInGameThread());
    const int32 Role=RivetGuardMotion::Index(Type);
    if(Role<0||Role>=int32(UE_ARRAY_COUNT(Foundry::PaintCodes))||Tier<0||Tier>2)return false;
    // Keep all three representations together. A missing optional casting uses
    // the complete stock arm throughout the LOD cycle.
    if(!Foundry::Sleeves[Role].Load(Stock(Type),Role))return false;
    for(int32 Q=0;Q<3;++Q)
        if(!Foundry::Tools[Role][Q].Load(3+3*Role+Q,Role))return false;
    return true;
}
void Emit(int32 Type,int32 Tier,bool Sleeve,UProceduralMeshComponent& M,
          UMaterialInterface* Surface,UMaterialInstanceDynamic* Signal)
{
    check(IsInGameThread());
    const int32 Role=RivetGuardMotion::Index(Type);
    const auto& Stamp=Sleeve?Foundry::Sleeves[Role]:Foundry::Tools[Role][Tier];
    Stamp.Emit(M,Surface,Signal);
}
}
