// File-local extension of RailArt.cpp. Reuse the bounded decimal decoder,
// hard-surface normals and material packing. No wider RailArt::Load access.
#include "ThunderMetal.h"

namespace ThunderMetal
{
namespace Works
{
struct FTemplate
{
    RailArt::Detail::FBatch Layer[3];
    int32 Channels=0;
    int64 Bytes=0;
};

template<bool Court> static TSharedPtr<const FTemplate> Parts(const FString& Name,bool* ColdRead=nullptr)
{
    using namespace RailArt::Detail;
    if(Name.Len()>56||
       !(Name.StartsWith(TEXT("fold_"),ESearchCase::CaseSensitive)||
         Name.StartsWith(TEXT("furnaceback_"),ESearchCase::CaseSensitive)||
         Name.StartsWith(TEXT("rayvolt_"),ESearchCase::CaseSensitive)))return {};
    for(TCHAR C:Name)if(C!='_'&&(C<'a'||C>'z')&&(C<'0'||C>'9'))return {};
    // Cache built sections by mesh, not material, because the two models
    // carry recurring hardware and can overlap an existing encounter.
    static TMap<FString,TSharedPtr<const FTemplate>> Tooling;
    static int64 Budget=0;
    if(auto* Reuse=Tooling.Find(Name))return *Reuse;
    // Cache raw triangles for an oversize later addition. If a model
    // exceeds even this reserve, rebuild it without growing the cache.
    static TMap<FString,TArray<FFace>> Overflow;
    static int64 Spare=0;
    const auto* Known=Overflow.Find(Name);
    if(ColdRead)
    {
        // Already parsed and outside the baked budget. A second build
        // here would be wasted; leave construction to the ordinary bind.
        if(Known)return {};
        *ColdRead=true;
    }
    TArray<FFace> Cold;
    if(!Known&&!Read(Name,Cold))return {};
    auto Asset=MakeShared<FTemplate>();
    const auto& Faces=Known?*Known:Cold;
    const FColor Trim=Name.StartsWith(TEXT("rayvolt_"))?FColor(157,239,255):FColor(255,140,63);
    for(const FFace& Face:Faces)
    {
        for(const auto& P:Face.P)if(P.GetAbsMax()>340.f)return {};
        const int32 Slot=Face.Swatch==MovingMark?1:Face.Swatch==FColor(254,53,92)?2:0;
        FColor Color=FColor::White;
        if(!Slot)
        {
            const bool Ember=Face.Swatch==StaticMark;
            Color=FLinearColor::FromSRGBColor(Ember?Trim:Face.Swatch).ToFColor(false);
            Color.A=Ember?155:0;
        }
        Asset->Layer[Slot].Add(Face,Color);
        Asset->Channels|=1<<Slot;
    }
    if(!(Asset->Channels&1))return {};
    for(auto& Batch:Asset->Layer)
    {
        auto& S=Batch.Data;
        S.bEnableCollision=false;
        for(auto& V:S.ProcVertexBuffer)V.UV0*=(150./36.);
        S.ProcVertexBuffer.Shrink();
        S.ProcIndexBuffer.Shrink();
        Asset->Bytes+=S.ProcIndexBuffer.GetAllocatedSize()+S.ProcVertexBuffer.GetAllocatedSize();
    }
    const TSharedPtr<const FTemplate> Ready=Asset;
    if(Tooling.Num()<(Court?108:192)&&Budget+Asset->Bytes<=(Court?19ll:28ll)*1024*1024)
    {
        Tooling.Add(Name,Ready);
        Budget+=Asset->Bytes;
    }
    else if(!Known&&Overflow.Num()<192)
    {
        Cold.Shrink();
        const int64 Used=static_cast<int64>(Cold.GetAllocatedSize());
        if(Spare+Used<=5ll*1024*1024)
        {
            Overflow.Add(Name,MoveTemp(Cold));
            Spare+=Used;
        }
    }
    return Ready;
}
// The cosmetic cache is independently bounded so a Court appearance never
// evicts a mammoth or ray scheduled later in the same set.
static TSharedPtr<const FTemplate> Stock(const FString& Name)
{
    if(Name.StartsWith(TEXT("fold_"),ESearchCase::CaseSensitive))return Parts<true>(Name);
    return Parts<false>(Name);
}
}
bool Pair(UProceduralMeshComponent& Part,const FString& Name,
          UMaterialInstanceDynamic* Lamp,UMaterialInstanceDynamic* Aux)
{
    if(!IsInGameThread()||Part.GetNumSections())return false;
    static TWeakObjectPtr<UMaterialInterface> Lacquer;
    if(!Lacquer.IsValid())Lacquer=FluxSilver::Gear();
    if(!Lacquer.IsValid())return false;
    const auto High=Works::Stock(Name),Low=Works::Stock(Name+TEXT("_lo"));
    if(!High||!Low||High->Channels!=Low->Channels)return false;
    if(((High->Channels&2)&&!IsValid(Lamp))||((High->Channels&4)&&!IsValid(Aux)))return false;
    UMaterialInterface* Paint[]={Lacquer.Get(),Lamp,Aux};
    int32 Index=0;
    for(int32 Step=0;Step<2;++Step)
    {
        const auto& Parts=Step?Low:High;
        for(int32 Track=0;Track<3;++Track)
        {
            if(!(Parts->Channels&(1<<Track)))continue;
            Part.SetProcMeshSection(Index,Parts->Layer[Track].Data);
            Part.SetMaterial(Index,Paint[Track]);
            if(Step)Part.SetMeshSectionVisible(Index,false);
            ++Index;
        }
    }
    return true;
}
void Detail(UProceduralMeshComponent& Part,bool Low)
{
    const int32 N=Part.GetNumSections();
    if(N==2||N==4||N==6)for(int32 S=0;S<N;++S)Part.SetMeshSectionVisible(S,(S>=N/2)==Low);
}
}
