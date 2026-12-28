#include "RailArt.h"
#include "CombatParts.h"
#include "DistrictProbe.h"
#include "SilverLayer.h"
#include "RedoubtArt.h"
#include "PassageMeshes.h"
#include "WatchMeshes.h"
#include "SummitParts.h"
#include "KeeperParts.h"
#include "TideParts.h"
#include "CustodianParts.h"
#include "OpalParts.h"
#include "SkylineFleet.h"
#include "AtlasCatalog.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace RailArt
{
namespace Detail
{
struct FFace
{
    FVector3f P[3];
    FColor Swatch;
};
static const FColor StaticMark(255,240,255);
static const FColor MovingMark(255,53,92);
static bool Supported(const FString& Name)
{
    if(Name.StartsWith(TEXT("skyline_"),ESearchCase::CaseSensitive))return SkylineFleet::Match(Name);
    if(Name.StartsWith(TEXT("atlas_"),ESearchCase::CaseSensitive))return AtlasArt::Supported(Name);
    if(Name.StartsWith(TEXT("watchrig_"),ESearchCase::CaseSensitive))return RedoubtArt::Supported(Name);
    if(Name.StartsWith(TEXT("inlay"),ESearchCase::CaseSensitive)){
        for(int I=0;I<24;++I)if(Name==FString::Printf(TEXT("inlay%d"),I))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("pass_"),ESearchCase::CaseSensitive))return PassageParts::Supports(Name,false);
    if(Name.StartsWith(TEXT("watch_"),ESearchCase::CaseSensitive))return WatchParts::Supports(Name,false);
    if(Name.StartsWith(TEXT("semaphore_"),ESearchCase::CaseSensitive)){
        for(const TCHAR* Item:{TEXT("semaphore_chain_l"),TEXT("semaphore_chain_r"),
            TEXT("semaphore_arrows_l"),TEXT("semaphore_arrows_r"),TEXT("semaphore_seal_l"),
            TEXT("semaphore_seal_r"),TEXT("semaphore_tooth")})
            if(Name.Equals(Item,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("sliprace_"),ESearchCase::CaseSensitive))
    {
        for(const TCHAR* Part:{TEXT("sliprace_sluice"),TEXT("sliprace_rotor"),TEXT("sliprace_coin"),
            TEXT("sliprace_grate"),TEXT("sliprace_tide"),TEXT("sliprace_spray")})
            if(Name.Equals(Part,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("tithe_"),ESearchCase::CaseSensitive)){
        static const TCHAR* const Kit[]={TEXT("tithe_body"),TEXT("tithe_vane"),TEXT("tithe_tail"),
            TEXT("tithe_sail_l"),TEXT("tithe_sail_r"),TEXT("tithe_fork"),TEXT("tithe_cannon"),
            TEXT("tithe_coffer"),TEXT("tithe_lid")};
        for(const TCHAR* Part:Kit)if(Name.Equals(Part,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name==TEXT("furnace_disc")||Name==TEXT("furnace_cart")||
       Name==TEXT("furnace_turret")||Name==TEXT("furnace_barrel"))return true;
    if(Name.StartsWith(TEXT("estuary_"),ESearchCase::CaseSensitive))
    {
        for(const TCHAR* Item:{TEXT("estuary_weir"),TEXT("estuary_hive"),TEXT("estuary_turbine"),TEXT("estuary_ladle"),
           TEXT("estuary_reel"),TEXT("estuary_vane"),TEXT("estuary_packet"),TEXT("estuary_sail"),
           TEXT("estuary_courier"),TEXT("estuary_stamp"),TEXT("estuary_fruiting"),TEXT("estuary_wheel"),
           TEXT("estuary_bulb"),TEXT("estuary_armature"),TEXT("estuary_finlet"),
           TEXT("estuary_chest"),TEXT("estuary_lid"),TEXT("estuary_sign"),TEXT("estuary_grove")})
            if(Name.Equals(Item,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("opera_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Sets[]={
        TEXT("opera_banner"),TEXT("opera_drum"),TEXT("opera_door"),TEXT("opera_lock"),
        TEXT("opera_badge"),TEXT("opera_irispoint"),TEXT("opera_mandala"),TEXT("opera_crown"),
        TEXT("opera_clapper"),TEXT("opera_basket"),TEXT("opera_drawer"),TEXT("opera_lid"),
        TEXT("opera_surf"),TEXT("opera_echo"),TEXT("opera_goblet"),TEXT("opera_lunette"),
        TEXT("opera_vellum")};
        for(const auto* N:Sets)if(Name.Equals(N,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("beacon_"),ESearchCase::CaseSensitive))
    {
        for(const TCHAR* Item:{TEXT("beacon_gallery"),TEXT("beacon_cap"),TEXT("beacon_fresnel"),TEXT("beacon_cog"),
            TEXT("beacon_wreck"),TEXT("beacon_cloth"),TEXT("beacon_flag"),TEXT("beacon_key"),TEXT("beacon_locker"),TEXT("beacon_sextant")})
            if(Name.Equals(Item,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("tandem_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Drones[]={
            TEXT("tandem_cradle_hull"),
            TEXT("tandem_cradle_jaw_l"),
            TEXT("tandem_cradle_jaw_r"),
            TEXT("tandem_cradle_screw_l"),
            TEXT("tandem_cradle_screw_r"),
            TEXT("tandem_cradle_spool"),
            TEXT("tandem_cradle_trim_l"),
            TEXT("tandem_cradle_trim_r"),
            TEXT("tandem_cradle_winch_l"),
            TEXT("tandem_cradle_winch_r"),
            TEXT("tandem_finch_chin"),
            TEXT("tandem_finch_cowl"),
            TEXT("tandem_finch_fan_l"),
            TEXT("tandem_finch_fan_r"),
            TEXT("tandem_finch_hull"),
            TEXT("tandem_finch_iris"),
            TEXT("tandem_finch_spar_l"),
            TEXT("tandem_finch_spar_r"),
        };
        for(const TCHAR* Key:Drones)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("heirloom_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Caches[]={TEXT("heirloom_far"),TEXT("heirloom_case"),TEXT("heirloom_lid"),
            TEXT("heirloom_rose"),TEXT("heirloom_clasp"),TEXT("heirloom_seed")};
        for(const TCHAR* Item:Caches)if(Name.Equals(Item,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("sky_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Areas[]={TEXT("sky_fair_"),TEXT("sky_bath_"),TEXT("sky_pear_"),TEXT("sky_ink_")};
        static const TCHAR* const Assets[]={TEXT("base"),TEXT("rotor"),TEXT("base_lo"),TEXT("rotor_lo"),TEXT("console"),
            TEXT("awning"),TEXT("portal"),TEXT("facade"),TEXT("story0"),TEXT("story1"),TEXT("story2"),TEXT("story3"),TEXT("story4"),TEXT("story5")};
        for(const TCHAR* Prefix:Areas)
        {
            if(!Name.StartsWith(Prefix,ESearchCase::CaseSensitive))continue;
            const FString Item=Name.Mid(FCString::Strlen(Prefix));
            for(const TCHAR* Suffix:Assets)if(Item.Equals(Suffix,ESearchCase::CaseSensitive))return true;
            return false;
        }
        return false;
    }
    if(Name.StartsWith(TEXT("wardenride_"),ESearchCase::CaseSensitive))return CustodianParts::Has(Name);
    if(Name.StartsWith(TEXT("opal_"),ESearchCase::CaseSensitive))return OpalParts::Has(Name);
    if(Name.StartsWith(TEXT("terrace_"),ESearchCase::CaseSensitive))return TideParts::Has(Name);
    if(Name.StartsWith(TEXT("keeper_"),ESearchCase::CaseSensitive))return BellKeeper::Supported(Name);
    if(Name.StartsWith(TEXT("summit_"),ESearchCase::CaseSensitive))return SummitParts::Has(Name);
    if(Name.StartsWith(TEXT("zenith_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const Standards[]={
            TEXT("zenith_orbit_pack"),
            TEXT("zenith_orbit_port"),
            TEXT("zenith_orbit_star"),
            TEXT("zenith_relay_pack"),
            TEXT("zenith_relay_port"),
            TEXT("zenith_relay_star"),
            TEXT("zenith_thurible_pack"),
            TEXT("zenith_thurible_port"),
            TEXT("zenith_thurible_star"),
        };
        for(const TCHAR* Key:Standards)if(Name.Equals(Key,ESearchCase::CaseSensitive))return true;
        return false;
    }
    if(Name.StartsWith(TEXT("mael_"),ESearchCase::CaseSensitive))
    {
        static const TCHAR* const WardenParts[]={
            TEXT("mael_h_arm"),
            TEXT("mael_h_foot"),
            TEXT("mael_h_heart"),
            TEXT("mael_h_hull"),
            TEXT("mael_h_jaw"),
            TEXT("mael_h_leg"),
            TEXT("mael_h_neck"),
            TEXT("mael_h_shin"),
            TEXT("mael_h_skull"),
            TEXT("mael_h_tail"),
            TEXT("mael_h_talon"),
            TEXT("mael_k_fang"),
            TEXT("mael_k_fin"),
            TEXT("mael_k_foot"),
            TEXT("mael_k_hose"),
            TEXT("mael_k_hull"),
            TEXT("mael_k_leg"),
            TEXT("mael_k_mantle"),
            TEXT("mael_k_pilot"),
            TEXT("mael_k_shin"),
            TEXT("mael_k_siphon"),
            TEXT("mael_k_streamer"),
            TEXT("mael_k_turbine"),
        };
        for(const TCHAR* Part:WardenParts)if(Name.Equals(Part,ESearchCase::CaseSensitive))return true;
        return false;
    }
    static const FString Stocks[]={TEXT("rail_leaf_"),TEXT("rail_oxide_"),TEXT("rail_codex_"),TEXT("rail_dusk_")};
    static const TCHAR* const Parts[]={TEXT("car"),TEXT("car_lo"),TEXT("rotor"),TEXT("beacon"),TEXT("beacon_lo"),
        TEXT("portal"),TEXT("facade"),TEXT("landing"),TEXT("story0"),TEXT("story1"),TEXT("story2"),TEXT("story3"),
        TEXT("story4"),TEXT("story5")};
    for(const FString& Stock:Stocks)
    {
        if(!Name.StartsWith(Stock,ESearchCase::CaseSensitive))continue;
        const FString Part=Name.Mid(Stock.Len());
        for(const TCHAR* Tail:Parts)if(Part.Equals(Tail,ESearchCase::CaseSensitive))return true;
        return false;
    }
    return false;
}
static bool Read(const FString& Name,TArray<FFace>& Faces)
{
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
    DistrictProbe::FScope TraceRail(DistrictProbe::Rail,-1,&Name);
    DistrictProbe::FScope TraceIO(DistrictProbe::Disk);
#endif
    TArray<uint8> Bytes;
#if defined(UE_BUILD_SHIPPING)
    if(!CombatParts::Read(Name,Bytes))return false;
#else
    // The standalone geometry harnesses extract this reader without UE.
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri"))))||
       Bytes.IsEmpty()||Bytes.Num()>1024*1024)return false;
#endif
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
    TraceIO.Finish();
#endif
    const uint8* P=Bytes.GetData();
    const uint8* End=P+Bytes.Num();
    auto Skip=[&](){while(P<End&&(*P==' '||*P=='\r'||*P=='\n'||*P=='\t'))++P;};
    auto Value=[&](float& Out)
    {
        Skip();
        const bool Minus=P<End&&*P=='-';
        if(Minus)++P;
        if(P>=End||*P<'0'||*P>'9')return false;
        int32 V=0,D=1;
        while(P<End&&*P>='0'&&*P<='9')
        {
            V=V*10+(*P++-'0');
            if(V>1024)return false;
        }
        if(P<End&&*P=='.')
        {
            ++P;
            if(P>=End||*P<'0'||*P>'9')return false;
            while(P<End&&*P>='0'&&*P<='9')
            {
                if(D>=1000)return false;
                V=V*10+(*P++-'0');D*=10;
            }
        }
        if(P<End&&*P!=' '&&*P!='\r'&&*P!='\n'&&*P!='\t')return false;
        Out=float(Minus?-V:V)/float(D);
        return true;
    };
    TArray<FFace> Temp;
    Temp.Reserve(FMath::Min(Bytes.Num()/56,9300));
    Skip();
    while(P<End)
    {
        if(Temp.Num()>=9300)return false;
        float A[12];
        for(float& X:A)if(!Value(X))return false;
        for(int32 I=0;I<3;++I)if(A[I]<0||A[I]>255||A[I]!=int32(A[I]))return false;
        FFace& F=Temp.AddDefaulted_GetRef();
        F.Swatch={uint8(A[0]),uint8(A[1]),uint8(A[2]),255};
        if(F.Swatch.R==255&&F.Swatch!=MovingMark&&F.Swatch!=StaticMark)return false;
        for(int32 I=0;I<3;++I)F.P[I]={A[3*I+3],A[3*I+4],A[3*I+5]};
        if(FVector3f::CrossProduct(F.P[2]-F.P[0],F.P[1]-F.P[0]).SizeSquared()<1.e-9f)return false;
        Skip();
    }
    if(Temp.IsEmpty())return false;
    Faces=MoveTemp(Temp);
    return true;
}
// Baked-in local grime and salt streaking. Never use world space on moving stock.
// Evaluate at construction only. Masked lamps bypass this and retain their event color.
static FColor Finish(FColor Base,const FVector& P,const FVector& N)
{
    if(Base.A!=0)return Base;
    const double Grain=FMath::Sin(P.X*.251+P.Y*.179+P.Z*.095);
    const double Valley=FMath::Cos(P.X*.087+P.Y*.13)+.17*FMath::Sin(P.Z*.083);
    const double Runoff=FMath::Clamp((Valley-.75)*2.9,0.,1.)*(1.-FMath::Abs(N.Z));
    const double Deposit=FMath::Clamp(1.-P.Z/150.,0.,1.);
    const double Light=.993+.065*Grain+.08*N.Z-.105*Runoff-.079*Deposit;
    auto Channel=[&](uint8 C,double Fade){return uint8(FMath::Clamp(FMath::RoundToInt(C*Light+Fade*Deposit),0,255));};
    return FColor(Channel(Base.R,2.35),Channel(Base.G,1.5),Channel(Base.B,.83),0);
}
struct FBatch
{
    FProcMeshSection Data;
    FColor Key=FColor::Black;
    int32 PrevA=0,PrevB=0;
    void Add(const FFace& F,FColor Color)
    {
        const FVector A(F.P[0]),B(F.P[1]),C(F.P[2]);
        const FVector N=FVector::CrossProduct(C-A,B-A).GetSafeNormal();
        const FVector U=FVector::CrossProduct(FMath::Abs(N.Z)>.97?FVector::ForwardVector:FVector::UpVector,N).GetSafeNormal();
        const FVector V=FVector::CrossProduct(N,U);
        auto& Vert=Data.ProcVertexBuffer;
        auto Put=[&](const FVector& P)
        {
            const int32 I=Vert.AddDefaulted();
            auto& Vertex=Vert[I];
            Vertex.Position=P;
            Vertex.Normal=N;
            Vertex.Color=Finish(Color,P,N);
            Vertex.Tangent=FProcMeshTangent(U,false);
            Vertex.UV0=FVector2D(FVector::DotProduct(P,U)/150.,FVector::DotProduct(P,V)/150.);
            Data.SectionLocalBox+=P;
            return I;
        };
        const bool Fan=!Vert.IsEmpty()&&Vert[PrevA].Position==A&&Vert[PrevB].Position==C&&
            Vert[PrevA].Normal.Equals(N,1.e-6)&&Vert[PrevA].Color==Finish(Color,A,N);
        const int32 Old=PrevB;
        if(!Fan)PrevA=Put(A);
        PrevB=Put(B);
        Data.ProcIndexBuffer.Add(PrevA);Data.ProcIndexBuffer.Add(PrevB);Data.ProcIndexBuffer.Add(Fan?Old:Put(C));
    }
};
}
#include "CisternBatch.inl"

UMaterialInstanceDynamic* Load(UProceduralMeshComponent* Mesh,const FString& Name,FLinearColor Light,float Cull,bool Moving)
{
    using namespace Detail;
    if(Name.StartsWith(TEXT("cis_"),ESearchCase::CaseSensitive))
    {
        UMaterialInstanceDynamic* Lamp=nullptr;
        Mills::Assemble(Mesh,Name,Light,Cull,Moving,nullptr,Lamp);
        return Lamp;
    }
    if(!IsValid(Mesh)||!Supported(Name))return nullptr;
    check(IsInGameThread());
    // Cache only authored CPU data, bounded by the filename whitelist. No scene references.
    static TMap<FString,TArray<FFace>> Cache;
    auto* Faces=Cache.Find(Name);
    if(!Faces)
    {
        auto& Entry=Cache.Add(Name);
        if(!Read(Name,Entry))UE_LOG(LogTemp,Warning,TEXT("Railhead unavailable: %s"),*Name);
        Faces=&Entry;
    }
    if(Faces->IsEmpty())return nullptr;
    static const bool Basic=FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"));
    auto* Paint=Basic?nullptr:FluxSilver::Gear();
    auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    auto* Default=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(!Default&&!Paint)return nullptr;
    if(!Signal)Signal=Default;
    if(!Signal)return nullptr;
    TArray<FBatch,TInlineAllocator<10>> Groups;
    const FColor StaticColor=(Light/FMath::Max(1.f,FMath::Max3(Light.R,Light.G,Light.B))).ToFColor(false);
    for(const auto& Face:*Faces)
    {
        const FColor Swatch=Face.Swatch;
        const bool Lamp=Swatch==StaticMark;
        const FColor Key=Paint&&Swatch!=MovingMark?FColor::Black:Swatch;
        auto* Batch=Groups.FindByPredicate([&](const FBatch& G){return G.Key==Key;});
        if(!Batch)
        {
            if(Groups.Num()>=10)return nullptr;
            Batch=&Groups.AddDefaulted_GetRef();Batch->Key=Key;
        }
        FColor Color=Lamp?StaticColor:FLinearColor::FromSRGBColor(Swatch).ToFColor(false);
        Color.A=Lamp?232:0;
        Batch->Add(Face,Color);
    }
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCullDistance(FMath::Max(0.f,Cull));
    Mesh->SetCastShadow(!Name.EndsWith(TEXT("_lo"))&&(Moving||Name.EndsWith(TEXT("_beacon"))));
    Mesh->ClearAllMeshSections();
    Mesh->EmptyOverrideMaterials();
    UMaterialInstanceDynamic* Cue=nullptr;
    for(int32 K=0;K<Groups.Num();++K)
    {
        auto& G=Groups[K];
        G.Data.bEnableCollision=false;
        Mesh->SetProcMeshSection(K,G.Data);
        if(Paint&&G.Key!=MovingMark){Mesh->SetMaterial(K,Paint);continue;}
        const bool Glow=G.Key==MovingMark||G.Key==StaticMark;
        auto* MID=UMaterialInstanceDynamic::Create(Glow?Signal:Default,Mesh);
        if(!MID)continue;
        MID->SetVectorParameterValue(TEXT("Color"),Glow?Light:FLinearColor::FromSRGBColor(G.Key));
        Mesh->SetMaterial(K,MID);
        if(G.Key==MovingMark)Cue=MID;
    }
    return Cue;
}
}

#include "MoonsailBatch.inl"
#include "MoonBatch.inl"

#include "EscortMetal.inl"
#include "VanguardBatch.inl"
#include "PursuitBatch.inl"
#include "CaravanBatch.inl"
#include "ThunderMetal.inl"
#include "DistrictWarm.inl"
