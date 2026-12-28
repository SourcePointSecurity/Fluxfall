// Included after RailArt, sharing the strict decimal reader and winding.
#include "EscortMetal.h"

namespace EscortMetal
{
namespace Fabrication
{
struct FPiece
{
    RailArt::Detail::FBatch Shell,Beacon;
    bool Lit=false;
};
static bool NameOK(const FString& Name)
{
    if(Name.IsEmpty()||Name.Len()>48)return false;
    for(TCHAR C:Name)if((C<'a'||C>'z')&&(C<'0'||C>'9')&&C!='_')return false;
    for(const TCHAR* Prefix:{TEXT("den_faro_"),TEXT("den_gasket_"),TEXT("den_tock_"),
        TEXT("skypet_nori_"),TEXT("skypet_cirrus_")})
        if(Name.StartsWith(Prefix,ESearchCase::CaseSensitive))return true;
    return false;
}

static bool Bake(FPiece& Piece,const FString& Name,int32 Tier,bool Moving)
{
    using namespace RailArt::Detail;
    if(!NameOK(Name))return false;
    // A small soft cache of decoded faces, never whole triplicates for the
    // three finishes. The bind path still works if this fills on a future set.
    static TMap<FString,TArray<FFace>> Store;
    static int64 Bytes=0;
    TArray<FFace> Scratch;
    const auto* Faces=Store.Find(Name);
    if(!Faces)
    {
        if(!Read(Name,Scratch))return false;
        for(const auto& Face:Scratch)
            for(const auto& P:Face.P)if(P.GetAbsMax()>160.f)return false;
        Scratch.Shrink();
        const int64 Size=static_cast<int64>(Scratch.GetAllocatedSize());
        if(Bytes+Size<=8*1024*1024&&Store.Num()<240)
        {
            Bytes+=Size;
            Faces=&Store.Add(Name,MoveTemp(Scratch));
        }
        else Faces=&Scratch;
    }
    const FColor Plating[]={FColor(199,121,69),FColor(255,202,85),FColor(199,234,255)};
    for(const auto& Face:*Faces)
    {
        const bool Hot=Face.Swatch==MovingMark;
        if(Hot&&Moving)
        {
            Piece.Beacon.Add(Face,FColor::White);
            Piece.Lit=true;
            continue;
        }
        const bool Fixed=Face.Swatch==StaticMark||Hot;
        const auto RGB=Fixed?FColor(255,225,173):
            Face.Swatch==FColor(254,182,104)?Plating[Tier]:Face.Swatch;
        auto Value=FLinearColor::FromSRGBColor(RGB).ToFColor(false);
        Value.A=Fixed?140:0;
        Piece.Shell.Add(Face,Value);
    }
    if(Piece.Shell.Data.ProcIndexBuffer.IsEmpty())return false;
    for(auto& V:Piece.Shell.Data.ProcVertexBuffer)V.UV0*=6.25;
    Piece.Shell.Data.bEnableCollision=Piece.Beacon.Data.bEnableCollision=false;
    return true;
}

static bool Prepare(UProceduralMeshComponent& Part,const FString& Name,int32 Tier,
                    UMaterialInstanceDynamic* Lamp,bool Both)
{
    if(!IsInGameThread()||Tier<0||Tier>2||Part.GetNumSections()!=0||
       (Lamp&&!IsValid(Lamp)))return false;
    static TWeakObjectPtr<UMaterialInterface> Finish;
    if(!Finish.IsValid())Finish=FluxSilver::Gear();
    if(!Finish.IsValid())return false;
    FPiece Stock[2];
    if(!Bake(Stock[0],Name,Tier,Lamp!=nullptr))return false;
    if(Both&&(!Bake(Stock[1],Name+TEXT("_lo"),Tier,Lamp!=nullptr)||Stock[0].Lit!=Stock[1].Lit))return false;
    int32 Slot=0;
    for(int32 I=0;I<(Both?2:1);++I)
    {
        auto Use=[&](const FProcMeshSection& Section,UMaterialInterface* Paint)
        {
            Part.SetProcMeshSection(Slot,Section);
            Part.SetMaterial(Slot,Paint);
            if(I)Part.SetMeshSectionVisible(Slot,false);
            ++Slot;
        };
        Use(Stock[I].Shell.Data,Finish.Get());
        if(Stock[I].Lit)Use(Stock[I].Beacon.Data,Lamp);
    }
    return true;
}
}
bool Set(UProceduralMeshComponent& Part,const FString& Name,int32 Tier,UMaterialInstanceDynamic* Lamp)
{
    return Fabrication::Prepare(Part,Name,Tier,Lamp,false);
}
bool Pair(UProceduralMeshComponent& Part,const FString& Name,int32 Tier,UMaterialInstanceDynamic* Lamp)
{
    return Fabrication::Prepare(Part,Name,Tier,Lamp,true);
}
void Detail(UProceduralMeshComponent& Part,bool Low)
{
    const int32 N=Part.GetNumSections();
    if(N==2||N==4)
        for(int32 I=0;I<N;++I)Part.SetMeshSectionVisible(I,(I>=N/2)==Low);
}
}
