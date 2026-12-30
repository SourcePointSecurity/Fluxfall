// Fold the rank-and-file fittings into the original torso, head and shoulder.
// Bodies are baked once. Costume changes never add a mesh section or allocate
// a separate copy of every skin. Only per-vertex paint changes on the game thread.
#include "RivetGuardMotion.h"
namespace RivetGuard
{
namespace Workshop
{
struct FPaint {uint32 RGB;int32 Role;};
struct FPiece {const TCHAR* Source;int32 Faces;const TCHAR* Wear;int32 Added;bool Lamp;};
#include "RivetGuardParts.inl"
static_assert(UE_ARRAY_COUNT(Dyes)==UE_ARRAY_COUNT(Parts));
static FColor Linear(uint32 RGB)
{
    FColor C=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB))).ToFColor(false);
    C.A=0;
    return C;
}
struct FMask {uint8 Ink,Shade;};
struct FSection
{
    bool Tried=false,Good=false;
    int32 Style=INDEX_NONE;
    FProcMeshSection Body,Lamp;
    TArray<FMask> Masks;
    bool Bake(int32 Role,int32 Part)
    {
        if(Tried)return Good;
        Tried=true;
        const auto& P=Parts[Role][Part];
        RailArt::Detail::FBatch Hull,Light;
        auto Append=[&](const TCHAR* Key,int32 Count,bool Fitting)
        {
            TArray<RailArt::Detail::FFace> Faces;
            // Only the exact role palette from the foundry is accepted here.
            // Some original enamels use a red channel of 255.
            if(!RailArt::Detail::Read(Key,Faces,true)||Faces.Num()!=Count)return false;
            for(const auto& Row:Faces)
            {
                for(const auto& Point:Row.P)if(Point.GetAbsMax()>128.f)return false;
                const int32 RGB=(int32(Row.Swatch.R)<<16)|(int32(Row.Swatch.G)<<8)|Row.Swatch.B;
                if(!RGB)return false;
                const auto& Palette=Dyes[Role];
                int32 Index=0;
                while(Index<int32(UE_ARRAY_COUNT(Palette))&&Palette[Index].RGB!=uint32(RGB))++Index;
                if(Index>=int32(UE_ARRAY_COUNT(Palette)))return false;
                if(!Palette[Index].Role)
                {
                    if(Fitting)return false;
                    Light.Add(Row,FColor::White);
                    continue;
                }
                // A neutral red stores terrain-independent plate wear. The green
                // component keeps adjacent paint regions from welding together.
                Hull.Add(Row,FColor(176,uint8(8*Index),128,0));
                const auto& Vertices=Hull.Data.ProcVertexBuffer;
                while(Masks.Num()<Vertices.Num())
                {
                    const uint8 Shade=Vertices[Masks.Num()].Color.R;
                    Masks.Add(FMask{uint8(Index),Shade});
                }
            }
            return true;
        };
        if(!Append(P.Source,P.Faces,false)||(P.Added&&!Append(P.Wear,P.Added,true))||
           Hull.Data.ProcIndexBuffer.IsEmpty()||P.Lamp==Light.Data.ProcIndexBuffer.IsEmpty())return false;
        Body=MoveTemp(Hull.Data);Lamp=MoveTemp(Light.Data);
        Body.bEnableCollision=Lamp.bEnableCollision=false;
        for(auto& V:Body.ProcVertexBuffer)V.UV0*=2.65;
        Good=true;
        return true;
    }
    void Paint(int32 Role,int32 Slot,int32 House)
    {
        const bool Alternate=Slot==1||Slot==3||Slot==7;
        const int32 Next=2*House+int32(Alternate);
        if(Style==Next)return;
        Style=Next;
        FColor Palette[24]{};
        const auto& Row=Dyes[Role];
        for(int32 J=0;J<int32(UE_ARRAY_COUNT(Row));++J)
        {
            const auto& Dye=Row[J];
            int32 Id=Dye.Role;
            if(Alternate&&(Id==13||Id==14))Id=27-Id;
            // The opposite upper arm, helmet and chest carry the role livery.
            if(Id==1&&(Slot==0||Slot==6||Slot==3))Id=6;
            Palette[J]=Linear(Id>=2?Houses[House][Id-2]:Dye.RGB);
        }
        for(int32 J=0;J<Masks.Num();++J)
        {
            const auto Mask=Masks[J];
            const FColor Base=Palette[Mask.Ink];
            auto Shade=[Mask](int32 Channel){return uint8(FMath::Min(255,(Channel*Mask.Shade+88)/176));};
            Body.ProcVertexBuffer[J].Color=FColor(Shade(Base.R),Shade(Base.G),Shade(Base.B),0);
        }
    }
};
static FSection Cache[UE_ARRAY_COUNT(Parts)][13];
constexpr int32 Start(int32 Tier){return Tier==0?0:Tier==1?7:10;}
}
bool Ready(int32 Type,int32 Tier)
{
    const int32 Role=RivetGuardMotion::Index(Type);
    if(Role<0||Role>=int32(UE_ARRAY_COUNT(Workshop::Parts))||Tier<0||Tier>2)return false;
    for(int32 K=0;K<(Tier?3:7);++K)
    {
        const int32 Part=Workshop::Start(Tier)+K;
        if(!Workshop::Cache[Role][Part].Bake(Role,Part))return false;
    }
    return true;
}
void Emit(int32 Type,int32 Tier,int32 Slot,int32 House,UProceduralMeshComponent& Mesh,
          UMaterialInterface* Surface,UMaterialInstanceDynamic* Light)
{
    check(IsInGameThread()&&House>=0&&House<4);
    static constexpr int32 Piece[]={0,0,1,1,2,3,4,4,5,5,6,6};
    const int32 Role=RivetGuardMotion::Index(Type);
    auto& Part=Workshop::Cache[Role][Workshop::Start(Tier)+Piece[Slot]];
    Part.Paint(Role,Slot,House);
    // SetProcMeshSection copies the game-thread buffer. Repainting a subsequent
    // spawn or opposite shoulder cannot change any resident component.
    Mesh.SetProcMeshSection(0,Part.Body);
    Mesh.SetMaterial(0,Surface);
    if(!Part.Lamp.ProcIndexBuffer.IsEmpty())
    {
        Mesh.SetProcMeshSection(1,Part.Lamp);
        Mesh.SetMaterial(1,Light);
    }
}
}

