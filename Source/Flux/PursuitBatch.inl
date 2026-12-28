// Included after VanguardBatch in RailArt.cpp. Share the production tangent,
// linear paint and strict reader without exposing a loose filename interface.
namespace PursuitArt
{
namespace Data
{
#include "PursuitParts.inl"
static VanguardVisual::Batch::FBake Cache[2][13];
static constexpr int32 Start(int32 Tier){return Tier==0?0:Tier==1?7:10;}
}
bool Ready(int32 Family,int32 Tier)
{
    if(Family<0||Family>1||Tier<0||Tier>2)return false;
    for(int32 K=0;K<(Tier?3:7);++K)
    {
        const int32 J=Data::Start(Tier)+K;
        if(!Data::Cache[Family][J].Make(Data::Catalog[Family][J],
            Tier?(K==1||K==2):(K==3||K==6),1))return false;
    }
    return true;
}
void Emit(int32 Family,int32 Tier,int32 Slot,UProceduralMeshComponent& Mesh,
    UMaterialInterface* Paint,UMaterialInstanceDynamic* Light)
{
    static constexpr int32 Unique[]={0,0,1,1,2,3,4,4,5,5,6,6};
    const auto& Piece=Data::Cache[Family][Data::Start(Tier)+Unique[Slot]];
    Mesh.SetProcMeshSection(0,Piece.Body);
    Mesh.SetMaterial(0,Paint);
    if(!Piece.Cue.ProcIndexBuffer.IsEmpty())
    {
        Mesh.SetProcMeshSection(1,Piece.Cue);
        Mesh.SetMaterial(1,Light);
    }
}
}
