#include "Lacquer.h"
#include "OperatorModels.h"
#include "SurfaceFinish.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace FluxLacquer
{
static bool Enabled()
{
    static const bool Plain=FParse::Param(FCommandLine::Get(),TEXT("ClassicLacquer"));
    return !Plain&&FApp::CanEverRender();
}
static bool Accept(const FString& Name)
{
    if(OperatorModels::Has(OperatorModels::ModelId(Name)))return true;
    if(Name.StartsWith(TEXT("docklight_"))||Name.StartsWith(TEXT("skystep_"))||Name.StartsWith(TEXT("deck_"))||Name.StartsWith(TEXT("plate"))||Name.StartsWith(TEXT("calling"))||
       Name.StartsWith(TEXT("echo_"))||Name.StartsWith(TEXT("ferris_"))||
       Name.StartsWith(TEXT("kora_"))||Name.StartsWith(TEXT("vale_"))||
       Name.StartsWith(TEXT("rill_"))||Name.StartsWith(TEXT("orris_"))||
       Name.StartsWith(TEXT("suri_"))||Name.StartsWith(TEXT("kest_"))||
       Name.StartsWith(TEXT("juno_"))||Name.StartsWith(TEXT("cairn_"))||Name.StartsWith(TEXT("furnace_"))||
       Name.StartsWith(TEXT("beacon_"))||
       Name.StartsWith(TEXT("carillon_"))||Name.StartsWith(TEXT("rootwake_"))||Name.StartsWith(TEXT("mael_")))return true;
    return Name.Contains(TEXT("_near_")) &&
        (Name.StartsWith(TEXT("sight_"))||Name.StartsWith(TEXT("batt_"))||Name.StartsWith(TEXT("slip_")));
}
FVector Coating(FColor Swatch)
{
    // roughness, fraction of bare metal, fraction of elastomer
    int High=FMath::Max3<int>(Swatch.R,Swatch.G,Swatch.B);
    int Low=FMath::Min3<int>(Swatch.R,Swatch.G,Swatch.B);
    if(High<73)return FVector(.649,0.,1.);
    if(High<106&&High-Low<62)return FVector(.498,0.,.37);
    // Light alloy, gunmetal, or a warm machined insert. Painted ivory and
    // bright orange enamel stay dielectric even on reflective trim.
    const bool Steel=High-Low<58&&High<220&&int(Swatch.B)+4>int(Swatch.R);
    const bool Brass=Swatch.R>=156&&Swatch.R<242&&Swatch.G>90&&Swatch.G<202&&
        int(Swatch.G)>int(Swatch.B)+31&&int(Swatch.G)*10>int(Swatch.R)*6;
    if(Steel||Brass)return FVector(Brass?.301:.345,1.,0.);
    return FVector(High>195?.358:.432,0.,0.);
}

UTexture2D* Detail()
{
    if(!Enabled())return nullptr;
    static TWeakObjectPtr<UTexture2D> Saved;
    static bool Missing=false;
    if(Missing)return nullptr;
    if(!Saved.IsValid())
    {
        auto* Tile=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Finish/T_Lacquer.T_Lacquer"),nullptr,LOAD_Quiet|LOAD_NoWarn);
#if WITH_EDITOR
        // UE can return a placeholder during the first async DDC build.
        // Resolve this one map once before deciding to keep the fallback.
        if(Tile)Tile->BlockOnAnyAsyncBuild();
#endif
        if(!Tile||Tile->GetSizeX()!=4096||Tile->GetSizeY()!=4096||Tile->SRGB)
        {
            UE_LOG(LogTemp,Display,TEXT("Flux Lacquer tile unavailable (%s %dx%d sRGB=%d). Keeping base coatings"),
                *GetNameSafe(Tile),Tile?Tile->GetSizeX():0,Tile?Tile->GetSizeY():0,Tile?int32(Tile->SRGB):-1);
            Missing=true;
            return nullptr;
        }
        // The near meshes are procedural and have no baked UV streaming
        // data. Request full detail for this single shared BC7 tile while it
        // is in use. Keep the normal memory bias and release with the asset.
        Tile->bForceMiplevelsToBeResident=true;
        Saved=Tile;
    }
    return Saved.Get();
}
FPanel::FPanel(const FString& Model)
{
    if(!Accept(Model)||!Detail())return;
    Wardrobe=OperatorModels::Has(OperatorModels::ModelId(Model))||Model.StartsWith(TEXT("deck_"))||
        Model.StartsWith(TEXT("plate"))||Model.StartsWith(TEXT("echo_"))||Model.StartsWith(TEXT("ferris_"))||
        Model.StartsWith(TEXT("kora_"))||Model.StartsWith(TEXT("vale_"))||
        Model.StartsWith(TEXT("rill_"))||Model.StartsWith(TEXT("orris_"))||
        Model.StartsWith(TEXT("suri_"))||Model.StartsWith(TEXT("kest_"))||
        Model.StartsWith(TEXT("juno_"))||Model.StartsWith(TEXT("cairn_"));
    static TWeakObjectPtr<UMaterialInterface> Saved;
    static bool Missing=false;
    if(Missing)return;
    if(!Saved.IsValid())
    {
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Lacquer.M_Lacquer"),nullptr,LOAD_Quiet|LOAD_NoWarn);
        if(!Base){Missing=true;return;}
        Saved=Base;
    }
    Parent=Saved.Get();
}
UMaterialInstanceDynamic* FPanel::Apply(UProceduralMeshComponent* Part,FColor Swatch,
    const TArray<FVector>& Normals,TArray<FProcMeshTangent>& Basis) const
{
    if(!Parent||Normals.IsEmpty()||Normals.Num()%3!=0)return nullptr;
    Basis.Reset(Normals.Num());
    for(int32 I=0;I<Normals.Num();I+=3)
    {
        FProcMeshTangent Frame;
        if(!FluxSurfaceFinish::FSurface::Tangent(Normals[I],Frame))return nullptr;
        Basis.Add(Frame);Basis.Add(Frame);Basis.Add(Frame);
    }
    auto* Painted=UMaterialInstanceDynamic::Create(Parent,Part);
    if(!Painted)return nullptr;
    if(Wardrobe)if(auto* Weave=OperatorModels::Cloth())Painted->SetTextureParameterValue(TEXT("LacquerTile"),Weave);
    const auto Profile=Coating(Swatch);
    Painted->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Swatch));
    Painted->SetVectorParameterValue(TEXT("Surface"),FLinearColor(Profile.X,Profile.Y,Profile.Z,1.f));
    return Painted;
}
}

