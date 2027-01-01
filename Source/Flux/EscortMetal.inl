// Included after RailArt, sharing the strict decimal reader and winding.
#include "EscortMetal.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"

namespace EscortMetal
{
namespace Fabrication
{
#include "PartnerSurface.inl"
struct FPiece
{
    RailArt::Detail::FBatch Shell,Beacon;
    bool Lit=false,Printed=false;
};
static bool NameOK(const FString& Name)
{
    if(Name.IsEmpty()||Name.Len()>48)return false;
    for(TCHAR C:Name)if((C<'a'||C>'z')&&(C<'0'||C>'9')&&C!='_')return false;
    for(const TCHAR* Prefix:{TEXT("shore_"),TEXT("den_faro_"),TEXT("den_gasket_"),TEXT("den_tock_"),TEXT("calling_actor_"),
        TEXT("partner_rime_"),TEXT("partner_brim_"),TEXT("partner_fin_"),TEXT("partner_mica_"),TEXT("partner_lux_"),
        TEXT("skypet_nori_"),TEXT("skypet_cirrus_"),TEXT("glyph_"),TEXT("mech_"),TEXT("wildsignal_")})
        if(Name.StartsWith(Prefix,ESearchCase::CaseSensitive))return true;
    return false;
}

static bool Bake(FPiece& Piece,const FString& Name,int32 Tier,bool Moving,const FColor* Pigments)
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
    const FPartnerSurface Decoration(Name);
    for(const auto& Face:*Faces)
    {
        if(Decoration.Printed(Face.Swatch)){Decoration.Paint(Piece.Shell,Face);Piece.Printed=true;continue;}
        const bool Hot=Face.Swatch==MovingMark;
        if(Hot&&Moving)
        {
            Piece.Beacon.Add(Face,FColor::White);
            Piece.Lit=true;
            continue;
        }
        const bool Fixed=Face.Swatch==StaticMark||Hot;
        const auto& S=Face.Swatch;
        const auto RGB=Fixed?FColor(255,225,173):
            S==FColor(254,182,104)?Plating[Tier]:
            (Pigments&&S.R==153&&S.G==91&&S.B>=192&&S.B<=196)?Pigments[S.B-192]:S;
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
                    UMaterialInstanceDynamic* Lamp,bool Both,const FColor* Pigments=nullptr)
{
    if(!IsInGameThread()||Tier<0||Tier>2||Part.GetNumSections()!=0||
       (Lamp&&!IsValid(Lamp)))return false;
    static TWeakObjectPtr<UMaterialInterface> Finish;
    if(!Finish.IsValid())Finish=FluxSilver::Gear();
    if(!Finish.IsValid())return false;
    FPiece Stock[2];
    if(!Bake(Stock[0],Name,Tier,Lamp!=nullptr,Pigments))return false;
    if(Both&&(!Bake(Stock[1],Name+TEXT("_lo"),Tier,Lamp!=nullptr,Pigments)||Stock[0].Lit!=Stock[1].Lit))return false;
    auto* Surface=Stock[0].Printed||(Both&&Stock[1].Printed)?
        FPartnerSurface(Name).Resolve(Finish.Get()):Finish.Get();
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
        Use(Stock[I].Shell.Data,Surface);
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
bool TintedPair(UProceduralMeshComponent& Part,const FString& Name,UMaterialInstanceDynamic* Lamp,
                const FColor (&Pigments)[5])
{
    return Fabrication::Prepare(Part,Name,0,Lamp,true,Pigments);
}
void Detail(UProceduralMeshComponent& Part,bool Low)
{
    const int32 N=Part.GetNumSections();
    if(N==2||N==4)
        for(int32 I=0;I<N;++I)Part.SetMeshSectionVisible(I,(I>=N/2)==Low);
}
}
