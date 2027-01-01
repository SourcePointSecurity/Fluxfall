#pragma once
#include "CoreMinimal.h"
#include "Highline.h"
#include "DriftPlate.h"

// Rebuild the playfield and its lighting. The caller owns all pawns and drops.
// Ground z=0, raised deck heights via FFluxNav::OnFloor. The first 25 metres along +X are open from the starting point.
constexpr float FluxWorldHalf = 10500.f;
constexpr int32 FluxLegacyDistrictCount = 24;
constexpr int32 FluxBreaklineDistrictCount = 32;
constexpr int32 FluxHighlineDistrictCount = 36;
constexpr int32 FluxDriftDistrictCount = 40;
constexpr int32 FluxRelayfallDistrictCount = 44;
constexpr int32 FluxUndertowDistrictCount = 52;
constexpr int32 FluxLongreachDistrictCount = 64;
constexpr int32 FluxWhitecapDistrictCount = 80;
constexpr int32 FluxRailheadDistrictCount = 104;
constexpr int32 FluxSkyvaultDistrictCount = 128;
constexpr int32 FluxCanopyDistrictCount = 150;
constexpr int32 FluxDistrictCount = 450;
struct FFluxMapRect
{
    FVector Center, Half;
    int32 Kind; // 0 cover, 1 wall, 2 accessible interior, 3 public square
};
const TArray<FFluxMapRect>& FluxMap(UWorld* World);
// Nonblocking fire bowls share a render batch. Borrow their world transforms
// only for the current camera update, without changing physics or navigation.
const TArray<FTransform>& FluxBraziers(UWorld* World);
FString FluxDistrictName(int32 Seed,bool Legacy=false,bool Breakline=false,bool HighlineEra=false,bool DriftEra=false,bool RelayEra=false,bool UndertowEra=false,bool LongreachEra=false,int32 FreshWave=0,bool RailEra=false,bool SkyEra=false,bool CisternEra=false,bool CanopyEra=false,bool ZephyrEra=false,bool Wide=false,bool BreakshoreEra=false);
FString FluxBiomeLabel(int32 Stage,int32 Seed,bool Legacy=false,bool Breakline=false,bool HighlineEra=false,bool DriftEra=false,bool RelayEra=false,bool UndertowEra=false,bool LongreachEra=false,int32 FreshWave=0,bool RailEra=false,bool SkyEra=false,bool CisternEra=false,bool CanopyEra=false,bool ZephyrEra=false,bool Wide=false,bool BreakshoreEra=false);
TArray<FVector> FluxObjectiveSites(UWorld* World);
TArray<FVector> FluxSurveySites(UWorld* World);
FString FluxFreshDistrictName(int32 Campaign,int32 Wave);
FVector FluxSpawn(UWorld* World,int32 Index);
void BuildArena(UWorld* World, int32 Seed, int32 Stage,bool Legacy=false,bool Breakline=false,bool HighlineEra=false,bool DriftEra=false,bool RelayEra=false,bool UndertowEra=false,bool LongreachEra=false,int32 FreshWave=0,bool RailEra=false,bool SkyEra=false,bool CisternEra=false,int32 EndZone=-1,int32 VaultId=-1,bool Lighthouse=false,bool Estuary=false,int32 Theatre=-1,int32 Passage=-1,int32 Watch=-1,bool CanopyEra=false,bool ZephyrEra=false,bool Regional=false,int32 IslandChart=-1,bool Wide=false,bool BreakshoreEra=false);
FString FluxSummitName(int32 Zone);
FString FluxBiomeName(int32 Stage);
void TickArena(UWorld* World, float Dt);
// Feed confirmed scenery contacts to the current district's visual debris pool.
void FluxWorldImpact(UWorld* World, FVector Point, FVector Normal, float Power=1.f);

namespace Skystep { struct FTrail; }
struct FFluxNav
{
    void Init(UWorld* World);
    void Update(FVector Target);
    int32 ProjectTarget(FVector P) const;
    bool Connected(FVector P) const;
    bool EscapeCell(FVector Avoid,FVector& Out) const;
    FVector Direction(FVector From) const;
    bool Walkable(FVector P) const;
    TArray<Highline::FSpan> Spans;
    bool Layered() const {return Spans.Num()&&Spans[0].Layer!=0;}
    bool Line(FVector From,FVector To) const;
    int Node(FVector P) const;
    FVector Site(int I) const;
    FVector OnFloor(FVector P) const { return Highline::Feet(Spans,P); }

private:
    friend class FFluxNavTest;
    friend struct Skystep::FTrail;
    friend struct FBreadcrumbPath;
    void MarkCover(const FTransform& T);
    struct FBarrier {double X,Y,HX,HY;};
    TArray<FBarrier> Barriers;
    static constexpr int W = 331;
    static constexpr int Spacing = 64;
    TArray<int32> Next, Queue;
    TArray<uint8> Blocked;
    FVector Goal = FVector::ZeroVector;
    int32 CachedStart = INDEX_NONE;
    static int32 Cell(FVector P);
    static FVector Center(int32 I);
    int32 Nearest(int32 I) const;
    static constexpr int Sheet=W*W;
    TArray<uint8> Height;
    TArray<uint8> LoftZ; // only the beacon has two elevations on its upper sheet
    void PrepareLayers();
    int Resolve(int From,int To) const;
    void Flood(int Start);
    FVector Follow(int Start,FVector From) const;
};
