// Included inside namespace Galleria. The existing loader, materials, batching,
// component ownership and cull distances are shared by the new assemblies.
namespace Breadcrumb
{
struct FThreshold
{
    double NX,NY,Depth,Offset,Radius,HalfWall;
    bool Return;
};
struct FGateRange { int32 First,Count; };
#include "BreadcrumbSites.inl"
static_assert(UE_ARRAY_COUNT(Bounds)==int32(EShell::Tram)+3);

static void Stamp(Detail::FBatch& Batch,EKit Kit,int32 Kind)
{
    if(!UseBreadcrumbs()||Kind<0||Kind>=int32(UE_ARRAY_COUNT(Bounds)))return;
    const auto& Faces=Detail::Surface(Kit,7);
    const auto& Span=Bounds[Kind];
    for(int32 K=0;K<Span.Count;++K)
    {
        const auto& D=Gates[Span.First+K];
        const FVector Out(D.NX,D.NY,0.);
        const FVector Right(-D.NY,D.NX,0.);
        const FVector Base=Out*D.Depth+FVector(D.NY!=0.?D.Offset:0.,D.NX!=0.?D.Offset:0.,0.);
        auto Place=[&](const FVector& P,bool Upper)
        {
            const double X=Upper?P.X-D.HalfWall:P.X;
            const double Y=Upper?P.Y+(P.Y>0.?1.:-1.)*(D.Radius-200.):P.Y*D.Radius/200.;
            return Base+Out*X+Right*Y+FVector(0.,0.,P.Z);
        };
        for(const auto& Face:Faces)
        {
            const bool Upper=Face.P[0].Z>5.;
            if(Upper&&!D.Return)continue;
            Batch.Add(Place(Face.P[0],Upper),Place(Face.P[1],Upper),Place(Face.P[2],Upper),Face.Tint);
        }
    }
}
}
bool UseBreadcrumbs()
{
    static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicWaymarks"));
    return !Old;
}
void RelayArtwork(UProceduralMeshComponent* Pad)
{
    if(!Pad||!UseBreadcrumbs()||Pad->GetNumSections()!=4)return;
    UMaterialInterface* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"));
    if(!Paint)return;
    // Both sections belong to the original rotating disc and die with it.
    const auto& Race=Detail::Surface(EKit::Haven,8);
    const auto& Symbol=Detail::Surface(EKit::Haven,9);
    if(Race.IsEmpty()||Symbol.IsEmpty())return;
    auto Place=[&](int32 Index,const TArray<Detail::FFace>& Faces)
    {
        Detail::FBatch B;
        for(const auto& Face:Faces)B.Add(Face.P[0],Face.P[1],Face.P[2],Face.Tint);
        Pad->SetProcMeshSection(Index,B.Mesh);
        Pad->SetMaterial(Index,Paint);
    };
    Place(4,Race);Place(5,Symbol);
}
void RelayApproach(UProceduralMeshComponent* Pad,double RangeSq)
{
    if(!Pad||Pad->GetNumSections()!=6)return;
    // Keep the space above the player clear while vaulting through the site.
    const bool Visible=Pad->IsMeshSectionVisible(5);
    if(Visible&&RangeSq<750.*750.)Pad->SetMeshSectionVisible(5,false);
    else if(!Visible&&RangeSq>855.*855.)Pad->SetMeshSectionVisible(5,true);
}
void StationThresholds(AActor* Owner,const FVector& Base,double Yaw,bool Major)
{
    if(!Owner||Classic()||!UseBreadcrumbs())return;
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"));
    if(!Material)return;
    // Rail courts don't have a Galleria shell. Submit one small section per hall,
    // without registering a dummy room with the map, Strongbox or enemy AI.
    Detail::FBatch Batch;
    const FSite S{EShell::Terminal,EKit::Zenith,Base,Yaw,0.,0};
    Breadcrumb::Stamp(Batch,S.Kit,int32(EShell::Tram)+(Major?1:2));
    Batch.Submit(Owner,S,Material,false,true);
}
