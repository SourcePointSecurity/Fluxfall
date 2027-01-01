#include "Arena.h"
#include "Mainsail.h"
#include "Draft.h"
#include "Casting.h"
#include "SilverLayer.h"
#include "Aperture.h"
#include "SummitSite.h"
#include "VaultWorks.h"
#include "SignalDetail.h"
#include "BasinDecor.h"
#include "TheatreWorks.h"
#include "PassageWorks.h"
#include "WatchWorks.h"
namespace FluxOutput { float WorldLamp(const UWorld* World); }
#include "ProofroomArena.h"
#include "Skystep.h"
#include "Fathom.h"
#include "RelayTransit.h"
#include "NightglassPanorama.h"
#include "AtlasRidge.h"
#include "Airworks.h"
#include "Cartouche.h"
#include "HorizonKit.h"
#include "Kerbworks.h"
#include "SkyLayers.h"
#include "Galleria.h"
#include "Undertow.h"
#include "Longreach.h"
#include "Whitecap.h"
#include "Railhead.h"
#include "Skyvault.h"
#include "Cistern.h"
#include "Causeway.h"
#include "Wildcoast.h"
#include "IslePlans.h"
#include "CausewayPlots.h"
#include "Crossrail.h"
#include "CrossrailPlots.h"
#include "Rainfront.h"
#include "RainfrontPlans.h"
#include "Breakshore.h"
#include "BreakshorePlans.h"
#include "BreakshoreWeather.h"
#include "BreakshoreVistas.h"
#include "Fairwind.h"
static_assert(Rainfront::First==Crossrail::First+Crossrail::Total);
static_assert(FluxDistrictCount==Breakshore::Count);
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "ProofLight.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Math/Float16Color.h"
#include "Strato.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"

static FString WayfindingTitle(int32 Plan);

namespace FluxArena
{
enum Paint : int32 { Carbon, Steel, Deck, Hull, Enamel, Stripe, Panel, Bark, Leaf, Frond, Beacon, Lamp, Mist, Dust, Inlay, Lumen, Count };
static_assert(Count <= 16, "Material index must fit the four low style bits");
constexpr int32 Solid = 16;
constexpr int32 Round = 32;
constexpr int32 Distant = 64;

constexpr int32 Drifting = 128;
constexpr int32 Moving = 256;
constexpr int32 Detail = 512;
constexpr int32 ConvoyPass = 1024;
constexpr int32 RotorBlade = 2048;
constexpr int32 FireJet = 4096, Ricochet = 8192, Pennant = 16384, Scorch = 32768;
constexpr int32 Bolide=65536;
constexpr int32 BlindA=131072, BlindB=262144;
double BlindLift(double Seconds,bool Opposite)
{
    const double Phase=FMath::Fmod(Seconds+(Opposite?5.:0.),10.);
    const double T=FMath::Max(0.,FMath::Min(1.,(Phase<5.?Phase-3.5:10.-Phase)/1.5));
    return 199.*T*T*(3.-2.*T);
}
constexpr int32 Shuttle=1048576;
constexpr int32 DriftScreen=2097152, DriftBand=4194304, DriftCell=8388608;
constexpr int32 OrbitSpark=16777216;
constexpr int32 TicketProxy=1<<26;
constexpr int32 LocalFx = OrbitSpark|Shuttle|RotorBlade|FireJet|Ricochet|Pennant|Bolide;
enum EZone : int32 { Orbital, Foundry, Glacier, Ward };
constexpr double BoundaryOffset = FluxWorldHalf-3054.;
constexpr double RingX = BoundaryOffset+5400.;
constexpr double TurbineX = BoundaryOffset+5030.;
constexpr double Entry = FluxWorldHalf-850.;
constexpr double Parcel = 2000.;
int32 DistrictOf(int32 Seed,bool Legacy=false,bool Breakline=false,bool HighlineEra=false,bool DriftEra=false,bool RelayEra=false,bool UndertowEra=false,bool LongreachEra=false,int32 FreshWave=0,bool RailEra=false,bool SkyEra=false,bool CisternEra=false,bool CanopyEra=false,bool ZephyrEra=false,bool Wide=false,bool BreakshoreEra=false)
{
    // Existing active saves, including the previous 64-plan roster, bypass the deck.
    if(FreshWave!=0&&!Legacy&&!Breakline&&!HighlineEra&&!DriftEra&&!RelayEra&&!UndertowEra&&!LongreachEra)
        return FreshWave<0?Whitecap::Card(uint32(Seed),-FreshWave):
            RailEra?Railhead::Card(uint32(Seed),FreshWave):SkyEra?Skyvault::Card(uint32(Seed),FreshWave):CisternEra?Waterway::Card(uint32(Seed),FreshWave):CanopyEra?Glasshouse::Card(uint32(Seed),FreshWave):
            ZephyrEra?Zephyr::Card(uint32(Seed),FreshWave):BreakshoreEra&&Wide?Breakshore::Card(uint32(Seed),FreshWave):
            Wide?Rainfront::Card(uint32(Seed),FreshWave):Causeway::Card(uint32(Seed),FreshWave);
    uint32 V = uint32(Seed);
    V ^= V >> 16;
    V *= 0x7feb352du;
    V ^= V >> 15;
    // Re-mix before selecting a raised district so consecutive wave seeds
    // don't produce a fixed short cycle. Older save formats bypass this tier.
    const uint32 Ridge=V*0x846ca68bu;
    if (!Legacy && !Breakline && ((Ridge>>24)&7u)==4u)
        return FluxBreaklineDistrictCount+int32((Ridge>>10)&3u);
    if (!Legacy && ((V>>18)&3u)==0) return FluxLegacyDistrictCount+int32((V>>20)&7u);
    // This branch only consumes original-plan draws, preserving the authored
    // Breakline/Vector and elevated trial fixtures across all four cohorts.
    if (!Legacy && !Breakline && !HighlineEra && ((Ridge>>9)&7u)==3u)
        return FluxHighlineDistrictCount+int32((Ridge>>26)&3u);
    // Leave every earlier expansion branch intact. Only redistribute a share
    // of original-plan draws after checking the current-sector generation.
    if(!Legacy&&!Breakline&&!HighlineEra&&!DriftEra&&((Ridge>>22)&7u)==6u)
        return FluxDriftDistrictCount+int32((Ridge>>9)&3u);
    // No previously expanded plan is reassigned. The additional selector
    // applies only when generating a fresh sector in the original cohort.
    if(!Legacy&&!Breakline&&!HighlineEra&&!DriftEra&&!RelayEra&&((Ridge>>11)&3u)==3u)
        return FluxRelayfallDistrictCount+int32(Ridge>>29);
    // Reassign three eighths of remaining original district rolls. Earlier
    // expansion draws and already deployed saves stay exactly where they were.
    const uint32 Air=(Ridge^(Ridge>>16))*0x24cf1357u;
    if(!Legacy&&!Breakline&&!HighlineEra&&!DriftEra&&!RelayEra&&!UndertowEra&&(Air>>29)<3u)
        return FluxUndertowDistrictCount+int32((Air>>16)%Longreach::Total);
    return int32(V % FluxLegacyDistrictCount);
}

int32 LightOf(int32 Seed) { return int32((uint32(Seed)*2654435761u >> 8)%3); }

int32 ZoneOf(int32 Stage) { return ((Stage % 4) + 3) % 4; }

// One roof per lot. The long halls register both parcels. Lookup cost is
// independent of the number of buildings or their wall count.
struct FRoofGrid
{
    struct FTile
    {
        FVector Center=FVector::ZeroVector;
        FVector Half=FVector::ZeroVector;
    };
    FTile Tiles[11*11];
    static int Axis(double Value)
    {
        return FMath::Clamp(FMath::RoundToInt(Value/Parcel)+5,0,10);
    }

    void Cover(FVector Center,FVector Half)
    {
        for (int X=Axis(Center.X-Half.X); X<=Axis(Center.X+Half.X); X++)
        for (int Y=Axis(Center.Y-Half.Y); Y<=Axis(Center.Y+Half.Y); Y++)
            Tiles[X+Y*11]={Center,Half};
    }

    // Two texels per lot. Local offsets retain centimeter precision in FP16
    // even at the edge of the district. No streaming or per-frame uploads.
    struct FShelterData
    {
        FFloat16Color Bounds[121];
        FFloat16Color Heights[121];
    };
    void Encode(FShelterData& Data) const
    {
        for(int32 I=0;I<121;++I)
        {
            const FTile& T=Tiles[I];
            const FVector2D Local(T.Center.X-(I%11-5)*Parcel,T.Center.Y-(I/11-5)*Parcel);
            Data.Bounds[I]=FFloat16Color(FLinearColor(Local.X,Local.Y,T.Half.X,T.Half.Y));
            Data.Heights[I]=FFloat16Color(FLinearColor(T.Center.Z+T.Half.Z,T.Center.Z>0?1.f:0.f,0,0));
        }
    }
    UTexture2D* MaterialMask() const
    {
        static_assert(sizeof(FShelterData)==11*22*8);
        FShelterData Data;
        Encode(Data);
        UTexture2D* Texture=UTexture2D::CreateTransient(11,22,PF_FloatRGBA,NAME_None,
            TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(&Data),sizeof(Data)));
        if(Texture)
        {
            Texture->NeverStream=true;
            Texture->SRGB=false;
            Texture->AddressX=TA_Clamp;
            Texture->AddressY=TA_Clamp;
            Texture->Filter=TF_Nearest;
            Texture->UpdateResource();
        }
        return Texture;
    }

    bool Sheltered(FVector P) const
    {
        const FTile& T=Tiles[Axis(P.X)+Axis(P.Y)*11];
        return T.Center.Z>0 && P.Z<T.Center.Z+T.Half.Z+22 &&
            FMath::Abs(P.X-T.Center.X)<T.Half.X && FMath::Abs(P.Y-T.Center.Y)<T.Half.Y;
    }
};

// Weak references keep the owning level responsible for component lifetime, including PIE teardown.
// Loose chips have a fixed budget, even for machine guns and overlapping blasts.
struct FShard
{
    FVector P=FVector::ZeroVector, V=FVector::ZeroVector;
    double Life=0;
    void Integrate(double Step)
    {
        Life-=Step;
        P+=V*Step;
        P.Z-=490.*Step*Step;
        V.Z-=980.*Step;
        if (P.Z<2.)
        {
            P.Z=2.;
            V.Z=FMath::Abs(V.Z)*.39;
            V.X*=.66; V.Y*=.66;
        }
    }
};

struct FMotion
{
    TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;
    TArray<FTransform> Base;
    TArray<FTransform> Pose;
    bool Weather = false;
    bool Convoy = false;
    int32 Local=0;
    int32 Blind=0;
    double LastLift=-1;
};

struct FSceneMotion
{
    FluxAperture::FRig Lighting;
    TSharedPtr<SummitPlan::FHouse> Shrine;
    TSharedPtr<VaultPlan::FWorks> Chambers;
    TSharedPtr<SignalPlan::FTower> Keeper;
    TSharedPtr<BasinPlan::FGrove> Estuary;
    TSharedPtr<PassagePlan::FStage> Arcade;
    TSharedPtr<WatchPlan::FStage> Watchtower;
    TSharedPtr<TheatrePlan::FStage> House;
    Galleria::FBlocks Blocks;
    Causeway::FCourts Bells;
    Wildcoast::FStage Regions;
    Crossrail::FExchange Exchange;
    Rainfront::FStage Waters;
    Breakshore::FStage Windlasses;
    TArray<Highline::FSpan> Spans;
    int32 Zone = 0;
    TArray<FFluxMapRect> Map;
    TArray<FFluxMapRect> Windows;
    TArray<FVector> Detours;
    TArray<FVector> Sites;
    FRoofGrid Roofs;
    double Time = 0;
    double LastWeather = -1;
    double LastLight = -1;
    float Density = 0;
    float WindStrength = 1;
    TWeakObjectPtr<UDirectionalLightComponent> Sunlight;
    float BaseLux = 0;
    float CloudDepth = 0;
    double CloudPhase = 0;
    TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
    TArray<FMotion> Tracks;
    TArray<TWeakObjectPtr<UPointLightComponent>> Lights;

    FluxAir::FField Air;
    Undertow::FMachine Tide;
    Longreach::FStation Station;
    Whitecap::FWeather Winter;
    Railhead::FLine Courier;
    Skyvault::FSpans Skies;
    Waterway::FPlant Plant;
    RelayTransit::FTraffic Traffic;
    Nightglass::FPanorama Panorama;
    Airworks::FPlant Extractors;
#if !UE_BUILD_SHIPPING
    TArray<Kerbworks::FSite> KerbPlaces;
#endif
    Nightglass::FStrata Strata;
    BreakshoreSky::FFront SkyFront;
    TSharedPtr<BreakshoreVista::FDisplay> Overflight;
    TSharedPtr<Fairwind::FReach> Convoys;
    TArray<FDriftPlate> Plates;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Screens, Bands, Cells;
    int32 PlateCue=0;
    void StepPlates(UWorld* World,float Dt)
    {
        if(Plates.IsEmpty() || !Screens.IsValid() || !Bands.IsValid() || !Cells.IsValid())return;
        const auto* PC=World->GetFirstPlayerController();
        if(!PC || !PC->GetPawn())return;
        const FVector Player=PC->GetPawn()->GetActorLocation();
        for(int I=0;I<Plates.Num();++I)
        {
            auto& Plate=Plates[I];
            const double Before=Plate.Lift();
            const int Last=Plate.Bars();
            const int Cue=Plate.Advance(Dt,Player);
            if(Cue && (Cue==1 || FVector::DistSquared2D(Plate.Pad,Player)<1120.*1120.)) PlateCue=Cue;
            const double Amount=Plate.Lift();
            if(Amount!=Before)
            {
                Screens->UpdateInstanceTransform(I,Plate.Screen(Amount),false,true,true);
                Bands->UpdateInstanceTransform(I,Plate.Band(Amount),false,true,true);
            }
            if(Plate.Bars()!=Last)
                for(int J=0;J<4;++J)
                    Cells->UpdateInstanceTransform(4*I+J,Plate.Lamp(J,J<Plate.Bars()),false,J==3,true);
        }
    }

    TArray<FTransform> Fixtures[2];
    FluxDraft::FColumns Draft;
    TWeakObjectPtr<UPointLightComponent> Flash;
    TArray<TWeakObjectPtr<UPointLightComponent>> Firelights;
    TArray<TWeakObjectPtr<UPointLightComponent>> GalleryLights;
    bool GalleryResponding=false;
    double FlashTime=-1;
    FRandomStream Sparks{32417};
    static constexpr int32 PoolSize=104;
    FShard Pieces[PoolSize];
    int32 WriteHead=0, ScarHead=0;
    double DisturbTime=-100.;
    FVector Disturbance=FVector::ZeroVector;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Scars;
    TArray<FTransform> Imprints;

    void Burst(FVector Point,FVector Normal,float Power)
    {
        Normal=Normal.GetSafeNormal();
        if (Normal.IsNearlyZero()) Normal=FVector::UpVector;
        const double Force=FMath::Clamp(double(Power),.35,3.);
        Disturbance=Point; DisturbTime=Time;
        Draft.Blow(Point,Normal,float(Force));
        if (Flash.IsValid())
        {
            Flash->SetRelativeLocation(Point+Normal*43.);
            Flash->SetIntensity(float(8200.*Force)*FluxOutput::WorldLamp(Flash->GetWorld()));
            FlashTime=Time;
        }
        // A mark cannot remain in empty space when its shutter retracts.
        const bool OnBlind=Windows.ContainsByPredicate([Point](const FFluxMapRect& R)
        {
            FVector D=(Point-R.Center).GetAbs();
            return D.X<=R.Half.X && D.Y<=R.Half.Y && D.Z<=R.Half.Z;
        });
        if (!OnBlind && Scars.IsValid() && Imprints.Num() && Power<2.f)
        {
            const int I=ScarHead;
            ScarHead=(ScarHead+1)%Imprints.Num();
            const double Radius=Sparks.FRandRange(.075f,.156f)*Force;
            Imprints[I]=FTransform(FRotationMatrix::MakeFromZ(Normal).ToQuat(),Point+Normal*2.38,FVector(Radius,Radius,.012));
            Scars->UpdateInstanceTransform(I,Imprints[I],false,true,true);
        }
        for (int I=0; I<int(9.*Force); I++)
        {
            auto& Piece=Pieces[WriteHead];
            WriteHead=(WriteHead+1)%PoolSize;
            Piece.P=Point+Normal*5.;
            FVector D=Sparks.VRand()+Normal*.77;
            const double Dot=FVector::DotProduct(D,Normal);
            if (Dot<0.) D-=Normal*(2.*Dot);
            Piece.V=D*Sparks.FRandRange(131.f,342.f)*FMath::Sqrt(Force);
            Piece.V.Z+=63.;
            Piece.Life=Sparks.FRandRange(.26f,.68f);
        }
    }

    void LocalMotion(FMotion& Track,float Dt)
    {
        const int Style=Track.Local;
        for (int I=0; I<Track.Base.Num(); I++)
        {
            const auto& Base=Track.Base[I];
            FTransform& Pose=Track.Pose[I];
            FVector P=Base.GetLocation();
            const double T=Time*WindStrength;
            if (Style & Ricochet)
            {
                FShard& Piece=Pieces[I];
                if (Piece.Life>0.) Piece.Integrate(Dt);
                if (Piece.Life<=0.) { Pose=Base; continue; }
                const double Width=.014*FMath::Min(Piece.Life*10.,1.);
                Pose=FTransform(Piece.V.Rotation().Quaternion(),Piece.P,FVector(Width*(1.+Piece.V.Size()*.018),Width,Width));
                continue;
            }
            const double Shock=Time-DisturbTime;
            const double Kick=Shock<1.5 ? FMath::Max(0.,1.-FVector::Dist(P,Disturbance)/980.)*FMath::Exp(-Shock*3.) : 0.;
            if (Style & OrbitSpark)
            {
                const double Angle=Time*73.+I*43.;
                Pose.SetLocation(P+Base.GetRotation().RotateVector(FRotator(0,Angle,0).Vector()*148.)+
                    FVector(0,0,22.*FMath::Sin(Angle*.034906585)));
                continue;
            }
            if (Style & Shuttle)
            {
                const double Phase=Time*.86+I*.37;
                // A small travelling read light follows a ceiling track.
                // Fading the carriage after impact reveals the dark rail.
                P+=Base.GetRotation().RotateVector({341.*FMath::Sin(Phase),0.,0.});
                Pose.SetLocation(P);
                Pose.SetScale3D(Base.GetScale3D()*FMath::Max(.33,1.-Kick*.72));
                continue;
            }
            if (Style & Bolide)
            {
                const double Flight=FMath::Fmod(Time*(.109+.009*I)+I*.47,1.);
                P.Y-=Flight*16100.;
                P.Z-=Flight*4921.;
                Pose.SetScale3D(Base.GetScale3D()*FMath::Max(.001,FMath::Sin(Flight*3.14159265)));
                Pose.SetLocation(P);
                continue;
            }
            if (Style & RotorBlade)
            {
                const FQuat Q=Base.GetRotation();
                Pose.SetRotation(Q*FQuat(FVector::ForwardVector,T*1.5+.07*FMath::Sin(T+I/3)));
                continue;
            }
            if (Style & FireJet)
            {
                const bool Ember=Draft.Active()&&(Style&Detail);
                if(Ember&&Draft.Frozen()){Pose.SetScale3D(FVector::ZeroVector);continue;}
                const double Age=FMath::Fmod(Time*(.93+.065*(I%9))+I*.618,1.);
                const double Phase=I*2.47+Age*2.6;
                const double Stretch=1.+.26*FMath::Sin(Time*9.+I);
                P.Z+=Age*(Ember?122.+31.*(I%4):I%4 ? 89. : 224.)*Stretch;
                P.X+=FMath::Sin(Phase)*Age*21.;
                P.Y+=Age*(17.*FMath::Cos(Phase)+WindStrength*26.);
                P+=(P-Disturbance).GetSafeNormal()*Kick*Age*92.;
                Pose.SetScale3D(Base.GetScale3D()*(1.-Age*.96));
                Pose.SetRotation(FRotator(Age*29.,Phase*57.,Age*39.).Quaternion());
            }
            if (Style & Pennant)
            {
                // Three joints: the upper hem is fixed to the crossbar.
                const int J=I%3;
                const FQuat Q=Base.GetRotation();
                P+=FVector(0,0,24.+J*48.);
                for (int K=0; K<=J; K++)
                {
                    const double Bend=.21+.16*FMath::Sin(3.*T+I/3-K*.96)+.08*FMath::Sin(5.*T-K)+Kick*.69;
                    const FQuat Fold=Q*FQuat(FVector::RightVector,Bend);
                    P+=Fold.RotateVector({0,0,K==J ? -24. : -48.});
                    if (K==J) Pose.SetRotation(Fold);
                }
            }
            Pose.SetLocation(P);
        }
    }

    void Advance(float Dt)
    {
        Time += Dt;
        SkyFront.Advance(Time,Strata);
        BreakshoreVista::Advance(Overflight,Time,SkyFront.State.Wind);
        Fairwind::Travel(Convoys,Time,SkyFront.State.Wind);
        if(Air.Actual)Air.Pattern.Wind=WindStrength*SkyFront.State.Wind;
        Draft.Step(Dt,WindStrength);
        if (FlashTime>=0 && Time-FlashTime>.061)
        {
            if (Flash.IsValid()) Flash->SetIntensity(0);
            FlashTime=-1;
        }
        const FQuat Rotor(FVector::ForwardVector,Time * (Zone == Orbital ? .19 : -.67));
        const FVector Hub = Zone == Orbital ? FVector(RingX,0,2430) : FVector(TurbineX,-1050,2480);
        const double Gust=WindStrength*(Time+.39*FMath::Sin(.85*Time)+.12*FMath::Sin(1.73*Time));
        const bool WeatherDue = Time-LastWeather >= (Zone==Ward ? 1./60. : 1./40.);
        if (WeatherDue) LastWeather = Time;
        for (auto& Track : Tracks)
        {
            auto* M = Track.Mesh.Get();
            if (!M || (Track.Weather && !WeatherDue)) continue;
            if (Track.Blind)
            {
                const double Lift=Tide.Plan.Present()?Undertow::GateLift(Time,Track.Blind==BlindB):
                    BlindLift(Time,Track.Blind==BlindB);
                if (FMath::Abs(Lift-Track.LastLift)>.01)
                {
                    M->SetRelativeLocation(FVector(0,0,Lift));
                    Track.LastLift=Lift;
                }
                continue;
            }
            if (Track.Local)
            {
                if ((Track.Local & Shuttle) && !WeatherDue) continue;
                if ((Track.Local & Ricochet) && Time-DisturbTime>.74 && Time-Dt-DisturbTime>.74) continue;
                LocalMotion(Track,Dt);
                M->BatchUpdateInstancesTransforms(0,Track.Pose,false,true,true);
                continue;
            }
            if (Track.Convoy)
            {
                const FRotator Turn(0,FMath::Fmod(Time*7.,360.),0);
                M->SetRelativeLocationAndRotation(FVector(0,0,76.*FMath::Sin(.51*Time)),Turn);
                continue;
            }
            // A single rigid transform per instanced batch keeps the complete train,
            // dock ring or turbine in sync without rewriting its instance buffer.
            if (!Track.Weather && Zone != Foundry)
            {
                if (Zone == Ward)
                    M->SetRelativeLocation(FVector(0,FMath::Fmod(Time*1740.+6800.,15600.)-7800.,0));
                else
                    M->SetRelativeLocationAndRotation(Hub-Rotor.RotateVector(Hub),Rotor);
                continue;
            }
            for (int I=0; I<Track.Base.Num(); I++)
            {
                const auto& Base = Track.Base[I];
                auto& Pose = Track.Pose[I];
                FVector P = Base.GetLocation();
                if (Track.Weather)
                {
                    constexpr double Fall[] = {35.,-129.,94.,1420.};
                    constexpr double Wind[] = {47.,75.,136.,265.};
                    const double T = Time*(1.+(I%13)*.024);
                    P.Z = FMath::Fmod(FMath::Fmod(P.Z - Fall[Zone]*T,1200.)+1200.,1200.);
                    P.Y = FMath::Fmod(P.Y + FluxWorldHalf + Wind[Zone]*Gust*(1.+(I%13)*.024),2.*FluxWorldHalf)-FluxWorldHalf;
                    if (Zone != Ward) P.X += 43.*FMath::Sin(.93*T + I);
                    if (Roofs.Sheltered(P)) P.Z=-150.;
                }
                else // Liquid metal pouring into the furnace trough.
                    P.Z = 1578. - FMath::Fmod(P.Z + Time*782.,824.);
                Pose.SetLocation(P);
            }
            M->BatchUpdateInstancesTransforms(0,Track.Pose,false,true,true);
        }
        // Slow atmospheric changes can update at a lower rate than projectiles.
        if (Time-LastLight < .08) return;
        LastLight=Time;
        const float Modulation=Flash.IsValid()?FluxOutput::WorldLamp(Flash->GetWorld()):1.f;
        for (int I=0; I<Firelights.Num(); I++)
            if(auto* Torch=Firelights[I].Get())
            {
                const double Glow=Draft.Active()?Draft.Modulation():Modulation;
                const double Average=Draft.Active()?17400.:12900.;
                Torch->SetIntensity(float(Average+Glow*(2460.*FMath::Sin(Time*7.+I)+1540.*FMath::Sin(Time*13.4+I*3.))));
            }
        // A strike near a working bay causes a local interruption and a
        // smooth recovery. The overhead fill never switches off.
        if(Time-DisturbTime<1.1 || GalleryResponding)
        {
            const double Recovery=FMath::Clamp((Time-DisturbTime)/1.1,0.,1.);
            for (const auto& Weak:GalleryLights)
            {
                if(auto* LampPart=Weak.Get())
                {
                    const double Dist=FVector::Dist(LampPart->GetComponentLocation(),Disturbance);
                    const double Weight=FMath::Max(0.,1.-Dist/1160.)*(1.-Recovery);
                    LampPart->SetIntensity(float(36700.*(1.-Modulation*.53*Weight)));
                }
            }
            GalleryResponding=Recovery<1.;
        }
        // Broad shadow bands pass slowly. Fill and emergency lighting stay constant.
        const double CloudTime=CloudPhase+Time*(.075+.045*WindStrength);
        const float Cover=CloudDepth*float(.5+.35*FMath::Sin(CloudTime)+.15*FMath::Sin(CloudTime*2.64));
        if (Sunlight.IsValid()) Sunlight->SetIntensity(BaseLux*(1.f-Cover)*SkyFront.State.Lux);
        if (Fog.IsValid()) Fog->SetFogDensity(Density*SkyFront.State.Mist*float(1.+.54*Cover+.09*FMath::Sin(Time*.31)+.025*FMath::Sin(Time*.78)));
        const double Flicker = Zone == Foundry ? .18*FMath::Sin(17.*Time)+.1*FMath::Sin(23.*Time) : .15*FMath::Sin(Time*2.);
        for (auto& Light : Lights)
            if (Light.IsValid()) Light->SetIntensity(float(6300.*(1.+Modulation*Flicker)));
    }
};

static TMap<TWeakObjectPtr<UWorld>, FSceneMotion> Scenes;

constexpr int32 HighDeck=524288;
// Separate static scenery from guidance without changing the four-bit tint index.
constexpr int32 QuietStrip=1<<25;
struct FYard
{
    AActor* Owner;
    FRandomStream Random;
    TMap<int32, TArray<FTransform>> Batches;
    FVector Origin = FVector::ZeroVector;
    FQuat Facing = FQuat::Identity;
    int32 Climate;
    int32 District;
    int32 Mood;
    TArray<FFluxMapRect> Rects;
    TArray<FVector> Sites;
    FRoofGrid Roofs;
    int32 ShrineId=-1,VaultTheme=-1;
    bool Coast=false,CloudFarm=false,Opera=false;
    int Play=-1;
    int Garrison=-1;
    int32 MapKind = 0;
    Galleria::FBlocks GalleryBlocks;
    Causeway::FPlan Belfries;
    Crossrail::FPlan Junction;
    Rainfront::FSite Weatherworks;
    Breakshore::FSite Crosswinds;
    Wildcoast::FPlan Isles;
    Kerbworks::FBook Kerbs;
    bool ShowTradePlates=false;
    FSceneMotion* Anim = nullptr;
    const int32 Experiments=FluxLight::Mask();
    int32 TrimPaint(int32 PaintId) const
    {
        return (Experiments&FluxLight::Trim) ? (PaintId|QuietStrip) : PaintId;
    }

    FYard(AActor* InOwner, int32 Seed, int32 Stage,bool Legacy=false,bool Breakline=false,bool HighlineEra=false,bool DriftEra=false,bool RelayEra=false,bool UndertowEra=false,bool LongreachEra=false,int32 FreshWave=0,bool RailEra=false,bool SkyEra=false,bool CisternEra=false,bool CanopyEra=false,bool ZephyrEra=false,bool Wide=false,bool BreakshoreEra=false)
        : Owner(InOwner), Random(Seed), Climate(ZoneOf(Stage)), District(DistrictOf(Seed,Legacy,Breakline,HighlineEra,DriftEra,RelayEra,UndertowEra,LongreachEra,FreshWave,RailEra,SkyEra,CisternEra,CanopyEra,ZephyrEra,Wide,BreakshoreEra)), Mood(LightOf(Seed))
    {
        if(Breakshore::Present(District))Climate=Breakshore::Climate[Breakshore::Region(District)];
        else if(Rainfront::Present(District))Climate=Rainfront::Weather[Rainfront::Region(District-Rainfront::First)];
        else if(District>=Crossrail::First){
            constexpr int Weather[]={Foundry,Ward,Glacier};
            Climate=Weather[(District-Crossrail::First)/4];
        }
        else if(District>=Causeway::First){
            constexpr int Weather[]={Foundry,Glacier,Ward};
            Climate=Weather[(District-Causeway::First)/6];
        }
        else if(District>=Zephyr::First){
            constexpr int Thermal[]={Ward,Foundry,Glacier};
            Climate=Thermal[(District-Zephyr::First)/4];
        }
        else if(District>=Glasshouse::First)Climate=(District-Glasshouse::First)/3==1||(District-Glasshouse::First)/3==2?Foundry:Ward;
        else if(District>=Waterway::First)Climate=District<Waterway::First+5?Orbital:Glacier;
        else if(District>=Skyvault::First)
        {
            constexpr int Highlands[]={Foundry,Glacier,Ward,Orbital};
            Climate=Highlands[(District-Skyvault::First)/6];
        }
        else if(District>=Railhead::First)
        {
            constexpr int Coasts[]={Ward,Foundry,Orbital,Glacier};
            Climate=Coasts[(District-Railhead::First)/6];
        }
        else if(District>=Whitecap::First)Climate=Glacier;
        else if(District>=Longreach::First)
        {
            constexpr int Weather[]={Ward,Foundry,Glacier};
            Climate=Weather[(District-Longreach::First)/4];
        }
        else if(District>=Undertow::First)
        {
            constexpr int Environments[]={Ward,Glacier,Orbital,Foundry};
            Climate=Environments[(District-Undertow::First)/2];
        }
    }

    template<class T> T* Part()
    {
        T* C = NewObject<T>(Owner);
        C->SetMobility(EComponentMobility::Movable);
        C->SetupAttachment(Owner->GetRootComponent());
        return C;
    }

    void Fixture(FVector P,double Yaw,bool Dish)
    {
        const FVector Position=Origin+Facing.RotateVector(P);
        Anim->Fixtures[Dish?1:0].Emplace(FRotator(0,Yaw,0).Quaternion(),Position,FVector(1.));
        if (Dish) return;
        const bool Volume=Anim->Draft.Prepare(Owner);
        for (int I=0; I<(Volume?11:24); I++)
        {
            const double Radius=Volume?(I%3?.83:1.5):(I%4 ? 8. : 2.);
            Shape(P+FVector(((I*17)%43)-21.,((I*31)%47)-23.,101.),{Radius,Radius,Radius*2.3},Lamp|FireJet|Detail);
        }
        if (Anim->Firelights.Num()>=6) return;
        auto* Fire=Part<UPointLightComponent>();
        Fire->SetVolumetricScatteringIntensity(.16f);
        Fire->SetRelativeLocation(Position+FVector(0,0,160));
        Fire->SetAttenuationRadius(657);
        Fire->SetCastShadows(false);
        Fire->SetLightColor(FLinearColor(1,.255f,.059f));
        Fire->SetIntensity(Volume?17400.f:12900.f);
        Fire->ComponentTags.Add(TEXT("Brazier"));
        if(Volume)
        {
            Fire->SetSourceRadius(29.f);
            Fire->SetSoftSourceRadius(47.f);
            Fire->SetSpecularScale(.67f);
            Fire->SetMaxDrawDistance(5600.f);
        }
        Fire->RegisterComponent();
        Anim->Firelights.Add(Fire);
    }

    void BuildFixtures()
    {
        // Reuse the original mesh data between districts. The new cast surface
        // folds all colors into one section. Keep the older per-color fallback.
        struct FFaceSet { TArray<FVector> Points,Normals; };
        static TMap<FColor,FFaceSet> Library[14];
        static const TCHAR* Files[]={TEXT("brazier.tri"),TEXT("dish.tri"),TEXT("vector_market.tri"),
            TEXT("vector_pump.tri"),TEXT("vector_dock.tri"),TEXT("vector_helix.tri"),TEXT("vector_archive.tri"),
            TEXT("vector_furnace.tri"),TEXT("vector_nursery.tri"),TEXT("vector_uplink.tri"),
            TEXT("drift_skiff.tri"),TEXT("drift_robot.tri"),TEXT("drift_bell.tri"),TEXT("drift_chart.tri")};
        static_assert(UE_ARRAY_COUNT(Files)==UE_ARRAY_COUNT(Library));
        auto* Mesh=Part<UProceduralMeshComponent>();
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        int Section=0;
        FluxDraft::FCasting Castings;
        for (int Bank=0; Bank<3; Bank++)
        {
            // Index 2 is a single district-specific kit. No other kit is
            // loaded, copied or submitted for this sector.
            const auto& Placements=Bank<2?Anim->Fixtures[Bank]:Dressing;
            if (Placements.IsEmpty()) continue;
            const int Id=Bank<2?Bank:District>=FluxHighlineDistrictCount?
                District-FluxHighlineDistrictCount+10:District-FluxLegacyDistrictCount+2;
            if (Id<0 || Id>=int(UE_ARRAY_COUNT(Library))) continue;
            auto& Parts=Library[Id];
            if (Parts.IsEmpty())
            {
                TArray<FString> Lines;
                const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/Files[Id];
                if (!FFileHelper::LoadFileToStringArray(Lines,*Path))
                    UE_LOG(LogTemp,Warning,TEXT("Missing arena fixture %s"),*Path);
                for (const auto& Line : Lines)
                {
                    TArray<FString> Words;
                    if (Line.ParseIntoArrayWS(Words)!=12) continue;
                    const FColor C(FCString::Atoi(*Words[0]),FCString::Atoi(*Words[1]),FCString::Atoi(*Words[2]));
                    FFaceSet& PartData=Parts.FindOrAdd(C);
                    const int First=PartData.Points.Num();
                    for (int K=3; K<12; K+=3)
                        PartData.Points.Emplace(FCString::Atod(*Words[K]),FCString::Atod(*Words[K+1]),FCString::Atod(*Words[K+2]));
                    const auto& P=PartData.Points;
                    const FVector N=((P[First+2]-P[First])^(P[First+1]-P[First])).GetSafeNormal();
                    for (int J=0; J<3; J++) PartData.Normals.Add(N);
                }
            }
            for (const auto& Pair : Parts)
            {
                TArray<FVector> V,N;
                TArray<int32> Indices;
                const auto& Src=Pair.Value;
                const int32 VertexCount=Src.Points.Num()*Placements.Num();
                const FColor C=Pair.Key;
                const bool Lit=Bank==2?C.R==255:((C.B>220 && C.G>180 && C.R<140) || (C.R>225 && (C.G<65 || Id==0)));
                if(!Castings.Finish){V.Reserve(VertexCount); N.Reserve(VertexCount); Indices.Reserve(VertexCount);}
                for (const auto& Transform : Placements)
                    for (int J=0; J+2<Src.Points.Num(); J+=3)
                    {
                        // Keep the eight-sided coal bed and every cage brace.
                        // Only the old solid flame spikes sit above it and
                        // entirely inside the 41 cm radius.
                        if(Bank==0&&Anim->Draft.Active()&&Pair.Key.R==255)
                        {
                            bool Upper=false,Inside=true;
                            for(int K=J;K<J+3;++K)
                            {
                                const auto& P=Src.Points[K];
                                Inside&=P.Z>85.&&P.SizeSquared2D()<41.*41.;
                                Upper|=P.Z>100.1;
                            }
                            if(Inside&&Upper)continue;
                        }
                        for(int K=J;K<J+3;++K)
                        {
                            if(Castings.Finish)
                            {
                                Castings.Append(Transform,Src.Points[K],Src.Normals[K],C,Bank,Lit);
                                continue;
                            }
                            Indices.Add(V.Num());
                            V.Add(Transform.TransformPosition(Src.Points[K]));
                            N.Add(Transform.TransformVectorNoScale(Src.Normals[K]));
                        }
                    }
                if (!V.Num()) continue;
                Mesh->CreateMeshSection(Section,V,Indices,N,TArray<FVector2D>{},{},{},false);
                auto* Base=LoadObject<UMaterialInterface>(nullptr,Lit ? TEXT("/Game/Finish/M_Signal.M_Signal") : TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
                if (Base)
                {
                    auto* M=UMaterialInstanceDynamic::Create(Base,Mesh);
                    M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(C)*(Lit ? (Bank==2?1.75f:4.f) : 1.f));
                    Mesh->SetMaterial(Section,M);
                }
                ++Section;
            }
        }
        Castings.Register(Mesh);
        Mesh->RegisterComponent();
        Anim->Draft.Build(Owner,Anim->Fixtures[0]);
        auto* Flash=Part<UPointLightComponent>();
        Flash->SetVolumetricScatteringIntensity(0.f);
        Flash->SetCastShadows(false);
        Flash->SetAttenuationRadius(397);
        Flash->SetLightColor(FLinearColor(1,.59f,.26f));
        Flash->SetIntensity(0);
        Flash->RegisterComponent();
        Anim->Flash=Flash;
        Frame(FVector::ZeroVector,0);
        for (int I=0; I<FSceneMotion::PoolSize; I++)
            Shape({0,0,-300},{1,1,1},Lamp|Ricochet|Distant);
        for (int I=0; I<48; I++)
            Shape({0,0,-310},{1,1,1},Carbon|Round|Scorch|Detail);
    }

    void Frame(FVector P, double Yaw)
    {
        Origin = P;
        Facing = FRotator(0, Yaw, 0).Quaternion();
    }

    void Shape(FVector P, FVector Size, int32 Style, FRotator Rotation = FRotator::ZeroRotator)
    {
        const FQuat R = Facing * Rotation.Quaternion();
        const FVector Center = Origin + Facing.RotateVector(P);
        Batches.FindOrAdd(Style).Emplace(R,Center,Size/100.);
        if ((Style&Solid) && Size.X>1200 && Size.Y>1100 && Center.Z>380 && Size.Z<90)
            Roofs.Cover(Center,R.RotateVector(Size*.5).GetAbs());
        if ((Style & Solid) && Center.Z>0 && Center.Z-Size.Z*.5<190 && Size.GetMax()<FluxWorldHalf)
            Rects.Add({Center,R.RotateVector(Size*.5).GetAbs(),MapKind});
    }

    void Finish()
    {
        auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
        auto* Tube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        auto* Basic = LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        auto* Matte = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Cladding.M_Cladding"));
        if (!Matte) Matte=Basic;
        auto* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Finish/M_Signal.M_Signal"));
        static const FLinearColor Finishes[4][Count] = {
            { {.023f,.037f,.06f}, {.084f,.143f,.19f}, {.237f,.281f,.297f}, {.47f,.56f,.59f}, {.87f,.89f,.84f},
              {.97f,.355f,.018f}, {.19f,.235f,.251f}, {.13f,.076f,.043f},{.035f,.24f,.17f},{.34f,.62f,.17f},{.04f,3.1f,5.8f}, {6,2.6f,.42f}, {1.6f,2.2f,2.7f},{1.6f,2.2f,2.7f} },
            { {.024f,.017f,.021f}, {.092f,.073f,.068f}, {.164f,.139f,.114f}, {.33f,.20f,.148f}, {.71f,.66f,.56f},
              {.89f,.17f,.018f}, {.113f,.092f,.081f}, {.11f,.043f,.018f},{.42f,.094f,.017f},{.9f,.43f,.03f},{9,.64f,.055f}, {8,2.17f,.21f}, {6,1.36f,.12f},{6,1.36f,.12f} },
            { {.03f,.067f,.112f}, {.086f,.17f,.236f}, {.46f,.57f,.66f}, {.38f,.58f,.69f}, {.91f,.97f,1},
              {.90f,.11f,.025f}, {.346f,.46f,.56f}, {.075f,.097f,.109f},{.045f,.184f,.202f},{.57f,.81f,.88f},{.13f,3.81f,5.75f}, {7,1.62f,.21f}, {1.22f,1.67f,2.f},{1.22f,1.67f,2.f} },
            { {.026f,.016f,.052f}, {.085f,.065f,.137f}, {.106f,.117f,.19f}, {.261f,.192f,.34f}, {.73f,.76f,.86f},
              {.75f,.027f,.25f}, {.085f,.077f,.141f}, {.084f,.035f,.065f},{.55f,.054f,.22f},{.93f,.27f,.46f},{.038f,3.f,3.38f}, {4.9f,.061f,1.73f}, {.21f,.34f,.5f},{.4f,.54f,.72f} }
        };
        // Alternate architecture finishes remain associated with the four
        // weather families. Keep dark trim for sight-line contrast at distance.
        FLinearColor Palette[Count];
        for (int I=0; I<Count; ++I) Palette[I]=Finishes[Climate][I];
        if (District>=FluxLegacyDistrictCount)
        {
            static const FLinearColor Clad[]={{.68f,.38f,.19f},{.089f,.33f,.31f},{.34f,.27f,.45f},{.11f,.31f,.25f}};
            static const FLinearColor Road[]={{.25f,.22f,.18f},{.145f,.21f,.218f},{.36f,.42f,.52f},{.075f,.136f,.133f}};
            static const FLinearColor Trim[]={{.026f,.75f,.79f},{1,.55f,.08f},{.98f,.27f,.42f},{.96f,.65f,.19f}};
            static const FLinearColor Signal[]={{.12f,3.3f,2.75f},{.96f,4.f,3.4f},{3.1f,1.3f,5.3f},{.13f,4.6f,2.f}};
            Palette[Hull]=Clad[Climate];
            Palette[Deck]=Road[Climate];
            Palette[Panel]=Road[Climate]*.84f;
            Palette[Stripe]=Trim[Climate];
            Palette[Beacon]=Signal[Climate];
            Palette[Leaf]=Climate==Glacier?FLinearColor(.23f,.088f,.22f):FLinearColor(.047f,.27f,.123f);
            Palette[Frond]=Climate==Glacier?FLinearColor(.86f,.23f,.32f):FLinearColor(.63f,.69f,.156f);
        }
        if (District>=FluxBreaklineDistrictCount && District<FluxHighlineDistrictCount)
        {
            // Ceramic and cobalt sluices, enamel and gold observatories,
            // saffron trusswork and indigo orchid bark. Keep ground and
            // neutral metal sensitive to climate and time of day.
            const int I=District-FluxBreaklineDistrictCount;
            static const FLinearColor Fascia[]={{.08f,.24f,.42f},{.25f,.18f,.39f},{.58f,.20f,.071f},{.055f,.24f,.214f}};
            static const FLinearColor Paintwork[]={{.24f,.84f,.83f},{.98f,.62f,.20f},{1,.62f,.068f},{.95f,.34f,.59f}};
            static const FLinearColor Diodes[]={{.16f,3.6f,4.1f},{1.7f,1.1f,4.2f},{3.5f,1.4f,.15f},{2.8f,.42f,2.1f}};
            Palette[Hull]=Fascia[I]*.8f+Palette[Hull]*.2f;
            Palette[Beacon]=Diodes[I];
            Palette[Stripe]=Paintwork[I];
            if (District==35)
            {
                Palette[Bark]={.145f,.105f,.237f};
                Palette[Leaf]={.043f,.35f,.245f};
                Palette[Frond]={.71f,.13f,.38f};
            }
        }
        {
            // Shared materials keep the trim and low-output practical lights
            // in two culled batches across every interior in this district.
            static const FLinearColor Veneers[]={
                {.73f,.11f,.067f},{.054f,.47f,.62f},{.82f,.47f,.086f},{.46f,.25f,.61f},
                {.63f,.32f,.094f},{.65f,.175f,.054f},{.35f,.56f,.139f},{.087f,.43f,.47f}};
            static const FLinearColor Lenses[]={
                {2.12f,.54f,.11f},{.09f,1.16f,1.52f},{1.72f,.98f,.35f},{.67f,.41f,1.56f},
                {1.44f,.91f,.37f},{2.31f,.44f,.078f},{.62f,1.21f,.32f},{.085f,1.35f,.95f}};
            const int Variant=District%8;
            Palette[Inlay]=Veneers[Variant];
            Palette[Lumen]=Lenses[Variant];
        }
        if (District>=FluxHighlineDistrictCount && District<FluxDriftDistrictCount)
        {
            const int I=District-FluxHighlineDistrictCount;
            static const FLinearColor Facades[]={{.043f,.29f,.31f},{.43f,.103f,.059f},{.094f,.081f,.235f},{.041f,.17f,.359f}};
            static const FLinearColor Trim[]={{1,.63f,.13f},{1,.35f,.041f},{.83f,.49f,.144f},{.52f,.76f,.81f}};
            static const FLinearColor GlowTints[]={{.12f,2.51f,2.06f},{4.11f,.57f,.08f},{.62f,1.36f,3.04f},{.16f,3.05f,1.85f}};
            Palette[Hull]=Facades[I]*.84f+Palette[Hull]*.16f;
            Palette[Stripe]=Trim[I];
            Palette[Beacon]=GlowTints[I];
            Palette[Lumen]=GlowTints[I]*.55f;
            Palette[Inlay]=Trim[I]*.61f;
            Palette[Lamp]={3.5f,1.87f,.42f};
        }
        if (District>=FluxDriftDistrictCount&&District<Undertow::First)
        {
            const int Id=District-FluxDriftDistrictCount;
            const FLinearColor Shell[]={{.34f,.034f,.066f},{.027f,.21f,.44f},{.72f,.163f,.037f},{.81f,.744f,.59f}};
            const FLinearColor Livery[]={{.95f,.74f,.41f},{.631f,.94f,.89f},{.039f,.076f,.164f},{.023f,.182f,.217f}};
            const FLinearColor Glint[]={{2.22f,.57f,.075f},{.117f,1.46f,2.12f},{1.31f,1.96f,.201f},{2.35f,1.37f,.385f}};
            Palette[Hull]=Shell[Id]*.9f+Palette[Hull]*.1f;
            Palette[Stripe]=Livery[Id];
            Palette[Beacon]=Glint[Id]; Palette[Lumen]=Glint[Id]*.76f;
            Palette[Inlay]=Livery[Id]*.79f;
            if(Id==1)Palette[Panel]={.094f,.217f,.317f};
            if(Id==2)Palette[Deck]={.237f,.145f,.077f};
        }
        if(SkyPlan.Present())
        {
            const int I=SkyPlan.Region();
            const FLinearColor Walls[]={{.57f,.067f,.034f},{.622f,.554f,.421f},{.129f,.32f,.158f},{.105f,.076f,.286f}};
            const FLinearColor Inks[]={{.119f,.032f,.042f},{.103f,.236f,.246f},{.082f,.149f,.119f},{.045f,.039f,.097f}};
            const FLinearColor Borders[]={{.913f,.372f,.054f},{.165f,.584f,.584f},{.84f,.63f,.174f},{.719f,.429f,.214f}};
            const FLinearColor Tile[]={{.277f,.152f,.102f},{.409f,.403f,.34f},{.296f,.279f,.208f},{.162f,.176f,.306f}};
            const FLinearColor Arc[]={{2.65f,1.07f,.196f},{.204f,1.71f,1.64f},{1.22f,1.85f,.31f},{.574f,1.103f,2.76f}};
            Palette[Hull]=Walls[I];Palette[Steel]=Inks[I];Palette[Stripe]=Borders[I];
            Palette[Deck]=Tile[I];Palette[Panel]=Inks[I]*.54f+Tile[I]*.46f;
            Palette[Beacon]=Arc[I];Palette[Lumen]=Arc[I]*.59f;Palette[Inlay]=Borders[I]*.71f;
            Palette[Lamp]=Arc[I]*.86f;
            if(I==2){Palette[Leaf]={.19f,.389f,.082f};Palette[Frond]={.464f,.607f,.102f};}
        }
        if(RailPlan.Present())
        {
            const int I=RailPlan.Region();
            const FLinearColor Body[]={{.061f,.265f,.151f},{.405f,.087f,.037f},{.055f,.095f,.214f},{.195f,.084f,.207f}};
            const FLinearColor Glint[]={{.37f,2.23f,.96f},{.107f,1.82f,1.93f},{.368f,1.42f,2.75f},{2.79f,1.31f,.18f}};
            const FLinearColor Livery[]={{.78f,.732f,.424f},{.719f,.334f,.125f},{.802f,.338f,.137f},{.838f,.457f,.163f}};
            const FLinearColor Canopy[]={{.129f,.315f,.027f},{.423f,.426f,.39f},{.031f,.263f,.365f},{.39f,.087f,.113f}};
            Palette[Hull]=Body[I];Palette[Deck]=Body[I]*.73f+FLinearColor(.04f,.05f,.052f);
            Palette[Beacon]=Glint[I];Palette[Stripe]=Livery[I];
            Palette[Lamp]={2.68f,1.45f,.52f};Palette[Enamel]=Livery[I]*.62f+FLinearColor(.258f,.224f,.205f);
            Palette[Leaf]=Canopy[I];Palette[Frond]=Canopy[I]*1.37f;
            Palette[Lumen]=Glint[I]*.75f;Palette[Inlay]=Livery[I]*.78f;
        }
        if(Polar.Id>=0)
        {
            const int I=Polar.Family();
            const FLinearColor HullPaint[]={{.028f,.234f,.31f},{.063f,.094f,.27f},{.087f,.067f,.075f},{.56f,.064f,.052f}};
            const FLinearColor SignalPaint[]={{.21f,2.71f,3.16f},{.26f,3.72f,1.71f},{3.71f,.90f,.18f},{3.18f,2.2f,.47f}};
            const FLinearColor EdgePaint[]={{.48f,.826f,.921f},{.239f,.689f,.529f},{.81f,.217f,.034f},{.886f,.734f,.478f}};
            Palette[Hull]=HullPaint[I];Palette[Beacon]=SignalPaint[I];Palette[Stripe]=EdgePaint[I];
            Palette[Lamp]={2.97f,1.57f,.3f};Palette[Deck]={.208f,.312f,.384f};Palette[Panel]={.073f,.122f,.177f};
            Palette[Leaf]={.185f,.468f,.617f};Palette[Frond]={.541f,.846f,.957f};
            Palette[Lumen]={.26f,1.68f,2.31f};Palette[Inlay]=EdgePaint[I]*.72f;
        }
        if(Reach.Present())
        {
            const int Id=Reach.Family();
            const FLinearColor FacingPaint[]={{.038f,.237f,.238f},{.202f,.162f,.114f},{.329f,.089f,.091f}};
            const FLinearColor Cladding[]={{.67f,.64f,.46f},{.152f,.177f,.196f},{.735f,.614f,.456f}};
            const FLinearColor Walk[]={{.083f,.157f,.154f},{.234f,.159f,.121f},{.265f,.312f,.412f}};
            const FLinearColor AccentPaint[]={{.084f,.575f,.525f},{.804f,.331f,.058f},{.774f,.442f,.158f}};
            const FLinearColor Light[]={{.286f,2.85f,2.51f},{3.3f,1.71f,.288f},{3.06f,1.54f,.231f}};
            const FLinearColor FillPaint[]={{2.86f,1.57f,.524f},{.275f,2.57f,2.8f},{.135f,1.98f,3.35f}};
            Palette[Hull]=FacingPaint[Id]; Palette[Deck]=Walk[Id]; Palette[Stripe]=AccentPaint[Id];
            Palette[Enamel]=Cladding[Id]; Palette[Beacon]=Light[Id]; Palette[Lamp]=FillPaint[Id];
            Palette[Inlay]=AccentPaint[Id]*.83f; Palette[Lumen]=Light[Id]*.73f;
            Palette[Steel]=Walk[Id]*.58f; Palette[Panel]=Walk[Id]*.72f;
            if(!Id){Palette[Leaf]={.073f,.385f,.223f};Palette[Frond]={.098f,.539f,.327f};}
        }
        if(Basin.Present())
        {
            const int Id=Basin.Theme();
            // Patinated brass, pale saltstone, damp basalt and blue iron.
            const FLinearColor Skins[]={{.042f,.244f,.308f},{.67f,.50f,.329f},{.214f,.131f,.28f},{.075f,.147f,.216f}};
            const FLinearColor Road[]={{.071f,.118f,.154f},{.382f,.292f,.216f},{.114f,.09f,.167f},{.084f,.074f,.081f}};
            const FLinearColor Wash[]={{.066f,.166f,.19f},{.254f,.197f,.131f},{.135f,.074f,.157f},{.127f,.118f,.141f}};
            const FLinearColor Trim[]={{.84f,.451f,.15f},{.66f,.197f,.035f},{.338f,.711f,.543f},{.869f,.353f,.053f}};
            const FLinearColor LampTint[]={{.065f,1.71f,2.52f},{2.59f,1.64f,.43f},{.31f,2.48f,1.45f},{3.21f,.68f,.117f}};
            Palette[Hull]=Skins[Id]; Palette[Stripe]=Trim[Id]; Palette[Panel]=Wash[Id];
            Palette[Deck]=Road[Id]; Palette[Steel]=Wash[Id]*.73f;
            Palette[Inlay]=Trim[Id]*.61f; Palette[Beacon]=LampTint[Id]; Palette[Lumen]=LampTint[Id]*.68f;
            Palette[Lamp]=Id==0?FLinearColor(2.f,1.33f,.62f):Id==1?FLinearColor(.46f,1.86f,2.76f):
                Id==2?FLinearColor(1.94f,.54f,1.42f):FLinearColor(.54f,1.43f,2.17f);
            if(Id==2)
            {
                Palette[Bark]={.118f,.053f,.119f};
                Palette[Frond]={.51f,.151f,.384f}; Palette[Leaf]={.052f,.31f,.259f};
            }
        }
        if(Cistern.Aerie())
        {
            const int K=Cistern.Air.Region();
            const FLinearColor Walls[]={{.631f,.753f,.658f},{.557f,.186f,.093f},{.079f,.279f,.277f}};
            const FLinearColor Ground[]={{.128f,.285f,.284f},{.323f,.183f,.165f},{.123f,.147f,.198f}};
            const FLinearColor Paint[]={{.104f,.458f,.419f},{.228f,.195f,.318f},{.498f,.206f,.097f}};
            const FLinearColor Lights[]={{.238f,2.327f,1.8f},{2.52f,1.202f,.52f},{.66f,1.686f,2.471f}};
            Palette[Hull]=Walls[K];Palette[Steel]=Ground[K]*.67f;Palette[Deck]=Ground[K];
            Palette[Panel]=Paint[K];Palette[Enamel]={.857f,.727f,.484f};
            Palette[Stripe]=K==0?FLinearColor(.945f,.389f,.209f):FLinearColor(.968f,.636f,.197f);
            Palette[Leaf]={.105f,.36f,.205f};Palette[Frond]={.321f,.641f,.193f};
            Palette[Lamp]={2.06f,1.62f,.751f};Palette[Beacon]=Lights[K];
            Palette[Lumen]=Lights[K]*.75f;Palette[Inlay]=Paint[K];
        }
        if(Breakshore::Present(Crosswinds.District))BreakshorePalette(Palette);
        else if(Weatherworks.Ready())RainPalette(Palette);
        else if(Junction.Active())CrossrailPalette(Palette);
        else if(Belfries.Active())CausewayPalette(Palette);
        if(Cistern.Garden())
        {
            const int K=Cistern.Cultivar();
            // Neutral footing under saturated foliage and glazed pipework.
            const FLinearColor Walls[]={{.115f,.274f,.218f},{.31f,.123f,.065f},{.698f,.641f,.511f},{.237f,.307f,.151f}};
            const FLinearColor Ground[]={{.15f,.205f,.212f},{.198f,.147f,.12f},{.233f,.237f,.246f},{.18f,.158f,.126f}};
            const FLinearColor Tees[]={{.386f,.604f,.545f},{.65f,.267f,.118f},{.066f,.267f,.35f},{.471f,.249f,.081f}};
            const FLinearColor LampTint[]={{.17f,2.36f,1.27f},{2.87f,1.07f,.24f},{.23f,1.75f,2.63f},{2.82f,1.61f,.34f}};
            Palette[Hull]=Walls[K];Palette[Deck]=Ground[K];Palette[Steel]=Ground[K]*.59f;
            Palette[Panel]=Tees[K];Palette[Enamel]={.764f,.759f,.588f};
            Palette[Stripe]=K==2?FLinearColor(.028f,.24f,.37f):FLinearColor(.94f,.38f,.067f);
            Palette[Leaf]={.041f,.196f,.122f};Palette[Frond]=K==3?FLinearColor(.921f,.349f,.03f):FLinearColor(.38f,.544f,.119f);
            Palette[Lamp]={2.2f,1.53f,.693f};Palette[Beacon]=LampTint[K];
            Palette[Lumen]=LampTint[K]*.75f;Palette[Inlay]=Tees[K];
        }
        if(ShrineId>=0)
        {
            // The strongest light is confined to the objective itself.
            static const FColor Walls[]={FColor(225,219,186),FColor(145,83,59),FColor(79,88,148)};
            static const FColor Tiles[]={FColor(100,132,140),FColor(79,74,82),FColor(68,69,105)};
            static const FColor Edges[]={FColor(28,147,166),FColor(239,162,62),FColor(226,169,82)};
            Palette[Hull]=FLinearColor::FromSRGBColor(Walls[ShrineId]);
            Palette[Deck]=FLinearColor::FromSRGBColor(Tiles[ShrineId]);
            Palette[Panel]=Palette[Deck]*.58f;
            Palette[Stripe]=FLinearColor::FromSRGBColor(Edges[ShrineId]);
            Palette[Beacon]=ShrineId==0?FLinearColor(.23f,1.45f,1.51f):ShrineId==1?FLinearColor(2.22f,.82f,.21f):FLinearColor(.72f,1.31f,2.53f);
        }
        if(VaultTheme>=0)
        {
            static const FColor Stone[]={FColor(112,183,162),FColor(115,49,58),FColor(51,113,139)};
            static const FColor Lane[]={FColor(119,135,131),FColor(81,78,73),FColor(143,109,82)};
            static const FColor Bank[]={FColor(191,148,68),FColor(215,127,55),FColor(227,121,68)};
            static const FColor Liner[]={FColor(71,97,98),FColor(75,66,74),FColor(44,76,87)};
            Palette[Hull]=FLinearColor::FromSRGBColor(Stone[VaultTheme]);
            Palette[Deck]=FLinearColor::FromSRGBColor(Lane[VaultTheme]);
            Palette[Stripe]=FLinearColor::FromSRGBColor(Bank[VaultTheme]);
            Palette[Panel]=FLinearColor::FromSRGBColor(Liner[VaultTheme]);
            Palette[Beacon]=VaultTheme==0?FLinearColor(.33f,1.76f,1.34f):VaultTheme==1?FLinearColor(2.f,.71f,.20f):FLinearColor(.19f,1.79f,.98f);
        }
        if(Garrison>=0){
            auto Pick=[&](FColor Tide,FColor Stone,FColor Brass){
                return FLinearColor::FromSRGBColor(Garrison==0?Tide:Garrison==1?Stone:Brass);
            };
            Palette[Enamel]=Pick(FColor(233,213,172),FColor(132,181,145),FColor(234,177,116));
            Palette[Hull]=Pick(FColor(135,135,127),FColor(74,86,98),FColor(125,77,62));
            Palette[Deck]=Pick(FColor(139,147,140),FColor(67,90,93),FColor(91,91,99));
            Palette[Panel]=Pick(FColor(103,116,117),FColor(52,79,82),FColor(89,79,77));
            Palette[Steel]=Pick(FColor(43,83,92),FColor(43,48,68),FColor(43,48,65));
            Palette[Stripe]=Pick(FColor(210,121,38),FColor(152,128,70),FColor(230,145,58));
            Palette[Bark]=Pick(FColor(102,65,43),FColor(107,62,79),FColor(85,52,53));
            Palette[Beacon]=Garrison==1?FLinearColor(.13f,.94f,.79f):FLinearColor(1.f,.50f,.17f);
            Palette[Lamp]=FLinearColor(1.6f,.87f,.42f);
        }else if(Play>=0){
            auto Tone=[&](FColor Snow,FColor Sand,FColor Neon){
                return FLinearColor::FromSRGBColor(Play==0?Snow:Play==1?Sand:Neon);
            };
            Palette[Enamel]=Tone(FColor(223,225,214),FColor(206,140,102),FColor(77,103,125));
            Palette[Hull]=Tone(FColor(145,151,157),FColor(198,129,91),FColor(61,72,95));
            Palette[Deck]=Tone(FColor(143,149,144),FColor(188,120,80),FColor(54,71,103));
            Palette[Panel]=Tone(FColor(93,103,102),FColor(169,109,76),FColor(35,43,73));
            Palette[Steel]=Tone(FColor(53,78,93),FColor(97,71,66),FColor(39,53,84));
            Palette[Stripe]=Tone(FColor(227,164,75),FColor(223,167,87),FColor(40,147,169));
            Palette[Bark]=Tone(FColor(92,65,50),FColor(133,69,48),FColor(82,53,98));
            Palette[Beacon]=Play==2?FLinearColor(.15f,.58f,.96f):FLinearColor(.87f,.48f,.17f);
            Palette[Lamp]=Play==2?FLinearColor(1.24f,.17f,.51f):FLinearColor(1.54f,.92f,.41f);
        }else if(Opera){
            Palette[Enamel]=FLinearColor::FromSRGBColor(FColor(52,122,129));
            Palette[Hull]=FLinearColor::FromSRGBColor(FColor(157,146,129));
            Palette[Deck]=FLinearColor::FromSRGBColor(FColor(88,105,113));
            Palette[Panel]=FLinearColor::FromSRGBColor(FColor(39,69,83));
            Palette[Steel]=FLinearColor::FromSRGBColor(FColor(29,46,66));
            Palette[Stripe]=FLinearColor::FromSRGBColor(FColor(211,155,73));
            Palette[Bark]=FLinearColor::FromSRGBColor(FColor(88,49,59));
            Palette[Beacon]=FLinearColor(.22f,1.17f,1.29f);
            Palette[Lamp]=FLinearColor(1.86f,1.29f,.53f);
        }else if(CloudFarm){
            Palette[Enamel]=FLinearColor::FromSRGBColor(FColor(248,219,169));
            Palette[Hull]=FLinearColor::FromSRGBColor(FColor(124,155,134));
            Palette[Deck]=FLinearColor::FromSRGBColor(FColor(85,115,124));
            Palette[Panel]=FLinearColor::FromSRGBColor(FColor(40,88,85));
            Palette[Steel]=FLinearColor::FromSRGBColor(FColor(39,41,64));
            Palette[Stripe]=FLinearColor::FromSRGBColor(FColor(231,152,66));
            Palette[Bark]=FLinearColor::FromSRGBColor(FColor(146,75,53));
            Palette[Beacon]=FLinearColor(.29f,1.38f,1.02f);
            Palette[Lamp]=FLinearColor(1.91f,1.09f,.38f);
        }else if(Coast){
            Palette[Enamel]=FLinearColor::FromSRGBColor(FColor(243,228,198));
            Palette[Hull]=FLinearColor::FromSRGBColor(FColor(193,190,166));
            Palette[Deck]=FLinearColor::FromSRGBColor(FColor(97,124,140));
            Palette[Panel]=FLinearColor::FromSRGBColor(FColor(42,92,103));
            Palette[Steel]=FLinearColor::FromSRGBColor(FColor(31,52,76));
            Palette[Stripe]=FLinearColor::FromSRGBColor(FColor(210,129,55));
            Palette[Bark]=FLinearColor::FromSRGBColor(FColor(106,56,41));
            Palette[Beacon]=FLinearColor(.17f,1.71f,1.88f);
            Palette[Lamp]=FLinearColor(2.24f,1.27f,.34f);
        }
        if(Isles.Active())Wildcoast::TintDeck(Isles.Kind(),Palette);
        UMaterialInterface* Sheet=nullptr;
        if(Experiments&FluxLight::Surface)
        {
            Sheet=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_ProofSurface.M_ProofSurface"));
            if(Sheet) Matte=Sheet;
            else UE_LOG(LogTemp,Warning,TEXT("FluxLight disabled surfaces because M_ProofSurface is missing"));
        }
        // Reuse the existing instancing key per colour. One spatially locked
        // texture services all ground panels in a district, including ramps.
        UMaterialInterface* Course=nullptr;
        UTexture2D* Relief=nullptr;
        if(Sheet && !Strato::Classic() && Climate>=0 && Climate<4)
        {
            Course=FluxSilver::Resolve(FluxSilver::ECoat::Course,TEXT("/Game/Finish/M_Strato.M_Strato"));
            if(Course) Relief=LoadObject<UTexture2D>(nullptr,Strato::Path(Climate));
            if(!Relief)
            {
                UE_LOG(LogTemp,Warning,TEXT("Strato fallback to sheet metal in climate %d"),Climate);
                Course=nullptr;
            }
        }
        // Reuse the existing instancing batches. Decorative lenses stay
        // separate from aim markers and every tactical signal.
        UMaterialInterface* Refinery=nullptr;
        UMaterialInterface* Reflector=nullptr;
        if(Sheet&&FluxSilver::Mill())
        {
            Refinery=FluxSilver::Resolve(FluxSilver::ECoat::Plating,TEXT("/Game/Finish/M_ProofSurface.M_ProofSurface"));
            if(Glow)Reflector=FluxSilver::Resolve(FluxSilver::ECoat::Reflector,TEXT("/Game/Finish/M_Signal.M_Signal"));
        }
        UTexture2D* RoofMask=Course && Course->GetFName()==TEXT("M_Rill") && FluxSilver::Enabled() ?
            Roofs.MaterialMask():nullptr;
        UMaterialInstanceDynamic* Materials[2*Count] = {};
        for (auto& Pair : Batches)
        {
            const int32 Style = Pair.Key;
            const int32 Tint = Style & 15;
            auto* C = Part<UInstancedStaticMeshComponent>();
            C->SetStaticMesh((Style & Round) && Tube ? Tube : Cube);
            C->SetCanEverAffectNavigation(false);
            C->SetCollisionProfileName((Style & Solid) ? FName(TEXT("BlockAll")) : FName(TEXT("NoCollision")));
            // Firing slits close on a timer. The fixed sill always controls pawn
            // movement, so sliding a blind cannot trap a player or change the grid.
            if ((Style&(BlindA|BlindB)) && Tint==Steel)
            {
                C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                C->SetCollisionResponseToAllChannels(ECR_Ignore);
                C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
                for (const FTransform& T:Pair.Value)
                    Anim->Windows.Add({T.GetLocation(),T.GetRotation().RotateVector(T.GetScale3D()*50.).GetAbs()+FVector(28.),0});
            }
            if (Style&DriftScreen)
            {
                C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                C->SetCollisionResponseToAllChannels(ECR_Ignore);
                C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
                Anim->Screens=C;
            }
            if (Style&DriftBand) Anim->Bands=C;
            if (Style&DriftCell) Anim->Cells=C;
            if(Style==(Dust|Drifting))C->ComponentTags.Add(TEXT("FluxOldWeather"));
            if (Style&HighDeck) C->ComponentTags.Add(TEXT("HighDeck"));
            // Contact FX follows the actual supporting primitive, including
            // the upper/lower deck distinction and authored mission climates.
            if ((Style&Solid)&&!(Style&(BlindA|BlindB|DriftScreen|Moving)))
            {
                const bool Harbour=Coast||Breakshore::Coast(Crosswinds.District)||VaultTheme==2||Play==2||Garrison==1||
                    (ShrineId==0&&Play<0&&Garrison<0&&VaultTheme<0);
                C->ComponentTags.Add(Climate==Glacier?TEXT("TraceRime"):
                    Climate==Foundry?TEXT("TraceCinder"):Harbour?TEXT("TraceWet"):
                    Climate==Ward&&ShrineId<0?TEXT("TraceRain"):TEXT("TraceDry"));
                if(Tint==Steel||Tint==Deck||Tint==Carbon)C->ComponentTags.Add(TEXT("TraceMetal"));
            }
            if (Style&TicketProxy) C->SetVisibility(false);
            C->SetGenerateOverlapEvents(false);
            C->SetCastShadow(Tint < Beacon && !(Style & (Distant|Detail|TicketProxy)));
            if (Style & Detail) C->SetCullDistances(5200,6450);
            const bool Passive=(Style&QuietStrip)!=0;
            const int Slot=Tint+(Passive?Count:0);
            if (!Materials[Slot] && Matte)
            {
                UMaterialInterface* Parent=Tint==Dust && Basic ? Basic : Tint >= Beacon && Tint!=Inlay && Glow ? Glow : Matte;
                if(Course && (Tint==Deck || Tint==Panel))Parent=Course;
                if(Refinery && Parent==Sheet && (Tint==Hull||Tint==Carbon||Tint==Steel||Tint==Enamel||Tint==Inlay||Tint==Stripe))
                    Parent=Refinery;
                if(Reflector && Parent==Glow && (Tint==Lamp||Tint==Beacon||Tint==Lumen))Parent=Reflector;
                auto* M=UMaterialInstanceDynamic::Create(Parent,Owner);
                FLinearColor Pigment=Palette[Tint];
                if(Passive)
                {
                    // Compress bright rows more strongly than lower-output accents.
                    const float Peak=FMath::Max3(Pigment.R,Pigment.G,Pigment.B);
                    Pigment*=FMath::Min(.52f,1.19f/FMath::Max(.01f,Peak));
                    Pigment.A=1;
                }
                if(Parent==Course && Relief)
                {
                    if(Climate==Glacier){Pigment*=.92f;Pigment.A=1;}
                    M->SetTextureParameterValue(TEXT("Surface"),Relief);
                    M->SetVectorParameterValue(TEXT("Finish"),Strato::Finish(Climate));
                    if(Parent->GetFName()==TEXT("M_Rill"))
                    {
                        M->SetVectorParameterValue(TEXT("Exposure"),FluxSilver::Exposure(Climate,Mood,Anim->Air.Actual));
                        if(RoofMask)
                        {
                            M->SetTextureParameterValue(TEXT("Parcels"),RoofMask);
                            M->SetScalarParameterValue(TEXT("Covered"),1.f);
                        }
                    }
                }
                else if(Parent==Sheet || Parent==Refinery)
                {
                    // Inverse cell scale, fabricated detail amount, mean roughness.
                    FLinearColor Profile(1,.77f,.55f);
                    switch(Tint)
                    {
                    case Deck:    Profile={.64f,.44f,.81f}; break;
                    case Panel:   Profile={.79f,.55f,.72f}; break;
                    case Hull:    Profile={1,.79f,.47f}; break;
                    case Enamel:  Profile={.93f,.48f,.42f}; break;
                    case Stripe:  Profile={1,.15f,.51f}; break;
                    case Carbon:  Profile={.88f,.57f,.68f}; break;
                    case Steel:   Profile={1.14f,.86f,.54f}; break;
                    case Bark:    Profile={.37f,0,.88f}; break;
                    case Leaf:    Profile={.63f,0,.72f}; break;
                    case Frond:   Profile={.46f,0,.78f}; break;
                    case Inlay:   Profile={.97f,.28f,.44f}; break;
                    default: break;
                    }
                    if(Climate==Glacier && (Tint==Deck || Tint==Panel || Tint==Enamel))
                    {
                        Pigment*=.92f;
                        Pigment.A=1;
                    }
                    M->SetVectorParameterValue(TEXT("Sheet"),Profile);
                    if(Parent==Refinery && Parent!=Sheet)
                    {
                        const float Conductivity=Tint==Steel?.58f:Tint==Carbon?.34f:Tint==Hull?.23f:Tint==Inlay?.47f:.082f;
                        const float Abrasion=Tint==Hull?.88f:Tint==Enamel?.36f:Tint==Stripe?.27f:.68f;
                        const float Oxide=Climate==Foundry?.95f:Climate==Glacier?.12f:Climate==Ward?.42f:.61f;
                        M->SetVectorParameterValue(TEXT("Foundry"),FLinearColor(Conductivity,Abrasion,Oxide));
                    }
                }
                M->SetVectorParameterValue(TEXT("Color"),Pigment);
                Materials[Slot] = M;
            }
            if (Materials[Slot]) C->SetMaterial(0, Materials[Slot]);
            C->AddInstances(Pair.Value, false, false, false);
            C->RegisterComponent();
            if (Anim && (Style & Scorch)) { Anim->Scars=C; Anim->Imprints=Pair.Value; }
            if (Anim && (Style & (Drifting | Moving | ConvoyPass | LocalFx | BlindA | BlindB)))
            {
                auto& Track = Anim->Tracks.AddDefaulted_GetRef();
                Track.Mesh = C;
                Track.Local=Style & LocalFx;
                Track.Blind=Style&(BlindA|BlindB);
                Track.Weather = (Style & Drifting) != 0;
                Track.Convoy = (Style & ConvoyPass) != 0;
                if (Track.Local || Track.Weather || (Climate==Foundry && !Track.Convoy && !Track.Blind))
                {
                    Track.Base = Pair.Value;
                    Track.Pose = Pair.Value;
                }
            }
        }
        Kerbs.Build(Owner,Climate,Palette[Hull],Palette[Stripe],Palette[Deck]);
    }

    void Atmosphere()
    {
        auto* Grade = Part<UPostProcessComponent>();
        Grade->bUnbound = true;
        Grade->Priority = 1.f;
        auto& S = Grade->Settings;
        S.bOverride_AutoExposureMethod = true;
        S.AutoExposureMethod = AEM_Manual;
        S.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
        S.AutoExposureApplyPhysicalCameraExposure = false;
        S.bOverride_AutoExposureBias = true;
        S.AutoExposureBias = 0.f;
        S.bOverride_MotionBlurAmount = true;
        S.MotionBlurAmount = 0.f;
        S.bOverride_BloomIntensity = true;
        S.BloomIntensity = Climate == Ward ? .79f : .55f;
        S.bOverride_VignetteIntensity = true;
        S.VignetteIntensity = .31f;
        S.bOverride_ColorContrast=true;
        S.ColorContrast=FVector4(1.,1.,1.,Climate==Ward ? 1.03 : 1.045);
        S.bOverride_ColorSaturation=true;
        S.ColorSaturation=FVector4(1.,1.,1.,Climate==Glacier ? .966 : 1.054);
        Grade->RegisterComponent();

        Part<USkyAtmosphereComponent>()->RegisterComponent();
        static const FLinearColor Key[] = { {1,.94f,.78f}, {1,.51f,.22f}, {.83f,.95f,1}, {.76f,.53f,1} };
        static const FLinearColor Bounce[] = { {.46f,.71f,1}, {.53f,.62f,.85f}, {.62f,.8f,1}, {.27f,.70f,1} };
        static const FLinearColor Air[] = { {.27f,.51f,.69f}, {.53f,.20f,.097f}, {.64f,.81f,1}, {.175f,.075f,.34f} };
        static constexpr float Elevation[] = { -39.f,-21.f,-31.f,-23.f };
        static constexpr float Intensity[] = { 5.7f,4.2f,3.7f,1.95f };
        static constexpr float Density[] = { .032f,.055f,.052f,.055f };
        const float Yaw = Random.FRandRange(112.f,244.f);
        auto* Sun = Part<UDirectionalLightComponent>();
        // Each climate has a clear morning, long sunset and thicker overcast.
        constexpr float PitchOffset[] = {-8.f,8.f,-2.f};
        constexpr float KeyScale[] = {1.07f,.94f,.72f};
        constexpr float FogScale[] = {.77f,1.f,1.36f};
        Sun->SetRelativeRotation(FRotator(Elevation[Climate]+PitchOffset[Mood],Yaw,0));
        const bool Expansion=District>=FluxLegacyDistrictCount;
        const FLinearColor AltKey[]={{1,.83f,.57f},{1,.74f,.46f},{1,.68f,.84f},{.69f,.88f,.91f}};
        const FLinearColor AltAir[]={{.67f,.41f,.19f},{.13f,.42f,.36f},{.39f,.33f,.59f},{.082f,.22f,.19f}};
        const FLinearColor TideKey[]={{.59f,.84f,1.f},{1.f,.833f,.57f},{.83f,.57f,1.f},{1.f,.57f,.34f}};
        const FLinearColor TideBounce[]={{.37f,.71f,.9f},{.65f,.8f,1.f},{.4f,.67f,.92f},{.438f,.66f,1.f}};
        const FLinearColor TideAir[]={{.056f,.193f,.252f},{.791f,.533f,.295f},{.219f,.129f,.31f},{.32f,.146f,.105f}};
        // The train occupies the middle distance. A soft gradient on the
        // far perimeter leaves its moving silhouette and the near lane clear.
        const int RailRegion=RailPlan.Present()?RailPlan.Region():INDEX_NONE;
        const bool OnRail=RailRegion>=0&&RailRegion<4;
        const int Loft=SkyPlan.Present()?SkyPlan.Region():INDEX_NONE;
        const bool Elevated=Loft>=0&&Loft<4;
        // Warm fair at dusk, sunlit limestone beneath blue mist,
        // filtered orchard light and a violet observatory after sunset.
        const FLinearColor HighKey[]={{1.f,.774f,.507f},{.73f,.973f,1.f},{1.f,.865f,.516f},{.732f,.685f,1.f}};
        const FLinearColor HighRim[]={{.563f,.65f,.956f},{.628f,.827f,.925f},{.49f,.811f,.667f},{.334f,.695f,.98f}};
        const FLinearColor HighHaze[]={{.691f,.335f,.223f},{.296f,.525f,.546f},{.457f,.589f,.283f},{.126f,.121f,.349f}};
        constexpr float HighSoftness[]={1.9f,4.6f,3.7f,2.2f};
        constexpr float HighLux[]={1.113f,1.039f,1.108f,1.041f};
        constexpr float HighMist[]={.91f,1.19f,.922f,.82f};
        constexpr float HighCloud[]={.058f,.131f,.092f,.044f};
        constexpr float HighFalloff[]={.137f,.178f,.144f,.092f};
        constexpr float HighBreeze[]={.88f,.648f,1.249f,1.022f};
        const FLinearColor RailKey[]={{1.f,.903f,.668f},{1.f,.643f,.401f},{.627f,.838f,1.f},{.972f,.694f,.826f}};
        const FLinearColor RailBounce[]={{.447f,.792f,.832f},{.593f,.813f,1.f},{.447f,.614f,.896f},{.583f,.511f,1.f}};
        const FLinearColor RailSky[]={{.32f,.57f,.489f},{.698f,.431f,.286f},{.113f,.201f,.364f},{.308f,.165f,.384f}};
        constexpr float RailStrength[]={1.054f,1.1f,1.024f,.953f};
        constexpr float RailMist[]={.82f,.93f,1.13f,.91f};
        constexpr float RailWind[]={1.16f,1.29f,.77f,.94f};
        constexpr float RailAngle[]={3.3f,1.8f,4.3f,2.74f};
        constexpr float RailHeight[]={.207f,.14f,.186f,.112f};
        constexpr float RailCloud[]={.081f,.033f,.119f,.056f};
        const FLinearColor GlassKey[]={FLinearColor(1.f,.942f,.719f),FLinearColor(.98f,.62f,.396f),FLinearColor(.98f,.829f,.68f)};
        const FLinearColor GlassAir[]={FLinearColor(.27f,.548f,.527f),FLinearColor(.29f,.139f,.104f),FLinearColor(.268f,.467f,.66f)};
        const FLinearColor Dawn[]={FLinearColor(.99f,.929f,.786f),FLinearColor(1.f,.801f,.659f),FLinearColor(.877f,.851f,1.f)};
        const FLinearColor Wet[]={FLinearColor(.183f,.423f,.52f),FLinearColor(.355f,.159f,.103f),FLinearColor(.075f,.071f,.214f)};
        const FLinearColor PassKey[]={FLinearColor(1.f,.89f,.73f),FLinearColor(1.f,.72f,.43f),FLinearColor(.49f,.65f,1.f)};
        const FLinearColor PassFog[]={FLinearColor(.34f,.47f,.61f),FLinearColor(.55f,.26f,.095f),FLinearColor(.081f,.11f,.26f)};
        FLinearColor SunTint=Garrison==0?FLinearColor(.99f,.91f,.79f):Garrison==1?FLinearColor(.59f,.91f,.89f):Garrison==2?FLinearColor(.99f,.77f,.63f):Play>=0?PassKey[Play]:CloudFarm?FLinearColor(1.f,.86f,.67f):Opera?FLinearColor(1.f,.80f,.65f):Coast?FLinearColor(1.f,.844f,.625f):VaultTheme>=0?GlassKey[VaultTheme]:ShrineId>=0?Dawn[ShrineId]:Elevated?HighKey[Loft]:OnRail?RailKey[RailRegion]:Basin.Present()?TideKey[Basin.Theme()]:Expansion?AltKey[Climate]:Key[Climate];
        FLinearColor Cold=Elevated?HighRim[Loft]:OnRail?RailBounce[RailRegion]:Basin.Present()?TideBounce[Basin.Theme()]:Bounce[Climate];
        float LocalLux=1.f;
        if(Isles.Active())Wildcoast::Forecast(Isles.Kind(),SunTint,Cold,LocalLux);
        const int Sea=Breakshore::Coast(Crosswinds.District);
        if(Sea){
            SunTint=Sea==Breakshore::Strand?FLinearColor(1.f,.885f,.713f):
                Sea==Breakshore::Offshore?FLinearColor(.88f,.946f,1.f):FLinearColor(1.f,.827f,.585f);
            Cold=FLinearColor(.47f,.77f,.947f);
            LocalLux=Sea==Breakshore::Strand?.94f:1.13f;
        }
        Sun->SetLightColor(ShrineId>=0?SunTint:Mood==1 ? SunTint*FLinearColor(1,.78f,.63f) : SunTint);
        Anim->Sunlight=Sun;
        Anim->BaseLux=Intensity[Climate]*KeyScale[Mood]*LocalLux*(Elevated?HighLux[Loft]:OnRail?RailStrength[RailRegion]:1.f);
        if(Garrison>=0)Anim->BaseLux*=Garrison==1?.81f:Garrison==0?1.06f:.91f;
        if(Play>=0)Anim->BaseLux*=Play==2?.63f:Play==0?1.12f:1.05f;
        Anim->Strata.Create(Owner,Climate,District,Mood,Sun->GetRelativeRotation());
        Anim->CloudDepth=Mood==2 ? .216f : Mood==1 ? .122f : .072f;
        if(Elevated)Anim->CloudDepth=Anim->CloudDepth*.71f+HighCloud[Loft];
        if(OnRail)Anim->CloudDepth=Anim->CloudDepth*.68f+RailCloud[RailRegion];
        Anim->CloudPhase=District*2.38+Climate*.79;
        Sun->SetIntensity(Anim->BaseLux);
        Sun->SetLightSourceAngle(Mood==2 ? 5.7f : Elevated ? HighSoftness[Loft] : OnRail ? RailAngle[RailRegion] : 2.3f);
        Sun->SetDynamicShadowDistanceMovableLight(15900);
        Sun->SetAtmosphereSunLight(true);
        // Translucent energy, water and fog use a single forward directional.
        // Keep them on the shadow caster throughout changes in weather and exposure.
        Sun->SetForwardShadingPriority(3);
        Sun->RegisterComponent();
        auto* Fill = Part<UDirectionalLightComponent>();
        Fill->SetRelativeRotation(FRotator(-28, Yaw+163, 0));
        Fill->SetLightColor(Cold);
        Fill->SetIntensity(Climate == Ward ? 1.48f : 1.85f);
        Fill->SetCastShadows(false);
        Fill->SetAtmosphereSunLight(false);
        Fill->SetForwardShadingPriority(2);
        Fill->SetVolumetricScatteringIntensity(0.f);
        Fill->RegisterComponent();

        // Cool grazing light keeps interior side walls readable in the roof shadow.
        auto* Rim=Part<UDirectionalLightComponent>();
        Rim->SetRelativeRotation(FRotator(-27,Yaw-97,0));
        Rim->SetLightColor(Cold);
        Rim->SetIntensity(Mood==2 ? 1.02f : .68f);
        Rim->SetAtmosphereSunLight(false);
        Rim->SetForwardShadingPriority(1);
        Rim->SetVolumetricScatteringIntensity(0.f);
        Rim->SetCastShadows(false);
        Rim->RegisterComponent();

        // Indirect ground bounce. The existing unshadowed lights point along
        // Yaw+163 and Yaw+263. The middle of their blind arc lies at Yaw+33.
        // Aim slightly up to lift the underside of eaves without washing floors.
        if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicShade")))
        {
            auto* Rebound=Part<UDirectionalLightComponent>();
            Rebound->SetRelativeRotation(FRotator(16.f,Yaw+33.f,0));
            Rebound->SetLightColor(Cold*.65f+FLinearColor(.35f,.322f,.282f));
            Rebound->SetIntensity(Climate==Ward?.58f:.68f);
            Rebound->SetCastShadows(false);
            Rebound->SetSpecularScale(0.f);
            Rebound->SetVolumetricScatteringIntensity(0.f);
            Rebound->SetAtmosphereSunLight(false);
            Rebound->RegisterComponent();
        }

        auto* Haze = Part<UExponentialHeightFogComponent>();
        Anim->Density=Density[Climate]*.60f*FogScale[Mood];
        Anim->Fog=Haze;
        Anim->WindStrength=Mood==2 ? 1.52f : Mood==1 ? .74f : 1.f;
        if(Elevated)
        {
            Anim->Density*=HighMist[Loft];
            Anim->WindStrength*=HighBreeze[Loft];
        }
        if(OnRail)
        {
            Anim->Density*=RailMist[RailRegion];
            Anim->WindStrength*=RailWind[RailRegion];
        }
        if(Garrison>=0)Anim->Density*=Garrison==1?1.42f:Garrison==0?1.09f:1.25f;
        if(Play>=0)Anim->Density*=Play==2?1.2f:Play==0?.87f:1.16f;
        if(Opera)Anim->Density*=1.21f;
        if(Isles.Active())Anim->Density*=Isles.Kind()==Wildcoast::Cinder?1.19f:Isles.Kind()==Wildcoast::Stadium?.54f:.82f;
        if(Sea)Anim->Density*=Sea==Breakshore::Delta?.74f:.53f;
        Haze->SetFogDensity(Anim->Density);
        Haze->SetFogHeightFalloff(Elevated?HighFalloff[Loft]:OnRail?RailHeight[RailRegion]:.12f);
        Haze->SetStartDistance(ShrineId>=0?2840.f:Elevated?1410.f:OnRail?1780.f:1250.f);
        Haze->SetFogInscatteringColor(Garrison==0?FLinearColor(.44f,.62f,.66f):Garrison==1?FLinearColor(.112f,.194f,.208f):Garrison==2?FLinearColor(.54f,.277f,.193f):Play>=0?PassFog[Play]:CloudFarm?FLinearColor(.29f,.38f,.51f):Opera?FLinearColor(.24f,.36f,.46f):Coast?FLinearColor(.27f,.48f,.57f):VaultTheme>=0?GlassAir[VaultTheme]:ShrineId>=0?Wet[ShrineId]:Elevated?HighHaze[Loft]:OnRail?RailSky[RailRegion]:Basin.Present()?TideAir[Basin.Theme()]:Expansion?AltAir[Climate]:Air[Climate]);
        Haze->SetDirectionalInscatteringColor(Elevated?HighKey[Loft]*.475f:OnRail?RailKey[RailRegion]*.49f:Climate == Ward ? FLinearColor(.19f,.07f,.25f) : Key[Climate]*.45f);
        if(Isles.Active())Haze->SetFogInscatteringColor(Cold*.39f+SunTint*.1f);
        if(Sea){
            Haze->SetStartDistance(2730.f);
            Haze->SetFogInscatteringColor(Sea==Breakshore::Delta?
                FLinearColor(.32f,.463f,.382f):FLinearColor(.33f,.58f,.71f));
        }
        Haze->SetDirectionalInscatteringStartDistance(1700);
        Haze->RegisterComponent();
        Anim->Lighting.Bind(Sun,Haze,Grade,Climate,Mood);
    }

    void Floor()
    {
        Shape({0,0,-50}, {21400,21400,100}, Deck | Solid);
        if(Breakshore::Coast(Crosswinds.District))return;
        for (int I=-13; I<=13; I++)
        {
            Shape({I*800.,0,.12},{2,21000,.05},Panel | Distant);
            Shape({0,I*800.,.13},{21000,2,.05},Panel | Distant);
        }
        for (int Side=0; Side<4; Side++)
        {
            Frame(FVector::ZeroVector,90*Side);
            Shape({Entry,0,.26},{1030,20200,.12},Panel|Distant);
            Shape({9170,0,.46},{17,18400,.12},Stripe|Distant);
            Shape({10120,0,.46},{9,20400,.12},Enamel|Distant);
            for (int J=-28; J<=28; J++)
                Shape({Entry,J*350.,.45},{10,201,.12},Hull|Distant);
        }
        Frame(FVector::ZeroVector,0);
        // Semi-recessed service panels; marks are render-only to keep capsule sweeps smooth.
        for (int X=-8; X<8; X++)
        for (int Y=-8; Y<8; Y++)
        {
            const double U=400.*X+200., V=400.*Y+200.;
            if ((X+Y)%2)
                Shape({U,V,.04}, {397,397,.08}, Panel | Distant);
            Shape({U-199,V,.13}, {2.5,400,.08}, Steel | Distant);
            Shape({U,V-199,.19}, {400,2.5,.08}, Steel | Distant);
            if (Random.FRand()<.42f)
            {
                Shape({U+122,V-173,.26},{108,18,.08},Steel | Distant);
                for (int K=0; K<4; K++)
                    Shape({U+86+K*22,V-173,.34},{7,12,.08},Deck | Distant);
            }
        }
        for (int I=0; I<4; I++)
        {
            Frame(FVector::ZeroVector,90*I);
            Shape({1590,286,.44}, {2340,18,.12}, Stripe | Distant);
            Shape({1590,310,.44}, {2340,4,.12}, Enamel | Distant);
            for (int J=0; J<12; J++)
            {
                Shape({480.+J*197,-286,.43}, {103,8,.14}, Hull | Distant);
                Shape({2720,395.+J*192,.46}, {36,8,.18}, Stripe | Distant, FRotator(0,36,0));
            }
            Shape({2710,1475,.42}, {4,2250,.16}, Hull | Distant);
            for (int J=0; J<6; J++)
                Shape({2920.,J*104.-260,.45}, {92,31,.2}, Stripe | Distant, FRotator(0,-30,0));

            // Rail lights, heat grates, snow drifts, and road markings differentiate each floor.
            if (Climate == Foundry)
            {
                Shape({1630,-222,.48},{2390,69,.14},Carbon | Distant);
                Shape({1630,-222,.58},{2360,32,.1},Beacon | Distant);
                for (int J=0; J<80; J++)
                    Shape({448.+J*30,-222,.69},{21,59,.1},Steel | Distant);
            }
            else if (Climate == Glacier)
            {
                for (int J=0; J<60; J++)
                {
                    const double U=Random.RandRange(150,3050), V=Random.RandRange(210,3050);
                    Shape({U,V,.57+.002*J},{Random.FRandRange(94.f,438.f),Random.FRandRange(9.f,87.f),.2},Enamel | Round | Distant, FRotator(0,13,0));
                }
            }
            else
            {
                for (int J=0; J<4; J++)
                {
                    const double U=625.+J*611.;
                    for (int K : {-1,1})
                    {
                        Shape({U,K*207.,.49},{257,17,.18},Carbon | Distant);
                        Shape({U,K*207.,.63},{183,6,.10},K<0 && Climate==Ward ? Lamp|Distant : Beacon|Distant);
                        if (Climate==Orbital)
                            Shape({U,K*52.,.49},{34,109,.16},Hull | Distant, FRotator(0,26*K,0));
                    }
                    if (Climate == Ward)
                        Shape({U,0,.42},{162,12,.12},Enamel | Distant);
                }
            }
        }
        for (int I=0; I<48; I++)
        {
            Frame(FVector::ZeroVector,7.5*I);
            Shape({355,0,.85}, {28,45,.15}, I%12 ? Steel|Distant : Beacon|Distant);
            Shape({321,0,.85}, {6,41,.15}, Stripe | Distant);
            if (I%3==0) Shape({385,0,.85},{11,9,.15},Enamel | Distant);
        }
    }

    // A single full collision primitive per cover prop prevents catching on ornamental trim.
    void Cover(int Type)
    {
        if(Owner)Kerbs.Add(Kerbworks::EPad(Type),Origin,Facing);
        if (Type == 0)
        {
            Shape({0,0,57}, {418,104,114}, Hull | Solid);
            Shape({0,0,107}, {424,110,15}, Stripe);
            Shape({0,0,9}, {427,117,18}, Steel);
            for (int Side : {-1,1})
            {
                Shape({Side*159.,0,58}, {22,118,118}, Carbon);
                Shape({Side*159.,0,106}, {12,120,9}, Beacon);
                for (int J=-2; J<=2; J++)
                    Shape({J*39.,Side*53.,58}, {17,4,43}, Steel, FRotator(25,0,0));
            }
        }
        else if (Type == 1)
        {
            Shape({0,0,126}, {456,205,252}, Steel | Solid);
            for (int Side : {-1,1})
            {
                for (int J=-7; J<=7; J++)
                    Shape({J*28.,Side*105.,126}, {18,7,219}, Hull);
                for (int K : {-1,1})
                {
                    Shape({Side*219.,K*102.,126}, {24,23,258}, Stripe);
                    Shape({Side*230.,K*46.,126}, {7,82,212}, Deck);
                    Shape({Side*235.,K*73.,126}, {5,6,212}, Carbon);
                }
                Shape({0,Side*111.,182}, {421,9,42}, Stripe);
                Shape({-148,Side*117.,182}, {85,4,10}, Enamel);
            }
            Shape({0,0,247}, {464,220,15}, Carbon);
        }
        else if (Type == 2)
        {
            Shape({0,0,180}, {252,252,360}, Hull | Solid | Round);
            for (double H : {15.,67.,301.,349.})
                Shape({0,0,H}, {272,272,28}, Carbon | Round);
            Shape({0,0,268}, {254,254,38}, Stripe | Round);
            Shape({0,0,303}, {275,275,8},TrimPaint(Beacon | Round));
            Shape({0,0,387}, {114,114,56}, Steel | Round);
            for (int Side : {-1,1})
                Shape({Side*130.,0,158}, {28,28,316}, Steel | Round);
        }
        else
        {
            Shape({0,0,86}, {182,182,172}, Deck | Solid);
            Shape({0,0,159}, {189,189,29}, Stripe);
            for (int Side : {-1,1})
            {
                Shape({Side*73.,0,88}, {15,192,176}, Carbon);
                Shape({0,Side*73.,88}, {192,15,176}, Carbon);
                for (int J=0; J<5; J++)
                {
                    Shape({Side*93.,0,44.+J*17}, {6,96,9}, Steel);
                    Shape({0,Side*93.,44.+J*17}, {96,6,9}, Steel);
                }
            }
        }
    }

    void Signature(bool FittedIce=false)
    {
        if(Owner&&FMath::Abs(Origin.X-650.)>1.)Kerbs.Add(Kerbworks::EPad(int(Kerbworks::EPad::Orbital)+Climate),Origin,Facing);
        switch (Climate)
        {
        case Orbital: // Landing strut, concentric magnetic couplers and flared stabilizers.
            Shape({0,0,202},{228,228,404},Deck | Round | Solid);
            for (double Z : {26.,104.,349.,403.})
                Shape({0,0,Z},{258,258,37},Steel | Round);
            for (double Z : {139.,315.})
                Shape({0,0,Z},{230,230,13},TrimPaint(Beacon | Round));
            for (int Sign : {-1,1})
            {
                Shape({0,Sign*107.,203},{87,23,274},Enamel);
                Shape({Sign*102.,0,203},{23,86,307},Stripe);
                Shape({Sign*102.,0,421},{39,138,76},Hull,FRotator(Sign*24,0,0));
            }
            Shape({0,0,425},{115,115,24},Lamp | Round);
            break;
        case Foundry: // Shielded induction coil.
            Shape({0,0,133},{206,206,266},Carbon | Round | Solid);
            for (int K=0; K<7; K++)
            {
                Shape({0,0,46.+28*K},{215,215,23},Steel | Round);
                Shape({0,0,35.+28*K},{210,210,9},TrimPaint(Beacon | Round));
            }
            for (int X : {-1,1}) for (int Y : {-1,1})
                Shape({X*74.,Y*74.,134},{29,29,260},Hull);
            for (double Z : {14.,247.})
                Shape({0,0,Z},{236,236,31},Hull | Round);
            Shape({0,0,263},{165,165,9},Lamp | Round);
            Shape({0,0,270},{98,98,28},Steel | Round);
            break;
        case Glacier: // Fractured ice ridge.
            Shape({0,0,65},{313,158,130},Hull | Solid);
            for (int K=-2; K<=2; K++)
            {
                const double H = Random.RandRange(131,274);
                // Keep the two decorative rows inside the retaining rails.
                // Same random height, tint, instance count and solid footprint.
                if(FittedIce)
                {
                    Shape({K*46.,K*3.,H*.44},{62,76,H},Enamel,FRotator(K*2.5,9*K,3*K));
                    Shape({K*46.,-22.,H*.32},{62,54,H*.67},Deck,FRotator(-3*K,6*K,2.5*K));
                    continue;
                }
                Shape({K*55.,K*8.,H*.44},{78,130,H},Enamel,FRotator(K*5,15*K,7*K));
                Shape({K*55.,-48.,H*.32},{72,83,H*.67},Deck,FRotator(K*6,-9*K,6*K));
            }
            break;
        default: // Transit kiosk with backlit vertical station markers.
            Shape({0,0,151},{218,136,302},Steel | Solid);
            Shape({0,0,280},{248,159,52},Carbon);
            Shape({0,0,277},{251,162,9},Lamp);
            for (int Sign : {-1,1})
            {
                Shape({0,Sign*69.,172},{184,9,130},Carbon);
                for (int Row=0; Row<4; Row++)
                    Shape({-18.,Sign*75.,129.+Row*25},{80.+Row*19,5,5},Row ? Beacon : Lamp);
                Shape({Sign*112.,0,174},{9,64,161},Stripe);
                Shape({Sign*118.,0,174},{6,12,134},Lamp);
            }
            Shape({0,0,24},{234,146,41},Deck);
            break;
        }
    }

    void Surface(FVector Center, double Yaw)
    {
        // Paint, expansion joints and exhaust scuffs share cosmetic batches. All
        // dimensions are in centimetres. Layers never affect player collision.
        Frame(Center,Yaw);
        for (int S : {-1,1})
        {
            const double Y=S*846.;
            Shape({0,Y,.35},{1764,18,.12},Panel|Detail);
            Shape({0,Y+S*24.,.44},{1735,4,.14},Steel|Detail);
            for (int J=-1; J<=1; J++)
            {
                Shape({J*617.,Y,.53},{164,31,.12},Steel|Detail);
                for (int K=-1; K<=1; K++)
                    Shape({J*617.+K*44,Y,.67},{16,29,.11},Deck|Detail);
            }
        }
    }

    void Runway()
    {
        Frame(FVector::ZeroVector,0);
        // Four striped approach markers are read from inside the insertion pad.
        for (int Side=0; Side<4; Side++)
        {
            Frame(FVector::ZeroVector,Side*90);
            const int PaintCode=Side==0 ? Stripe : Hull;
            for (int J=0; J<=Side; J++)
                Shape({448,(J-Side*.5)*44,1.47},{85,22,.16},PaintCode|Detail);
            for (int K : {-1,1})
            {
                Shape({683,K*290.,1.47},{429,39,.21},Carbon|Detail);
                for (int J=0; J<11; J++)
                    Shape({497.+J*37,K*290.,1.73},{16,41,.15},PaintCode|Detail,FRotator(0,K*28,0));
            }
        }
        Frame(FVector::ZeroVector,0);
        for (int K : {-1,1})
        for (int I=0; I<18; I++)
        {
            const double Y=K*(94.+I%3*13.);
            Shape({599.+I*128,Y,1.42+I*.008},{109.+(I%4)*11,7.,.15},Panel|Detail,FRotator(0,K*2.,0));
        }
    }

    void Street(FVector Center, double Yaw, bool Through)
    {
        Frame(Center,Yaw);
        Shape({0,0,.85},{1998,817,.20},Panel | Distant);
        for (int S : {-1,1})
        {
            Shape({0,S*249.,1.02},{1940,4,.10},Steel|Detail);
            for (int K=-2; K<=2; K++)
                Shape({K*376.,S*258.,1.18},{197,6,.13},Deck|Detail);
            Shape({714.,S*321.,1.14},{327,34,.11},Carbon|Detail);
            for (int J=-3; J<=3; J++)
                Shape({714.+J*42,S*321.,1.33},{23,29,.11},Steel|Detail);
        }
        for (int S : {-1,1})
        {
            Shape({0,S*367.,1.06},{1790,10,.17},Stripe | Distant);
            for (int L=-2; L<=2; L++)
                Shape({L*358.,S*347.,1.18},{189,4,.12},Hull | Distant);
        }
        for (int L=-2; L<=2; L++)
            Shape({L*353.,0,1.06},{147,8,.15},Enamel | Distant);
        if (!Through) return;
        if(Owner)Kerbs.Add(Kerbworks::EPad::Through,Origin,Facing);
        for (int S : {-1,1})
        {
            Shape({0,S*602.,185},{1174,143,370},Steel|Solid);
            Shape({0,S*524.,197},{1167,18,143},Deck);
            Shape({0,S*513.,224},{1156,7,17},Stripe);
            for (int J=-2; J<=2; J++)
            {
                Shape({J*263.,S*505.,184},{47,26,367},Carbon);
                Shape({J*263.,S*488.,307},{28,11,32},TrimPaint(Beacon));
            }
        }
    }

    void Square(FVector Center)
    {
        Frame(Center,0);
        Rects.Add({Center,FVector(831,831,0),3});
        Shape({0,0,.77},{1640,1640,.13},Panel|Distant);
        for (int I=0; I<4; I++)
        {
            Frame(Center,90*I);
            Shape({766,0,.96},{7,1510,.18},Hull|Distant);
            // Different curb markings distinguish a public square from a through-road.
            for (int J=-3; J<=3; J++)
                Shape({705,J*102.,1.06},{146,43,.17},Hull|Distant);
            Shape({701,598,1.07},{16,200,.14},Stripe|Distant);
            Shape({601,698,1.09},{213,16,.14},Stripe|Distant);
        }
    }

    void Gateway()
    {
        // A pair of beacons always marks the east exit from the insertion pad.
        // Upper silhouettes stay visible above roofs from the perimeter streets.
        Frame({2370,0,0},0);
        const double H=715.+(District%3)*73.;
        for (int S : {-1,1})
        {
            Shape({0,S*737.,H*.5},{171,165,H},Steel|Solid);
            Shape({0,S*737.,77},{190,182,154},Deck);
            Shape({0,S*737.,H-72},{192,202,118},Hull);
            Shape({0,S*737.,H-19},{204,213,24},Stripe);
            Shape({-105,S*896.,H-74},{39,321,29},Steel);
            for (int J=0; J<3; J++)
                Shape({-105,S*947.,H-98.-J*48.},{7,176,50},Stripe|Pennant|Distant);
            for (int K : {-1,1})
            {
                Shape({K*91.,S*737.,H*.51},{15,111,H*.59},Carbon);
                Shape({K*103.,S*737.,H*.51},{11,23,H*.48},TrimPaint(Beacon));
                for (int J=0; J<3; J++)
                    Shape({K*98.,S*(694.+J*39),87},{17,16,64},Stripe,FRotator(0,0,18));
            }
            Shape({0,S*681.,H+92},{152,406,71},Steel,FRotator(0,0,S*29));
            Shape({-86,S*681.,H+92},{12,313,18},Lamp,FRotator(0,0,S*29));
        }
        Shape({241,-737,H-33},{568,127,61},Steel|Distant);
        if (Owner)
        {
            Fixture({431,-737,H-2},174,true);
        }
        for (int K : {-1,1})
        {
            // Leave room for the west flank around the first pressure pad.
            // The gate's smaller marker and its trim move as one assembly.
            const double Post=K==1&&District>=36&&District<40?-1257.:-921.;
            Shape({Post,K*665.,54},{159,156,108},Steel|Solid);
            Shape({Post,K*665.,104},{166,167,13},Hull);
            Shape({Post,K*665.,65},{162,159,14},Stripe);
            if (Owner)
            {
                Fixture({Post,K*665.,111},180,false);
            }
        }
        const double Z=H+231.;
        switch (District)
        {
        case 0: case 6: // Directional cross or a suspended transit ring.
            for (int J=0; J<32; J++)
            {
                const FRotator R(0,0,J*11.25);
                const double Radius=District==0 ? 303. : 392.;
                const FVector P=FVector(0,0,Z)+R.RotateVector({0,0,Radius});
                Shape(P,{117,Radius*.201,46},Carbon|Distant,R);
                if (J%8<6) Shape(P+FVector(-62,0,0),{9,Radius*.196,13},TrimPaint(Beacon|Distant),R);
            }
            if (District==0)
                for (int K : {0,90}) Shape({0,0,Z},{48,45,412},Hull|Distant,FRotator(0,0,K));
            for (int S : {-1,1}) Shape({0,S*445.,Z-55},{95,280,52},Steel|Distant);
            break;
        case 1: case 8: // Lattice freight gantry or elevated twin viaduct.
            for (int K : {-1,1})
            {
                Shape({0,0,Z+K*96},{159,1736,48},Steel|Distant);
                Shape({-82,0,Z+K*96},{8,1667,15},K==1 ? Stripe|Distant : Lamp|Distant);
            }
            for (int J=-5; J<=5; J++)
                Shape({0,J*142.,Z},{74,41,244},Deck|Distant,FRotator(0,0,(J%2?1:-1)*37));
            if (District==8) Shape({0,0,Z+154},{458,1931,66},Hull|Distant);
            else Shape({0,-388,Z+231},{224,354,242},Stripe|Distant);
            break;
        case 2: case 7: // Layered market roof.
            for (int J=0; J<(District==2?2:3); J++)
            {
                const double Width=1980.-J*331.;
                Shape({0,0,Z+J*164.},{457,Width,66},Carbon|Distant);
                Shape({0,0,Z+J*164.-31},{471,Width+20.,11},Lamp|Distant);
                Shape({0,0,Z+J*164.+82},{320,Width-471.,116},Hull|Distant);
            }
            break;
        case 3: case 5: // Tilted vanes point along the route.
            for (int S : {-1,1})
            for (int J=0; J<3; J++)
            {
                const double Y=S*(536.+J*161.);
                const double Height=District==3 ? 393.+J*117. : 657.-J*146.;
                Shape({0,Y,H+Height*.45},{91,108,Height},Deck|Distant,FRotator(0,0,S*16));
                Shape({-54,Y,H+Height*.45},{17,36,Height*.84},J==1 ? Lamp|Distant : Stripe|Distant,FRotator(0,0,S*16));
            }
            break;
        case 10: // Canopy Walk: branching shade screens.
            for (int S : {-1,1})
            for (int J=0; J<4; J++)
            {
                const double Y=S*(267.+J*213.);
                const double Z0=Z+99.*J;
                Shape({0,Y,Z0},{264,381,81},Leaf|Distant,FRotator(0,0,S*24));
                Shape({-97,Y,Z0+45},{98,371,29},Frond|Distant,FRotator(0,0,S*24));
                Shape({0,Y,Z0-129},{59,58,259},Steel|Distant,FRotator(0,0,-S*31));
            }
            break;
        case 11: // Breakwater: angled concrete shields.
            for (int S : {-1,1})
            for (int J=0; J<3; J++)
            {
                Shape({0,S*(496.+J*172),Z+J*105},{352,144,580},Hull|Distant,FRotator(0,0,S*21));
                Shape({-182,S*(496.+J*172),Z+J*105},{13,53,412},Stripe|Distant,FRotator(0,0,S*21));
            }
            break;
        case 12: // Meridian: the clockwork calibration dial.
            for (int J=0; J<24; J++)
            {
                const FRotator R(0,0,J*15.);
                const FVector P=FVector(0,0,Z)+R.RotateVector({0,0,383});
                Shape(P,{84,103,69},Steel|Distant,R);
                Shape(P+FVector(-46,0,0),{14,24,J%6?38.:127.},J%6?Lamp|Distant:Beacon|Distant,R);
            }
            Shape({0,0,Z},{82,51,762},Stripe|Distant,FRotator(0,0,37));
            Shape({0,0,Z},{81,88,81},Lamp|Distant);
            for (int S : {-1,1}) Shape({0,S*471.,Z-46},{126,207,49},Hull|Distant);
            break;
        case 13: // Old Quarter: tiered lintels and a lantern curtain.
            Shape({0,0,Z},{412,1910,148},Bark|Distant);
            for (int J=-5; J<=5; J++)
            {
                const double L=J%2 ? 218. : 133.;
                Shape({0,J*123.,Z-L*.5},{16,16,L},Carbon|Distant);
                Shape({0,J*123.,Z-L},{69,69,92},Lamp|Distant|Round);
            }
            break;
        case 14: // Substation: paired insulators.
            for (int S : {-1,1})
            {
                Shape({0,S*642.,Z+121},{182,182,518},Steel|Distant|Round);
                for (int K=0; K<6; K++)
                {
                    Shape({0,S*642.,Z+K*79},{278,278,41},Hull|Distant|Round);
                    Shape({0,S*642.,Z+K*79+25},{253,253,12},Beacon|Distant|Round);
                }
                Shape({0,S*642.,Z+513},{45,45,251},Carbon|Distant);
                Shape({0,S*642.,Z+652},{86,86,86},Lamp|Distant);
            }
            break;
        case 15: // Glassworks: a suspended diamond truss.
            for (int S : {-1,1})
            {
                Shape({0,S*523.,Z},{139,476,94},Steel|Distant);
                for (int K : {-1,1})
                {
                    Shape({0,S*171.,Z+K*171.},{115,59,503},Carbon|Distant,FRotator(0,0,-S*K*45));
                    Shape({-62,S*171.,Z+K*171.},{14,22,487},TrimPaint(Beacon|Distant),FRotator(0,0,-S*K*45));
                }
            }
            break;
        case 24: case 25: case 26: case 27:
        case 28: case 29: case 30: case 31:
        case 32: case 33: case 34: case 35:
        case 36: case 37: case 38: case 39:
        case 40: case 41: case 42: case 43:
        case 44: case 45: case 46: case 47:
        case 48: case 49: case 50: case 51:
        {
            const int Emblem=District-FluxLegacyDistrictCount;
            Shape({0,0,Z},{146,1541,176},Carbon|Distant);
            Shape({-83,0,Z-72},{21,1510,15},TrimPaint(Beacon|Distant));
            for (int S : {-1,1})
            {
                Shape({0,S*724.,Z+125},{125,106,633},Steel|Distant);
                Shape({0,S*724.,Z+421},{147,135,72},Lamp|Distant);
                for (int J=0; J<3; ++J)
                    Shape({-99,S*634.,Z+52.-42*J},{39,105,19},(Emblem&(1<<J)) ? Lamp|Distant:Hull|Distant);
            }
            if (Owner)
            {
                auto* Title=Part<UTextRenderComponent>();
                Title->SetRelativeLocation(Origin+FVector(-78,0,Z));
                Title->SetRelativeRotation(FRotator(0,180,0));
                Title->SetHorizontalAlignment(EHTA_Center);
                Title->SetVerticalAlignment(EVRTA_TextCenter);
                Title->SetWorldSize(92);
                Title->SetText(FText::FromString(WayfindingTitle(District).ToUpper()));
                Title->RegisterComponent();
            }
            break;
        }
        case 16: case 19: case 23: // Floral filigree, reliquary rays or paired halos.
        {
            const int Sides=District==16 ? 12 : District==19 ? 24 : 40;
            for (int J=0; J<Sides; J++)
            {
                const FRotator R(0,0,360.*J/Sides);
                const FVector Radial=R.RotateVector({0,0,1});
                const FVector Hub(0,0,Z+53);
                const double RayExtent=District==19 ? (J%2 ? 246. : 401.) : (J%2 ? 149. : 92.);
                Shape(Hub+Radial*335.,{108,2160./Sides,53},Steel|Distant,R);
                Shape(Hub+Radial*335.+FVector(-59,0,0),{16,2090./Sides,17},Lamp|Distant,R);
                if (District==23)
                {
                    Shape(Hub+Radial*261.,{49,43,26},Beacon|Distant,R);
                    if (J%5==0) Shape(Hub+Radial*392.,{64,43,246},Hull|Distant,R);
                }
                else
                {
                    Shape(Hub+Radial*(346.+RayExtent*.5),{81,524./Sides,RayExtent},District==16?Frond|Distant:Stripe|Distant,R);
                    Shape(Hub+Radial*(346.+RayExtent),{69,43,49},Beacon|Distant,R);
                }
            }
            for (int S : {-1,1}) Shape({0,S*501.,Z+53},{135,332,76},Carbon|Distant);
            break;
        }
        case 17: case 18: // Rail semaphore and suspended main.
            for (int S : {-1,1})
            {
                Shape({S*117.,0,Z},{97,2020,86},Steel|Distant);
                Shape({S*117.,0,Z+48},{109,2120,28},Hull|Distant);
                if (District==17)
                {
                    Shape({0,S*707.,Z+216},{127,223,453},Carbon|Distant);
                    for (int J=0; J<3; J++)
                        Shape({-78,S*707.,Z+89.+129*J},{96,96,34},(J==1 ? Beacon : Lamp)|Round|Distant,FRotator(90,0,0));
                }
            }
            for (int J=-6; J<=6; J++)
                Shape({0,J*154.,Z-48},{372,74,62},Deck|Distant);
            if (District==18)
            {
                Shape({0,0,Z+81},{196,2083,152},Beacon|Distant);
                for (int J=-4; J<=4; J++) Shape({0,J*219.,Z+77},{296,53,213},Carbon|Distant);
            }
            break;
        case 20: case 21: case 22:
            for (int S : {-1,1})
            {
                Shape({0,S*675.,Z+87},{97,111,716},Steel|Distant);
                if (District==20)
                {
                    for (int J=0; J<3; J++)
                        Shape({-94,S*675.,Z+334},{63,71,793},Enamel|Distant|RotorBlade,FRotator(0,0,J*120.));
                    Shape({-141,S*675.,Z+334},{64,109,112},Lamp|Distant);
                }
                else if (District==21)
                {
                    for (int J=0; J<4; J++)
                    {
                        Shape({0,S*(675.-J*126),Z+J*108},{246,394,76},Hull|Distant);
                        Shape({-126,S*(675.-J*126),Z+J*108},{11,367,19},TrimPaint(Beacon|Distant));
                    }
                }
                else
                {
                    for (int J=0; J<6; J++)
                        Shape({0,S*675.,Z+68.+J*79},{95,464.-J*63,31},J%2?Lamp|Distant:Hull|Distant);
                    if (Owner)
                    {
                        Fixture({0,S*675.,Z+483},177,true);
                    }
                }
            }
            break;
        default: // Paired illuminated spires.
            for (int S : {-1,1})
            {
                const double Height=District==9 ? 1224. : (S>0 ? 520. : 786.);
                Shape({0,S*737.,H+Height*.5},{133,135,Height},Hull|Distant);
                Shape({0,S*737.,H+Height+121},{26,27,260},Steel|Distant);
                Shape({0,S*737.,H+Height+276},{47,47,58},Lamp|Distant);
                for (int K=0; K<6; K++)
                    Shape({0,S*737.,H+Height-74.-K*51},{164,169,16},K%3==0 ? Beacon|Distant : Steel|Distant);
            }
            break;
        }
    }

    void UpperStorey(int Number,double H)
    {
        if ((Number+District)%3==0) return;
        const int Floors=(Number+District)%3;
        for (int J=0; J<Floors; J++)
        {
            const double Z=H+215.+J*280.;
            const double W=952.-J*131.;
            Shape({0,0,Z},{W,945,284},Panel|Distant);
            for (int S : {-1,1})
            {
                Shape({S*W*.5,0,Z},{23,828,131},Carbon|Distant);
                Shape({0,S*479.,Z},{W-99.,27,131},Carbon|Distant);
                for (int K=-2; K<=2; K++)
                {
                    const int PaintCode=(Number+K+J*11)%7==0 ? Mist : Steel;
                    Shape({S*(W*.5+15),K*155.,Z},{9,134,95},PaintCode|Distant);
                    Shape({K*136.,S*499.,Z},{116,16,95},PaintCode|Distant);
                }
            }
            Shape({0,0,Z+137},{W+98.,1067,27},Hull|Distant);
        }
        const double Roof=H+76.+Floors*280.;
        Shape({138,94,Roof+121},{24,24,244},Carbon|Distant);
        Shape({138,94,Roof+271},{38,38,45},Lamp|Distant);
    }

    void Grove(FVector Center,double Yaw)
    {
        // Paired planters leave both side aisles passable. The trunk is a solid;
        // the leaf clusters are deliberately above sight height.
        Frame(Center,Yaw);
        Rects.Add({Center,FVector(846,846,0),3});
        Shape({0,0,.73},{1710,1710,.15},Panel|Distant);
        for (int S : {-1,1})
        {
            const double X=S*335.,Y=S*472.;
            Shape({X,Y,51},{744,341,102},Steel|Solid);
            Shape({X,Y,102},{760,361,17},Hull);
            Shape({X,Y,113},{695,304,11},Bark);
            Shape({X,Y-S*184.,62},{582,12,16},Stripe|Detail);
            const double H=Random.RandRange(507,751);
            Shape({X,Y,H*.5},{94,94,H},Bark|Round|Solid);
            for (int K : {-1,1})
            {
                Shape({X+K*81,Y,H-114},{48,49,274},Bark,FRotator(K*37,0,0));
                Shape({X+K*218,Y,155},{183,226,76},Leaf,FRotator(K*11,2,0));
            }
            if (Climate==Glacier)
            {
                for (int J=0; J<4; J++)
                {
                    const double R=421.-J*86;
                    Shape({X,Y,H-142+J*102},{R,R,137},Leaf,FRotator(0,J*28,0));
                    Shape({X,Y,H-76+J*102},{R+12,R+12,49},Frond,FRotator(0,J*28,0));
                }
            }
            else
            {
                for (int K=0; K<7; K++)
                {
                    const FVector Limb=FRotator(0,K*51.,0).RotateVector({212,0,0});
                    const FVector P=FVector(X,Y,H+Random.RandRange(-104,94))+Limb;
                    Shape(P,{297,269,184},Leaf,FRotator(7*K-14,K*51,7));
                    Shape(P+FVector(0,0,70),{251,238,121},Frond,FRotator(6,K*51-14,13));
                }
                Shape({X,Y,H+148},{358,340,164},Frond,FRotator(0,44,14));
            }
        }
    }

    void Battery(FVector Center,double Yaw)
    {
        Frame(Center,Yaw);
        // Offset switch housings break a long sightline while allowing a diagonal escape.
        for (int S : {-1,1})
        {
            const double X=396.*S, Y=236.*S;
            Shape({X,Y,194},{344,805,388},Steel|Solid);
            Shape({X,Y,35},{365,818,70},Carbon);
            Shape({X,Y,342},{351,810,71},Stripe);
            for (int K : {-1,1})
            {
                for (int J=-3; J<=3; J++)
                    Shape({X+K*182,Y+J*104,193},{26,38,181},Panel);
                Shape({X+K*179,Y,344},{9,629,14},TrimPaint(Beacon));
            }
            for (int J=-1; J<=1; J++)
            {
                Shape({X,Y+J*241,476},{125,125,192},Carbon|Round);
                for (int K=0; K<4; K++)
                    Shape({X,Y+J*241,410.+K*39},{161,161,19},K==3?Lamp|Round:Hull|Round);
            }
        }
    }

    void SideRoom(FVector Center,double Yaw,int Number)
    {
        // Two open corners, opposed benches and a third escape through the central bay.
        GalleryBlocks.Add(Galleria::EShell::Shop,Galleria::EKit::Kiln,Center,Yaw,504.);
        Frame(Center,Yaw);
        Rects.Add({Center,Facing.RotateVector({788,744,0}).GetAbs(),2});
        Shape({0,0,1.27},{1541,1442,.16},Panel|Distant);
        Shape({0,0,531},{1654,1582,54},Steel|Solid);
        Shape({0,0,569},{1699,1592,31},Carbon);
        for (int S : {-1,1})
        {
            MapKind=1;
            Shape({S*758.,S*263.,252},{60,962,504},Hull|Solid);
            Shape({S*758.,-S*481.,433},{60,528,142},Panel|Solid);
            for (int K : {-1,1})
                Shape({K*489.,S*714.,252},{483,60,504},Deck|Solid);
            Shape({0,S*714.,433},{495,60,142},Carbon|Solid);
            Shape({S*787.,S*264.,272},{16,913,52},Stripe);
            Shape({S*792.,-S*475.,393},{21,486,23},Lamp);
            Shape({0,S*749.,378},{462,14,16},Beacon);
            Shape({0,S*767.,475},{1432,86,62},Stripe);
            Shape({S*327.,0,485},{28,982,11},Beacon);
            MapKind=0;
            Shape({S*524.,S*414.,72},{342,227,144},Steel|Solid);
            Shape({S*524.,S*414.,143},{355,226,18},Enamel);
            for (int K=-1; K<=1; K++)
                Shape({S*524.+K*91,S*498.,187},{66,49,85},K?Carbon:Stripe);
            Shape({S*279.,0,1.56},{19,1377,.18},Stripe|Detail);
            // Field workshop. A gantry with twin diagnostic gauges sits
            // behind each existing bench, away from the offset exits.
            Shape({S*715.,S*374.,262},{24,426,203},Carbon|Detail);
            for(int J:{-1,1})
            {
                Shape({S*698.,S*374.+J*95.,262},{129,129,19},Inlay|Round|Detail,FRotator(90,0,0));
                Shape({S*682.,S*374.+J*95.,262},{11,11,80},Lumen|Detail,FRotator(0,0,J*26.));
            }
            Shape({S*565.,S*429.,414},{326,232,38},Steel|Detail);
            Shape({S*565.,S*429.,391},{225,71,17},Lumen|Detail);
            Shape({S*565.,S*429.,472},{37,37,87},Inlay|Detail);
        }
        for (int J=-2; J<=2; J++)
        {
            Shape({J*307.,0,652},{255,1388,92},Deck|Distant,FRotator(28,0,0));
            Shape({J*307.+103,0,651},{22,1358,137},Hull|Distant);
        }
        if (Owner)
        {
            Accent({0,0,353},FLinearColor(.38f,.86f,1));
            for (int S : {-1,1})
            {
                auto* Sign=Part<UTextRenderComponent>();
                Sign->SetRelativeLocation(Center+Facing.RotateVector({S*807.,S*280.,365}));
                Sign->SetRelativeRotation(FRotator(0,Yaw+(S>0?0:180),0));
                Sign->SetHorizontalAlignment(EHTA_Center);
                Sign->SetVerticalAlignment(EVRTA_TextCenter);
                Sign->SetWorldSize(65);
                Sign->SetText(FText::FromString(FString::Printf(TEXT("REPAIR  /  %02d"),Number+1)));
                Sign->RegisterComponent();
            }
        }
    }

    void Infrastructure(FVector Center,double Yaw,char Site)
    {
        Frame(Center,Yaw);
        const bool Rails=Site=='I';
        if (Rails)
        {
            // A split tram siding. Waist-high wheels flank a shootable corridor.
            for (int K : {-1,1})
            {
                const double X=K*349.;
                const double Y=K*468.;
                for (int J=-4; J<=4; J++)
                    Shape({J*202.,Y,.84},{55,389,.17},Steel|Detail);
                for (int P : {-1,1})
                    Shape({0,Y+P*129.,1.06},{1932,24,.31},Hull|Distant);
                Shape({X,Y,97},{817,352,194},Deck|Solid);
                Shape({X,Y,206},{842,374,39},Hull);
                Shape({X,Y,145},{834,371,39},Stripe);
                for (int P : {-1,1})
                {
                    Shape({X+P*382.,Y,206},{76,357,191},Steel);
                    Shape({X+P*428.,Y,185},{17,212,22},Lamp);
                    for (int J : {-1,1})
                        Shape({X+P*249.,Y+J*181.,54},{116,116,39},Carbon|Round|Detail,FRotator(0,0,90));
                }
                for (int J=-2; J<=2; J++)
                    Shape({X+J*117.,Y,243},{87,312,46},Steel|Detail);
            }
            return;
        }
        if (Site=='R')
        {
            // Broken masonry alcoves with two offset flank approaches.
            for (int K : {-1,1})
            {
                for (int J=0; J<4; J++)
                {
                    const double H=107.+(3-J)*(K>0 ? 138. : 104.);
                    const double X=K*(591.-J*217.);
                    Shape({X,K*495.,H*.5},{217,246,H},Hull|Solid);
                    Shape({X,K*495.,H+14},{224,253,31},Steel);
                    Shape({X,K*495.,H-28},{221,250,16},Stripe);
                    for (int P=1; P*86.<H-42; P++)
                        Shape({X,K*495.,P*86.},{220,250,8},Deck|Detail);
                }
                Shape({K*591.,K*227.,146},{217,290,292},Hull|Solid);
                Shape({K*591.,K*227.,287},{236,304,35},Deck);
            }
            return;
        }
        if (Site=='Q')
        {
            // Arcades carry illuminated water mains over an open crossing.
            for (int K : {-1,1})
            {
                for (int J : {-1,1})
                {
                    Shape({J*547.,K*482.,359},{208,212,718},Hull|Solid);
                    Shape({J*547.,K*482.,76},{216,223,151},Deck);
                    Shape({J*547.,K*482.,177},{214,222,27},Steel);
                    Shape({J*547.,K*368.,362},{39,18,281},Beacon);
                    Shape({J*336.,K*482.,575},{116,213,521},Hull,FRotator(39*J,0,0));
                }
                Shape({0,K*482.,751},{1900,265,128},Steel|Solid);
                Shape({0,K*482.,863},{1892,214,101},Beacon|Distant);
                for (int J=-3; J<=3; J++)
                    Shape({J*278.,K*482.,860},{48,267,134},Carbon|Distant);
            }
            return;
        }
        if (Site=='F')
        {
            Shape({0,0,437},{184,184,874},Steel|Solid);
            Shape({0,0,796},{232,184,183},Hull);
            Shape({0,0,106},{203,209,211},Deck);
            Shape({0,0,215},{199,203,29},Stripe);
            // Blades rotate around the local shaft in the animation pass.
            for (int J=0; J<3; J++)
            {
                const FRotator R(0,0,J*120.);
                Shape({123,0,796},{45,74,993},Enamel|RotorBlade|Distant,R);
            }
            Shape({157,0,796},{35,96,96},Beacon);
            return;
        }
        for (int K : {-1,1})
        {
            const double X=K*366., Y=K*463.;
            Shape({X,Y,135},{324,319,270},Deck|Solid);
            Shape({X,Y,64},{332,327,46},Stripe);
            Shape({X,Y,276},{336,329,25},Steel);
            Shape({X,Y,213},{330,325,15},Site=='D' ? Beacon : Lamp);
            if (Owner)
            {
                Fixture({X,Y,289},Yaw+(K>0 ? 180 : 0),Site=='D');
            }
        }
    }

    void Facade(double H,int Style)
    {
        // The shell below the eaves retains the original line tests. Only
        // shallow cladding hugs its faces. All overhangs clear door heights.
        const int Skin=Style==0||Style==4?Bark:Style==6?Leaf:Steel;
        for(int S:{-1,1})
        {
            Shape({S*1764.,0,H-42.},{47,3362,82},Skin|Distant);
            Shape({0,S*1764.,H-42.},{3362,47,82},Skin|Distant);
            for(int K:{-1,1})
            {
                const double Y=K*(Style%2?1210.:971.);
                Shape({S*1756.,Y,H*.45},{26,614,H*.73},Skin|Distant);
                for(int J=-1;J<=1;++J)
                {
                    const double Z=H*.37+J*61.;
                    Shape({S*1775.,Y,Z},{15,539,34},J==0?Inlay|Distant:Hull|Distant);
                }
                Shape({S*1776.,K*1576.,H*.49},{66,138,H*.97},Skin|Distant);
                Shape({S*1813.,K*1576.,H*.58},{11,39,H*.68},Inlay|Distant);
                Shape({K*1419.,S*1758.,H*.5},{366,28,H*.81},Skin|Distant);
                Shape({K*1419.,S*1775.,H*.45},{267,16,58},Inlay|Distant);
                Shape({K*1421.,S*1779.,H*.68},{217,21,14},Lumen|Distant);
            }
            if(Style==0||Style==4)
            {
                const double W=Style==0?1394.:1144.;
                for(int J:{-1,1})
                    Shape({S*1798.,J*W*.251,H+61.},{384,W*.53,55},Skin|Distant,FRotator(0,0,J*19.));
                Shape({S*1798.,0,H+171.},{397,101,47},Inlay|Distant);
            }
            else if(Style==1||Style==5)
            {
                for(int K:{-1,1})
                {
                    Shape({S*1746.,K*419.,H*.5},{104,104,H},Inlay|Round|Distant);
                    Shape({S*1746.,K*419.,H-59.},{123,123,42},Steel|Round|Distant);
                }
            }
            else if(Style==3||Style==7)
            {
                for(int J=-2;J<=2;++J)
                    Shape({S*1790.,J*178.,H+64.-J*J*16.},{268,104,138},J==0?Lumen|Distant:Inlay|Distant,FRotator(0,0,J*21.));
            }
            else
            {
                for(int K:{-1,1})
                    Shape({S*1780.,K*557.,H-39.},{225,378,62},Inlay|Distant,FRotator(0,0,-K*24.));
            }
        }
    }

    // Each important roof has an identifiable profile when approached
    // from another district block. These ornaments never enter the nav feed.
    void SkylineMark(int Style)
    {
        // Link the towers to their surrounding roofs. A deep base and
        // service fins distinguish the silhouettes from the street level.
        if(Style==0||Style==3||Style==7)
        {
            const bool Disc=Style!=0;
            for(int J=0;J<2;++J)
            {
                const double Width=(Style==0?2641.:2784.)-J*339.;
                Shape({0,0,46.+J*74.},{Width,Width,91},J==0?(Disc?Steel|Round|Distant:Steel|Distant):(Disc?Inlay|Round|Distant:Inlay|Distant));
            }
            for(int J=0;J<8;++J)
            {
                const double A=J*.7853981634;
                Shape({991.*FMath::Cos(A),991.*FMath::Sin(A),198.},{Style==0?456.:775.,107,125},
                    Style==0?Bark|Distant:Hull|Distant,FRotator(-21.,J*45.,0));
            }
        }
        else if(Style==1||Style==2||Style==5)
        {
            Shape({0,0,58.},{2764,1610,118},Steel|Distant);
            Shape({0,0,126.},{2564,1410,41},Inlay|Distant);
            for(int K:{-1,1})
            {
                Shape({K*774.,0,273.},{802,802,269},Hull|Round|Distant);
                for(int J=-3;J<=3;++J)
                    Shape({J*317.,K*779.,127.},{231,168,69},Carbon|Distant);
            }
        }
        else
        {
            for(int S:{-1,1})
            {
                Shape({S*1484.,0,239.},{42,2925,387},Style==6?Leaf|Distant:Bark|Distant);
                for(int J=-3;J<=3;++J)
                    Shape({S*1516.,J*426.,233.},{65,145,327},Inlay|Distant);
            }
        }
        if (Style==0)
        {
            // Bell finial and swept corners on three tiered eaves.
            for(int J=0;J<3;++J)
            {
                const double Edge=990.-224.5*J,Height=271.+246.*J;
                for(int S:{-1,1})for(int K:{-1,1})
                {
                    Shape({S*Edge,K*Edge,Height+87.},{413,86,59},Inlay|Distant,
                        FRotator(28,S>0?K*45.:180.-K*45.,0));
                    Shape({S*Edge,K*Edge,Height-73.},{76,76,131},Lamp|Round|Distant);
                }
            }
            Shape({0,0,915},{71,71,432},Steel|Round|Distant);
            for(int J=0;J<4;++J)
                Shape({0,0,813.+J*72.},{341.-74*J,341.-74*J,36},Inlay|Round|Distant);
        }
        else if(Style==1)
        {
            // Three raised pressure lines and a vertical intake skeleton.
            for(int J=-1;J<=1;++J)
            {
                const double H=1038.-J*118.;
                for(int S:{-1,1})
                {
                    Shape({S*774.,J*149.,(H+622.)*.5},{107,107,H-622.},Steel|Round|Distant);
                    Shape({S*774.,J*149.,H},{151,151,144},Inlay|Round|Distant);
                }
                Shape({0,J*149.,H},{112,112,1518},Hull|Round|Distant,FRotator(90,0,0));
                for(int S:{-1,1}) Shape({S*375.,J*149.,H},{133,133,61},Lumen|Round|Distant,FRotator(90,0,0));
            }
        }
        else if(Style==2)
        {
            // A counterweighted lattice boom and diagonal tension cables.
            Shape({483.,0,1281},{3567,106,66},Steel|Distant);
            for(int J=-3;J<=6;++J)
                Shape({J*327.,0,1176},{61,127,335},Hull|Distant,FRotator(J%2?42.:-42.,0,0));
            Shape({0,0,1463},{95,95,446},Inlay|Distant);
            for(int S:{-1,1})
            {
                Shape({S*553.,0,1479.},{1180,31,31},Carbon|Distant,FRotator(-S*19.,0,0));
                Shape({S*120.,S*233.,555.},{52,55,1153},Inlay|Distant,FRotator(0,0,S*18.));
            }
        }
        else if(Style==3)
        {
            // Two wound ascending contours follow the offset fins.
            for (int J=0;J<14;++J)
            {
                const double A=J*13.*.01745329252;
                for(int S:{-1,1})
                    Shape({S*819.*FMath::Cos(A),S*819.*FMath::Sin(A),43.+J*84.},{65,263,76},
                        J%3?Inlay|Distant:Lumen|Distant,FRotator(0,J*13.,0));
            }
            Shape({0,0,1198},{493,493,81},Steel|Round|Distant);
            Shape({0,0,1256},{357,357,41},Lumen|Round|Distant);
        }
        else if(Style==4)
        {
            // Barrel-vault reading lights above the stacks.
            for (int K=-2;K<=2;++K) for(int J=-3;J<=3;++J)
            {
                const double A=J*.402;
                Shape({K*581.,922.*FMath::Sin(A),331.+615.*FMath::Cos(A)},{101,359,73},
                    J?Inlay|Distant:Lumen|Distant,FRotator(0,0,J*18.));
            }
        }
        else if(Style==5)
        {
            // Twin heat exchangers, vent halos and a guarded service bridge.
            Shape({0,0,592},{1558,424,74},Steel|Distant);
            for(int S:{-1,1})
            {
                Shape({0,S*201.,739},{1390,27,23},Inlay|Distant);
                for(int J=-2;J<=2;++J)
                    Shape({J*247.,S*201.,671},{21,21,155},Steel|Distant);
                for(int J=0;J<8;++J)
                {
                    const double A=J*.7853981634;
                    Shape({S*774.+209.*FMath::Cos(A),209.*FMath::Sin(A),1042.},{57,76,429},Hull|Distant,FRotator(-12,J*45.,0));
                }
                Shape({S*774.,0,1177.},{394,394,27},Lamp|Round|Distant);
            }
        }
        else if(Style==6)
        {
            // Layered fan branches above the nursery canopy.
            for(int S:{-1,1})
            {
                Shape({S*728.,0,612},{174,174,567},Bark|Round|Distant);
                for(int J=0;J<10;++J)
                {
                    const double A=J*.628318530718;
                    Shape({S*728.+377.*FMath::Cos(A),377.*FMath::Sin(A),817.+J%2*96.},{811,161,68},
                        J%2?Leaf|Distant:Frond|Distant,FRotator(J%2?19.:-13.,J*36.,12));
                }
                Shape({S*728.,0,1024},{264,264,355},Inlay|Round|Distant);
                Shape({S*728.,0,1216},{166,166,53},Lumen|Round|Distant);
            }
        }
        else
        {
            // Cantilevered aerials and radial receiver banks.
            for(int S:{-1,1})
            {
                Shape({S*585.,0,532},{1049,84,83},Inlay|Distant,FRotator(S*23.,0,0));
                Shape({S*1062.,0,863},{73,73,352},Hull|Distant);
                for(int J=-3;J<=3;++J)
                    Shape({S*1062.+S*J*121.,0,1054.+S*J*59.+J*J*11.},{131,854.-J*J*61,50},
                        J==0?Lumen|Distant:Enamel|Distant,FRotator((S*J)*8.+27.,0,0));
                Shape({S*994.,0,1254},{25,25,393},Steel|Distant,FRotator(20,0,0));
            }
        }
    }

    // The placement list belongs to this layout. The importer batches one
    // kit by finish, regardless of the number of copies in the district.
    TArray<FTransform> Dressing;
    void DisplayKit(FVector P,double Yaw=0.,double Scale=1.)
    {
        Dressing.Emplace(Facing*FRotator(0,Yaw,0).Quaternion(),Origin+Facing.RotateVector(P),FVector(Scale));
    }

    void Gallery(FVector Center,double Yaw,double H,int Style,int Lot)
    {
        Frame(Center,Yaw);
        const int Surface=Style==0||Style==4?Bark:Style==6?Leaf:Steel;
        const bool Alternate=(Lot%3)==1;
        // Interior faces of the two end walls. Nothing projects into a
        // door or the moving window. Existing lintels stay authoritative.
        for (int S:{-1,1})
        {
            Shape({S*1682.,0,412},{26,535,90},Carbon|Detail);
            Shape({S*1666.,0,372},{9,516,8},Lumen|Detail);
            Shape({S*1669.,0,414},{8,195,29},Inlay|Detail);
            for (int K:{-1,1})
            {
                Shape({S*1681.,K*966.,60},{29,1398,116},Surface|Detail);
                Shape({S*1667.,K*966.,110},{6,1396,9},Inlay|Detail);
                Shape({S*1682.,K*294.,232},{28,52,462},Steel|Detail);
                Shape({S*1665.,K*293.,248},{8,19,156},Lumen|Detail);
                // Deep upper recess, cladding ribs and a backlit edge.
                Shape({S*1686.,K*977.,H-79.},{22,1247,156},Surface|Detail);
                for(int J=0;J<4;++J)
                {
                    const double Y=K*(495.+J*292.);
                    Shape({S*1669.,Y,H-72.},{35,41,139},Inlay|Detail,FRotator(0,0,23.*K));
                }
                Shape({S*1667.,K*976.,H-154.},{28,1229,7},Lumen|Detail);
                // Side approach trim is on the room-facing side of the wall.
                Shape({K*888.,S*1686.,H-62.},{472,21,117},Surface|Detail);
                Shape({K*888.,S*1672.,348},{447,15,11},Lumen|Detail);
                Shape({K*1386.,S*1683.,93},{523,28,176},Surface|Detail);
                Shape({K*1386.,S*1666.,169},{526,9,17},Inlay|Detail);
                // A mechanical lift indicator travels exactly with this blind.
                // The marker uses a non-steel tint, so it is visual only.
                Shape({K*537.,S*1684.,226},{53,28,286},Carbon|Detail);
                Shape({K*537.,S*1665.,226},{9,13,255},Inlay|Detail);
                Shape({K*537.,S*1650.,125},{48,15,26},Lumen|Detail|(S>0?BlindA:BlindB));
                Shape({K*1602.,S*1596.,H*.51},{14,69,H*.83},Inlay|Detail);
                Shape({K*833.,S*238.,1.70},{1607,8,.26},Inlay|Detail);
                Shape({K*900.,S*1444.,1.82},{364,46,.25},Surface|Detail);
            }
            // Slow lights on a pair of overhead return tracks respond to
            // nearby world impacts. Stay well above silhouettes and windows.
            Shape({0,S*1351.,H-48.},{3130,67,95},Surface|Detail);
            Shape({0,S*1351.,H-96.},{2800,12,6},Inlay|Detail);
            for (int J=-1;J<=1;++J)
                Shape({J*843.,S*1351.,H-101.},{228,37,12},Lumen|Detail|Shuttle);
        }
        for(int S:{-1,1})for(int K:{-1,1})
        {
            const double X=S*612.;
            if(Style==0||Style==4)
            {
                for(int J=0;J<4;++J)
                    Shape({X+S*128.*J,K*193.,1.94},{53,53,.22},Inlay|Detail,FRotator(0,45,0));
            }
            else if(Style==2||Style==5)
            {
                for(int J=-2;J<=2;++J)
                    Shape({X+J*121.,K*189.,1.93},{36,83,.21},Inlay|Detail,FRotator(0,-S*K*28.,0));
            }
            else
            {
                Shape({X,K*176.,1.96},{541,17,.23},Inlay|Detail);
                Shape({S*303.,K*137.,1.96},{119,17,.23},Inlay|Detail,FRotator(0,S*K*38.,0));
            }
        }
        // The overhead centre has a different silhouette in every building.
        if (Style==0)
        {
            // Lantern arcade. Lacquered awnings, ribbed lamp shades and wares.
            for(int J=-2;J<=2;++J)
            {
                const double X=J*637.,Drop=J%2?99.:67.;
                Shape({X,0,H-19.},{69,3378,36},Bark|Detail);
                for(int K:{-1,1})
                {
                    const double Y=K*(J%2?339.:462.);
                    Shape({X,Y,H-Drop*.5},{9,9,Drop},Steel|Detail);
                    Shape({X,Y,H-Drop-47.},{91,91,96},Lumen|Round|Detail);
                    for(int N:{-1,1})
                        Shape({X,Y,H-Drop-47.+N*42.},{105,105,19},Bark|Round|Detail);
                    Shape({X,Y,H-Drop-115.},{9,9,43},Inlay|Detail);
                }
            }
            for(int S:{-1,1})for(int K:{-1,1})
            {
                const double X=S*666.,Y=K*835.;
                DisplayKit({X,Y,121.5},K<0?180.:0.);
                for(int J=-2;J<=2;++J)
                {
                    Shape({X+J*139.,Y-K*288.,357.},{137,18,76},J%2?Inlay|Detail:Enamel|Detail);
                    Shape({X+J*119.,Y-K*251.,62.},{83,9,73},J%2?Inlay|Detail:Hull|Detail);
                }
            }
        }
        else if (Style==1)
        {
            // Hydraulic plant. Twin pressure pipes and pump inspection panels.
            for(int S:{-1,1})
            {
                Shape({0,S*347.,H-54.},{93,93,3392},Inlay|Round|Detail,FRotator(90,0,0));
                for(int J=-3;J<=3;++J)
                    Shape({J*466.,S*347.,H-54.},{115,115,47},Steel|Round|Detail,FRotator(90,0,0));
                for(int K:{-1,1})
                {
                    const double X=S*415.,Y=K*(S==K?1011.:647.);
                    DisplayKit({X,Y-K*228.,205.},K>0?0.:180.);
                    // Face the second large side into the maintenance ring.
                    for(int J=-2;J<=2;++J)
                        Shape({X+S*182.,Y+J*63.,196.},{17,23,J%2?140.:223.},J?Carbon|Detail:Lumen|Detail);
                    Shape({S*1375.,K*620.,61.},{309,628,16},Inlay|Detail);
                }
            }
            for(int J=-2;J<=2;++J)
                Shape({J*662.,0,H-122.},{51,872,11},Lumen|Detail);
        }
        else if (Style==2)
        {
            // Leave visible air fore and aft so the hull reads from the aisles.
            DisplayKit({0,0,H-249.},Alternate?180.:0.,.6);
            for(int S:{-1,1})for(int K:{-1,1})
            {
                Shape({S*634.,K*214.,H-81.},{14,14,162},Inlay|Detail);
                Shape({S*634.,K*214.,H-153.},{36,36,51},Stripe|Detail);
                Shape({S*555.,K*1003.,58.},{361,688,67},Carbon|Detail);
                for(int J=-2;J<=2;++J)
                    Shape({S*555.,K*1003.+J*118.,81.},{366,35,69},Inlay|Detail,FRotator(0,0,22));
                Shape({S*1368.,K*790.,368},{91,24,230},Carbon|Detail);
                Shape({S*1368.,K*775.,370},{29,11,166},Lumen|Detail);
            }
        }
        else if (Style==3)
        {
            // Helix. A suspended model passes through three scanner collars.
            DisplayKit({0,0,H-92.});
            for(int J=-1;J<=1;++J)
            {
                const double X=J*834.;
                for(int I=0;I<16;++I)
                {
                    const double A=I*.392699081698724;
                    Shape({X,127.*FMath::Sin(A),H-100.+101.*FMath::Cos(A)},{29,52,15},
                        I%4?Enamel|Detail:Lumen|Detail,FRotator(0,0,22.5*I));
                }
            }
            for(int S:{-1,1})for(int K:{-1,1})
            {
                const bool Wide=S==K;
                const double X=S*(Wide?982.:464.),Y=K*(Wide?465.:1001.);
                for(int J=-3;J<=3;++J)
                {
                    const double P=J*118.,D=J%3?62.:93.;
                    Shape({X+(Wide?P:S*69.),Y+(Wide?K*69.:P),98.},{Wide?87.:13.,Wide?13.:87.,109.},
                        J%2?Inlay|Detail:Steel|Detail);
                    Shape({X+(Wide?P:S*69.),Y+(Wide?K*69.:P),257.},{Wide?29.:14.,Wide?14.:29.,J%2?80.:33.},
                        J==0?Lumen|Detail:Carbon|Detail);
                    Shape({X+(Wide?P:-S*67.),Y+(Wide?-K*67.:P),112},{Wide?85.:12.,Wide?12.:85.,D},J%2?Steel|Detail:Inlay|Detail);
                    Shape({X+(Wide?P:-S*69.),Y+(Wide?-K*69.:P),273},{Wide?86.:14.,Wide?14.:86.,41},Carbon|Detail);
                }
            }
        }
        else if(Style==4)
        {
            // Brass coffer ribs frame the archive and its reading aisle.
            for(int J=-2;J<=2;++J)
            {
                const double X=J*643.;
                Shape({X,0,H-34.},{76,3378,66},Bark|Detail);
                Shape({X,0,H-65.},{43,2693,11},Inlay|Detail);
                Shape({X,0,H-98.},{232,232,66},Steel|Round|Detail);
                Shape({X,0,H-133.},{172,172,15},Lumen|Round|Detail);
                for(int S:{-1,1})Shape({X,S*1339.,H-103.},{66,548,61},Bark|Detail,FRotator(0,0,S*23.));
            }
            for(int S:{-1,1})for(int K:{-1,1})for(int J=0;J<2;++J)
            {
                const double X=S*(433.+J*909.),Y=K*(J?741.:967.);
                if(J||K!=S)
                {
                    for(int Side:{-1,1})DisplayKit({X+Side*92.,Y,0},Side<0?0.:180.);
                    Shape({X,Y-K*388.,276},{169,11,79},Inlay|Detail);
                    for(int L=-1;L<=1;++L)Shape({X+L*43.,Y-K*398.,278},{19,12,47},Bark|Detail);
                }
                else for(int L=-2;L<=2;++L)
                    Shape({X-S*94.,Y+L*138.,68},{11,114,48},Inlay|Detail);
            }
        }
        else if(Style==5)
        {
            // Forging hoods. Visible coils sit above the shielded platen.
            for(int S:{-1,1})for(int K:{-1,1})
            {
                const double X=S*806.,Y=K*(S==K?1066.:665.);
                DisplayKit({X,Y,H-244.});
                Shape({X,Y-K*166.,62},{732,9,56},Carbon|Detail);
                for(int J=-3;J<=3;++J)
                {
                    Shape({X+J*88.,Y-K*174.,62},{34,13,51},Inlay|Detail,FRotator(S*21,0,0));
                    Shape({X+J*88.,Y-K*127.,H-83.},{29,17,86},J%2?Lumen|Detail:Inlay|Detail);
                }
                Shape({X,Y-K*142.,H-29.},{912,63,37},Hull|Detail);
                Shape({X,Y-K*152.,H-151.},{912,63,37},Hull|Detail);
            }
            for(int S:{-1,1})
            {
                Shape({0,S*238.,H-45.},{3356,78,84},Steel|Detail);
                for(int J=-4;J<=4;++J)Shape({J*365.,S*238.,H-93.},{241,38,14},Lumen|Detail);
            }
        }
        else if(Style==6)
        {
            // Layered foliage replaces the two rectangular crown proxies.
            for(int S:{-1,1})for(int K:{-1,1})
            {
                const double X=S*638.,Y=K*790.;
                DisplayKit({X,Y,308.},Lot*11.+S*39.+K*21.);
                for(int N:{-1,1})
                {
                    Shape({X+N*91.,Y,271.},{39,43,167},Bark|Detail,FRotator(N*35.,0,0));
                    Shape({X,Y+N*80.,270.},{32,33,143},Bark|Detail,FRotator(0,0,N*41.));
                    Shape({X+N*105.,Y-K*104.,296.},{7,7,55},Leaf|Detail);
                    Shape({X+N*105.,Y-K*104.,246.},{21,21,55},Lumen|Round|Detail);
                }
                for(int J=-2;J<=2;++J)
                {
                    Shape({X+J*107.,Y-K*295.,57.},{88,16,73},J%2?Leaf|Detail:Inlay|Detail);
                    Shape({X+J*107.,Y-K*296.,90.},{55,18,8},Lumen|Detail);
                }
            }
            for(int J=-3;J<=3;++J)
            {
                Shape({J*478.,0,H-39.},{356,1976,31},Leaf|Detail,FRotator(0,0,J%2?4.:-4.));
                Shape({J*478.,0,H-66.},{89,1888,25},Lumen|Detail);
                Shape({J*478.,0,H-89.},{41,2099,24},Steel|Detail);
            }
        }
        else
        {
            // Armoured communications boards and a suspended radar array.
            for(int S:{-1,1})for(int K:{-1,1})
            {
                const double X=S*581.,Y=K*1027.;
                DisplayKit({X+S*115.,Y,179},S<0?0.:180.);
                for(int J=-2;J<=2;++J)
                {
                    Shape({S*1330.+J*67.,K*389.,126},{34,15,88},J%2?Carbon|Detail:Inlay|Detail);
                    Shape({X+J*41.,Y-K*364.,218},{19,12,J%2?86.:144.},J==0?Lumen|Detail:Inlay|Detail);
                }
                Shape({X,Y,423},{106,289,126},Steel|Detail);
            }
            Shape({0,0,H-32.},{1126,1126,61},Steel|Round|Detail);
            Shape({0,0,H-68.},{991,991,16},Inlay|Round|Detail);
            Shape({0,0,H-87.},{932,932,29},Carbon|Round|Detail);
            for(int J=0;J<24;++J)
            {
                const double A=J*.26179938779915;
                Shape({396.*FMath::Cos(A),396.*FMath::Sin(A),H-106.},{J%3?38.:94.,24,11},Lumen|Detail,FRotator(0,J*15.,0));
            }
            Shape({0,0,H-112.},{181,181,32},Lumen|Round|Detail);
        }
    }

    // Small rooms retain their walkable footprint and lateral sight lines.
    // Dark bezels keep the wall displays legible next to an exterior view.
    void Workroom(double H,bool Office,bool Clinic,int Number)
    {
        const int Skin=Clinic?Enamel:Office?Hull:Inlay;
        for(int S:{-1,1})
        {
            Shape({S*617.,0,349},{14,427,84},Carbon|Detail);
            Shape({S*608.,0,337},{8,237,11},Lumen|Detail);
            Shape({0,S*538.,H-63.},{866,18,95},Skin|Detail);
            for(int J=-1;J<=1;++J)
                Shape({J*204.,S*523.,H-62.},{130,13,18},J==0?Lumen|Detail:Steel|Detail);
        }
        // Cabinet ID, ventilation slots and protected foot rail.
        Shape({421,386,31},{315,22,48},Carbon|Detail);
        for(int J=0;J<3;++J)
        {
            Shape({318.+J*99,379,152},{57,9,17},J==Number%3?Lumen|Detail:Inlay|Detail);
            Shape({318.+J*99,377,65},{52,9,22},Steel|Detail);
        }
        if (Clinic)
        {
            // Ceiling medical boom and a wall defibrillator.
            Shape({-273,-348,H-49.},{24,24,101},Steel|Detail);
            Shape({-273,-348,H-109.},{307,78,53},Enamel|Detail);
            Shape({-273,-348,H-138.},{232,49,9},Lumen|Detail);
            // The Haven instrument occupies this same face. Keep the old
            // cross for ClassicBuildings only. Furniture and collision stay put.
            if(!ShowTradePlates)
            {
                Shape({-608,394,196},{31,192,184},Skin|Detail);
                Shape({-588,394,196},{12,143,43},Inlay|Detail);
                Shape({-587,394,196},{12,43,143},Inlay|Detail);
            }
        }
        else if(Office)
        {
            // Two signal columns and a centre line hanging over the desks.
            if(!ShowTradePlates)
            {
                Shape({-612,409,218},{21,261,220},Carbon|Detail);
                for(int J=0;J<5;++J)
                    Shape({-599,409,154.+J*34.},{9,76.+(J*53+Number*31)%143,11},J==2?Lumen|Detail:Hull|Detail);
            }
            Shape({0,0,H-21.},{1240,32,42},Steel|Detail);
            for(int S:{-1,1})Shape({S*274.,0,H-44.},{463,12,8},Lumen|Detail);
        }
        else
        {
            // Store room rails and tie-down straps on the existing cargo.
            for(int S:{-1,1})
            {
                Shape({S*317.,0,H-49.},{63,1088,78},Skin|Detail);
                Shape({S*317.,0,H-91.},{27,1079,16},Carbon|Detail);
                Shape({-286.+S*111.,-376,64},{19,16,96},Inlay|Detail);
            }
            Shape({-286,-366,61},{127,15,25},Steel|Detail);
        }
    }

    void Furnish(FVector Center,double Yaw,double H,int Style)
    {
        Frame(Center,Yaw);
        for (int S : {-1,1})
        for (int K : {-1,1})
        {
            if (Style==0) // Two ring lanes around island stalls with alternating awnings.
            {
                const double X=S*666., Y=K*835.;
                Shape({X,Y,58},{624,487,116},Bark|Solid);
                Shape({X,Y,112},{646,509,19},Enamel);
                Shape({X,Y,377},{754,573,27},Carbon);
                for (int J : {-1,1})
                {
                    Shape({X+J*271.,Y,237},{29,29,259},Bark);
                    Shape({X+J*329.,Y,334},{52,52,96},Lamp|Round);
                }
                for (int J=-2; J<=2; ++J)
                    Shape({X+J*139.,Y,395},{137,601,22},J%2 ? Stripe : Hull);
            }
            else if (Style==1) // Pump banks break axial sight, clear outer service ring.
            {
                const double X=S*415., Y=K*(S==K ? 1011. : 647.);
                Shape({X,Y,201},{348,447,402},Steel|Solid);
                for (int J=0; J<4; ++J)
                    Shape({X,Y,75.+78*J},{357,455,34},Hull);
                Shape({X,Y,425},{273,273,63},Stripe|Round);
                Shape({X,Y,(H+449)*.5},{106,106,H-449},Lumen|Round|Detail);
                Shape({S*1375.,K*620.,55},{289,613,110},Deck|Solid);
                Shape({S*1375.,K*620.,112},{302,624,13},Enamel);
            }
            else if (Style==2) // A suspended hull, running room along both sides.
            {
                Shape({S*555.,K*1003.,65},{356,684,130},Deck|Solid);
                Shape({S*555.,K*1003.,122},{373,696,25},Stripe);
                Shape({S*1368.,K*877.,H*.5},{203,167,H},Hull|Solid);
                Shape({S*1368.,K*877.,176},{214,176,47},Steel);
                if (K>0) Shape({S*1368.,0,H-76},{187,3131,75},Steel);
                Shape({S*656.,K*877.,H-119},{1540,86,84},Stripe);
                Shape({S*449.,K*756.,H-172},{24,24,163},Carbon);
            }
            else if (Style==3) // Clockwise baffles force a turn at each flank door.
            {
                const double X=S*(S==K ? 982. : 464.), Y=K*(S==K ? 465. : 1001.);
                const double A=S==K ? 890. : 129., B=S==K ? 129. : 890.;
                Shape({X,Y,160},{A,B,320},Hull|Solid);
                Shape({X,Y,203},{A+10,B+10,46},Carbon);
                Shape({X,Y,204},{A+17,B+17,11},Beacon);
                Shape({X,Y,320},{A+22,B+22,25},Stripe);
            }
            else if (Style==4) // Long shelves and low card catalogues.
            {
                for (int J=0; J<2; ++J)
                {
                    const double X=S*(433.+J*909.),Y=K*(J?741.:967.);
                    const double Height=J==0 && K==S ? 114. : 342.;
                    Shape({X,Y,Height*.5},{182,759,Height},Bark|Solid);
                    for (int L=0; L<Height/68.; ++L)
                        Shape({X,Y,28.+L*68},{195,776,12},Steel|Detail);
                    Shape({X,Y,Height+8},{201,787,18},Enamel);
                    Shape({X,Y-K*386.,Height*.5},{116,17,55},Beacon|Detail);
                }
            }
            else if (Style==5) // Elevated hot lines above jumpable crucibles.
            {
                const double Y=K*(S==K?1066.:665.);
                Shape({S*806.,Y,57},{815,328,114},Steel|Solid);
                Shape({S*806.,Y,116},{813,317,8},Lamp);
                for (int J=-2; J<=2; ++J)
                    Shape({S*806.+J*166,Y,119},{137,327,18},Carbon);
                Shape({S*806.,Y,H-87},{833,239,158},Carbon);
                for (int J=-2; J<=2; ++J)
                    Shape({S*806.+J*166,Y,H-174},{62,141,26},Lamp);
            }
            else if (Style==6) // Greenhouse beds with clear space beneath the canopy.
            {
                const double X=S*638., Y=K*790.;
                Shape({X,Y,51},{573,585,102},Deck|Solid);
                Shape({X,Y,105},{582,593,22},Hull);
                Shape({X,Y,225},{145,145,218},Bark|Round);
                for (int J=0; J<5; ++J)
                    Shape({X+J*93.-186.,Y-K*224.,132},{72,76,64},J%2?Leaf|Detail:Frond|Detail);
            }
            else // Bastion. Short, offset blast shields guard each console.
            {
                const double X=S*581.,Y=K*1027.;
                Shape({X,Y,186},{227,722,372},Steel|Solid);
                Shape({X,Y,343},{232,751,18},Stripe);
                Shape({S*1330.,K*580.,128},{393,376,256},Deck|Solid);
                Shape({S*1330.,K*580.,216},{404,387,43},Carbon);
                Shape({S*1330.,K*580.,216},{413,396,13},Beacon);
                Shape({X,Y,H-56},{153,591,84},Hull);
            }
        }
        if (Style==2)
        {
            Shape({0,0,H-199.5},{1719.6,370.2,99.},Steel|Solid);
        }
        Roofline(Center,Yaw,H,Style);
    }

    void Roofline(FVector Center,double Yaw,double H,int Style)
    {
        Frame(Center+FVector(0,0,H+48),Yaw);
        SkylineMark(Style);
        if (Style==0)
        {
            for (int J=0; J<3; ++J)
            {
                const double Width=1800.-449.*J;
                Shape({0,0,127.+J*246},{Width,Width,251},Bark|Distant);
                Shape({0,0,221.+J*246},{Width+215,Width+215,33},Lamp|Distant);
                Shape({0,0,251.+J*246},{Width+432,Width+432,53},Carbon|Distant);
            }
        }
        if (Style==1 || Style==5)
        {
            for (int S : {-1,1})
            {
                const double Size=Style==1?613.:364., Height=Style==1?668.:1150.;
                Shape({S*774.,0,Height*.5},{Size,Size,Height},Deck|Round);
                for (int J=1; J<=3; ++J)
                    Shape({S*774.,0,Height-J*93.},{Size+16,Size+16,42},J%2?Hull|Round:Stripe|Round);
                Shape({S*774.,0,Height+9},{Size-51,Size-51,25},Style==1?Beacon|Round:Lamp|Round);
            }
            if (Style==1) Shape({0,0,423},{1578,212,212},Steel|Distant);
        }
        if (Style==2)
        {
            Shape({0,0,513},{338,311,1026},Steel);
            Shape({533,0,1058},{3721,259,156},Stripe);
            Shape({-751,0,844},{592,456,357},Carbon);
            Shape({0,0,1201},{112,117,376},Hull);
            Shape({2140,0,766},{23,32,445},Carbon);
            Shape({2140,0,559},{155,174,74},Lamp);
        }
        if (Style==3)
        {
            for (int K=0; K<14; ++K)
                Shape({0,0,K*84.+43},{1642,263,77},K%4?Hull|Distant:Beacon|Distant,FRotator(0,K*13.,0));
        }
        if (Style==4 || Style==6)
        {
            for (int J=-2; J<=2; ++J)
            {
                Shape({0,J*608.,214},{2931,513,381},Style==4?Steel|Distant:Leaf|Distant);
                Shape({0,J*608.,433},{2993,604,121},Style==4?Hull|Distant:Frond|Distant,FRotator(0,0,19));
                Shape({0,J*608.-252.,345},{2726,43,75},TrimPaint(Beacon|Distant));
            }
        }
        if (Style==7)
        {
            Shape({0,0,523},{349,349,1046},Steel);
            for (int J=0; J<4; ++J)
            {
                Shape({0,0,J*155.+433},{688,688,77},Hull|Round);
                Shape({0,0,J*155.+474},{602,602,29},Beacon|Round);
            }
            Shape({0,0,1251},{52,52,433},Steel);
            Shape({0,0,1474},{89,89,73},Lamp);
        }
    }

    TArray<FVector> SurveyStops()const
    {
        // Prefer three distinct directions in open streets. These probes
        // cannot affect cache placement, enemy navigation or campaign RNG.
        TArray<FVector> Result;
        for(int Arm=0;Arm<3;++Arm)
        {
            const int Start=District*79+120*Arm;
            for(int I=0;I<120;++I)
            {
                const double Distance=I<84?2890.+(Arm*727+I*827)%4035:1180.+(I*779)%5951;
                const double Bearing=Start+(I<84?(I*37)%85-42:(I-84)*137);
                const FVector P=FRotator(0,Bearing,0).Vector()*Distance;
                bool Free=!Highline::Reserved(Spans,P,275.);
                for(const auto& Stop:Cistern.Sites)if(FVector::DistSquared2D(P,Stop)<680.*680.)Free=false;
                for(const auto& Point:Sites)if(FVector::DistSquared2D(Point,P)<930.*930.)Free=false;
                for(const auto& Point:Result)if(FVector::DistSquared2D(Point,P)<1500.*1500.)Free=false;
                if(!Free)continue;
                for(const auto& R:Rects)
                {
                    if(FMath::Abs(P.X-R.Center.X)<R.Half.X+271.&&FMath::Abs(P.Y-R.Center.Y)<R.Half.Y+271.)
                    {Free=false;break;}
                }
                if(Free){Result.Add(P);break;}
            }
        }
        return Result;
    }

    void ObjectiveSites()
    {
        // Fixed easy first approach. Do not consume any RNG or reorder room
        // records: those seed the persistent cache choices on older maps.
        Sites.Add({2050,-165,0});
        for (int X : {-1,1})
        for (int Y : {-1,1})
        {
            bool Present=false;
            for (const FVector& P:Sites)
                if (X*P.X>600 && Y*P.Y>600) Present=true;
            if (Present) continue;
            FVector Candidate=FVector::ZeroVector;
            double Best=1.e12;
            auto Try=[&](FVector P,double Penalty)
            {
                if (X*P.X<1000 || Y*P.Y<1000 || P.X*P.X+P.Y*P.Y<3200.*3200.) return;
                const double Score=(X*P.X-4200.)*(X*P.X-4200.)+(Y*P.Y-4200.)*(Y*P.Y-4200.)+Penalty;
                if (Score>=Best) return;
                for (const auto& R:Rects)
                    if (R.Kind!=3 && FMath::Abs(P.X-R.Center.X)<R.Half.X+237. &&
                        FMath::Abs(P.Y-R.Center.Y)<R.Half.Y+237.) return;
                Candidate=P; Best=Score;
            };
            for (const auto& R:Rects)
                if (R.Kind==3) Try(R.Center,0.);
            for (int A=1; A<=8; ++A)
            for (int B=1; B<=8; ++B)
                Try({X*A*1000.,Y*B*1000.,0},1.6e7);
            if (Best<1.e12) Sites.Add(Candidate);
        }
        for (int I=1; I<Sites.Num(); ++I)
        for (int J=I; J>0; --J)
        {
            if (FVector::DistSquared2D(Sites[J],FVector::ZeroVector)>=
                FVector::DistSquared2D(Sites[J-1],FVector::ZeroVector)) break;
            const FVector Tmp=Sites[J];
            Sites[J]=Sites[J-1]; Sites[J-1]=Tmp;
        }
    }

    void Rally(FVector Center,double Yaw)
    {
        Sites.Add(Center);
        Rects.Add({Center,{878,878,0},3});
        // Four islands split attacking lanes while leaving every cardinal
        // entrance and the central capture space completely unobstructed.
        for (int J=0; J<4; ++J)
        {
            Frame(Center,Yaw+90*J);
            const double Height=J%2==0 ? 107. : 287.;
            Shape({586,586,Height*.5},{302,302,Height},Steel|Solid);
            Shape({586,586,Height-23},{310,310,29},Stripe);
            Shape({586,586,Height+6},{324,324,14},Hull);
            Shape({586,427,58},{186,15,15},Beacon);
            if (J%2)
            {
                Shape({586,586,474},{44,44,391},Carbon);
                for (int K=0; K<3; K++)
                    Shape({586,586,553.+K*52},{132.-K*22,132.-K*22,21},Beacon|Distant);
            }
            Shape({342,0,1.6},{14,504,.21},Stripe|Distant);
            for (int K : {-1,1})
                Shape({532,K*78.,1.76},{34,202,.21},Enamel|Distant,FRotator(0,-K*36.,0));
        }
    }

    void Atrium(FVector Center,double Yaw,int Lot)
    {
        // One 40 m block. Six doors and two firing windows face different
        // approaches. The room centre and main spine remain clear throughout.
        const int Style=District-FluxLegacyDistrictCount;
        const double H=534.+(Style%3)*54.;
        GalleryBlocks.Add(Galleria::EShell::Atrium,Galleria::Region(District),Center,Yaw,H);
        const int Face=Style==6?Enamel:Style%2?Deck:Hull;
        Frame(Center,Yaw);
        Rects.Add({Center,Facing.RotateVector({1744,1744,0}).GetAbs(),2});
        Shape({0,0,H+23},{3588,3588,46},Steel|Solid);
        Shape({0,0,1.06},{3422,3422,.26},Panel|Distant);
        Shape({0,0,1.38},{3442,459,.23},Style==4||Style==0?Bark|Distant:Steel|Distant);
        MapKind=1;
        for (int S : {-1,1})
        {
            Shape({S*1720.,0,(H+360)*.5},{48,534,H-360},Face|Solid);
            Shape({S*1747.,0,412},{18,606,93},Carbon);
            Shape({S*1764.,0,363},{18,548,16},Beacon);
            Shape({S*1785.,0,472},{205,828,29},Steel);
            Shape({0,S*1720.,59},{927,48,118},Face|Solid);
            Shape({0,S*1720.,(H+298)*.5},{927,48,H-298},Face|Solid);
            Shape({0,S*1720.,114},{932,89,17},Steel);
            Shape({0,S*1720.,309},{932,89,23},Steel);
            const int Motion=S>0?BlindA:BlindB;
            Shape({0,S*1720.,208},{913,31,174},Steel|Distant|Motion);
            for (int J=-3; J<=3; ++J)
                Shape({J*115.,S*1720.,199},{42,41,131},Stripe|Distant|Motion,FRotator(26,0,0));
            Shape({0,S*1720.,348},{909,109,21},Lamp);
            for (int K : {-1,1})
            {
                Shape({S*1720.,K*1005.5,H*.5},{48,1477,H},Face|Solid);
                Shape({S*1749.,K*873.,132},{15,1154,54},Stripe);
                Shape({S*1754.,K*292.,184},{19,39,360},Carbon);
                Shape({S*1766.,K*292.,194},{9,20,199},Beacon);
                Shape({K*562.,S*1720.,H*.5},{197,48,H},Face|Solid);
                Shape({K*1406.,S*1720.,H*.5},{580,48,H},Face|Solid);
                Shape({K*888.25,S*1720.,(H+333)*.5},{455.5,48,H-333},Face|Solid);
                Shape({K*888.,S*1751.,351},{495,21,21},Beacon);
                Shape({K*888.,S*1775.,420},{649,204,47},Carbon);
                Shape({K*1141.,S*1754.,165},{38,23,331},Stripe);
                Shape({K*888.,S*1512.,1.64},{339,17,.20},Enamel|Detail);
                Shape({S*1650.,K*1599.,H*.5},{86,132,H},Steel|Solid);
                Shape({S*1720.,K*1711.,H+61},{125,125,213},Steel);
                Shape({S*1720.,K*1711.,H+134},{134,134,25},Lamp);
                for (int I=0; I<3; ++I)
                    Shape({S*(1111.+I*144),K*121.,1.66},{31,193,.22},Enamel|Detail,FRotator(0,S*K*32.,0));
            }
            Shape({0,S*1764.,H+47},{3384,76,89},Inlay|Distant);
            Shape({S*1764.,0,H+47},{76,3384,89},Inlay|Distant);
            if (Owner)
            {
                static const TCHAR* Titles[]={TEXT("NIGHT MARKET"),TEXT("PUMP HOUSE"),TEXT("HULL BAY"),TEXT("ROTUNDA"),
                    TEXT("STACKS"),TEXT("CASTING"),TEXT("NURSERY"),TEXT("UPLINK")};
                auto* Sign=Part<UTextRenderComponent>();
                Sign->SetRelativeLocation(Center+Facing.RotateVector({S*1761.,0,413}));
                Sign->SetRelativeRotation(FRotator(0,Yaw+(S>0?0:180),0));
                Sign->SetHorizontalAlignment(EHTA_Center);
                Sign->SetVerticalAlignment(EVRTA_TextCenter);
                Sign->SetWorldSize(57);
                Sign->SetText(FText::FromString(FString::Printf(TEXT("%s  %02d"),Titles[Style],Lot+1)));
                Sign->RegisterComponent();
            }
        }
        MapKind=0;
        Facade(H,Style);
        Furnish(Center,Yaw,H,Style);
        Gallery(Center,Yaw,H,Style,Lot);
        if (Owner)
        {
            Frame(Center,Yaw);
            // Soften the central hotspot. Two smaller wall washes restore
            // depth in the side aisles. Keep all three unshadowed and local.
            static const FLinearColor Wash[]={
                {1,.38f,.125f},{.26f,.65f,1},{1,.59f,.22f},{.57f,.34f,1},
                {1,.61f,.25f},{1,.245f,.067f},{.56f,1,.49f},{.17f,.81f,.89f}};
            for(int S:{-1,0,1})
            {
                auto* Light=Part<UPointLightComponent>();
                // The hull and specimen hang beneath a high roof. Put their
                // center light below the keel so the lower faces carry detail.
                const bool Underside=(Style==2 || Style==3) && !S;
                const FVector Local(S*540.,S*711.,Underside?262.:(S?H*.53:H*.635));
                Light->SetRelativeLocation(Center+Facing.RotateVector(Local));
                Light->SetLightColor(S?Wash[Style]:FLinearColor(.81f,.89f,1));
                Light->SetAttenuationRadius(S?1320.f:1890.f);
                Light->SetSourceRadius(S?84.f:119.f);
                Light->SetSoftSourceRadius(147.f);
                Light->SetSpecularScale(.24f);
                Light->SetMaxDrawDistance(6340.f);
                Light->SetIntensity(Underside?53500.f:(S?36700.f:43700.f));
                Light->SetCastShadows(false);
                Light->RegisterComponent();
                if(S) Anim->GalleryLights.Add(Light);
            }
        }
    }

    #include "HighlineYard.inl"
    #include "DriftYard.inl"
    #include "RelayYard.inl"
    #include "UndertowYard.inl"
    #include "LongreachYard.inl"
    #include "WhitecapYard.inl"
    #include "RailYard.inl"
    #include "CisternYard.inl"
#include "FurnaceYard.inl"
#include "ZephyrYard.inl"
#include "CausewayYard.inl"
#include "CrossrailYard.inl"
#include "RainfrontYard.inl"
#include "BreakshoreYard.inl"
#include "WildcoastYard.inl"
#include "SkyYard.inl"
    void Layout()
    {
        // H/B offices, Ww double lots, V vaults, A landmarks, T stations,
        // +/- public squares and roads, X/Y trenches. Rotate all facing-sensitive lots.
        static constexpr const char* Plans[FluxDriftDistrictCount][9] = {
            {"WwC-v-ABH","CBCHvHCAC","CY++v++YC","BACHvHCAB","----S>---","BACBvHCAB","CX++v++XC","CBAHvHCHC","HBV-v-CWw"},
            {"CWwCHBCAB","X--X--X--","HHACHAH-V","C---V---C","XHBCS>-XH","-X---X---","ABCHCBCAB","--X--X--X","BCAHVCWwH"},
            {"BCWwCHCHB","C+++++++C","B+HAXAH+B","Y+CV+VC+Y","-+++S>++-","X+CV+VC+X","C+BAYAB+C","C+++++++C","HCHACWwCB"},
            {"HC--Ww-BH","vCB--CH-v","v+YVv+ABv","AB--C--HC","BYCAS>vHC","vH+v-+vBC","B--XAHC-A","-A-CHWw-v","BCHC-CAHB"},
            {"AYC---CYA","vWwBvHBHv","CvHAvHBvC","CvCC+CCvC","-X--S>X--","CvH+++BvC","CvBHvAHvC","vHBHvBWwv","AYC---CYA"},
            {"WwATBTACB","BvvCYCAvB","HvvCBHCvC","CvvC+HCvC","TVV-S>VVT","CvCH+CvVH","CvCHBCvvH","BvACYCHvB","BCATHTAWw"},
            {"A---B---A","vWw-v-BHv","vHB-Y-HCv","vXY-+-YXv","BC--S>-CB","vXY-+-YXv","vCH-Y-BHv","vHB-v-Wwv","A---B---A"},
            {"AWw-CCABH","CvBHATvCH","-+---X-Bv","BvHCvCC+T","T-C-S>-CB","vCCAvH+vH","BTT+X---C","HCBvTBBv+","CCA+WwCAB"},
            {"WwCV+HBCV","-v-Xv-HBC","BH-AvvATB","C-H-+Y-VC","+-TvS>-T+","CV-Y+-H-C","BTA-vA-HB","CBH-vX-v-","VCBH+VCWw"},
            {"CTWw+WwTC","H-CB+BCAH","C-HvAvH-C","AX-+++--A","V-V-S>V-V","A--+++-XA","C-HvAvH-C","HACB+BC-H","CTWw+WwTC"},
            {"WwO-B-OWw","CGCvYvCGC","BG++C++GH","vvCBABCvv","-X--S>-X-","vvCHAHCvv","HG++C++GB","CGCvYvCGC","WwO-H-OWw"},
            {"WwAB+BCAG","Bv+VYV+vB","CAH-v-HAC","-v-O---v-","C-+CS>+-C","-v---O-v-","CAH-v-HAC","Bv+VYV+vB","GACB+BAWw"},
            {"BWwC-CWwB","vvGAvAGvv","H+COvOC+H","AX--T--XA","-+T-S>T+-","AX--T--XA","H+COvOC+H","vvGAvAGvv","BWwC-CWwB"},
            {"TA-GWw-BG","vBY++C+Tv","HCv-BvXvC","v-AGvC-HA","B+--S>--G","-vXCHABvv","GCCvYvT-H","vT-Ww-AvC","CH+CB+GBH"},
            {"WwOCCCOBH","CCCvXvCCC","H-GvAvG-B","CA-TOT-AC","H-X-S>X-B","CA-TOT-AC","B-GvAvG-H","CCCvXvCCC","HBOCCCOWw"},
            {"HT--A--TH","BCGvHvGCB","-X-OTTO-X","vBAvHvABv","Ww-+S>+Ww","vBAvHvABv","-X-OTO-X-","BCGvHvGCB","HT--A--TH"},
            {"WwL-Q-LWw","O+BBYBB+O","V+R---R+G","vHT-O-THv","-X-+S>+X-","vHT-O-THv","V+R---R+G","O+BBYBB+O","WwL-Q-LWw"},
            {"IWwI+IHBH","vAGIXIACv","H--I-I--B","GvvOvOvVG","I-CTS>TCI","GvvOvOvVG","B--I-I--H","vAGIXIACv","HBHI+IWwI"},
            {"BQCBWwCQH","-Q-OA-OQ-","GQH-v-HQG","C-T---T-C","QQQ-S>-QQ","C-T---T-C","GQH-v-HQG","-Q-OA-OQ-","HQCWwBCQB"},
            {"WwHRRRHBV","v+R-T-R+v","BRvHCHvRB","R-L---L-R","R-X+S>+XR","R-L---L-R","BRvHCHvRB","v+R-T-R+v","VBHRRRHWw"},
            {"G-F-C-F-G","vWw+G+HBv","FvB-A-BvF","vT-OFO-Tv","C-C-S>-CC","vT-OFO-Tv","FvB-A-BvF","vHB+G+Wwv","G-F-C-F-G"},
            {"WwHTBHCVR","C-Y-L-Y-H","HT+V+V+TC","v-V+++-vv","B-L+S>V-H","vv-+++V-v","CT+V+V+TH","H-Y-L-Y-C","RVCHBTHWw"},
            {"WwDCvB-CG","B-G-vD-XH","A+BCv-H+B","vDH-D-Gvv","-X--S>--X","vvG-D-HDv","B+H-vCB+A","HX-Dv-G-B","GC-BvCDWw"},
            {"DWw-+-WwD","BRCQXQCRB","HCT+++TCH","vQ+HOH+Qv","-X+OS>+X-","vQ+HOH+Qv","HCT+++TCH","BRCQXQCRB","DWw-+-WwD"},
            {"MmOTLTOMm","NnB-Y-BNn","OTH@-@HTO","-L-+++-L-","-X-+S>+X-","-L-+++-L-","OTH@-@HTO","MmB-V-BMm","NnOTLTONn"},
            {"WwQ+V+QBH","GvQMm-QvG","HvQNn-QvH","-@Q-T-Q@-","CHX-S>-XC","-@Q-T-Q@-","BvQ-MmQvB","GvQ-NnQvG","HBQ+C+QWw"},
            {"MmIA-IBHB","NnIHBICvG","B@ITvIV@C","-XI-+-IX-","HB--S>--H","-XI-+-IX-","C@IVvIT@B","GvCIBHIMm","BBWw-IANn"},
            {"B---X--Mm","vMmGOTvNn","vNn@--vHB","H-vBvT@-v","Ww-+S>+Xv","v-@T-Bv-H","BHv--@MmV","GvTOGCNnv","H--X----B"},
            {"MmBH-HBMm","NnTCvCTNn","-@WwvWw@-","BHB-Y-BHB","-V--S>--V","BHB-Y-BHB","-@WwvWw@-","MmTCvCTMm","NnBH-HBNn"},
            {"BVG-L-GVB","-@-X--X@-","MmYHCAYMm","NnYGvGYNn","IVI-S>IVI","HBYGvGYHB","HCYACBYCH","-@X--X-@-","WwT-L-TWw"},
            {"OWwO-F-Ww","OMmT+TMmO","ONn@O@NnO","F-Ov+vO-F","HOV-S>VOH","F-Ov+vO-F","OMm@O@MmO","ONnT+TNnO","Ww-F-OCBH"},
            {"MmRRDRRMm","NnV-H-VNn","R@HBGBH@R","RCT-X-TCR","DHY-S>YHD","RCT-X-TCR","R@WwGWw@R","MmV-H-VMm","NnRRDRRNn"},
            // Kestrel. Parallel turbine races between banks of pump rooms.
            {"WwQHBHQBH","H-Q-T-Q-B","-@Q-V-Q@-","HMm-v-MmB","-Nn-S>Nn-","B-Q-v-Q-H","-@Q-T-Q@-","H-Q-X-Q-B","BHQBHBQWw"},
            // Star Loom. A clockwise circuit with four orbit stations.
            {"WwBMmD-HB","H@-Nn-T@H","D-+vYv+--","Mm-T+T-HB","NnX-S>-Mm","HB-T+T-Nn","--+vYv+-D","B@V-Mm-@H","HBD-NnBWw"},
            // Viaduct. Two long bridges across a freight interchange.
            {"WwITFITBH","B@IMmzI@H","H-YNnzY-B","-XI-T-IX-","HIT-S>TIH","-XI-V-IX-","B-YMmzY-H","H@INnzI@B","BHI-V-IWw"},
            // Orchid. Staggered plant beds, service tunnels and a long nursery.
            {"OMmOOHWwO","ONn-F-OOH","B-@-O-@-O","TVHOvOMmH","O-O-S>NnO","BOF-v-O-B","H-@-T-@-H","OWwMmzOBH","OBONnzOFO"},
            // Departure concourse and parallel baggage tunnels.
            {"MmH-OT-Mm","NnI-HI-Nn","I-@-X-@-I","HvWw-v-Ww","-X--S>---","Ww-v+Ww-B","T-@-X-@-T","B-I-Mm-IH","OHO-Nn-BO"},
            // Cruciform yard around two offset furnaces.
            {"FHBTFTBHF","H@-Mm--@T","V-YNn-G-R","T-X-+-X-G","F-Y-S>Y-F","G-X-+-X-T","R-G-MmY-V","T@--Nn-@H","FHBVFTBHF"},
            // Twin cloisters and a long axial nave.
            {"BHMmT-MmH","T-NnB-NnT","L-@-v-@-L","HOV-Y-VOH","-T--S>--T","HOV-Y-VOH","L-@-v-@-L","T-MmB-MmT","BHNnT-NnH"},
            // Market loop with a station blocking the northern shortcut.
            {"MmR-BH-Ww","Nn-G+-@-H","B@T--MmGB","R-Y--Nn+R","--X-S>X--","R+-G+-Y-H","B-G-V-T@B","H-@--G-Mm","Ww-BTR-Nn"}
        };
        const int Axis=90*Random.RandRange(0,3);
        const FRotator Turn(0,Axis,0);
        const bool Mirror = Random.FRand() < .5f;
        const bool Dressed=HorizonKit::Build(Owner,Climate,District);
        Gateway();
        // Small cover pockets flank the landing pad without blocking the first shot.
        for (int X : {-1,1})
        for (int Y : {-1,1})
        {
            Frame({X*650.,Y*673.,0},90);
            if (X==1) Signature(Dressed);
            else Cover(0);
        }
        if(Isles.Active()){CoastLayout();return;}
        if(District>=Longreach::First)
        {
            if(Breakshore::Present(District))BreakshoreLayout();
            else if(Rainfront::Present(District))RainLayout();
            else if(District>=Crossrail::First)CrossrailLayout();
            else if(District>=Causeway::First)CausewayLayout();
            else if(District>=Zephyr::First)ZephyrLayout();
            else if(District>=Waterway::First)CisternLayout();
            else if(District>=Skyvault::First)SkyLayout();
            else if(District>=Railhead::First)RailLayout();
            else if(District>=Whitecap::First)PolarLayout();else LongLayout();
            return;
        }
        if(District>=Undertow::First)
        {
            UndertowLayout();
            return;
        }
        if(District>=FluxDriftDistrictCount)
        {
            RelayLayout();
            return;
        }
        // At least one traversable bank and one covered passage in every district.
        bool Bank=false, Passage=false;
        for (int Row=0; Row<9; Row++)
        for (int Col=0; Col<9; Col++)
        {
            char Rule=Plans[District][Row][Col];
            const FVector C=Turn.RotateVector(FVector((Col-4)*Parcel,(Row-4)*Parcel*(Mirror?-1:1),0));
            if (Rule=='S' || Rule=='w' || Rule=='m' || Rule=='N' || Rule=='n' || Rule=='z') continue;
            if (Rule=='M')
            {
                if (District>=FluxHighlineDistrictCount)
                    DriftStation(C+Turn.RotateVector({1000.,Mirror?-1000.:1000.,0}),Axis+90*((Col+Row)%4),Row*9+Col);
                else if (District<FluxBreaklineDistrictCount)
                    Atrium(C+Turn.RotateVector({1000.,Mirror?-1000.:1000.,0}),Axis+90*((Col+Row)%4),Row*9+Col);
                else
                {
                    const bool Long=Col<7 && Plans[District][Row][Col+2]=='z';
                    const bool Cross=!Long && (District==32 || (District==33 ? (Col==0||Col==7) : Row==0));
                    const FVector Pivot=C+Turn.RotateVector({Long?2000.:1000.,Mirror?-1000.:1000.,0});
                    Overlook(Pivot,Axis+(Cross?90:0),Row*9+Col,Long);
                }
                continue;
            }
            if (Rule=='@')
            {
                if(District>=FluxHighlineDistrictCount) DriftSquare(C,Axis+90*((Row+2*Col+District)%4),true);
                else Rally(C,Axis);
                continue;
            }
            if ((Col+Row)%2==0 && Rule!='W') Surface(C,Axis);
            if (C.X>Parcel-1 && C.X<Parcel+1 && FMath::Abs(C.Y)<1.)
            {
                // The east gate pier begins at X=2284.5. Offset the screen four
                // nav cells west, so both 416 cm flanking routes clear its base.
                if(District>=FluxHighlineDistrictCount) DriftSquare(C+FVector(District<40?-256.:0.,0,0),90.,false);
                else Street(C,0,false);
                continue;
            }
            if (Rule=='W')
            {
                Hall(C+Turn.RotateVector({Parcel*.5,0,0}),Axis,Col+Row*9);
                continue;
            }
            if (Rule=='C' && !Bank) Rule='V';
            else if (Rule=='C' && !Passage) Rule='T';
            Bank |= Rule=='V';
            Passage |= Rule=='T';
            if (Rule=='V') { Vault(C,Axis+90*Random.RandRange(0,1)); continue; }
            if (Rule=='T') { Transit(C,Axis+90*Random.RandRange(0,1)); continue; }
            if (Rule=='+')
            {
                Square(C);
                if (Random.FRand()<.5f)
                {
                    Frame(C+FVector(0,520,0),0);
                    Cover(0);
                }
                continue;
            }
            if (Rule=='>' || Rule=='-' || Rule=='v' || Rule=='X' || Rule=='Y')
            {
                Street(C,Axis+((Rule=='Y' || Rule=='v') ? 90. : 0.),Rule=='X' || Rule=='Y');
                continue;
            }
            const int Heading=90*Random.RandRange(0,3);
            if (Rule=='I' || Rule=='R' || Rule=='Q' || Rule=='F' || Rule=='L' || Rule=='D')
            {
                Infrastructure(C,Rule=='I' ? Axis+90 : Rule=='Q' ? Axis : Heading,Rule);
                continue;
            }
            if (Rule=='O') { Grove(C,Heading); continue; }
            if (Rule=='G') { Battery(C,Heading); continue; }
            if (Rule=='H' || Rule=='B')
            {
                const int Lot=Col+Row*9;
                const int Angle=Axis+(Rule=='B'?0:90)+(Heading>=180 ? 180 : 0);
                if ((Lot+District+Climate)%4==0) SideRoom(C,Angle,Lot);
                else Building(C,Angle,Lot);
                continue;
            }
            if (Rule=='A') { Landmark(C,Heading); continue; }
            const int Variant=Random.RandRange(0,12);
            if (Variant>=9)
            {
                Infrastructure(C,Heading,"IRQF"[Variant-9]);
                continue;
            }
            if (Variant==0) { Grove(C,Heading); continue; }
            if (Variant==1) { Market(C,Heading); continue; }
            if (Variant==4) { Battery(C,Heading); continue; }
            if (Variant==2) { Vault(C,Heading); continue; }
            if (Variant==3) { Transit(C,Heading); continue; }
            // Two staggered stacks or a service tank. Keep the centre and outside
            // edges of each parcel accessible regardless of prop heading.
            const int Count = Random.RandRange(1,2);
            for (int J=0; J<Count; J++)
            {
                const FVector Shift(Random.RandRange(-280,280),J ? 360 : -360,0);
                Frame(C+FRotator(0,Heading,0).RotateVector(Shift),Heading+90*Random.RandRange(0,1));
                if (Random.FRand()<.38f) Signature();
                else Cover(Random.RandRange(0,3));
            }
        }
        ObjectiveSites();
    }

    void Vault(FVector Center,double Yaw)
    {
        Frame(Center,Yaw);
        if(Owner)Kerbs.Add(Kerbworks::EPad::Step,Origin,Facing);
        // Two opposed equipment banks leave an unbroken lane for agents. A player
        // can climb from either end in 26 cm steps or jump the low central plinth.
        for (int S : {-1,1})
        {
            Shape({0,S*444.,52},{654,331,104},Deck|Solid);
            Shape({0,S*444.,102},{648,324,4},Hull);
            for (int K : {-1,1})
            for (int J=0; J<3; J++)
            {
                const double X=K*(384.+J*114);
                const double H=26.*(3-J);
                Shape({X,S*444.,H*.5},{114,331,H},Steel|Solid);
                Shape({X+K*46.,S*444.,H+.5},{16,315,1},Stripe|Distant);
            }
            Shape({0,S*274.,63},{598,10,21},Stripe);
            for (int J=-1; J<=1; J++)
                Shape({J*189.,S*265.,63},{99,8,9},Beacon);
        }
        for (int J=-1; J<=1; J++)
            for (int S : {-1,1})
                Shape({J*273.,S*39.,1.17},{27,90,.17},Enamel|Distant,FRotator(0,S*31,0));
    }

    void Transit(FVector Center,double Yaw)
    {
        Frame(Center,Yaw);
        if(Owner)Kerbs.Add(Kerbworks::EPad::Tram,Origin,Facing);
        // Train awning with four clear openings and a pair of accessible firing bays.
        GalleryBlocks.Add(Galleria::EShell::Tram,Galleria::Region(District),Center,Yaw,510.);
        for (int S : {-1,1})
        for (int K : {-1,1})
        {
            Shape({S*651.,K*630.,260},{124,114,520},Steel|Solid);
            Shape({S*651.,K*630.,78},{139,129,156},Hull);
            Shape({S*651.,K*630.,182},{129,121,37},Stripe);
            Shape({S*651.,K*569.,359},{35,14,194},TrimPaint(Beacon));
        }
        for (int S : {-1,1})
        {
            Shape({0,S*611.,53},{486,102,106},Hull|Solid);
            Shape({0,S*611.,97},{490,112,19},Stripe);
            Shape({0,S*644.,549},{1542,227,77},Carbon|Solid);
            Shape({0,S*764.,548},{1528,14,16},Lamp);
            Shape({0,S*471.,502},{872,25,23},Beacon);
        }
        for (int J=-4; J<=4; J++)
            Shape({J*164.,0,568},{108,1362,67},Steel|Solid);
        Shape({0,0,611},{1594,1590,32},Hull|Solid);
        Shape({0,0,647},{1071,780,48},Panel);
        if (Owner) Accent({0,0,380},FLinearColor(.26f,.66f,1));
    }

    void Market(FVector Center,double Yaw)
    {
        Frame(Center,Yaw);
        if(Owner)Kerbs.Add(Kerbworks::EPad::Counter,Origin,Facing);
        // Open bazaar with two offset stalls, clear corners and a wide central aisle.
        for (int S : {-1,1})
        {
            const double X=S*204.,Y=S*539.;
            Shape({X,Y,56},{777,166,112},Hull|Solid);
            Shape({X,Y,110},{792,182,19},Stripe);
            for (int K : {-1,1})
                Shape({X+K*374.,Y,176},{31,31,352},Carbon|Solid);
            for (int J=-3; J<=3; J++)
            {
                Shape({X+J*122.,Y,361},{121,414,44},J%2?Hull:Stripe,FRotator(0,0,S*9));
                Shape({X+J*122.,Y-S*196.,316},{120,31,79},J%2?Deck:Stripe);
                Shape({X+J*87.,Y,133},{73,111,34},J%2?Carbon:Deck);
            }
            Shape({X,Y-S*115.,298},{568,14,19},Lamp);
        }
    }

    void Hall(FVector Center,double Yaw,int Number)
    {
        // Two joined parcels make a 34 m through-hall. A central cross passage
        // links the side streets while staggered screens break the long sightline.
        Frame(Center,Yaw);
        Rects.Add({Center,Facing.RotateVector({1712,762,0}).GetAbs(),2});
        const bool Rail=(Number+District)%2==0;
        const int AccentPaint=Rail ? Beacon : Lamp;
        const double Ceiling=Rail ? 717. : 638.;
        GalleryBlocks.Add(Galleria::EShell::Terminal,Rail?Galleria::EKit::Kiln:Galleria::EKit::Zenith,Center,Yaw,Ceiling);
        Shape({0,0,1.02},{3400,1510,.24},Steel|Distant);
        Shape({0,0,1.36},{3390,424,.15},Panel|Distant);
        Shape({0,0,1.57},{440,1500,.15},Panel|Distant);
        Shape({0,0,Ceiling+21},{3480,1586,42},Carbon|Solid);
        Shape({0,0,Ceiling+61},{3492,1596,42},Hull);
        for (int K=-3; K<=3; K++)
        {
            Shape({K*484.,0,Ceiling-36},{65,1500,72},Deck);
            Shape({K*484.,0,Ceiling-74},{31,918,8},AccentPaint);
        }
        for (int S : {-1,1})
        {
            MapKind=1;
            // Exit lintels are physical. The navigation grid ignores overhead solids.
            Shape({S*1688.,0,(Ceiling+378)*.5},{48,490,Ceiling-378},Steel|Solid);
            Shape({0,S*738.,(Ceiling+326)*.5},{420,48,Ceiling-326},Deck|Solid);
            Shape({S*1717.,0,392},{17,498,19},AccentPaint);
            Shape({0,S*766.,341},{422,12,14},AccentPaint);
            for (int K : {-1,1})
            {
                Shape({S*1688.,K*503.5,Ceiling*.5},{48,517,Ceiling},Hull|Solid);
                Shape({S*1718.,K*291.,216},{34,87,432},Stripe);
                Shape({S*1740.,K*270.,231},{8,24,256},AccentPaint);
                // Low sill, glass-free 166 cm aperture and upper facade.
                Shape({S*937.,K*738.,57},{1454,48,114},Hull|Solid);
                Shape({S*937.,K*738.,(Ceiling+280)*.5},{1454,48,Ceiling-280},Deck|Solid);
                for (int J=0; J<4; J++)
                {
                    const double X=S*(249.+J*458);
                    Shape({X,K*738.,197},{78,48,166},Steel|Solid);
                    Shape({X,K*781.,Ceiling*.5},{79,41,Ceiling},Carbon);
                    Shape({X,K*807.,Ceiling*.71},{26,13,136},Stripe);
                }
                Shape({S*937.,K*771.,306},{1450,19,36},Stripe);
                Shape({S*937.,K*768.,106},{1450,22,14},Carbon);
            }
            Shape({S*687.,S*371.,180},{52,687,360},Hull|Solid);
            Shape({S*687.,S*58.,180},{76,75,360},Stripe);
            Shape({S*687.,S*15.,220},{39,12,173},AccentPaint);
            MapKind=0;
            // Bench seats or work tables and a wall-mounted information board.
            Shape({S*1040.,-S*602.,51},{604,220,102},Carbon|Solid);
            Shape({S*1040.,-S*602.,103},{612,226,15},Rail?Stripe:Enamel);
            if (Rail)
            {
                for (int J=-1; J<=1; J++)
                {
                    Shape({S*1040.+J*188,-S*676.,156},{163,29,105},Hull);
                    Shape({S*1040.+J*188,-S*578.,120},{163,143,23},Deck);
                }
            }
            else
            {
                for (int J=-2; J<=2; J++)
                {
                    Shape({S*1040.+J*112,-S*595.,162},{62,62,104},Deck|Round);
                    Shape({S*1040.+J*112,-S*595.,190},{65,65,15},Beacon|Round);
                }
            }
            Shape({S*1198.,-S*701.,406},{658,26,193},Carbon);
            for (int J=0; J<4; J++)
                Shape({S*1198.,-S*681.,357.+J*35},{286.+J*68,13,9},J==3 ? AccentPaint : Hull);
            Shape({0,S*204.,1.89},{3320,9,.24},Stripe|Distant);
            Shape({S*1736.,0,482},{68,959,151},Carbon);
            Shape({S*1736.,0,563},{93,1029,11},AccentPaint);
            Shape({S*1745.,0,368},{139,770,23},Steel);
            Shape({0,S*780.,538},{3320,86,146},Steel);
            Shape({0,S*824.,514},{3284,9,21},AccentPaint);
            if (Owner)
            {
                auto* Sign=Part<UTextRenderComponent>();
                Sign->SetRelativeLocation(Center+Facing.RotateVector({S*1778.,0,478}));
                Sign->SetRelativeRotation(FRotator(0,Yaw+(S>0?0:180),0));
                Sign->SetHorizontalAlignment(EHTA_Center);
                Sign->SetVerticalAlignment(EVRTA_TextCenter);
                Sign->SetWorldSize(84);
                Sign->SetText(FText::FromString(FString::Printf(TEXT("%s  %02d"),Rail?TEXT("TERMINAL"):TEXT("RESEARCH"),Number+1)));
                Sign->RegisterComponent();
                auto* Light=Part<UPointLightComponent>();
                Light->SetRelativeLocation(Center+Facing.RotateVector({S*821.,0,325}));
                Light->SetLightColor(Rail ? FLinearColor(.43f,.78f,1) : FLinearColor(1,.67f,.33f));
                Light->SetSourceRadius(72.f);
                Light->SetSpecularScale(.29f);
                Light->SetIntensity(28000.f);
                Light->SetAttenuationRadius(1173.f);
                Light->SetMaxDrawDistance(4900.f);
                Light->SetCastShadows(false);
                Light->RegisterComponent();
            }
        }
        // Transit signs and research service arms are visible from both
        // ends of each double lot without covering any window or exit.
        for(int S:{-1,1})
        {
            if(Rail)
            {
                Shape({S*501.,0,Ceiling-162.},{34,768,129},Carbon|Detail);
                for(int K:{-1,1})
                {
                    Shape({S*501.+K*19.,0,Ceiling-164.},{9,622,86},Inlay|Detail);
                    for(int J=-2;J<=2;++J)
                        Shape({S*501.+K*27.,J*97.,Ceiling-162.},{9,29,57},Lumen|Detail,FRotator(0,0,36*S));
                }
            }
            else
            {
                Shape({S*1040.,-S*534.,Ceiling-144.},{784,83,79},Inlay|Detail);
                Shape({S*1040.,-S*534.,Ceiling-177.},{704,126,24},Lumen|Detail);
                for(int J:{-1,1})
                    Shape({S*1040.+J*237.,-S*534.,Ceiling-71.},{27,34,145},Steel|Detail);
            }
        }
        // Mechanical roof towers distinguish the long buildings from single rooms.
        for (int J=-1; J<=1; J++)
        {
            Shape({J*960.,0,Ceiling+212},{687,694,286},Steel);
            Shape({J*960.,0,Ceiling+332},{705,708,68},Hull);
            Shape({J*960.,0,Ceiling+381},{557,557,45},Carbon|Round);
            for (int S : {-1,1})
                Shape({J*960.,S*350.,Ceiling+214},{468,15,43},AccentPaint);
        }
    }

    void Building(FVector Center, double Yaw, int Number)
    {
        const bool Office = (Number%3)==0;
        const bool Clinic = (Number%3)==1;
        const double H = Office ? 527. : Clinic ? 436. : 471.;
        GalleryBlocks.Add(Galleria::EShell::Studio,Office?Galleria::EKit::Zenith:Clinic?Galleria::EKit::Haven:Galleria::EKit::Arbour,Center,Yaw,H,(Number+District)%3);
        const int AccentPaint = Clinic ? Beacon : Lamp;
        const int Exterior = Office ? Hull : Clinic ? Enamel : Deck;
        Frame(Center,Yaw);
        Rects.Add({Center,Facing.RotateVector({671,598,0}).GetAbs(),2});
        // Open 4.2 m-wide paired entrances. The actual floor is continuous across the thresholds.
        Shape({0,0,1},{1310,1160,.26},Steel | Distant);
        Shape({0,0,1.32},{1301,376,.18},Panel | Distant);
        Shape({0,0,H+25},{1422,1296,50},Steel | Solid);
        Shape({0,0,H+59},{1450,1303,19},Carbon);
        for (int S : {-1,1})
        {
            MapKind=1;
            for (int K : {-1,1})
            {
                Shape({S*648.,K*404.,H*.5},{47,388,H},Exterior | Solid);
                Shape({S*673.,K*396.,121},{8,322,62},Stripe);
                Shape({S*676.,K*226.,157},{26,36,314},Carbon);
                Shape({S*691.,K*226.,180},{6,14,201},AccentPaint);
                Shape({S*613.,K*456.,51},{20,257,102},Steel);
            }
            Shape({S*648.,0,151.+H*.5},{47,420,H-302.},Exterior|Solid);
            Shape({S*701.,0,326},{178,601,41},Carbon);
            Shape({S*738.,0,302},{56,389,8},AccentPaint);
            Shape({S*677.,0,384},{12,498,72},Steel);
            // The lower sill and the two jambs block movement, while the middle
            // aperture between 111 cm and 253 cm permits shooting both ways.
            Shape({0,S*574.,55.5},{1251,48,111},Exterior|Solid);
            Shape({0,S*574.,126.5+H*.5},{1251,48,H-253.},Exterior|Solid);
            for (int K : {-1,1})
                Shape({K*497.,S*574.,182},{257,48,142},Exterior|Solid);
            Shape({0,S*574.,182},{29,48,142},Carbon|Solid);
            Shape({0,S*574.,106},{773,76,10},Steel);
            Shape({0,S*574.,256},{775,77,10},Steel);
            Shape({0,S*606.,312},{1148,19,56},Stripe);
            Shape({0,S*619.,315},{748,9,8},AccentPaint);
            Shape({0,S*609.,56},{1171,27,71},Steel);
            // Reading the side elevation from an alley gives a visual cue to the room inside.
            for (int K : {-1,1})
            {
                const double X=K*482.;
                Shape({X,S*602.,192},{147,14,148},Carbon|Detail);
                Shape({X,S*610.,192},{128,6,131},Steel|Detail);
                if (Clinic)
                {
                    Shape({X,S*615.,192},{91,7,26},Beacon|Detail);
                    Shape({X,S*616.,192},{26,7,91},Beacon|Detail);
                }
                else if (Office)
                {
                    for (int J=-1; J<=1; ++J)
                    {
                        const double Height=64.+K*J*23.;
                        Shape({X+J*31.,S*615.,142.+Height*.5},{18,7,Height},Lamp|Detail);
                    }
                }
                else
                {
                    for (int J=-2; J<=2; ++J)
                        Shape({X,S*618.,192.+J*23.},{112,17,9},Hull|Detail,FRotator(0,0,S*23.));
                }
                Shape({K*619.,S*604.,H*.5},{42,34,H},Steel|Detail);
                Shape({K*620.,S*623.,H*.5},{11,5,H-58},Stripe|Detail);
            }
            Shape({0,S*658.,365},{883,117,24},Carbon|Detail);
            Shape({0,S*714.,365},{821,8,9},Exterior|Detail);
            Shape({0,S*638.,H+32},{1368,24,18},Stripe);
            Shape({0,S*218.,1.53},{1311,9,.17},Stripe | Distant);
            Shape({0,S*291.,H-12},{685,48,23},Carbon);
            Shape({0,S*291.,H-26},{611,24,7},AccentPaint);
            if (Owner)
            {
                auto* Label = Part<UTextRenderComponent>();
                Label->SetRelativeLocation(Center+Facing.RotateVector({S*686.,0,383}));
                Label->SetRelativeRotation(FRotator(0,Yaw+(S>0 ? 0 : 180),0));
                Label->SetHorizontalAlignment(EHTA_Center);
                Label->SetVerticalAlignment(EVRTA_TextCenter);
                Label->SetWorldSize(51);
                const TCHAR* Name = Office ? TEXT("CONTROL") : Clinic ? TEXT("MEDICAL") : TEXT("STORES");
                Label->SetText(FText::FromString(FString::Printf(TEXT("%s   %02d"),Name,Number+1)));
                Label->RegisterComponent();
            }
        }
        MapKind=0;
        // Furniture stays against the wall so the opposite entrances form a through-route.
        Shape({-284,-467,53},{428,172,106},Deck|Solid);
        Shape({-284,-467,107},{436,174,10},Enamel);
        Shape({421,472,93},{314,158,186},Steel|Solid);
        if (Office)
        {
            for (int J=0; J<3; J++)
            {
                Shape({-426.+J*142,-473,163},{116,20,84},Carbon,FRotator(0,0,8));
                Shape({-426.+J*142,-459,164},{95,8,61},Beacon,FRotator(0,0,8));
                Shape({-426.+J*142,-401,117},{83,31,8},Carbon);
            }
        }
        else if (Clinic)
        {
            Shape({-281,-463,125},{373,121,24},Hull);
            Shape({-438,-463,146},{62,116,28},Enamel);
            Shape({-281,-376,61},{74,9,16},Beacon);
            Shape({-281,-376,61},{16,9,74},Beacon);
        }
        else
        {
            for (int J=0; J<4; J++)
                Shape({-445.+J*105,-477,146},{79,97,66},J%2 ? Carbon : Stripe);
        }
        for (int J=0; J<3; J++)
        {
            Shape({318.+J*99,389,93},{87,13,173},Hull);
            Shape({318.+J*99,378,112},{41,9,9},Carbon);
        }
        Workroom(H,Office,Clinic,Number);
        UpperStorey(Number,H);
        Shape({-317,242,H+116},{381,332,110},Deck);
        for (int J=-2; J<=2; J++)
            Shape({-317,242.+J*51,H+174},{325,27,9},Carbon);
        if (Owner)
        {
            auto* Light=Part<UPointLightComponent>();
            Light->SetRelativeLocation(Center+FVector(0,0,H*.74));
            Light->SetLightColor(Clinic ? FLinearColor(.48f,.82f,1) : FLinearColor(1,.69f,.34f));
            Light->SetSourceRadius(56.f);
            Light->SetSpecularScale(.31f);
            Light->SetIntensity(23000.f);
            Light->SetAttenuationRadius(929.f);
            Light->SetMaxDrawDistance(4400.f);
            Light->SetCastShadows(false);
            Light->RegisterComponent();
        }
    }

    void Landmark(FVector Center, double Yaw)
    {
        Frame(Center,Yaw);
        const int Height = Random.RandRange(862,1248);
        const double H=Height;
        // Gates remain landmarks from both directions, with a six-metre passage through.
        for (int S : {-1,1})
        {
            Shape({0,S*487.,H*.5},{242,221,H},Steel|Solid);
            Shape({0,S*487.,70},{281,254,140},Hull);
            Shape({0,S*487.,H*.55},{248,226,61},Stripe);
            Shape({0,S*487.,H-26},{266,251,76},Deck);
            Shape({-152,S*621.,H-51},{37,326,23},Carbon);
            for (int J=0; J<3; J++)
                Shape({-152,S*691.,H-75.-J*48.},{8,166,50},Stripe|Pennant|Distant);
            for (int K : {-1,1})
            {
                Shape({K*127.,S*487.,H*.57},{21,115,H*.61},Carbon);
                Shape({K*143.,S*487.,H*.57},{14,22,H*.55},TrimPaint(Beacon));
            }
            for (int K=-3; K<=3; K++)
                Shape({S*288.,K*85.,1.08},{98,34,.21},Stripe|Distant,FRotator(0,26*S,0));
        }
        Shape({0,0,H},{251,1381,123},Hull|Solid);
        Shape({0,0,H-66},{91,716,15},Lamp);
        if (Climate==Orbital)
        {
            // A suspended cargo pallet waiting for pickup.
            Shape({0,0,H+94},{296,530,95},Stripe);
            for (int K : {-1,1})
                Shape({0,K*169.,H-152},{17,17,252},Steel);
            Shape({0,0,H-315},{229,437,163},Deck);
            for (int K=-2; K<=2; K++)
                Shape({0,K*89.,H-315},{250,29,189},Enamel);
            Shape({0,0,H-409},{255,466,25},Stripe);
        }
        else if (Climate==Foundry)
        {
            for (int S : {-1,1})
            {
                Shape({0,S*487.,H+223},{192,192,384},Carbon|Round);
                for (int J=0; J<4; J++)
                    Shape({0,S*487.,H+132.+J*78},{198,198,17},Beacon|Round);
                Shape({0,S*487.,H+421},{248,248,31},Panel|Round);
            }
            Shape({0,0,H-157},{198,862,141},Carbon);
            for (int J=-4; J<=4; J++)
                Shape({0,J*72.,H-159},{208,31,86},Lamp,FRotator(0,0,19));
        }
        else if (Climate==Glacier)
        {
            Shape({0,0,H+202},{78,78,304},Carbon|Round);
            Shape({0,0,H+372},{536,536,65},Enamel|Round,FRotator(48,0,0));
            Shape({-109,0,H+470},{48,48,328},Steel|Round,FRotator(48,0,0));
            Shape({-230,0,H+568},{75,75,75},Lamp);
            for (int S : {-1,1})
                Shape({0,S*562.,H+225},{43,43,445},Stripe);
        }
        else
        {
            Shape({0,0,H+79},{496,1590,61},Carbon);
            Shape({0,0,H+113},{501,1597,12},Lamp);
            for (int K=-3; K<=3; K++)
            {
                Shape({0,K*106.,H-113},{16,16,165},Carbon);
                Shape({0,K*106.,H-209},{71,71,128},K%2 ? Lamp|Round : Beacon|Round);
                Shape({0,K*106.,H-281},{46,46,23},Carbon|Round);
            }
        }
        if (Owner)
        {
            Accent({0,0,372},Climate==Foundry ? FLinearColor(1,.21f,.037f) : FLinearColor(.16f,.71f,1));
            const TCHAR* Tags[] = { TEXT("CARGO LIFT"),TEXT("HOT ZONE"),TEXT("UPLINK"),TEXT("NIGHT LINE") };
            for (int S : {-1,1})
            {
                Shape({S*142.,0,H},{46,693,156},Carbon);
                auto* Text = Part<UTextRenderComponent>();
                Text->SetRelativeLocation(Center+Facing.RotateVector({S*169.,0,H}));
                Text->SetRelativeRotation(FRotator(0,Yaw+(S>0 ? 0 : 180),0));
                Text->SetWorldSize(81);
                Text->SetHorizontalAlignment(EHTA_Center);
                Text->SetVerticalAlignment(EVRTA_TextCenter);
                Text->SetText(FText::FromString(Tags[Climate]));
                Text->RegisterComponent();
            }
        }
    }

    void Accent(FVector Local, FLinearColor Color)
    {
        auto* Light = Part<UPointLightComponent>();
        Light->SetRelativeLocation(Origin + Facing.RotateVector(Local));
        Light->SetLightColor(Color);
        Light->SetIntensity(6300.f);
        Light->SetAttenuationRadius(965.f);
        Light->SetMaxDrawDistance(5300.f);
        Light->SetCastShadows(false);
        Light->RegisterComponent();
        Anim->Lights.Add(Light);
    }

    double WallHeight() const
    {
        return Climate == Glacier ? 330. : Climate == Orbital ? 484. : 741.;
    }

    void Perimeter()
    {
        const double Height = Coast?3900.:WallHeight();
        for (int I=0; I<4; I++)
        {
            Frame(FVector::ZeroVector,90*I);
            Shape({FluxWorldHalf+136.,0,Height*.5},{272,21500,Height},Carbon|Solid|
                (Coast||Play>=0||Garrison>=0||Isles.Active()||Breakshore::Coast(Crosswinds.District)?TicketProxy:0));
        }
    }

    void Gate(int Side)
    {
        Frame(FVector::ZeroVector,90*Side);
        Origin = Facing.RotateVector({BoundaryOffset,0,0});
        const double Height = WallHeight();
        for (int Sign : {-1,1})
        for (int J=0; J<11; J++)
        {
            const double Y=Sign*(3490.+J*670);
            Shape({3040,Y,Height*.5},{31,657,Height},Steel);
            Shape({3019,Y,Height*.63},{13,611,Height*.35},Hull);
            Shape({3010,Y,Height*.48},{11,549,26},Stripe);
            Shape({3023,Y+Sign*322.,Height*.54},{86,57,Height*1.08},Carbon);
            if (J%2==0) Shape({2977,Y+Sign*322.,Height*.67},{8,17,194},TrimPaint(Beacon));
        }
        for (int I=-4; I<=4; I++)
        {
            const double Y = I*700.;
            if (!I) continue;
            Shape({3048,Y,Height*.5}, {16,680,Height}, Steel);
            if (Climate==Glacier)
            {
                Shape({3038,Y,Height*.5},{24,656,Height*.96},Hull);
                Shape({3023,Y,167},{10,626,24},Stripe);
                Shape({3050,Y,Height},{104,664,58},Enamel);
                for (int J=0; J<6; J++)
                    Shape({3050,Y-286.+J*109,Height-32},{69,47,Random.FRandRange(70.f,166.f)},Enamel,FRotator(0,0,8));
            }
            else if (Climate==Foundry)
            {
                Shape({3033,Y,304},{25,437,561},TrimPaint(Beacon));
                for (int J=-4; J<=4; J++)
                    Shape({3012,Y,308.+J*61},{28,465,53},Carbon);
                for (int K : {-1,1})
                    Shape({3043,Y+K*292,371},{89,89,753},Hull|Round);
                Shape({3028,Y,650},{61,651,101},Deck);
            }
            else if (Climate==Ward)
            {
                Shape({3034,Y,247},{28,617,430},Carbon);
                Shape({3034,Y,513},{58,657,102},Hull);
                Shape({3000,Y,464},{12,652,11},I%2 ? Lamp : Beacon);
                for (int J=-3; J<=3; J++)
                {
                    Shape({3018,Y+J*82.,277},{21,64,307},Panel);
                    Shape({3005,Y+J*82.,460.-Random.RandRange(85,175)},{12,7,104},I%2 ? Beacon : Lamp);
                }
                Shape({3040,Y,725},{115,694,36},Carbon);
                Shape({2981,Y,711},{6,694,8},Lamp);
            }
            else
            {
                Shape({3033,Y,275},{30,643,362},Enamel);
                Shape({3015,Y,351},{8,635,68},Stripe);
                Shape({3010,Y,196},{11,420,93},Steel);
                for (int J=-3; J<=3; J++)
                    Shape({2999,Y+J*54.,196},{14,24,61},Panel,FRotator(0,0,25));
                Shape({3041,Y,Height},{94,684,44},Deck);
                Shape({2992,Y,Height},{7,327,11},Beacon);
            }
        }
        Shape({3065,0,291},{91,707,582},Carbon);
        for (int J=0; J<12; J++)
            Shape({3019,0,J*38.+20}, {21,634,34}, Steel);
        for (int K : {-1,1})
        {
            Shape({3030,K*343.,270}, {43,76,540}, Stripe);
            Shape({3005,K*343.,292}, {10,13,405}, Beacon);
        }
        Shape({3013,0,548}, {94,778,177}, Deck);
        Shape({2960,0,472}, {12,621,14}, Lamp);
        auto* Label = Part<UTextRenderComponent>();
        Label->SetRelativeLocation(Origin+Facing.RotateVector({2956,0,555}));
        Label->SetRelativeRotation(FRotator(0,Side*90+180,0));
        Label->SetHorizontalAlignment(EHTA_Center);
        Label->SetVerticalAlignment(EVRTA_TextCenter);
        Label->SetWorldSize(108);
        const TCHAR* Tags[] = {TEXT("DOCK"),TEXT("KILN"),TEXT("SILO"),TEXT("LINE")};
        Label->SetText(FText::FromString(FString::Printf(TEXT("%s  //  0%d"),Tags[Climate],Side+1)));
        Label->RegisterComponent();
        const FLinearColor Colors[] = { {.17f,.69f,1}, {1,.25f,.03f}, {.92f,.57f,.25f}, {.06f,.85f,1} };
        Accent({2820,0,268},Colors[Climate]);
        if (Climate==Ward || Climate==Foundry)
            Accent({2740,1370,235},Climate==Foundry ? Colors[Foundry] : FLinearColor(1,.032f,.38f));

        if(SkyPlan.Present()){SkyStreets(Side);return;}
        if(RailPlan.Present())
        {
            RailSidings(Side);
            return;
        }
        if (Climate==Orbital)
        {
            // Suspended docking clamps and a rotating, segmented transfer ring.
            for (int K : {-1,1})
            {
                Shape({3640,K*1880.,761},{314,335,1522},Hull|Distant);
                Shape({3640,K*1880.,1450},{442,427,162},Steel|Distant);
                Shape({3412,K*1880.,1450},{12,314,36},TrimPaint(Beacon|Distant));
                Shape({3570,K*1585.,1737},{310,899,230},Enamel|Distant,FRotator(0,0,32*K));
                Shape({3411,K*1585.,1737},{12,711,59},Stripe|Distant,FRotator(0,0,32*K));
                Shape({3480,K*1880.,746},{46,131,1208},Carbon|Distant);
                Shape({3454,K*1880.,746},{8,27,875},TrimPaint(Beacon|Distant));
                for (int J=0; J<4; J++)
                {
                    const double Draw=Random.RandRange(1480,4900);
                    const double Z=(Experiments&FluxLight::Skyline) ?
                        1150.+(Draw-1480.)*.34+(J==2 ? 3650. : J==1 ? 2050. : J==3 ? 1390. : 0.) : Draw;
                    const double Y2=(2450+J*1550.)*K;
                    Shape({8340,Y2,Z*.5},{600,659,Z},Hull|Distant);
                    Shape({8340,Y2,Z},{620,696,192},Stripe|Distant);
                    Shape({8018,Y2,Z*.57},{62,241,Z*.69},Panel|Distant);
                    Shape({7983,Y2,Z*.58},{14,43,Z*.49},Steel|Distant);
                    for (int L=0; L<6; L++)
                        Shape({8031,Y2,Z-186.-L*91},{24,497,49},Steel|Distant);
                    Shape({8340,Y2,Z+395},{56,74,656},Steel|Distant);
                    Shape({8340,Y2,Z+752},{68,81,75},Lamp|Distant);
                }
            }
            if (Side==0 || Side==2)
            {
                const int Motion = Side==0 ? Moving : 0;
                for (int J=0; J<60; J++)
                {
                    const FRotator R(0,0,J*6.);
                    const FVector Hub(5400,0,2430);
                    Shape(Hub+R.RotateVector({0,0,1020}),{226,109,98},Steel|Distant|Motion,R);
                    Shape(Hub+R.RotateVector({-119,0,989}),{19,107,22},TrimPaint(Beacon|Distant|Motion),R);
                    if (J%15<10)
                        Shape(Hub+R.RotateVector({-62,0,861}),{47,94,18},Hull|Distant|Motion,R);
                    if (J%15==0)
                    {
                        Shape(Hub+R.RotateVector({-60,0,889}),{58,49,193},Steel|Distant|Motion,R);
                        Shape(Hub+R.RotateVector({-98,0,825}),{18,58,72},Lamp|Distant|Motion,R);
                    }
                    if (J%5==0)
                    {
                        Shape(Hub+R.RotateVector({0,0,1076}),{305,141,195},Enamel|Distant|Motion,R);
                        Shape(Hub+R.RotateVector({-157,0,1119}),{12,128,51},Stripe|Distant|Motion,R);
                    }
                }
            }
        }
        else if (Climate==Foundry)
        {
            // Refractory drum with bright downward-flowing slag, framed by exhaust stacks.
            Shape({4020,0,1281},{1156,1156,2562},Steel|Round|Distant);
            for (double H : {735.,1670.,2260.,2520.})
                Shape({4020,0,H},{1240,1240,110},Hull|Round|Distant);
            Shape({4020,0,2387},{1180,1180,138},Lamp|Round|Distant);
            Shape({3438,0,1653},{202,655,109},Carbon|Distant);
            for (int K : {-1,1})
            {
                Shape({3411,K*287.,1165},{94,99,959},Carbon|Distant);
                Shape({3355,K*287.,1165},{26,46,878},Hull|Distant);
            }
            Shape({3420,0,1185},{65,447,922},TrimPaint(Beacon|Distant));
            for (int K=-4; K<=4; K++)
            {
                Shape({3376,K*47.,1185},{27,17,920},Lamp|Distant);
                Shape({3352,K*47.,K*101.+475},{28,28,116},Hull|Distant|Moving);
            }
            for (int K : {-1,1})
            {
                Shape({3770,K*1375.,1267},{238,2885,176},Hull|Distant);
                Shape({3645,K*1530.,1283},{24,2037,27},Stripe|Distant);
                for (int L=0; L<8; L++)
                {
                    const double Y=K*(637.+L*308.);
                    Shape({3613,Y,1223},{64,51,255},Carbon|Distant);
                    Shape({3613,Y+K*154.,1085},{49,49,398},Hull|Distant,FRotator(0,0,K*51));
                    Shape({3613,Y+K*154.,972},{46,322,34},Carbon|Distant);
                }
                for (int J=0; J<5; J++)
                {
                    const double Draw=Random.RandRange(1790,4400);
                    const double H=(Experiments&FluxLight::Skyline) ?
                        1430.+.24*(Draw-1790.)+((J+Side)%3==1 ? 2720. : J*118.) : Draw;
                    const double X=Random.RandRange(4400,6800);
                    const double Y=K*(1340.+J*662);
                    Shape({X,Y,H*.5},{442,442,H},Carbon|Round|Distant);
                    Shape({X-167,Y+144,H*.45},{59,57,H*.9},Hull|Round|Distant);
                    for (double Level : {.43,.57})
                    {
                        Shape({X,Y,H*Level},{544,544,60},Steel|Round|Distant);
                        Shape({X,Y,H*Level+61},{458,458,31},Stripe|Round|Distant);
                    }
                    for (int T=0; T<4; T++)
                        Shape({X,Y,H-264.*T},{477,477,106},T ? Hull|Round|Distant : Beacon|Round|Distant);
                }
            }
        }
        else if (Climate==Glacier)
        {
            // A working turbine stands in front of the distant range.
            for (int J=0; J<6; J++)
            {
                const double Y=J*1210.-3025.;
                const double H=Random.RandRange(411,828);
                Shape({4260,Y,H*.5},{47,43,H},Steel|Distant);
                Shape({4260,Y,H},{82,84,28},Lamp|Distant);
                Shape({4260,Y+78,H-77},{13,157,59},Stripe|Distant,FRotator(0,0,-8));
            }
            Shape({5240,-1050,1230},{99,99,2460},Enamel|Round|Distant);
            Shape({5190,-1050,2480},{329,168,173},Hull|Distant);
            for (int J=0; J<3; J++)
            {
                const FRotator R(0,0,120*J+Side*19);
                const FVector Hub(5030,-1050,2480);
                const int Motion = Side==0 ? Moving : 0;
                Shape(Hub+R.RotateVector({0,0,411}),{42,72,795},Enamel|Distant|Motion,R);
                Shape(Hub+R.RotateVector({0,0,764}),{45,75,78},Stripe|Distant|Motion,R);
            }
            Shape({4985,-1050,2480},{139,139,147},Stripe|Round|Distant,FRotator(90,0,0));
        }
        else
        {
            Shape({3940,0,972},{422,8860,144},Steel|Distant);
            Shape({3724,0,986},{12,8850,17},Lamp|Distant);
            for (int I=-2; I<=2; I++)
                Shape({3940,I*1930.,468},{229,225,936},Carbon|Distant);
            if (Side==0)
            for (int J=-1; J<=1; J++)
            {
                Shape({3940,J*1350.,1220},{339,1320,332},Hull|Distant|Moving);
                Shape({3764,J*1350.,1128},{17,1295,27},Lamp|Distant|Moving);
                Shape({3940,J*1350.,1402},{227,810,49},Steel|Distant|Moving);
                Shape({3767,J*1350.,1267},{21,1280,151},Carbon|Distant|Moving);
                for (int K=-4; K<=4; K++)
                {
                    const double Y=J*1350.+K*140.;
                    if (K%3==0)
                    {
                        Shape({3749,Y,1235},{23,121,182},Hull|Distant|Moving);
                        Shape({3734,Y,1276},{13,42,71},Lamp|Distant|Moving);
                    }
                    else Shape({3744,Y,1287},{22,92,78},Beacon|Distant|Moving);
                }
            }
            for (int J=-7; J<=7; J++)
            {
                const double X=Random.RandRange(5400,8100);
                const double Y=J*1050.;
                const double Draw=Random.RandRange(1930,5020);
                const int Step=FMath::Abs(J);
                const double H=(Experiments&FluxLight::Skyline) ?
                    1600.+.26*(Draw-1930.)+3610.*FMath::Max(0.,1.-FMath::Abs(Step-5)*.33) : Draw;
                Shape({X,Y,H*.5},{813,994,H},Carbon|Distant);
                Shape({X,Y,H},{672,782,245},Steel|Distant);
                Shape({X-414,Y-355,H*.58},{33,52,H*.78},TrimPaint(J%2 ? Lamp|Distant : Beacon|Distant));
                for (int K=0; K<10; K++)
                    Shape({X-414,Y+87,H-154.-K*130},{33,702,38},K%4 ? Panel|Distant : Mist|Distant);
            }
        }
    }

    void Mountains()
    {
        // Two continuous annular ridges, with hard normals and an uneven snow line.
        // Three material sections for the entire mountain vista. No collision or shadows.
        struct FFaceGroup
        {
            TArray<FVector> Vertices, Normals;
            TArray<int32> Indices;

            void Face(FVector A, FVector B, FVector C)
            {
                FVector N = ((C-A)^(B-A)).GetSafeNormal();
                if (N.X*A.X + N.Y*A.Y > 0)
                {
                    Swap(B,C);
                    N *= -1.;
                }
                const int32 I = Vertices.Num();
                Vertices.Add(A); Vertices.Add(B); Vertices.Add(C);
                for (int K=0; K<3; K++) { Normals.Add(N); Indices.Add(I+K); }
            }
        };
        FFaceGroup Groups[3];
        constexpr int Segments=156;
        constexpr int Rows=6;
        for (int Layer=0; Layer<2; Layer++)
        {
            TArray<FVector> Ridge;
            Ridge.SetNum((Segments+1)*Rows);
            const double Phase = Random.FRandRange(0.f,6.f);
            for (int J=0; J<Segments; J++)
            {
                const double A = J * (2.*PI/Segments) + Phase;
                const double Radius = (Layer ? 22500. : 16500.) + Random.RandRange(-235,235);
                const double Fold = .5*FMath::Cos(9.*A)+.27*FMath::Sin(17.*A)+.23*FMath::Sin(31.*A);
                const double OriginalPeak=Layer ? 7050.+3970.*Fold : 3260.+1820.*Fold;
                // A saddle beyond spawn keeps enemy outlines and high walkways clear.
                const double Valley=FMath::Clamp((FMath::Cos(A)-.89)/.11,0.,1.);
                const double Peak=(Experiments&FluxLight::Skyline) ? OriginalPeak*(1.07-.55*Valley) : OriginalPeak;
                for (int K=0; K<Rows; K++)
                {
                    const double T = double(K)/(Rows-1);
                    const double Distance = Radius + (Layer ? 3050. : 1850.)*T + Random.RandRange(-118,118);
                    const double Z = -310.+T*(Peak+310.)+Random.RandRange(-160,160);
                    const double Angle = A + Random.FRandRange(-.012f,.012f);
                    Ridge[J*Rows+K] = FVector(Distance*FMath::Cos(Angle),Distance*FMath::Sin(Angle),Z);
                }
            }
            for (int K=0; K<Rows; K++) Ridge[Segments*Rows+K] = Ridge[K];
            for (int J=0; J<Segments; J++)
            for (int K=0; K<Rows-1; K++)
            {
                const int A=J*Rows+K, B=A+Rows;
                const double Z=Ridge[A+1].Z;
                const int Tone = Z > (Layer ? 2600. : 1490.) ? 2 : K<2 ? 0 : 1;
                Groups[Tone].Face(Ridge[A],Ridge[A+1],Ridge[B]);
                Groups[K==Rows-2 ? 2 : Tone].Face(Ridge[A+1],Ridge[B+1],Ridge[B]);
            }
        }
        auto* C=Part<UProceduralMeshComponent>();
        C->SetCastShadow(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        const FLinearColor Tones[] = {{.08f,.15f,.24f},{.24f,.41f,.57f},{.84f,.93f,1}};
        for (int K=0; K<3; K++)
        {
            auto& G = Groups[K];
            C->CreateMeshSection(K,G.Vertices,G.Indices,G.Normals,{}, {}, {},false);
            if (auto* Mat=UMaterialInstanceDynamic::Create(Base,C))
            {
                const FLinearColor Slate[]={{.057f,.108f,.18f},{.19f,.346f,.515f},{.79f,.886f,.97f}};
                Mat->SetVectorParameterValue(TEXT("Color"),(Experiments&FluxLight::Skyline)?Slate[K]:Tones[K]);
                C->SetMaterial(K,Mat);
            }
        }
        AtlasRidge::Shade(*C,Climate,true);
        C->RegisterComponent();
    }

    void Eclipse()
    {
        Frame(FVector::ZeroVector,0);
        FVector Focus(18300,-6460.+District*173,6060.+Mood*869);
        if(Experiments&FluxLight::Skyline)
        {
            const double Azimuth=((District+Climate+Mood)%2?1.:-1.)*(25.+(District%4)*2.);
            constexpr double Heights[]={5180.,4490.,6820.,6090.};
            Focus=FRotator(0,Azimuth,0).RotateVector(FVector(19500.,0.,Heights[Climate]+397.*Mood));
        }
        const FVector View=Focus.GetSafeNormal();
        const FRotator Disc=FRotationMatrix::MakeFromZ(View).Rotator();
        // A partial corona and a line of intermittent flares frame the transit.
        Shape(Focus,{3860,3860,98},(Climate==Ward?Beacon:Lamp)|Distant|Round,Disc);
        Shape(Focus-View*107.+Disc.RotateVector({-49,27,0}),{3690,3690,83},Carbon|Distant|Round,Disc);
        for (int J=0; J<64; J++)
        {
            const FRotator R(0,360.*J/64.,0);
            const FVector Point=Focus+Disc.RotateVector(R.RotateVector({1916,0,0}));
            const double H=117.+86.*FMath::Sin(J*.89)+43.*FMath::Sin(J*.46);
            if (H>75.)
                Shape(Point,{H,57,47},(Climate==Ward?Beacon:Lamp)|Distant,(Disc.Quaternion()*R.Quaternion()).Rotator());
        }
        // Cold motes stream across the atmospheric limb and taper into trails.
        for (int I=0; I<7; I++)
        {
            const FVector P(16730+I*238.,-10700.+I*3134.,4470.+(I%3)*1156.);
            Shape(P,{39,533,37},Mist|Distant|Bolide,FRotator(0,0,-17));
            Shape(P+FVector(0,-264,-81),{74,84,69},Lamp|Distant|Bolide);
        }
    }

    void Convoy()
    {
        // Survey skiffs circle above the highest gateway. Each material is a
        // single rigid instanced batch, so individual hull pieces never tick.
        constexpr int HullStyle=Hull|ConvoyPass|Distant;
        constexpr int EngineStyle=Carbon|ConvoyPass|Distant;
        constexpr int JetStyle=Beacon|ConvoyPass|Distant;
        for (int I=0; I<3; I++)
        {
            const FRotator R(0,120*I+District*7,0);
            Frame(R.RotateVector({6850.+I*516,0,2900.+I*244}),R.Yaw+90);
            Shape({0,0,0},{863,237,171},HullStyle);
            Shape({216,0,80},{287,161,112},EngineStyle,FRotator(-12,0,0));
            Shape({414,0,-11},{162,211,116},EngineStyle,FRotator(-9,0,0));
            Shape({280,0,91},{139,178,29},JetStyle,FRotator(-12,0,0));
            Shape({-82,0,-116},{461,188,136},EngineStyle);
            for (int K : {-1,1})
            {
                Shape({-36,K*271.,7},{198,481,46},HullStyle,FRotator(0,24*K,0));
                Shape({-113,K*439.,32},{329,122,116},EngineStyle);
                Shape({-291,K*439.,32},{32,105,91},JetStyle);
                Shape({-374,K*439.,32},{135,33,34},JetStyle);
                Shape({-315,K*88.,141},{146,37,215},HullStyle,FRotator(-26,0,0));
                Shape({-393,K*83.,0},{134,94,104},EngineStyle);
                Shape({-468,K*83.,0},{19,62,65},JetStyle);
                Shape({-132,K*123.,-31},{330,21,42},EngineStyle);
                for (int J=0; J<4; J++)
                    Shape({-237.+J*68,K*137.,-31},{43,13,19},JetStyle);
            }
        }
    }

    void Highline()
    {
        // Catenary-shaped cable runs hang above the outer ring road, out of
        // reach of jump and dash. The cords trace the boundary against the sky.
        for (int Side=0; Side<4; Side++)
        {
            Frame(FVector::ZeroVector,Side*90);
            for (int I=-3; I<=3; I++)
            {
                const double Y=I*2980.;
                Shape({10568,Y,698},{101,106,1396},Steel|Distant);
                Shape({10568,Y,1290},{284,148,88},Hull|Distant);
                Shape({10421,Y,1276},{24,107,39},Beacon|Distant);
                if (I==3) break;
                const double Span=2980./12.;
                for (int J=0; J<12; J++)
                {
                    const double Gap=J-6.;
                    const double A=891.+Gap*Gap*11.;
                    const double B=891.+(Gap+1.)*(Gap+1.)*11.;
                    const double Mid=(A+B)*.5;
                    const double Tilt=-FMath::RadiansToDegrees(FMath::Atan2(B-A,Span));
                    for (double Z : {0.,58.})
                        Shape({10568,Y+(J+.5)*Span,Mid+Z},{14,FMath::Sqrt(Span*Span+(B-A)*(B-A))+3.,14},Carbon|Distant,FRotator(0,0,Tilt));
                    if (J%3==1)
                    {
                        Shape({10568,Y+J*Span,A-57},{33,41,131},Carbon|Distant);
                        Shape({10568,Y+J*Span,A-146},{56,66,99},J%2?Beacon|Distant:Lamp|Distant);
                    }
                }
            }
        }
    }

    void Weather()
    {
        Frame(FVector::ZeroVector,0);
        constexpr int CountByZone[] = {720,1340,1820,1990};
        const int Particles=CountByZone[Climate]*(Mood==2 ? 12 : Mood==1 ? 8 : 10)/10;
        for (int J=0; J<Particles; J++)
        {
            const FVector P(Random.FRandRange(-10400.f,10400.f),Random.FRandRange(-10400.f,10400.f),Random.FRandRange(0.f,1200.f));
            const double S = Random.FRandRange(1.1f,Climate==Glacier ? 3.7f : 2.8f);
            FVector Size(S,S,S);
            if (Climate==Ward) Size=FVector(1.3,1.3,40.);
            if (Climate==Foundry) Size.Z*=2.5;
            Shape(P,Size,Dust | Drifting, FRotator(0,0,Climate==Ward ? -10 : 25));
        }
    }
};
}

void ClearFluxArena(UWorld* World)
{
    if (!World) return;
    Skystep::ClearWorld(World);
    ReleaseProofroom(World);
    if(auto* Previous=FluxArena::Scenes.Find(World))Previous->SkyFront.Hush();
    if(auto* Old=FluxArena::Scenes.Find(World)){if(Old->Watchtower)Old->Watchtower->Hush();if(Old->Arcade)Old->Arcade->Hush();if(Old->House)Old->House->Hush();if(Old->Estuary)Old->Estuary->Hush();if(Old->Keeper)Old->Keeper->Hush();if(Old->Chambers)Old->Chambers->Loop.Voice.Reset();if(Old->Shrine)Old->Shrine->Loop.Voice.Reset();Old->Air.Hush();Old->Tide.Stop();Old->Station.Stop();Old->Winter.Restore();Old->Courier.Stop();Old->Skies.Loop.Voice.Reset();Old->Plant.Loop.Voice.Reset();Old->Plant.Falls.Reset();}
    for (auto It=FluxArena::Scenes.CreateIterator(); It; ++It)
        if (!It.Key().IsValid() || It.Key().Get()==World) It.RemoveCurrent();
    for (TActorIterator<AActor> It(World); It; ++It)
        if (It->ActorHasTag(TEXT("FluxArena"))) It->Destroy();
}

#include "SummitYard.inl"
#include "VaultYard.inl"
#include "SignalYard.inl"
#include "BasinYard.inl"

namespace BasinPlan
{
FGrove* Locate(UWorld* World)
{
    auto* Scene=World?FluxArena::Scenes.Find(World):nullptr;
    return Scene?Scene->Estuary.Get():nullptr;
}
const FSite* Read(UWorld* World)
{
    const auto* S=Locate(World);
    return S?&S->Site:nullptr;
}
void Set(UWorld* World,int32 Active,int32 Done,int32 Heroic,int32 CompletedMask,int32 SecretsMask,int32 VistaMask,bool RewardReady)
{
    if(auto* S=Locate(World))S->Change(World,Active,Done,Heroic,CompletedMask,SecretsMask,VistaMask,RewardReady);
}
}
#include "TheatreYard.inl"
#include "PassageYard.inl"
#include "WatchYard.inl"

namespace WatchPlan
{
FStage* Locate(UWorld* World)
{
    auto* Scene=World?FluxArena::Scenes.Find(World):nullptr;
    return Scene?Scene->Watchtower.Get():nullptr;
}
const FSite* Read(UWorld* World)
{
    auto* Fort=Locate(World);
    return Fort?&Fort->Site:nullptr;
}
void Set(UWorld* World,int32 HotLaneMask,int32 Round,bool Armed,bool Victory)
{
    if(auto* Fort=Locate(World))Fort->Change(World,HotLaneMask,Round,Armed,Victory);
}
}

namespace PassagePlan
{
FStage* Locate(UWorld* World)
{
    auto* Scene=World?FluxArena::Scenes.Find(World):nullptr;
    return Scene?Scene->Arcade.Get():nullptr;
}
const FSite* Read(UWorld* World)
{
    const auto* Stage=Locate(World);
    return Stage?&Stage->Site:nullptr;
}
void Set(UWorld* World,int32 SwitchMask,bool Heroic,bool OpenGate,bool RewardReady)
{
    if(auto* Stage=Locate(World))Stage->Change(World,SwitchMask,Heroic,OpenGate,RewardReady);
}
bool Open(UWorld* World)
{
    const auto* Stage=Locate(World);
    return Stage&&Stage->Unlocked;
}
}
namespace TheatrePlan
{
FStage* Locate(UWorld* World)
{
    auto* Scene=World?FluxArena::Scenes.Find(World):nullptr;
    return Scene?Scene->House.Get():nullptr;
}
const FSite* Read(UWorld* World)
{
    const auto* Stage=Locate(World);
    return Stage?&Stage->Site:nullptr;
}
void Set(UWorld* World,int32 Cleared,int32 SecretsMask,bool RewardReady)
{
    if(auto* Stage=Locate(World))Stage->Change(World,Cleared,SecretsMask,RewardReady);
}
bool Open(UWorld* World,int32 GateIndex)
{
    const auto* Stage=Locate(World);
    return Stage&&GateIndex>=0&&GateIndex<3&&Stage->Unlocked[GateIndex];
}
}
namespace SignalPlan
{
FTower* LocateTower(UWorld* World)
{
    auto* Site=World?FluxArena::Scenes.Find(World):nullptr;
    return Site?Site->Keeper.Get():nullptr;
}
const FSite* Read(UWorld* World)
{
    const auto* Site=LocateTower(World);
    return Site?&Site->Plan:nullptr;
}
FVector Focus(UWorld* World)
{
    const auto* Site=LocateTower(World);
    return Site?Site->Aim:FVector::ZeroVector;
}
void Set(UWorld* World,int32 Completed,int32 SecretsMask,bool Lit)
{
    if(auto* Site=LocateTower(World))Site->Confirm(Completed,SecretsMask,Lit);
}
}
#include "BreezeSill.inl"
namespace VaultPlan
{
FWorks* Locate(UWorld* World)
{
    const auto* Info=World?FluxArena::Scenes.Find(World):nullptr;
    return Info?Info->Chambers.Get():nullptr;
}
const FRoom* Get(UWorld* World)
{
    const auto* Scene=Locate(World);
    return Scene?&Scene->Plan:nullptr;
}
void Set(UWorld* World,int32 Completed,bool ChestClaimed,bool ExitReady,int32 Lamps,int32 Goal)
{
    if(auto* Scene=Locate(World))Scene->Motion.Set(Completed,ChestClaimed,ExitReady,Lamps,Goal);
}
FString Name(int32 Dungeon,int32 Room)
{
    static const TCHAR* const Series[]={TEXT("Heliograph Spire"),TEXT("Cinder Bore"),TEXT("Dawn Locks")};
    static const TCHAR* const Rooms[]={
        TEXT("Parallax Stair"),TEXT("Shutter Choir"),TEXT("Heliograph Crown"),
        TEXT("Coal Chutes"),TEXT("Helix Kiln"),TEXT("Countershaft"),
        TEXT("Breakwater"),TEXT("Caisson Locks"),TEXT("Dragonfly Pier")
    };
    if(Room<0&&Dungeon>=0&&Dungeon<3)return Series[Dungeon];
    const int Id=Resolve(Dungeon,Room);
    return Valid(Id)?FString(Rooms[Id]):FString();
}
}

namespace SummitPlan
{
FHouse* Find(UWorld* World)
{
    const auto* Info=World?FluxArena::Scenes.Find(World):nullptr;
    return Info?Info->Shrine.Get():nullptr;
}
void Signal(UWorld* World,int32 I,int32 State,float Progress)
{
    if(auto* Stage=Find(World))Stage->Change(World,I,State,Progress);
}
int32 Read(UWorld* World,int32 I)
{
    const auto* Stage=Find(World);
    return Stage&&I>=0&&I<SealCount?Stage->Seals[I].State:0;
}
int32 Venue(UWorld* World)
{
    const auto* Stage=Find(World);
    return Stage?Stage->Zone:-1;
}
}

FString FluxSummitName(int32 Zone)
{
    static const TCHAR* const Names[]={TEXT("Salt Cathedral"),TEXT("Hollow Dynamo"),TEXT("Celestial Loom")};
    return SummitPlan::Valid(Zone)?FString(Names[Zone%3]):FString();
}

void BuildArena(UWorld* World, int32 Seed, int32 Stage,bool Legacy,bool Breakline,bool HighlineEra,bool DriftEra,bool RelayEra,bool UndertowEra,bool LongreachEra,int32 FreshWave,bool RailEra,bool SkyEra,bool CisternEra,int32 EndZone,int32 VaultId,bool Lighthouse,bool Estuary,int32 Theatre,int32 Passage,int32 Watch,bool CanopyEra,bool ZephyrEra,bool Regional,int32 IslandChart,bool Wide,bool BreakshoreEra)
{
    if (!World) return;
    ClearFluxArena(World);
    auto* Owner = World->SpawnActor<AActor>();
    if (!Owner) return;
    Owner->Tags.Add(TEXT("FluxArena"));
    auto* Root = NewObject<USceneComponent>(Owner);
    Owner->SetRootComponent(Root);
    Root->RegisterComponent();
    FluxArena::FYard Yard(Owner,Seed,Stage,Legacy,Breakline,HighlineEra,DriftEra,RelayEra,UndertowEra,LongreachEra,FreshWave,RailEra,SkyEra,CisternEra,CanopyEra,ZephyrEra,Wide,BreakshoreEra);
    Yard.Anim = &FluxArena::Scenes.Add(World);
    const bool Dungeon=VaultPlan::Valid(VaultId);
    const bool Show=Theatre>=0&&Theatre<3;
    const bool Short=Passage>=0&&Passage<9;
    const bool Defense=Watch>=0&&Watch<3;
    const bool Special=Defense||Short||Show||Estuary||Lighthouse||Dungeon||SummitPlan::Valid(EndZone);
    SignalPlan::FScenery Equipment;
    TUniquePtr<BasinPlan::FScenery> Garden;
    TUniquePtr<PassagePlan::FKit> Pass;
    TUniquePtr<WatchPlan::FKit> Garrison;
    TUniquePtr<TheatrePlan::FGallery> Company;
    VaultPlan::FSetting Interior;
    SummitPlan::FAssembly Kit;
    Yard.ShowTradePlates=!Galleria::Classic();
    if(Defense){Garrison=MakeUnique<WatchPlan::FKit>();FluxArena::WatchSites::Raise(Yard,*Garrison,Watch);}
    else if(Short){Pass=MakeUnique<PassagePlan::FKit>();FluxArena::PassageSites::Raise(Yard,*Pass,Passage);}
    else if(Show){Company=MakeUnique<TheatrePlan::FGallery>();FluxArena::RaiseTheatre(Yard,*Company,Theatre);}
    else if(Estuary)
    {
        Garden=MakeUnique<BasinPlan::FScenery>();
        FluxArena::RaiseEstuary(Yard,*Garden);
    }
    else if(Lighthouse)FluxArena::RaiseBeacon(Yard,Equipment);
    else if(Dungeon)FluxArena::RaiseVault(Yard,VaultId,Interior);
    else if(Special)FluxArena::RaiseSanctum(Yard,EndZone,Kit);
    const bool OnIsland=!Special&&BrassIsles::Valid(IslandChart);
    if((Regional||OnIsland)&&!Special)
    {
        Yard.Isles.Id=OnIsland?BrassIsles::Geography(IslandChart):Wildcoast::Plan(Yard.District);
        if(Yard.Isles.Active())
        {
            static constexpr int Weather[]={FluxArena::Foundry,FluxArena::Orbital,FluxArena::Ward,
                                           FluxArena::Foundry,FluxArena::Orbital,FluxArena::Ward};
            Yard.Climate=Weather[Yard.Isles.Kind()];
        }
    }
    Yard.Anim->Zone = Yard.Climate;
    if(OnIsland)Yard.CoastLayout(BrassIsles::Docks[IslandChart]);
    else if(!Special)Yard.Layout();
    Yard.Anim->Detours=Yard.SurveyStops();
    if(BreakshoreEra&&Wide&&!Special&&!OnIsland)Yard.BreakshoreRelays(Yard.Anim->Detours);
    Yard.Anim->Spans=MoveTemp(Yard.Spans);
    Yard.Anim->Sites=MoveTemp(Yard.Sites);
    Yard.Anim->Map = MoveTemp(Yard.Rects);
    Yard.Anim->Roofs=Yard.Roofs;
    Yard.Atmosphere();
    Yard.Anim->SkyFront.Start(Owner,Seed,Yard.District,Yard.Climate,Yard.Mood,
        Breakshore::Coast(Yard.Crosswinds.District),Yard.Anim->Strata);
    if(!Special&&!OnIsland)
        Yard.Anim->Overflight=BreakshoreVista::Assemble(Owner,Yard.District,Yard.Climate,
            Breakshore::Coast(Yard.Crosswinds.District));
    Yard.Frame(FVector::ZeroVector,0);
    const bool SeaFront=Breakshore::Coast(Yard.Crosswinds.District)!=0;
    if(!Special&&!OnIsland)
        Yard.Anim->Convoys=Fairwind::Build(Owner,Yard.District,Breakshore::Coast(Yard.Crosswinds.District),Yard.Mood);
    if(!Special){Yard.Floor();if(!SeaFront)Yard.Runway();}
    Yard.Perimeter();
    if(!Special&&!Yard.Isles.Active()&&!SeaFront)for (int Side=0; Side<4; Side++) Yard.Gate(Side);
    if (!Defense&&!Short&&!SeaFront&&!Yard.Isles.Active()&&Yard.Climate==FluxArena::Glacier) Yard.Mountains();
    if(!Special&&!Yard.Isles.Active()&&!SeaFront)Yard.Highline();
    if(Yard.Service.Present())
    {
        Yard.Guideway();
        Yard.Anim->Traffic.Build(Owner,Yard.Service);
    }
    else if(!Special&&!SeaFront&&!Yard.Isles.Active()&&!Yard.Cistern.Present()&&!Yard.SkyPlan.Present()&&!Yard.RailPlan.Present())Yard.Convoy();
    if(!Special&&!SeaFront&&!Yard.Isles.Active())Yard.Eclipse();
    auto& Air=Yard.Anim->Air;
    if(!Special&&Air.Begin(Owner,Seed,Yard.Climate,Yard.Anim->WindStrength))Yard.Weather();
    else if(Air.Actual)
    {
        for(const auto& Pair:Yard.Batches)
            if(!(Pair.Key&(FluxArena::LocalFx|FluxArena::Moving|FluxArena::ConvoyPass)))
                Air.Cover(Pair.Value,(Pair.Key&FluxArena::Solid)!=0);
        // Keep the sheltered stop ring, coloured route pads and plate
        // indicators clear. Arcglass has a full-length vaulted canopy.
        if(Yard.Service.Present())
            for(int32 I:{0,1})
            {
                const FVector P=RelayTransit::FLine::Station(I);
                if(Yard.Service.Id==1)Air.Protect(P,806.,2775.,2210.);
                else Air.Protect(P,400.,400.,375.);
            }
        for(const FVector& P:Yard.Anim->Sites)Air.Protect(P,112.,112.,164.);
        for(const FDriftPlate& Plate:Yard.Anim->Plates)Air.Protect(Plate.Pad,146.,146.,198.);
        if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicBreeze"))
#if !UE_BUILD_SHIPPING
            ||FParse::Param(FCommandLine::Get(),TEXT("FluxBreezeTrial"))
#endif
          )
            FluxArena::BreezeSills(Yard,Air.Pattern.Sky,Air.Breeze.Choice);
        Air.Breeze.Begin(Owner,Yard.Climate,Air.Actual);
        Air.Seal();
    }
    Yard.BuildFixtures();
    Yard.Finish();
    if(!Defense&&!Short&&!Show&&!Estuary&&!Lighthouse&&(Dungeon||SummitPlan::Live(EndZone)))
    {
        const auto* SteelFrames=Yard.Batches.Find(FluxArena::Steel|FluxArena::Solid);
        const auto* HullFrames=Yard.Batches.Find(FluxArena::Hull|FluxArena::Solid);
        const TArray<FTransform> Empty;
        Cartouche::Fit(Owner,Dungeon?VaultId/3:3+EndZone,SteelFrames?*SteelFrames:Empty,HullFrames?*HullFrames:Empty);
    }
#if !UE_BUILD_SHIPPING
    Yard.Anim->KerbPlaces=MoveTemp(Yard.Kerbs.Sites);
#endif
    if(!Special)
        Yard.Anim->Extractors.Build(Owner,Yard.GalleryBlocks.Sites,Yard.Anim->Map,Yard.Batches,Yard.District,Yard.Climate,
            FluxArena::Solid,FluxArena::Round,FluxArena::LocalFx|FluxArena::Moving|FluxArena::ConvoyPass|FluxArena::Drifting);
    Yard.GalleryBlocks.Build(Owner);
    Yard.Anim->Blocks=MoveTemp(Yard.GalleryBlocks);
    if(Garrison){
        Yard.Anim->Watchtower=MakeShared<WatchPlan::FStage>();
        Yard.Anim->Watchtower->Build(Owner,*Garrison);
    }else if(Pass){
        Yard.Anim->Arcade=MakeShared<PassagePlan::FStage>();
        Yard.Anim->Arcade->Build(Owner,*Pass);
    }else if(Company){
        Yard.Anim->House=MakeShared<TheatrePlan::FStage>();
        Yard.Anim->House->Build(Owner,*Company);
    }
    else if(Garden)
    {
        Yard.Anim->Estuary=MakeShared<BasinPlan::FGrove>();
        Yard.Anim->Estuary->Build(Owner,*Garden);
    }
    else if(Lighthouse)
    {
        Yard.Anim->Keeper=MakeShared<SignalPlan::FTower>();
        Yard.Anim->Keeper->Build(Owner,Equipment);
    }
    else if(Dungeon)
    {
        Yard.Anim->Chambers=MakeShared<VaultPlan::FWorks>();
        Yard.Anim->Chambers->Build(Owner,Interior);
    }
    else if(Special)
    {
        Yard.Anim->Shrine=MakeShared<SummitPlan::FHouse>();
        Yard.Anim->Shrine->Begin(Owner,EndZone,Kit);
    }
    else if(!Yard.Isles.Active()&&!SeaFront)Yard.Anim->Panorama.Build(Owner,Yard.Climate,Yard.District,Yard.Mood,(Yard.Experiments&FluxLight::Skyline)!=0);
    if(Yard.Basin.Present())Yard.Anim->Tide.Begin(Owner,MoveTemp(Yard.Basin));
    if(Yard.Reach.Present())Yard.Anim->Station.Begin(Owner,MoveTemp(Yard.Reach));
    if(Yard.Belfries.Active())Yard.Anim->Bells.Start(Owner,Yard.Belfries);
    if(Yard.Junction.Active())Yard.Anim->Exchange.Start(Owner,Yard.Junction);
    if(Yard.Weatherworks.Ready())Yard.Anim->Waters.Start(Owner,Yard.Weatherworks);
    if(Yard.Crosswinds.Num>0)Yard.Anim->Windlasses.Start(Owner,Yard.Crosswinds);
    if(Yard.Isles.Active())Yard.Anim->Regions.Start(Owner,MoveTemp(Yard.Isles));
    if(Yard.Cistern.Present())Yard.Anim->Plant.Begin(Owner,MoveTemp(Yard.Cistern));
    if(Yard.SkyPlan.Present())Yard.Anim->Skies.Begin(Owner,MoveTemp(Yard.SkyPlan));
    if(Yard.RailPlan.Present())Yard.Anim->Courier.Begin(Owner,MoveTemp(Yard.RailPlan));
    if(Yard.Polar.Id>=0)Yard.Anim->Winter.Begin(Owner,MoveTemp(Yard.Polar),Yard.Ribs);
    Yard.Anim->Advance(0.f);
    Air.Tick(World,0.);
}

const TArray<Galleria::FSite>* Galleria::Probe(UWorld* World)
{
    auto* Scene=FluxArena::Scenes.Find(World);
    return Scene?&Scene->Blocks.Sites:nullptr;
}
#if !UE_BUILD_SHIPPING
const TArray<Kerbworks::FSite>* Kerbworks::Probe(UWorld* World)
{
    const auto* Scene=FluxArena::Scenes.Find(World);
    return Scene?&Scene->KerbPlaces:nullptr;
}
#if WITH_DEV_AUTOMATION_TESTS
bool Airworks::Witness(int32 Wave,int32& District,FSchedule& Planned)
{
    FluxArena::FYard Yard(nullptr,757+Wave*7919,Wave,false,false,false,false,false,false,false,Wave,false,false,false,false,false,true,true);
    Yard.Layout();
    Yard.Perimeter();
    District=Yard.District;
    const auto RandomBefore=Yard.Random.GetCurrentSeed();
    Casting::SurveyWalls(Planned,Yard.GalleryBlocks.Sites,Yard.Rects,Yard.Batches,Yard.District,Yard.Climate,
        FluxArena::Solid,FluxArena::Round,FluxArena::LocalFx|FluxArena::Moving|FluxArena::ConvoyPass|FluxArena::Drifting);
    return RandomBefore==Yard.Random.GetCurrentSeed();
}
#endif
const Airworks::FPlant* Airworks::Probe(UWorld* World)
{
    const auto* Scene=FluxArena::Scenes.Find(World);
    return Scene?&Scene->Extractors:nullptr;
}
const Nightglass::FPanorama* Nightglass::Probe(UWorld* World)
{
    const auto* Scene=FluxArena::Scenes.Find(World);
    return Scene?&Scene->Panorama:nullptr;
}
const FluxAir::FField* FluxWeatherProbe(UWorld* World)
{
    const auto* Scene=FluxArena::Scenes.Find(World);
    return Scene?&Scene->Air:nullptr;
}
const Fairwind::FReach* Fairwind::Probe(UWorld* World)
{
    const auto* Scene=FluxArena::Scenes.Find(World);
    return Scene?Scene->Convoys.Get():nullptr;
}
const BreakshoreVista::FDisplay* BreakshoreVista::Probe(UWorld* World)
{
    const auto* Scene=FluxArena::Scenes.Find(World);
    return Scene?Scene->Overflight.Get():nullptr;
}
#endif

FString FluxFreshDistrictName(int32 Campaign,int32 Wave)
{
    return FluxDistrictName(int32(uint32(Campaign)+uint32(Wave)*7919u),false,false,false,false,false,false,false,Wave,false,false,false,false,false,true,true);
}

FString FluxDistrictName(int32 Seed,bool Legacy,bool Breakline,bool HighlineEra,bool DriftEra,bool RelayEra,bool UndertowEra,bool LongreachEra,int32 FreshWave,bool RailEra,bool SkyEra,bool CisternEra,bool CanopyEra,bool ZephyrEra,bool Wide,bool BreakshoreEra)
{
    return WayfindingTitle(FluxArena::DistrictOf(Seed,Legacy,Breakline,HighlineEra,DriftEra,RelayEra,UndertowEra,LongreachEra,FreshWave,RailEra,SkyEra,CisternEra,CanopyEra,ZephyrEra,Wide,BreakshoreEra));
}

static FString WayfindingTitle(int32 Plan)
{
    static const TCHAR* Names[] = { TEXT("Crossroads"), TEXT("Freight Row"), TEXT("The Commons"), TEXT("Switchback"), TEXT("Arcade"),
        TEXT("Slipstream"), TEXT("Ring Road"), TEXT("Tangle Market"), TEXT("Overpass"), TEXT("Twin Spires"),
        TEXT("Canopy Walk"), TEXT("Breakwater"), TEXT("Meridian"), TEXT("Old Quarter"), TEXT("Substation"), TEXT("Glassworks"),
        TEXT("Aster Yard"), TEXT("Railhead"), TEXT("Aqueduct"), TEXT("Reliquary"),
        TEXT("Windfarm"), TEXT("Sunken Court"), TEXT("Signal Hill"), TEXT("Halo"),
        TEXT("Lantern Court"), TEXT("Floodgate"), TEXT("Dry Dock"), TEXT("Helix Station"),
        TEXT("Archive"), TEXT("Furnace Mile"), TEXT("Sky Garden"), TEXT("Relay Keep"),
        TEXT("Kestrel Dam"), TEXT("Star Loom"), TEXT("Saffron Viaduct"), TEXT("Orchid Reactor"),
        TEXT("Tideglass Terminal"), TEXT("Meridian Forge"), TEXT("Choir Vault"), TEXT("Parallax Exchange"),
        TEXT("Switchyard"), TEXT("Arcglass"), TEXT("Levity Quay"), TEXT("Summit Cable"),
        TEXT("Bellwater"), TEXT("Sounding Lock"), TEXT("Sun Choir"), TEXT("Argent Steps"),
        TEXT("Lantern Root"), TEXT("Violet Hollow"), TEXT("Cobalt Spring"), TEXT("Ash Weir"),
        TEXT("Lattice Falls"), TEXT("Orchid Exchange"), TEXT("Siphon Nine"), TEXT("The Drowned Archive"),
        TEXT("Flint Scaffold"), TEXT("The Ballast Works"), TEXT("Rust Needle"), TEXT("Cinder Launch"),
        TEXT("Bellweather Court"), TEXT("Signal Psalter"), TEXT("Prayer of Glass"), TEXT("Zenith Observatory"),
        TEXT("Packbreaker Pier"), TEXT("Lantern Drydock"), TEXT("Narwhal Lock"), TEXT("Ghostwater Berths"),
        TEXT("Parallax Ridge"), TEXT("Hush Telescope"), TEXT("Polar Archive"), TEXT("Echo Transit"),
        TEXT("Scalded Moraine"), TEXT("Obsidian Works"), TEXT("Bore Nine"), TEXT("Steam Cathedral"),
        TEXT("Crosswind Yards"), TEXT("Kitewright House"), TEXT("Sled Exchange"), TEXT("Gale Observatory"),
        TEXT("Tea Stair"), TEXT("Papyrus Lock"), TEXT("Canopy Silo"), TEXT("Pearled Weir"),
        TEXT("Glass Orchard"), TEXT("Clover Exchange"), TEXT("Sunken Bogies"), TEXT("Magnet Reef"),
        TEXT("Brake Kilns"), TEXT("Last Coupling"), TEXT("Crane Hollow"), TEXT("Oxide Fan"),
        TEXT("Index Sound"), TEXT("Lantern Pens"), TEXT("Tidal Scriptorium"), TEXT("Seal Vault"),
        TEXT("Inkwell Dock"), TEXT("Librarian's Cut"), TEXT("Parallax Reach"), TEXT("Umbra Flight"),
        TEXT("Eventide Mirror"), TEXT("Gold Horizon"), TEXT("Zenith Laboratory"), TEXT("Quiet Aperture"),
        TEXT("Spice Ribbon"), TEXT("Dumpling Steps"), TEXT("Juniper Stage"), TEXT("Kite Race"),
        TEXT("Lantern Loom"), TEXT("Ember Arcade"), TEXT("Mosaic Spring"), TEXT("Riven Cistern"),
        TEXT("Marble Stoa"), TEXT("Sunken Calder"), TEXT("Chalk Cascade"), TEXT("Pearl Arcade"),
        TEXT("Graft Terrace"), TEXT("Sky Apiary"), TEXT("Windfall Press"), TEXT("Lantern Pear"),
        TEXT("Root Market"), TEXT("Nectar Exchange"), TEXT("Orbit Index"), TEXT("Indigo Meridian"),
        TEXT("Glass Eclipse"), TEXT("Nebula Atlas"), TEXT("Sable Refractor"), TEXT("Zenith Folio"),
        TEXT("Buoy Court"), TEXT("Chain Locks"), TEXT("Tidal Hospice"), TEXT("Ferrymen's Cross"),
        TEXT("Deep Arcade"), TEXT("Sundial Gate"), TEXT("Falling Hours"), TEXT("Summer Cistern"),
        TEXT("Meridian Steps"), TEXT("Fountain Theater"),
        TEXT("Palm Exchange"), TEXT("Lily Lanterns"), TEXT("Greenhouse Spiral"),
        TEXT("Petal Press"), TEXT("Copper Trellis"), TEXT("Firewheel Court"),
        TEXT("Porcelain Mile"), TEXT("Glaze Works"), TEXT("Crucible Row"),
        TEXT("Seville Canopy"), TEXT("Orange Freight"), TEXT("Sunfruit Crossing"),
        TEXT("Lucent Spillway"), TEXT("Diver Walk"), TEXT("Ripple Stair"),
        TEXT("Pavilion of Rain"), TEXT("Cinnabar Wharf"), TEXT("Spool Bridge"),
        TEXT("Pennant Cut"), TEXT("Threadbare Pier"), TEXT("Mint Gear Row"),
        TEXT("Turbine Steps"), TEXT("Weather Needle"), TEXT("Blue Alloy Loft"),
        TEXT("Sundial Walk"), TEXT("Prism Barracks"), TEXT("The Crescent"),
        TEXT("Noon Chapel"), TEXT("Aureate Cut"), TEXT("Mosaic Parade"),
        TEXT("Ballast Quay"), TEXT("Three Locks"), TEXT("Brine Mill"),
        TEXT("Chime Foundry"), TEXT("Split Keel"), TEXT("Sounding Yard"),
        TEXT("Velvet Court"), TEXT("Fig Market"), TEXT("Violet Pavilion"),
        TEXT("Hanging Lights"), TEXT("Tamarind Rows"), TEXT("Moonlit Bower"),
        TEXT("Copper Terminus"), TEXT("Scissor Cut"), TEXT("Roundhouse Mile"), TEXT("Eastbound Shed"),
        TEXT("Rain Lily Works"), TEXT("Lotus Cascade"), TEXT("Clearwater Walk"), TEXT("Iris Arcade"),
        TEXT("Highwave Relay"), TEXT("Storm Gable"), TEXT("Aerial Exchange"), TEXT("Echo Bluff") };
    static_assert(UE_ARRAY_COUNT(Names)==Rainfront::First);
    if(Breakshore::Present(Plan))return ANSI_TO_TCHAR(Breakshore::Atlas[Plan-Breakshore::First].Name);
    if(Rainfront::Present(Plan))return ANSI_TO_TCHAR(Rainfront::Atlas[Plan-Rainfront::First].Name);
    return Names[Plan];
}

FString FluxBiomeLabel(int32 Stage,int32 Seed,bool Legacy,bool Breakline,bool HighlineEra,bool DriftEra,bool RelayEra,bool UndertowEra,bool LongreachEra,int32 FreshWave,bool RailEra,bool SkyEra,bool CisternEra,bool CanopyEra,bool ZephyrEra,bool Wide,bool BreakshoreEra)
{
    const int Id=FluxArena::DistrictOf(Seed,Legacy,Breakline,HighlineEra,DriftEra,RelayEra,UndertowEra,LongreachEra,FreshWave,RailEra,SkyEra,CisternEra,CanopyEra,ZephyrEra,Wide,BreakshoreEra);
    if(Id<FluxLegacyDistrictCount)return FluxBiomeName(Stage);
    if(Breakshore::Present(Id))return ANSI_TO_TCHAR(Breakshore::Names[Breakshore::Region(Id)]);
    if(Rainfront::Present(Id))return ANSI_TO_TCHAR(Rainfront::Regions[Rainfront::Region(Id-Rainfront::First)]);
    if(Id>=Crossrail::First){
        static const TCHAR* const Region[]={TEXT("Switchback Depot"),TEXT("Glassfen"),TEXT("Signal Cliffs")};
        return Region[(Id-Crossrail::First)/4];
    }
    if(Id>=Causeway::First){
        static const TCHAR* const Region[]={TEXT("Solar Cloisters"),TEXT("Tidal Machines"),TEXT("Night Orchard")};
        return Region[(Id-Causeway::First)/6];
    }
    if(Id>=Zephyr::First){
        static const TCHAR* const Terraces[]={TEXT("Mother-of-Pearl Gardens"),TEXT("Red Kite Reach"),TEXT("Verdigris Works")};
        return Terraces[(Id-Zephyr::First)/4];
    }
    if(Id>=Glasshouse::First){
        static const TCHAR* const Biomes[]={TEXT("Glass Palms"),TEXT("Copper Bloom"),TEXT("Ceramic Kilns"),TEXT("Citrus Gantries")};
        return Biomes[(Id-Glasshouse::First)/3];
    }
    if(Id>=Waterway::First)return Id<Waterway::First+5?TEXT("Tidal Reservoir"):TEXT("Sun Clock");
    if(Id>=Skyvault::First)
    {
        static const TCHAR* Courts[]={TEXT("Vermilion Fair"),TEXT("Limestone Baths"),TEXT("Cloud Orchard"),TEXT("Ink Observatory")};
        return Courts[(Id-Skyvault::First)/6];
    }
    if(Id>=Railhead::First)
    {
        static const TCHAR* Coasts[]={TEXT("Verdant Terraces"),TEXT("Wreck Salt"),TEXT("Scriptorium Deep"),TEXT("Eventide Array")};
        return Coasts[(Id-Railhead::First)/6];
    }
    if(Id>=Whitecap::First)
    {
        static const TCHAR* IceNames[]={TEXT("Floe Harbor"),TEXT("Aurora Array"),TEXT("Thermal Rift"),TEXT("Kite Stations")};
        return IceNames[(Id-Whitecap::First)/4];
    }
    if(Id>=Longreach::First)
    {
        static const TCHAR* Families[]={TEXT("Canopy Aqueduct"),TEXT("Mountain Driver"),TEXT("Summit Monastery")};
        return Families[(Id-Longreach::First)/4];
    }
    if(Id>=Undertow::First)
    {
        static const TCHAR* Families[]={TEXT("Abyssal Reach"),TEXT("Salt Expanse"),TEXT("Bloom Caverns"),TEXT("Caldera Rim")};
        return Families[(Id-Undertow::First)/2];
    }
    static const TCHAR* Names[]={TEXT("Amber Reach"),TEXT("Copper Delta"),TEXT("Polar Dusk"),TEXT("Jade Night")};
    return Names[FluxArena::ZoneOf(Stage)];
}

TArray<FVector> FluxSurveySites(UWorld* World)
{
    if(const auto* Scene=FluxArena::Scenes.Find(World))return Scene->Detours;
    return {};
}

TArray<FVector> FluxObjectiveSites(UWorld* World)
{
    if (const auto* Scene=FluxArena::Scenes.Find(World)) return Scene->Sites;
    return {};
}

const TArray<FFluxMapRect>& FluxMap(UWorld* World)
{
    static const TArray<FFluxMapRect> Empty;
    const auto* Scene = FluxArena::Scenes.Find(World);
    return Scene ? Scene->Map : Empty;
}

const TArray<FTransform>& FluxBraziers(UWorld* World)
{
    static const TArray<FTransform> Empty;
    const auto* Scene=FluxArena::Scenes.Find(World);
    return Scene?Scene->Fixtures[0]:Empty;
}

FVector FluxSpawn(UWorld* World,int32 Index)
{
    const int32 I = ((Index%24)+24)%24;
    return FRotator(0,90*(I%4),0).RotateVector(FVector(FluxArena::Entry,(I/4)*3320-8300,0));
}

FString FluxBiomeName(int32 Stage)
{
    static const TCHAR* Names[] = {TEXT("Orbital Dock"), TEXT("Cinderworks"), TEXT("Frostline"), TEXT("Neon Ward")};
    return Names[FluxArena::ZoneOf(Stage)];
}

void FluxWorldImpact(UWorld* World, FVector Point, FVector Normal, float Power)
{
    if (auto* Scene=FluxArena::Scenes.Find(World)){
        if(Scene->Windlasses.Ocean&&Scene->Windlasses.Ripple(Point,Normal,Power))return;
        Scene->Burst(Point,Normal,Power);
    }
}

const TArray<FDriftPlate>& FluxPlates(UWorld* World)
{
    static const TArray<FDriftPlate> Empty;
    if(const auto* Scene=FluxArena::Scenes.Find(World))return Scene->Plates;
    return Empty;
}
int32 FluxConsumePlateCue(UWorld* World)
{
    if(auto* Scene=FluxArena::Scenes.Find(World))
    {
        const int32 Cue=Scene->PlateCue;
        Scene->PlateCue=0;
        return Cue;
    }
    return 0;
}

float Mainsail::Breeze(UWorld* World)
{
    const auto* Scene=World?FluxArena::Scenes.Find(World):nullptr;
    if(!Scene)return 0.f;
    return float(Scene->WindStrength*Scene->SkyFront.State.Wind);
}

const RelayTransit::FTraffic* FluxTraffic(UWorld* World)
{
    const auto* Scene=FluxArena::Scenes.Find(World);
    return Scene&&Scene->Traffic.Route.Present()?&Scene->Traffic:nullptr;
}
bool FluxInterceptBolt(UWorld* World,FVector Pawn,FVector At)
{
    auto* Scene=FluxArena::Scenes.Find(World);
    return Scene&&Scene->Traffic.Route.Present()&&Scene->Traffic.Absorb(World,Pawn,At);
}

Breakshore::FStage* Breakshore::Find(UWorld* World)
{
    auto* Scene=World?FluxArena::Scenes.Find(World):nullptr;
    return Scene&&Scene->Windlasses.Sites.Num>0?&Scene->Windlasses:nullptr;
}

Rainfront::FStage* Rainfront::Find(UWorld* World)
{
    auto* Scene=World?FluxArena::Scenes.Find(World):nullptr;
    return Scene&&Scene->Waters.Sites.Ready()?&Scene->Waters:nullptr;
}

Crossrail::FExchange* Crossrail::Find(UWorld* World)
{
    auto* Scene=World?FluxArena::Scenes.Find(World):nullptr;
    return Scene&&Scene->Exchange.Sites.Active()?&Scene->Exchange:nullptr;
}

Wildcoast::FStage* Wildcoast::Find(UWorld* World)
{
    auto* Scene=FluxArena::Scenes.Find(World);
    return Scene&&Scene->Regions.SitesPlan.Active()?&Scene->Regions:nullptr;
}
Causeway::FCourts* Causeway::Find(UWorld* World)
{
    auto* Scene=World?FluxArena::Scenes.Find(World):nullptr;
    return Scene&&Scene->Bells.Sites.Active()?&Scene->Bells:nullptr;
}

Waterway::FPlant* FluxWaterway(UWorld* World)
{
    auto* Scene=FluxArena::Scenes.Find(World);
    return Scene&&Scene->Plant.Plan.Present()?&Scene->Plant:nullptr;
}

FCistern* FluxCistern(UWorld* World)
{
    auto* Scene=FluxArena::Scenes.Find(World);
    return Scene&&Scene->Plant.Plan.Present()?&Scene->Plant.Plan:nullptr;
}

Skyvault::FSpans* FluxSkyvault(UWorld* World)
{
    auto* Scene=FluxArena::Scenes.Find(World);
    return Scene&&Scene->Skies.Plan.Present()?&Scene->Skies:nullptr;
}
Railhead::FLine* FluxRailhead(UWorld* World)
{
    auto* Scene=FluxArena::Scenes.Find(World);
    return Scene&&Scene->Courier.Plan.Present()?&Scene->Courier:nullptr;
}
Whitecap::FWeather* FluxWinter(UWorld* World)
{
    auto* Scene=FluxArena::Scenes.Find(World);
    return Scene&&Scene->Winter.On()?&Scene->Winter:nullptr;
}
bool FluxIceRoof(UWorld* World,FVector Position)
{
    const auto* Scene=FluxArena::Scenes.Find(World);
    return Scene&&Scene->Roofs.Sheltered(Position);
}

Longreach::FStation* FluxWind(UWorld* World)
{
    auto* Scene=FluxArena::Scenes.Find(World);
    return Scene&&Scene->Station.Plan.Present()?&Scene->Station:nullptr;
}
Undertow::FMachine* FluxTides(UWorld* World)
{
    auto* Scene=FluxArena::Scenes.Find(World);
    return Scene&&Scene->Tide.Plan.Present()?&Scene->Tide:nullptr;
}

void FluxAperture::Apply(UWorld* World,int32 StyleId)
{
    if(auto* Scene=FluxArena::Scenes.Find(World))Scene->Lighting.Set(StyleId);
}
#if !UE_BUILD_SHIPPING
bool FluxAperture::Verify(UWorld* World,int32 StyleId)
{
    const auto* Scene=FluxArena::Scenes.Find(World);
    return Scene&&Scene->Lighting.Check(StyleId);
}
#endif

void TickArena(UWorld* World, float Dt)
{
    if (Dt > 0)
        if (auto* Scene=FluxArena::Scenes.Find(World))
        {
#if !UE_BUILD_SHIPPING
            if(Scene->Air.FixedStep)Dt=1.f/60.f;
#endif
            Scene->Advance(Dt);
            if(Scene->Bells.Sites.Active())Scene->Bells.Advance(World,Dt);
            if(Scene->Regions.SitesPlan.Active())Scene->Regions.Tick(World,Dt);
            if(Scene->Exchange.Sites.Active())Scene->Exchange.Advance(World,Dt);
            if(Scene->Waters.Sites.Active())Scene->Waters.Advance(World,Dt);
            if(Scene->Windlasses.Sites.Num>0)Scene->Windlasses.Advance(Dt);
            if(Scene->Shrine)Scene->Shrine->Advance(World,Dt);
            if(Scene->Estuary)Scene->Estuary->Tick(World,Dt);
            if(Scene->Arcade)Scene->Arcade->Tick(World,Dt);
            if(Scene->Watchtower)Scene->Watchtower->Tick(World,Dt);
            if(Scene->House)Scene->House->Tick(World,Dt);
            if(Scene->Keeper)Scene->Keeper->Tick(World,Dt);
            if(Scene->Chambers)Scene->Chambers->Advance(World,Dt);
            Scene->Panorama.Advance(Scene->Time);
            Scene->Extractors.Step(World,Dt);
            Scene->Strata.Advance(Scene->Time);
            Scene->Air.Tick(World,Scene->Time);
            if(Scene->Tide.Plan.Present())Scene->Tide.Advance(World,Dt);
            Scene->StepPlates(World,Dt);
            if(Scene->Plant.Plan.Present()){Scene->Plant.Wind.Force=Scene->WindStrength;Scene->Plant.Step(World,Dt);}
            if(Scene->Station.Plan.Present())Scene->Station.Advance(World,Dt);
            if(Scene->Traffic.Route.Present())Scene->Traffic.Advance(World,Dt);
        }
}

int32 FFluxNav::Cell(FVector P)
{
    const int32 X = FMath::Clamp(FMath::RoundToInt(P.X/Spacing)+W/2,0,W-1);
    const int32 Y = FMath::Clamp(FMath::RoundToInt(P.Y/Spacing)+W/2,0,W-1);
    return Y*W+X;
}

FVector FFluxNav::Center(int32 I)
{
    return FVector((I%W-W/2)*Spacing,(I/W-W/2)*Spacing,0);
}

void FFluxNav::Init(UWorld* World)
{
    Barriers.Reset();
    Spans.Reset();Height.Reset();LoftZ.Reset();
    if(const auto* Scene=FluxArena::Scenes.Find(World)) Spans=Scene->Spans;
    CachedStart = INDEX_NONE;
    Blocked.Init(0,W*W);
    Next.Init(INDEX_NONE,W*W);
    Queue.Reset(W*W);
    // Read only arena collision. This excludes temporary effects and live pawns.
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("FluxArena"))) continue;
        TInlineComponentArray<UInstancedStaticMeshComponent*> Parts;
        It->GetComponents(Parts);
        for (auto* Mesh : Parts)
        {
            if (Mesh->ComponentHasTag(TEXT("HighDeck"))) continue;
            if (!Mesh->IsCollisionEnabled() || Mesh->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block) continue;
            for (int I=0; I<Mesh->GetInstanceCount(); I++)
            {
                FTransform T;
                if (!Mesh->GetInstanceTransform(I,T,true)) continue;
                MarkCover(T);
            }
        }
    }
}

void FFluxNav::MarkCover(const FTransform& T)
{
    PrepareLayers();
    const FVector P = T.GetLocation();
    if(LoftZ.Num())
    {
        const FVector H=T.GetRotation().RotateVector(T.GetScale3D()*50.).GetAbs();
        const int A=Cell(P-H-FVector(54.)),B=Cell(P+H+FVector(54.));
        for(int Y=A/W;Y<=B/W;++Y)for(int X=A%W;X<=B%W;++X)
        {
            const int I=Y*W+X;
            const double Top=LoftZ[I]*8.;
            if(Blocked[Sheet+I]!=2&&P.Z+H.Z>Top+4.&&P.Z-H.Z<Top+190.)Blocked[Sheet+I]=1;
        }
    }
    else if(Height.Num()&&P.Z+T.GetScale3D().Z*50.>516.&&P.Z-T.GetScale3D().Z*50.<702.)
    {
        const FVector Extent=T.GetRotation().RotateVector(T.GetScale3D()*50.).GetAbs()+FVector(54.);
        const int A=Cell(P-Extent),B=Cell(P+Extent);
        for(int Y=A/W;Y<=B/W;++Y)for(int X=A%W;X<=B%W;++X)
            if(Blocked[Sheet+Y*W+X]!=2)Blocked[Sheet+Y*W+X]=1;
    }
    if (P.Z <= 0 || P.Z - T.GetScale3D().Z*50. >= 190) return;
    // All solids are grid-aligned quarter turns. Cylinders use a conservative AABB.
    const FVector Half = T.GetRotation().RotateVector(T.GetScale3D()*50.).GetAbs()+FVector(54.);
    // Preserve sub-cell cover for a target whose capsule hugs a wall.
    // Keep 30 cm of its 34 cm radius to tolerate physics contact offsets.
    Barriers.Add(FBarrier{P.X,P.Y,Half.X-24.,Half.Y-24.});
    const int Min = Cell(P-Half), Max = Cell(P+Half);
    for (int Y=Min/W; Y<=Max/W; Y++)
        for (int X=Min%W; X<=Max%W; X++)
            Blocked[Y*W+X] = 1;
}

// Layer 0 carries the original streets and the solid ramps. Layer 1
// contains only the chambers' overlapping decks. An absent deck is marked
// 2, distinct from an occupied deck cell, so an edge cannot fall through.
void FFluxNav::PrepareLayers()
{
    if(!Layered()||Blocked.Num()==2*Sheet)return;
    Height.Init(0,Sheet);
    // Only the detached lantern and its two bridges need a variable top.
    // They never overlap the first gallery, so two sheets are sufficient.
    for(const auto& S:Spans)if(S.Layer>=3){LoftZ.Init(64,Sheet);break;}
    Blocked.Init(0,2*Sheet);
    for(int I=Sheet;I<2*Sheet;++I)Blocked[I]=2;
    for(const auto& S:Spans)
    {
        if(S.Layer==4)
        {
            const FVector Side(-S.Axis.Y,S.Axis.X,0);
            for(int I=0;I<=32;++I)for(int K=-7;K<=7;++K)
            {
                const int Index=Cell(S.Center+S.Axis*(I*64.)+Side*(K*64.));
                Blocked[Sheet+Index]=0;
                LoftZ[Index]=uint8(64+2*I);
            }
        }
        else if(S.Layer==1||S.Layer==3)
        {
            const int A=Cell(S.Center-FVector(512.)),B=Cell(S.Center+FVector(512.));
            for(int Y=A/W;Y<=B/W;++Y)for(int X=A%W;X<=B%W;++X)
            {
                Blocked[Sheet+Y*W+X]=0;
                if(S.Layer==3)LoftZ[Y*W+X]=128;
            }
        }
        else if(S.Layer==2)
        {
            const FVector Side(-S.Axis.Y,S.Axis.X,0);
            for(int I=0;I<=36;++I)for(int K=-7;K<=7;++K)
            {
                const int Index=Cell(S.Center+S.Axis*(I*64.)+Side*(K*64.));
                // The back of the ramp is solid, also underneath its lip.
                if(I>=32)Blocked[Index]=1;
                else Height[Index]=uint8(I*2);
            }
        }
    }
}

int FFluxNav::Node(FVector P) const
{
    const int I=Cell(P);
    if(Height.Num()&&P.Z>=384.&&Blocked[Sheet+I]!=2&&(!LoftZ.Num()||P.Z>=LoftZ[I]*8.-128.))return Sheet+I;
    return I;
}
FVector FFluxNav::Site(int I) const
{
    FVector P=Center(I%Sheet);
    if(Height.Num())P.Z=I>=Sheet?(LoftZ.Num()?LoftZ[I-Sheet]*8.:512.):Height[I]*8.;
    return P;
}

// Resolve adjacent horizontal cells at their actual elevations. This is
// also the only permitted connection across the two nav sheets.
int FFluxNav::Resolve(int From,int To) const
{
    if(To<0||To>=Sheet)return INDEX_NONE;
    if(LoftZ.Num()){
        // Crossing sheets is legal only at a true grade seam. Without
        // this check a diagonal shortcut could walk through a ramp soffit.
        const int OriginZ=From>=Sheet?LoftZ[From-Sheet]:Height[From];
        if(!Blocked[Sheet+To]&&FMath::Abs(OriginZ-int(LoftZ[To]))<=2)return Sheet+To;
        if(!Blocked[To]&&FMath::Abs(OriginZ-int(Height[To]))<=2)return To;
        return INDEX_NONE;
    }
    if(From>=Sheet)
    {
        if(!Blocked[To+Sheet])return To+Sheet;
        if(!Blocked[To]&&Height[To]>=62)return To;
        return INDEX_NONE;
    }
    if(!Blocked[To]&&FMath::Abs(int(Height[From])-int(Height[To]))<=2)return To;
    return Height[From]>=62&&!Blocked[To+Sheet]?To+Sheet:INDEX_NONE;
}

void FFluxNav::Flood(int Start)
{
    Next.Init(INDEX_NONE,Sheet*2);
    if(Start<0)return;
    Next[Start]=Start;Queue.Add(Start);
    for(int Head=0;Head<Queue.Num();++Head)
    {
        const int I=Queue[Head],At=I%Sheet;
        for(int Move:{1,-1,W,-W,1+W,1-W,-1+W,-1-W})
        {
            const int To=At+Move;
            if(To<0||To>=Sheet||FMath::Abs(To%W-At%W)>1)continue;
            const int J=Resolve(I,To);
            if(J<0||Next[J]>=0)continue;
            if(To%W!=At%W&&To/W!=At/W)
            {
                const int A=Resolve(I,At/W*W+To%W),B=Resolve(I,To/W*W+At%W);
                if(A<0||B<0||Resolve(A,To)!=J||Resolve(B,To)!=J)continue;
            }
            Next[J]=I;Queue.Add(J);
        }
    }
}

bool FFluxNav::Line(FVector From,FVector To) const
{
    if(!Height.Num())return false;
    int Current=Node(From);
    const int End=Node(To),GoalCell=End%Sheet;
    if(Blocked[Current]||Blocked[End])return false;
    const int SX=To.X>From.X?1:-1,SY=To.Y>From.Y?1:-1;
    const FVector C=Center(Current%Sheet);
    const double X=FMath::Abs(To.X-From.X),Y=FMath::Abs(To.Y-From.Y);
    double TX=(Spacing*.5+(C.X-From.X)*SX)*Y,TY=(Spacing*.5+(C.Y-From.Y)*SY)*X;
    while(Current%Sheet!=GoalCell)
    {
        const int At=Current%Sheet;
        const bool Row=At/W==GoalCell/W,Col=At%W==GoalCell%W;
        if(!Row&&!Col&&FMath::Abs(TX-TY)<.00001)
        {
            if(Resolve(Current,At+SX)<0||Resolve(Current,At+W*SY)<0)return false;
        }
        if(!Col&&(Row||TX<TY)){Current=Resolve(Current,At+SX);TX+=Spacing*Y;}
        else {Current=Resolve(Current,At+W*SY);TY+=Spacing*X;}
        if(Current<0)return false;
    }
    return Current==End;
}
FVector FFluxNav::Follow(int I,FVector From) const
{
    if(I<0||Next[I]<0)return FVector::ZeroVector;
    if(FVector::DistSquared2D(Goal,From)<2600.*2600.&&Line(From,Goal))return (Goal-From).GetSafeNormal2D();
    if(Node(From)!=I||Next[I]==I)return (Site(I)-From).GetSafeNormal2D();
    int Look=Next[I];
    for(int K=0;K<8&&Next[Look]!=Look;++K)
    {
        if(!Line(From,Site(Next[Look])))break;
        Look=Next[Look];
    }
    return (Site(Look)-From).GetSafeNormal2D();
}

int32 FFluxNav::Nearest(int32 I) const
{
    if (!Blocked[I]) return I;
    int Best = INDEX_NONE;
    int Distance = MAX_int32;
    const int Base=I>=Sheet?W:0;
    for (int Y=FMath::Max(Base,I/W-6); Y<=FMath::Min(Base+W-1,I/W+6); Y++)
        for (int X=FMath::Max(0,I%W-6); X<=FMath::Min(W-1,I%W+6); X++)
        {
            int D = FMath::Square(X-I%W)+FMath::Square(Y-I/W);
            if (D<Distance && !Blocked[Y*W+X])
            {
                Distance = D;
                Best = Y*W+X;
            }
        }
    return Best;
}

bool FFluxNav::Walkable(FVector P) const
{
    return Blocked.Num() && FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y)) < FluxWorldHalf-54 && !Blocked[Node(P)] &&
        (!Height.Num()||FMath::Abs(P.Z-OnFloor(P).Z)<384.);
}

// Project a target close to a wall onto its own side of the wall. The
// 64 cm occupancy grid includes a 54 cm steering margin. A human with a
// 34 cm capsule can walk between a bench and a wall where no grid center
// fits. In that case the nearest cell can be in a different room.
int32 FFluxNav::ProjectTarget(FVector P) const
{
    if(!Blocked.Num())return INDEX_NONE;
    const int I=Node(P);
    if(!Blocked[I])return I;
    const int Old=Nearest(I);
    if(!Barriers.Num()||I>=Sheet||(Height.Num()&&Height[I]))return Old;
    // The projection tests a short corridor only. Keep ramps, stacked
    // decks and actual movement on their existing clearance rules.
    constexpr int Reach=12;
    constexpr double Radius=Spacing*(Reach+1);
    const FBarrier* Local[96];
    int N=0;
    bool Full=false;
    for(const auto& Box:Barriers)
    {
        if(FMath::Abs(Box.X-P.X)>Box.HX+Radius||FMath::Abs(Box.Y-P.Y)>Box.HY+Radius)continue;
        if(N==96){Full=true;break;}
        Local[N++]=&Box;
    }
    auto Open=[&](FVector Q)
    {
        // A 2D segment and a box overlap iff they share projections on
        // both axes of the box and on the normal of the segment.
        const double DX=(Q.X-P.X)*.5,DY=(Q.Y-P.Y)*.5;
        const double AX=FMath::Abs(DX),AY=FMath::Abs(DY);
        const int Limit=Full?Barriers.Num():N;
        for(int J=0;J<Limit;J++)
        {
            const FBarrier& Box=Full?Barriers[J]:*Local[J];
            const double X=P.X+DX-Box.X,Y=P.Y+DY-Box.Y;
            if(FMath::Abs(X)>Box.HX+AX||FMath::Abs(Y)>Box.HY+AY)continue;
            if(FMath::Abs(X*DY-Y*DX)>Box.HX*AY+Box.HY*AX)continue;
            // Standing on top of a crate must not block every exit.
            if(FMath::Abs(P.X-Box.X)<Box.HX&&FMath::Abs(P.Y-Box.Y)<Box.HY)continue;
            return false;
        }
        return true;
    };
    if(Old!=INDEX_NONE&&Open(Center(Old)))return Old;
    int Pick=INDEX_NONE;
    double Best=Radius*Radius;
    const int X0=I%W,Y0=I/W;
    for(int Y=FMath::Max(0,Y0-Reach);Y<=FMath::Min(W-1,Y0+Reach);Y++)
    for(int X=FMath::Max(0,X0-Reach);X<=FMath::Min(W-1,X0+Reach);X++)
    {
        const int CellId=Y*W+X;
        if(Blocked[CellId]||(Height.Num()&&Height[CellId]))continue;
        const FVector Q=Center(CellId);
        const double D=FVector::DistSquared2D(P,Q);
        if(D>=Best||!Open(Q))continue;
        Best=D;Pick=CellId;
    }
    // With no better approach, leave the established flood unchanged.
    return Pick!=INDEX_NONE?Pick:Old;
}

void FFluxNav::Update(FVector Target)
{
    if (!Blocked.Num()) return;
    PrepareLayers();
    if(!Height.Num()&&Spans.Num()&&!Walkable(Target))Target=Highline::GroundGoal(Spans,Target);
    if(CachedStart!=INDEX_NONE&&Target.X==Goal.X&&Target.Y==Goal.Y&&Target.Z==Goal.Z)return;
    Goal = Target;
    const int Start = ProjectTarget(Target);
    if (CachedStart==Start) return;
    CachedStart=Start;
    if(Height.Num()){Queue.Reset();Flood(Start);return;}
    Next.Init(INDEX_NONE,W*W);
    if (Start == INDEX_NONE) return;
    Queue.Reset();
    Next[Start] = Start;
    Queue.Add(Start);
    for (int Head=0; Head<Queue.Num(); Head++)
    {
        const int I = Queue[Head];
        for (int Step : {1,-1,W,-W,1+W,1-W,-1+W,-1-W})
        {
            int J = I+Step;
            if (J<0 || J>=W*W || FMath::Abs(J%W-I%W)>1 || Blocked[J] || Next[J]!=INDEX_NONE) continue;
            if (Blocked[I/W*W+J%W] || Blocked[J/W*W+I%W]) continue;
            Next[J] = I;
            Queue.Add(J);
        }
    }
}

bool FFluxNav::Connected(FVector P) const
{
    return Walkable(P)&&Next.Num()==Blocked.Num()&&Next[Node(P)]!=INDEX_NONE;
}

bool FFluxNav::EscapeCell(FVector Avoid,FVector& Out) const
{
    // Only for an exceptional stranded actor. Sample the connected flood
    // in reverse order, favoring remote flat terrain over elevated rails.
    double Best=2600.*2600.;
    bool Found=false;
    for(int I=Queue.Num()-1;I>=0;I-=FMath::Max(1,Queue.Num()/144))
    {
        const FVector P=Site(Queue[I]);
        const double D=FVector::DistSquared2D(P,Avoid);
        if(D<=Best||!Connected(P)||Highline::Reserved(Spans,P))continue;
        if(!Walkable(P+FVector(96,0,0))||!Walkable(P-FVector(96,0,0))||
           !Walkable(P+FVector(0,96,0))||!Walkable(P-FVector(0,96,0)))continue;
        Out=OnFloor(P);Best=D;Found=true;
    }
    return Found;
}

FVector FFluxNav::Direction(FVector From) const
{
    if (!Blocked.Num()) return FVector::ZeroVector;
    const int I = Nearest(Node(From));
    if(Height.Num())return Follow(I,From);
    if (I == INDEX_NONE || Next[I] == INDEX_NONE) return FVector::ZeroVector;
    // Visit every cell crossed by a shortcut. Fixed-length samples can skip the
    // corner of a doorway, especially on the diagonal approach from an alley.
    auto Clear = [&](FVector End)
    {
        int At=Cell(From);
        const int EndCell=Cell(End);
        const int SX=End.X>From.X ? 1 : -1;
        const int SY=End.Y>From.Y ? 1 : -1;
        const double AX=FMath::Abs(End.X-From.X), AY=FMath::Abs(End.Y-From.Y);
        const FVector C=Center(At);
        double XCross=(Spacing*.5+(C.X-From.X)*SX)*AY;
        double YCross=(Spacing*.5+(C.Y-From.Y)*SY)*AX;
        while (At!=EndCell)
        {
            if (At%W!=EndCell%W && (At/W==EndCell/W || XCross<YCross))
            {
                At+=SX;
                XCross+=Spacing*AY;
            }
            else
            {
                At+=W*SY;
                YCross+=Spacing*AX;
            }
            if (Blocked[At]) return false;
        }
        return true;
    };
    if (Next[I] == I)
    {
        // A player can stand on a crate or closer to a wall than the steering margin.
        // Stop at the nearest reachable cell instead of chasing through the solid.
        if (Clear(Goal)) return (Goal-From).GetSafeNormal2D();
        return FVector::DistSquared2D(Center(I),From)<24.*24.
            ? FVector::ZeroVector : (Center(I)-From).GetSafeNormal2D();
    }
    if (FVector::DistSquared2D(Goal,From)<2600.*2600. && Clear(Goal)) return (Goal-From).GetSafeNormal2D();
    int Look = Next[I];
    for (int K=0; K<7 && Next[Look]!=Look; K++)
    {
        if (!Clear(Center(Next[Look]))) break;
        Look = Next[Look];
    }
    return (Center(Look)-From).GetSafeNormal2D();
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#include "Campaign.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRoofIndexTest,"Flux.Arena.RoofIndex",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxRoofIndexTest::RunTest(const FString& Parameters)
{
    using namespace FluxArena;
    int32 Covered=0,Open=0,Edges=0,Checks=0;
    // Decode the actual upload on generated levels. Avoid the narrow visual
    // transition at eaves. Roof deck feet are above the slab, unfrosted
    // interiors below it. The 30 cm offset matches Weatherline.
    for(int32 Seed=1;Seed<=128;++Seed)
    {
        FYard Yard(nullptr,Seed*7919,Seed,false,false,false,false,false,false,false,Seed);
        Yard.Layout();
        Yard.Perimeter();
        FRoofGrid::FShelterData Data;
        Yard.Roofs.Encode(Data);
        for(int32 I=0;I<121;++I)
        {
            const auto B=Data.Bounds[I].GetFloats(), H=Data.Heights[I].GetFloats();
            const auto& Lot=Yard.Roofs.Tiles[I];
            if(H.G<.5f){++Open;if(Lot.Center.Z>0)return false;continue;}
            ++Covered;
            if(FMath::Abs(H.R-Lot.Center.Z-Lot.Half.Z)>1.)return false;
            const FVector Base((I%11-5)*Parcel,(I/11-5)*Parcel,0);
            for(int32 X=-4;X<=4;X++)
            for(int32 Y=-4;Y<=4;Y++)
            {
                FVector Pt=Base+FVector(X*237.5,Y*237.5,0);
                const double Lip=FMath::Min(B.B-FMath::Abs(Pt.X-Base.X-B.R), B.A-FMath::Abs(Pt.Y-Base.Y-B.G));
                if(FMath::Abs(Lip)<30){++Edges;continue;}
                for(double Z:{0.,double(H.R-35.f),double(H.R)})
                {
                    Pt.Z=Z;
                    const bool Sheltered=Lip>=28 && H.R-Pt.Z>=25;
                    if(Sheltered!=Yard.Roofs.Sheltered(Pt+FVector(0,0,30)))
                    {
                        AddError(FString::Printf(TEXT("Eaves mismatch in seed %d lot %d"),Seed,I));
                        return false;
                    }
                    ++Checks;
                }
            }
        }
    }
    AddInfo(FString::Printf(TEXT("RoofIndex covered=%d open=%d edges=%d checks=%d"),Covered,Open,Edges,Checks));
    return Covered>100 && Open>100 && Checks>10000 && Edges>0;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxNavTest, "Flux.Arena.Nav",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxNavTest::RunTest(const FString& Parameters)
{
    // Replay the actual Indigo Meridian sight line at ground and jump
    // height. A 34 cm player can back into a gap the 64 cm grid omits.
    {
        constexpr int32 Seed=758,Sector=114;
        FluxArena::FYard Yard(nullptr,Seed+7919*Sector,FluxRun::Biome(Seed,Sector),
            false,false,false,false,false,false,false,Sector,false,false,false,false,true);
        Yard.Layout();
        Yard.Perimeter();
        if(!TestTrue(TEXT("Indigo Meridian fixture"),Yard.District==123&&Yard.SkyPlan.Id==19))return false;
        for(int Side=0;Side<4;Side++)Yard.SkyStreets(Side);
        FFluxNav Nav;
        Nav.Spans=Yard.Spans;
        Nav.Blocked.Init(0,Nav.Sheet);
        for(const auto& Batch:Yard.Batches)
            if((Batch.Key&FluxArena::Solid)&&!(Batch.Key&FluxArena::HighDeck))
                for(const FTransform& T:Batch.Value)Nav.MarkCover(T);
        const FVector Enemy(921.17,-1328.22,0.);
        for(double Z:{90.,199.82})
        {
            const FVector Player(693.99,-1350.03,Z);
            Nav.Update(Player);
            const int32 GoalIndex=Nav.CachedStart;
            if(!TestTrue(TEXT("Inside approach stays inside"),GoalIndex!=INDEX_NONE&&
                Nav.Site(GoalIndex).Equals(FVector(256.,-1408.,0.),.01)&&Nav.Connected(Enemy)))return false;
            FVector Bot=Enemy;
            bool Door=false;
            int Steps=0;
            for(;Steps<300;++Steps)
            {
                if(Bot.Y<-1350.&&FMath::Abs(Bot.X)<205.){Door=true;break;}
                const FVector NextPoint=Bot+Nav.Direction(Bot)*12.;
                if(!Nav.Walkable(NextPoint))break;
                Bot=Nav.OnFloor(NextPoint);
            }
            if(!TestTrue(TEXT("Bot goes around the partition to the interior"),Door&&Steps>0))return false;
            UE_LOG(LogTemp,Display,TEXT("Indigo approach PASS seed=%d sector=%d z=%.2f steps=%d"),Seed,Sector,Z,Steps);
        }
    }
    // Each seed uses the production parcel builder, collisions, and steering algorithm.
    TSet<uint32> Layouts;
    int RoomCount=0, Routes=0;
    TSet<int32> Districts,LegacyDistricts;
    // Preserve the original 128 physical simulations. Check additional
    // style witnesses once each, independently of first-batch frequency.
    int Tested=0;
    for (int Seed=1; Seed<=4096; Seed++)
    {
        if(Seed>128)
        {
            if(Districts.Num()==FluxDistrictCount)break;
            if(Districts.Contains(FluxArena::DistrictOf(Seed*7919,false,false,false,false,false,false,false,Seed,false,false,false,false,false,true,true)))continue;
        }
        ++Tested;
        FluxArena::FYard Yard(nullptr,Seed*7919,Seed,false,false,false,false,false,false,false,Seed,false,false,false,false,false,true,true);
        Yard.Layout();
        Yard.Perimeter();
        Districts.Add(Yard.District);
        Yard.BreakshoreRelays(Yard.SurveyStops());
        // Compare the preserved hash with the old selector independently,
        // and require every unchanged plan to retain its exact cache order.
        FluxArena::FYard Prior(nullptr,Seed*7919,Seed,true);
        Prior.Layout();
        Prior.Perimeter();
        LegacyDistricts.Add(Prior.District);
        uint32 Key=uint32(Seed*7919);
        Key^=Key>>16; Key*=0x7feb352du; Key^=Key>>15;
        if (Prior.District!=int32(Key%24u)) return TestTrue(TEXT("Legacy seed mapping"),false);
        const int32 Saved=((Key>>18)&3u)==0 ? FluxLegacyDistrictCount+int32((Key>>20)&7u) : Prior.District;
        if (FluxArena::DistrictOf(Seed*7919,false,true)!=Saved) return TestTrue(TEXT("Breakline resume mapping"),false);
        const uint32 PreviousKey=Key*0x846ca68bu;
        const int32 Elevated=((PreviousKey>>24)&7u)==4u ? FluxBreaklineDistrictCount+int32((PreviousKey>>10)&3u) : Saved;
        if(FluxArena::DistrictOf(Seed*7919,false,false,true)!=Elevated)
            return TestTrue(TEXT("Highline resume mapping"),false);
        const int32 Drift=(Elevated<FluxLegacyDistrictCount&&((PreviousKey>>9)&7u)==3u)?
            FluxHighlineDistrictCount+int32((PreviousKey>>26)&3u):Elevated;
        if(FluxArena::DistrictOf(Seed*7919,false,false,false,true)!=Drift)
            return TestTrue(TEXT("Drift resume mapping"),false);
        const int32 Rail=Drift<FluxLegacyDistrictCount&&((PreviousKey>>22)&7u)==6u?
            FluxDriftDistrictCount+int32((PreviousKey>>9)&3u):Drift;
        if(FluxArena::DistrictOf(Seed*7919,false,false,false,false,true)!=Rail)
            return TestTrue(TEXT("Relayfall resume mapping"),false);
        const int32 UndertowId=Rail<FluxLegacyDistrictCount&&((PreviousKey>>11)&3u)==3u?
            FluxRelayfallDistrictCount+int32(PreviousKey>>29):Rail;
        if(FluxArena::DistrictOf(Seed*7919,false,false,false,false,false,true)!=UndertowId)
            return TestTrue(TEXT("Undertow resume mapping"),false);
        const uint32 Air=(PreviousKey^(PreviousKey>>16))*0x24cf1357u;
        const int32 ReachId=UndertowId<FluxLegacyDistrictCount&&(Air>>29)<3u?
            FluxUndertowDistrictCount+int32((Air>>16)%12u):UndertowId;
        if(FluxArena::DistrictOf(Seed*7919,false,false,false,false,false,false,true)!=ReachId)
            return TestTrue(TEXT("Longreach resume mapping"),false);
        if(FluxArena::DistrictOf(Seed*7919,false,false,false,false,false,false,false,-Seed)!=Whitecap::Card(uint32(Seed*7919),Seed))
            return TestTrue(TEXT("Whitecap resume mapping"),false);
        if(FluxArena::DistrictOf(Seed*7919,false,false,false,false,false,false,false,Seed,true)!=Railhead::Card(uint32(Seed*7919),Seed))
            return TestTrue(TEXT("Railhead resume mapping"),false);
        if(FluxArena::DistrictOf(Seed*7919,false,false,false,false,false,false,false,Seed,false,true)!=Skyvault::Card(uint32(Seed*7919),Seed))
            return TestTrue(TEXT("Skyvault resume mapping"),false);
        if(Yard.Cistern.Present())
        {
            if(Yard.Cistern.Id!=Yard.District-Waterway::First||Yard.Cistern.Fountains.Num()!=(Yard.Cistern.Garden()?0:4))
                return TestTrue(TEXT("Cistern fixture allocations"),false);
        }
        else if(Yard.SkyPlan.Present())
        {
            const auto& City=Yard.SkyPlan;
            if(City.Id!=Yard.District-Skyvault::First||City.Doors.Num()!=6||City.Halls.Num()!=3||
                City.Consoles.Num()!=4||City.Towers.Num()!=1||City.Story.Num()!=2||City.Facades.Num()!=4)
                return TestTrue(TEXT("Skyvault fixture allocations"),false);
        }
        else if(Yard.RailPlan.Present())
        {
            const auto& Line=Yard.RailPlan;
            if(Line.Id!=Yard.District-Railhead::First||Line.Halls.Num()!=2||Line.Doors.Num()!=4||
               Line.Facades.Num()!=4||Line.Story.Num()!=1||Line.Markers.Num()!=2||Line.Stations.Num()!=2||Yard.Spans.Num()!=4)
                return TestTrue(TEXT("Railhead stations and lineage"),false);
        }
        else if(Yard.Polar.Id>=0)
        {
            if(Yard.Polar.Id!=Yard.District-Whitecap::First||
               Yard.Polar.Lanes.Num()!=2||Yard.Polar.Consoles.Num()!=2||Yard.Polar.Doors.Num()!=4||
               Yard.Polar.Story.Num()!=1||Yard.Polar.Facades.Num()!=4||Yard.Ribs.Num()!=4||Yard.Spans.Num()!=3)
                return TestTrue(TEXT("Polar assets and lineage"),false);
        }
        else if(Yard.Reach.Present())
        {
            const auto& Spec=Yard.Reach;
            if(Spec.Id!=Yard.District-Longreach::First||
               Spec.Lanes.Num()!=2||Spec.Consoles.Num()!=2||Spec.Doors.Num()!=4||Spec.Story.Num()!=1||
               Spec.Facades.Num()!=4||Spec.Far.Num()!=1||Spec.Near.Num()!=1||Yard.Spans.Num()!=3)
                return TestTrue(TEXT("Longreach allocations and selection lineage"),false);
        }
        else if(Yard.Basin.Present())
        {
            if(Yard.Basin.Id!=Yard.District-Undertow::First||
                Yard.Basin.Runs.Num()!=3||Yard.Basin.Doors.Num()!=2||Yard.Service.Present())
                return TestTrue(TEXT("Undertow selection lineage and channels"),false);
        }
        else if(Breakshore::Present(Yard.District))
        {
            if(Yard.Crosswinds.District!=Yard.District||Yard.Crosswinds.Num!=Breakshore::Pads||Yard.Spans.Num()!=3)
                return TestTrue(TEXT("Breakshore landing and relay count"),false);
        }
        else if(Rainfront::Present(Yard.District))
        {
            if(!Yard.Weatherworks.Ready()||Yard.Weatherworks.Id!=Yard.District-Rainfront::First||Yard.Spans.Num()!=2)
                return TestTrue(TEXT("Rainfront plan identity and fixtures"),false);
        }
        else if(Yard.Junction.Active())
        {
            const auto& Plan=Yard.Junction;
            if(Plan.Id!=Yard.District-Crossrail::First||!Crossrail::ValidPlan(Plan.Id))
                return TestTrue(TEXT("Crossrail district identity"),false);
        }
        else if(Yard.Belfries.Active())
        {
            const auto& Plan=Yard.Belfries;
            if(Plan.Id!=Yard.District-Causeway::First||!Causeway::ValidPlan(Plan.Id))
                return TestTrue(TEXT("Causeway district identity"),false);
        }
        else if(Yard.District>=FluxDriftDistrictCount)
        {
            if(Yard.Service.Id!=Yard.District-FluxDriftDistrictCount)
                return TestTrue(TEXT("Relayfall selection lineage"),false);
        }
        if (Yard.District<FluxLegacyDistrictCount&&Yard.District==Prior.District)
        {
            if (Yard.District!=Prior.District || Yard.Rects.Num()!=Prior.Rects.Num())
                return TestTrue(TEXT("Preserved district geometry"),false);
            for (int I=0; I<Yard.Rects.Num(); ++I)
            {
                const auto& R=Yard.Rects[I];
                const auto& P=Prior.Rects[I];
                if (R.Kind!=P.Kind || !R.Center.Equals(P.Center) || !R.Half.Equals(P.Half))
                    return TestTrue(TEXT("Preserved cache candidates and order"),false);
            }
        }
        FFluxNav Nav;
        Nav.Spans=Yard.Spans;
        if (Yard.District>=FluxBreaklineDistrictCount && Yard.District<FluxHighlineDistrictCount && Nav.Spans.Num()<2)
            return TestTrue(TEXT("Raised districts include opposing routes"),false);
        Nav.Blocked.Init(0,Nav.W*Nav.W);
        for (const auto& Batch : Yard.Batches)
            if ((Batch.Key & FluxArena::Solid) && !(Batch.Key & FluxArena::HighDeck))
                for (const FTransform& T : Batch.Value) Nav.MarkCover(T);
        if(Yard.Service.Present())
            for(int Stop=0;Stop<2;++Stop)
            for(int K=0;K<16;++K)
            {
                const FVector P=RelayTransit::FLine::Station(Stop)+FRotator(0,K*22.5,0).Vector()*RelayTransit::Radius;
                if(!Nav.Walkable(P))return TestTrue(TEXT("Shelter clearance"),false);
            }
        Layouts.Add(FCrc::MemCrc32(Nav.Blocked.GetData(),Nav.Blocked.Num()));
        const auto Stops=Yard.SurveyStops();
        if(Stops.Num()!=3)return TestTrue(TEXT("Three detached survey sites"),false);
        for(const auto& P:Stops)
            if(!Nav.Walkable(P)||Nav.OnFloor(P).Z>1.||P.Size2D()<900.)
                return TestTrue(TEXT("Survey clearance"),false);
        if(Yard.SkyPlan.Present())
        {
            for(int I=0;I<4;++I)
            {
                const auto P=Yard.SkyPlan.Pad(I);
                if(!Nav.Walkable(P)||FMath::Abs(Nav.OnFloor(P).Z-P.Z)>1.||Yard.Roofs.Sheltered(P))
                    return TestTrue(TEXT("Open launcher at expected grade"),false);
            }
        }
        if(Yard.RailPlan.Present())
        {
            for(int X=-2560;X<=2560;X+=20)for(int Y=-450;Y<=450;Y+=50)
            {
                auto P=Yard.RailPlan.Track.At(X,Y);
                if(!Nav.Walkable(P)||Nav.OnFloor(P).Z>1||Yard.Roofs.Sheltered(P))
                    return TestTrue(TEXT("Railhead crossing free"),false);
            }
        }
        for(const auto& Run:Yard.Polar.Lanes)
            for(double X=0.;X<=Whitecap::Length;X+=21.)
                for(double Y:{-247.,0.,247.})
                {
                    const auto Point=Run.At(X,Y);
                    if(!Nav.Walkable(Point)||Nav.OnFloor(Point).Z>1.||Yard.Roofs.Sheltered(Point))
                        return TestTrue(TEXT("Open ice crossing"),false);
                }
        for(const auto& Run:Yard.Reach.Lanes)
            for(double X=-196.;X<=4100.;X+=20.)
                for(double Y:{-245.,0.,245.})
                {
                    const auto At=Run.At(X,Y);
                    if(!Nav.Walkable(At)||FMath::Abs(Nav.OnFloor(At).Z)>1.)
                        return TestTrue(TEXT("Wind corridor walkable end to end"),false);
                }
        for(const auto& Run:Yard.Basin.Runs)
            for(double X=-Run.Half;X<=Run.Half;X+=22.)
                for(double Y:{-Undertow::Spread,0.,Undertow::Spread})
                    if(!Nav.Walkable(Run.At(X,Y)))return TestTrue(TEXT("Current entirely walkable"),false);
        TArray<FVector> Rooms;
        for (const auto& Rect : Yard.Rects) if (Rect.Kind==2) Rooms.Add(Rect.Center);
        RoomCount += Rooms.Num();
        if (!Rooms.Num()) return TestTrue(TEXT("Building interiors present"),false);
        if (Yard.Sites.Num()!=5 || Yard.Sites[0].Size2D()>2500.)
            return TestTrue(TEXT("Five sites including a short approach"),false);
        for (FVector Site:Yard.Sites)
            for (double X:{-99.,0.,99.}) for (double Y:{-99.,0.,99.})
                if (!Nav.Walkable(Site+FVector(X,Y,0))) return TestTrue(TEXT("Beacon clearance"),false);
        if (Seed<=5)
        {
            // The player can approach a wall more closely than the conservative field.
            Nav.Update(FVector(FluxWorldHalf-35.,0,0));
            FVector Chase(FluxArena::Entry,0,0);
            for (int Step=0; Step<90; Step++)
            {
                Chase+=Nav.Direction(Chase)*16.;
                if (!Nav.Walkable(Chase)) return TestTrue(TEXT("Wall approach collision"),false);
            }
            if (Chase.X<FluxWorldHalf-178) return TestTrue(TEXT("Pursuit reaches the wall"),false);
        }
        for (int X=0; X<=2500; X+=25)
            if (!Nav.Walkable(FVector(X,0,0))) return TestTrue(TEXT("Opening lane clear"),false);
        TArray<FVector> Goals={FVector::ZeroVector,Rooms[Seed%Rooms.Num()]};
        if(Yard.Crosswinds.Num!=Breakshore::Pads)
            return TestTrue(FString::Printf(TEXT("Four district relays for district %d"),Yard.District),false);
        for(int I=0;I<Yard.Crosswinds.Num;++I){
            const auto& CenterPoint=Yard.Crosswinds.Pad[I];
            if(!Nav.Walkable(CenterPoint)||Highline::Reserved(Yard.Spans,CenterPoint,Breakshore::Radius))
                return TestTrue(FString::Printf(TEXT("Open relay center in district %d"),Yard.District),false);
            for(int J=0;J<24;++J){
                const auto Point=CenterPoint+FRotator(0,15.*J,0).Vector()*(Breakshore::Radius-1.);
                if(!Nav.Walkable(Point)||Yard.Crosswinds.At(Point)!=I)
                    return TestTrue(FString::Printf(TEXT("Walkable relay rim in district %d"),Yard.District),false);
            }
        }
        if(Yard.Weatherworks.Ready())
        {
            for(int I=0;I<Rainfront::Pools;++I)for(int J=0;J<32;++J){
                const FVector P=Yard.Weatherworks.Lake[I]+FRotator(0,J*11.25,0).Vector()*(Rainfront::Radius-1.);
                if(!Nav.Walkable(P)||Yard.Weatherworks.At(P)!=I)
                    return TestTrue(TEXT("Rainfront wet rim navigation"),false);
            }
        }
        if(Yard.Junction.Active())
        {
            for(const auto& Pad:Yard.Junction.Pads)
            {
                for(int J=0;J<32;++J)
                    if(!Nav.Walkable(Pad+FRotator(0,11.25*J,0).Vector()*Crossrail::Radius))
                        return TestTrue(TEXT("Crossrail floor clearance"),false);
                Goals.Add(Pad);
            }
            Goals.Add({5000,0,0});
        }
        if(Yard.Belfries.Active())
        {
            for(const auto& Bell:Yard.Belfries.Bells)
            {
                for(int J=0;J<16;++J)
                    if(!Nav.Walkable(Bell+FRotator(0,22.5*J,0).Vector()*Causeway::Radius))
                        return TestTrue(TEXT("Causeway bell pickup clearance"),false);
                Goals.Add(Bell);
            }
        }
        if(Yard.Cistern.Present())
        {
            for(auto Stop:Yard.Cistern.Sites)Goals.Add(Stop);
            if(Yard.Cistern.Ramps.Num()<2||Yard.Cistern.Pads.Num()<5||Yard.Cistern.Sites.Num()!=3)
                return TestTrue(TEXT("Cistern access and galleries"),false);
        }
        else for (const auto& Span:Yard.Spans) Goals.Add(Span.At(0,0,Highline::Rise));
        for (FVector Goal : Goals)
        {
            Nav.Update(Goal);
            int Open=0;
            for (uint8 B : Nav.Blocked) if (!B) Open++;
            if (Nav.Queue.Num()!=Open)
                return TestTrue(FString::Printf(TEXT("Connected field seed %d"),Seed),false);
            for (FVector Room : Rooms)
                if (!Nav.Walkable(Room) || Nav.Next[Nav.Cell(Room)]==INDEX_NONE)
                    return TestTrue(TEXT("Interior connected"),false);
            for (int I=0; I<24; I++)
            {
                FVector P=FluxSpawn(nullptr,I);
                if (!Nav.Walkable(P) || Nav.Next[Nav.Cell(P)]==INDEX_NONE)
                    return TestTrue(TEXT("All perimeter spawns accessible"),false);
                // Simulate a rotating subset from every edge; static graph checks cover all 24.
                if (I/4!=Seed%6) continue;
                for (int Step=0; Step<2900 && FVector::DistSquared(Goal,P)>95.*95.; Step++)
                {
                    const FVector NextPosition=Nav.OnFloor(P+Nav.Direction(P)*16.);
                    if (!Highline::LegalRise(P,NextPosition)) return TestTrue(TEXT("No cliff shortcuts"),false);
                    P=NextPosition;
                    if (!Nav.Walkable(P))
                        return TestTrue(FString::Printf(TEXT("Blocked step in seed %d at %s"),Seed,*P.ToString()),false);
                }
                ++Routes;
                if (FVector::Dist(Goal,P)>95.)
                    return TestTrue(FString::Printf(TEXT("Route seed %d spawn %d stopped at %s aiming for %s"),Seed,I,*P.ToString(),*Goal.ToString()),false);
            }
        }
    }
    AddInfo(FString::Printf(TEXT("%d distinct masks, %d interiors, %d simulated routes"),Layouts.Num(),RoomCount,Routes));
    if (!TestEqual(TEXT("All district styles exercised"),Districts.Num(),FluxDistrictCount)) return false;
    if (!TestEqual(TEXT("All original districts replayed"),LegacyDistricts.Num(),FluxLegacyDistrictCount)) return false;
    for (int I=0; I<=600; ++I)
        if (!FMath::IsNearlyEqual(FluxArena::BlindLift(I/60.,true)+FluxArena::BlindLift(I/60.,false),199.,.001))
            return TestTrue(TEXT("Opposing shutters travel in complementary phases"),false);
    if (!TestEqual(TEXT("No duplicate seeded maps"),Layouts.Num(),Tested)) return false;
    return true;
}
#endif
