#include "DistrictProbe.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "UObject/UObjectArray.h"
#include "UObject/UObjectGlobals.h"

// Development only. All samples, including the collector callbacks, are on
// the game thread. Never hold a world, actor, object or asset in the sampler.
namespace DistrictProbe
{
namespace
{
struct FSlice
{
    double Ms[Total]{},Peak=0,GC=0;
    int Count[Total]{},Wave=0,Type=-1,Species=0,Destination=0;
    double Age=0;
    bool Live=false;
    TCHAR Asset[70]={};
};
FSlice S;
double Last=0,Collect=0;
int Preps=0,Initial=0;
double PrimeTotal=0,PrimeHigh=0;
bool Enabled()
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("TraceDistricts"));
    return On;
}
void BeginGC(){if(IsInGameThread())Collect=FPlatformTime::Seconds();}
void EndGC()
{
    if(!IsInGameThread()||!Collect)return;
    S.GC+=1000.*(FPlatformTime::Seconds()-Collect);Collect=0;
}
}
FScope::FScope(EBucket In,int Kind,const FString* Asset):Key(In),Name(Asset)
{
    if(!Enabled()||!IsInGameThread())return;
    if(In==Arrange)S.Type=Kind;
    if(In==Hunt)S.Species=Kind;
    if(In==Room)S.Destination=Kind;
    if(In==Prep)Initial=S.Count[Rail]+S.Count[Shape];
    Start=FPlatformTime::Seconds();
}
FScope::~FScope(){Finish();}
void FScope::Finish()
{
    if(!Start)return;
    const double Delta=1000.*(FPlatformTime::Seconds()-Start);
    Start=0;
    ++S.Count[Key];S.Ms[Key]+=Delta;
    if(Key==Prep&&Initial<S.Count[Rail]+S.Count[Shape])
    {
        ++Preps;PrimeTotal+=Delta;PrimeHigh=FMath::Max(PrimeHigh,Delta);
    }
    if(Name&&Delta>S.Peak)
    {
        S.Peak=Delta;
        FCString::Strncpy(S.Asset,**Name,UE_ARRAY_COUNT(S.Asset));
    }
}
void Census(AField& F)
{
    if(!Enabled()||!F.GetWorld()||!F.GetWorld()->GetCurrentLevel())return;
    const double T=FPlatformTime::Seconds();
    int Actors=0,Parts=0,Meshes=0,Sections=0;
    int64 Vertex=0;
    TSet<const UMaterialInstanceDynamic*> Dyes;
    TInlineComponentArray<UActorComponent*> Pieces;
    for(const auto& Item:F.GetWorld()->GetCurrentLevel()->Actors)
    {
        AActor* Actor=Item;
        if(!IsValid(Actor)||Actor->IsActorBeingDestroyed())continue;
        ++Actors;
        Pieces.Reset();
        Actor->GetComponents(Pieces);
        Parts+=Pieces.Num();
        for(auto* Comp:Pieces)
        {
            auto* M=Cast<UProceduralMeshComponent>(Comp);
            if(!IsValid(M))continue;
            ++Meshes;
            Sections+=M->GetNumSections();
            for(int K=0;K<M->GetNumSections();++K)
            {
                if(const auto* P=M->GetProcMeshSection(K))Vertex+=P->ProcVertexBuffer.Num();
                if(auto* C=Cast<UMaterialInstanceDynamic>(M->GetMaterial(K)))Dyes.Add(C);
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("District census next=%d actors=%d parts=%d pmc=%d sections=%d vertices=%lld mids=%d objects=%d cost=%.3f prep_calls=%d prep_total=%.2f prep_peak=%.2f"),
        F.P?F.P->Wave:0,Actors,Parts,Meshes,Sections,Vertex,Dyes.Num(),GUObjectArray.GetObjectArrayNumMinusAvailable(),
        (FPlatformTime::Seconds()-T)*1000.,Preps,PrimeTotal,PrimeHigh);
    Preps=0;PrimeTotal=PrimeHigh=0;
}
void Frame(AField& F)
{
    if(!Enabled())return;
    const double Now=FPlatformTime::Seconds();
    if(!Last)
    {
        FCoreUObjectDelegates::GetPreGarbageCollectDelegate().AddStatic(&BeginGC);
        FCoreUObjectDelegates::GetPostGarbageCollect().AddStatic(&EndGC);
    }
    const double Wall=Last?(Now-Last)*1000.:0.;
    const bool Event=Wall>=35.||S.GC>=1.||S.Count[Room]||S.Count[Spawn]||S.Count[Hunt]||S.Ms[Rail]>5.||S.Ms[Shape]>5.||S.Ms[Prep]>5.;
    if(Event)
    {
        UE_LOG(LogTemp,Display,TEXT("District probe w=%d age=%.2f phase=%s wall=%.2f game=%.2f room=%.2f next=%d yard=%.2f adds=%d type=%d spawn=%.2f place=%.2f hunt=%d deploy=%.2f shape=%d legacy=%.2f rail=%d read=%.2f io=%.2f top=%.2f asset=%s gc=%.2f prep=%.2f"),
            S.Wave,S.Age,S.Count[Room]?TEXT("transition"):S.Live?TEXT("live"):TEXT("other"),
            Wall,S.Ms[Game],S.Ms[Room],S.Destination,S.Ms[Yard],S.Count[Spawn],S.Type,S.Ms[Spawn],S.Ms[Arrange],
            S.Species,S.Ms[Hunt],S.Count[Shape],S.Ms[Shape],S.Count[Rail],S.Ms[Rail],S.Ms[Disk],S.Peak,S.Asset[0]?S.Asset:TEXT("-"),S.GC,S.Ms[Prep]);
    }
    S=FSlice{};
    S.Wave=F.P?F.P->Wave:0;
    S.Age=F.Age;
    S.Live=F.Ready&&!F.Menu&&F.Wait<=0&&!F.Dead&&!F.Clear&&!F.Chart&&F.Age>1.f;
    Last=FPlatformTime::Seconds();
}
}
#endif
