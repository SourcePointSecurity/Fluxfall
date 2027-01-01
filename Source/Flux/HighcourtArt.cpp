#include "HighcourtArt.h"
#include "HighcourtArt.inl"
#include "Highcourt.h"
#include "Field.h"
#include "ArsenalDraw.h"
#include "DistrictWarm.h"
#include "JourneyRules.h"
#include "Carillon.h"
#include "DriftOrrery.h"
#include "MaelVisual.h"
#include "Rootwake.h"
#include "SummitVisual.h"
#include "TitanBeam.h"
#include "FluxShapeData.h"
#include "SilverLayer.h"
#include "Async/Async.h"
#include "CoreGlobals.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/Archive.h"
#include <atomic>

namespace HighcourtArt
{
namespace Studio
{
struct FPanelJob;
using FPanelPtr=TSharedPtr<FPanelJob,ESPMode::ThreadSafe>;
}
struct FLookahead
{
    int Id=INDEX_NONE;
    TWeakObjectPtr<UFluxSave> Career;
    int Wave=0,Seed=0,Journey=INDEX_NONE,BodyCount=0,Requested=0,Needed=0,Served=0;
    double BindAt=0.;
    bool Bodies=false;
    TSharedPtr<FStreamableHandle> Load;
    Studio::FPanelPtr Panels;
    TFuture<void> Task;
    void Launch(const AField& F);
    bool Matches(const AField& F)const;
    Studio::FPanelPtr Take(int Card,bool Coated);
    void Stop();
    ~FLookahead();
};

namespace Studio
{
using namespace Motion;
static_assert(FRig::Capacity==MaxLinks);
constexpr uint8 Substrate[14]={0,0,1,1,2,2,3,3,4,5,6,7,8,9};
constexpr const TCHAR* Dies[6]={
    TEXT("Cinder"),TEXT("Arc"),TEXT("Brine"),TEXT("Sun"),TEXT("Void"),TEXT("Rime")
};
constexpr const TCHAR* SignalPath=TEXT("/Game/Finish/M_Signal.M_Signal");
constexpr const TCHAR* CourtPath=TEXT("/Game/Finish/M_Highcourt.M_Highcourt");
constexpr const TCHAR* PressPath=TEXT("/Game/Finish/T_Highcourt.T_Highcourt");

static FString FoilPath(int Id)
{
    const auto* Name=Dies[int(Highcourt::Cards[Id].Kind)];
    return FString::Printf(TEXT("/Game/Finish/T_Highcourt_%s.T_Highcourt_%s"),Name,Name);
}
static TArray<FSoftObjectPath> Assets(int Id)
{
    return {FSoftObjectPath(FString(SignalPath)),FSoftObjectPath(FString(CourtPath)),
        FSoftObjectPath(FString(PressPath)),FSoftObjectPath(FoilPath(Id))};
}
static bool Measure()
{
#if !UE_BUILD_SHIPPING
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("FluxPlayMetrics"));
    return Enabled;
#else
    return false;
#endif
}
static bool Classic()
{
#if !UE_BUILD_SHIPPING
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("ClassicCourtLookahead"));
    return Enabled;
#else
    return false;
#endif
}
static bool ClassicPanels()
{
#if !UE_BUILD_SHIPPING
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("ClassicCourtMesh"));
    return Enabled;
#else
    return false;
#endif
}
static bool ClassicHosts()
{
#if !UE_BUILD_SHIPPING
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("ClassicCourtHost"))||
        FParse::Param(FCommandLine::Get(),TEXT("ColdDistricts"));
    return Enabled;
#else
    return false;
#endif
}
static int Resident(const TArray<FSoftObjectPath>& Paths)
{
    int Mask=0;
    for(int I=0;I<Paths.Num();++I)if(IsValid(Paths[I].ResolveObject()))Mask|=1<<I;
    return Mask;
}
static FColor Color(unsigned int C){return {uint8(C>>16),uint8(C>>8),uint8(C)};}
static FVector Point(const FTriple& P){return {P.X,P.Y,P.Z};}

// The host owns every socket transform. Aiming, recoil, folding, gait,
// bob, turn, passage scale and wreck movement remain in the host rig.
static USceneComponent* Mount(FHostile& B,int Slot)
{
    auto* Parent=B.Actor->GetRootComponent();
    if(Slot==0)return Parent;
    if(Slot==1){
        if(B.Beacon)return B.Beacon->Hull;
        if(B.Mael)return B.Mael->Part[0];
        if(B.Orrery.Hull)return B.Orrery.Hull;
        if(B.Chimes)return B.Chimes->Hull;
        if(B.Bloom)return B.Bloom->Hull;
        if(B.CrownRig)return B.CrownRig->Part[0];
        return Parent;
    }
    if(B.Mael&&Slot>=10&&Slot<10+MaelKinetics::Capacity)return B.Mael->Part[Slot-10];
    if(B.CrownRig&&Slot>=10&&Slot<10+SummitAct::Capacity)return B.CrownRig->Part[Slot-10];
    if(Slot==2){
        if(B.Chimes)return B.Chimes->Pendulum;
        if(B.Bloom)return B.Bloom->Iris;
        return B.Core;
    }
    if(Slot==3||Slot==4){
        const int Side=Slot-3;
        if(B.Beacon)return B.Beacon->Fist[Side];
        if(B.Orrery.Hull)return B.Orrery.Lance[Side];
        if(B.Chimes)return B.Chimes->Arm[Side];
        if(B.Bloom)return B.Bloom->Arm[Side];
        return B.Limb[2+Side];
    }
    if(Slot==8||Slot==9)return B.Limb[Slot-8];
    if(B.Beacon){
        if(Slot==10||Slot==11)return B.Beacon->Lamp[Slot-10];
        if(Slot==12||Slot==13)return B.Beacon->Arm[Slot-12];
        if(Slot==14||Slot==15)return B.Beacon->Glass[Slot-14];
    }
    if(B.Type==26&&Slot>=10&&Slot<=13)return B.Limb[Slot-10];
    if(B.Orrery.Hull){
        if(Slot==10||Slot==11)return B.Orrery.Sail[Slot-10];
        if(Slot>=12&&Slot<=14)return B.Orrery.Dial[Slot-12];
    }
    if(B.Chimes){
        if(Slot>=10&&Slot<=12)return B.Chimes->Bell[Slot-10];
        if(Slot==13)return B.Chimes->Crown;
        if(Slot==14)return B.Chimes->Spire;
    }
    if(B.Bloom){
        if(Slot>=10&&Slot<=15)return B.Bloom->Petal[Slot-10];
        if(Slot==16||Slot==17)return B.Bloom->Tip[Slot-16];
        if(Slot==18)return B.Bloom->Ring;
    }
    return nullptr;
}

static bool Tile(const UTexture2D* Texture,int Dim)
{
    if(!IsValid(Texture))return false;
#if WITH_EDITOR
    // A new source texture may still expose the engine's small stand-in
    // resource. Validate source dimensions on that frame. Keep the real
    // object bound so the material automatically sees the compiled tile.
    if(Texture->IsDefaultTexture())return Texture->GetImportedSize()==FIntPoint(Dim,Dim);
#endif
    return Texture->GetSizeX()==Dim&&Texture->GetSizeY()==Dim;
}
static UMaterialInterface* Glaze(FHostile& B,FRig& R)
{
    if(!FluxSilver::Enabled())return FluxSilver::Gear();
    auto* Main=LoadObject<UMaterialInterface>(nullptr,CourtPath,nullptr,LOAD_NoWarn|LOAD_Quiet);
    auto* Plate=LoadObject<UTexture2D>(nullptr,PressPath,nullptr,LOAD_NoWarn|LOAD_Quiet);
    const FString Label=FoilPath(R.Id);
    auto* Foil=LoadObject<UTexture2D>(nullptr,*Label,nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(Main&&Tile(Plate,4096)&&Tile(Foil,2048)){
        if(auto* Coat=UMaterialInstanceDynamic::Create(Main,B.Actor)){
            Coat->SetTextureParameterValue(TEXT("Press"),Plate);
            Coat->SetTextureParameterValue(TEXT("Die"),Foil);
            R.Stock=Plate;
            R.Die=Foil;
            R.Finished=true;
            return Coat;
        }
    }
    UE_LOG(LogTemp,Warning,TEXT("Highcourt finish unavailable id=%d material=%d plate4096=%d foil2048=%d path=%s"),R.Id,
        int(IsValid(Main)),int(Tile(Plate,4096)),int(Tile(Foil,2048)),*Label);
    return FluxSilver::Gear();
}

// One draw section for the armor and at most two more for live lights.
// Signed local projection travels with each part. Preserve sharp edges,
// smooth matching facets along curved carapaces and use a real tangent
// basis for both packed normal fields.
struct FBatch
{
    FProcMeshSection Section;
    void Add(const FVector* V,const FVector& N,FColor Paint,double Pitch)
    {
        auto& Vertices=Section.ProcVertexBuffer;
        auto& Indices=Section.ProcIndexBuffer;
        const FVector A=N.GetAbs();
        const bool XY=A.Z>FMath::Max(A.X,A.Y);
        const bool YZ=!XY&&A.X>A.Y;
        const FVector Along=YZ?FVector::RightVector:FVector::ForwardVector;
        const FVector Across=XY?FVector::RightVector:FVector::UpVector;
        const bool Flip=((N^Along)|Across)<0.;
        for(int K=0;K<3;++K){
            Indices.Add(Vertices.Num());
            auto& Vertex=Vertices.AddDefaulted_GetRef();
            Vertex.Position=V[K];
            Vertex.Normal=N;
            Vertex.Color=Paint;
            Vertex.UV0=FVector2D((V[K]|Along)/Pitch+.5,(V[K]|Across)/Pitch+.5);
            Vertex.Tangent=FProcMeshTangent(Along,Flip);
            Section.SectionLocalBox+=V[K];
        }
    }
    void Finish(bool Smooth)
    {
        Section.bEnableCollision=false;
        auto& V=Section.ProcVertexBuffer;
        const int Count=V.Num();
        if(!Count)return;
        TMap<FVector,int32> Roots;
        TArray<int32> Next;
        TArray<FVector> Raw;
        if(Smooth){
            Next.SetNumUninitialized(Count);
            Raw.Reserve(Count);
            Roots.Reserve(Count/3);
            for(int I=0;I<Count;++I){
                Raw.Add(V[I].Normal);
                int32& First=Roots.FindOrAdd(V[I].Position,INDEX_NONE);
                Next[I]=First;
                First=I;
            }
        }
        for(int I=0;I<Count;++I){
            auto& P=V[I];
            if(Smooth){
                const FVector Old=Raw[I];
                FVector Sum=FVector::ZeroVector;
                // A cap can have many coincident corners. Bound traversal
                // even if an individual file has been replaced locally.
                int Remaining=48;
                for(int J=Roots.FindChecked(P.Position);J!=INDEX_NONE&&Remaining-->0;J=Next[J]){
                    if(P.Color==V[J].Color&&(Old|Raw[J])>.824)Sum+=Raw[J];
                }
                if(!Sum.IsNearlyZero())P.Normal=Sum.GetSafeNormal();
            }
            const FVector T=P.Tangent.TangentX;
            P.Tangent.TangentX=(T-P.Normal*(P.Normal|T)).GetSafeNormal();
        }
    }
};
#include "BreakshoreArmature.inl"

// The immutable motion table, one private file and CPU buffers are the
// entire input to this step. Never touch actors, render resources, the
// streamable manager, profile data or the shared Shape cache on a worker.
struct FPanel
{
    FBatch Batch[3];
    int Faces=0,Sections=0;
};
static bool BuildPanel(FPanel& Out,const FString& Folder,int Id,int Index,bool Coated)
{
    const int Base=Highcourt::Base(Id);
    const auto& Card=Cards[Base];
    const auto& Link=Card.Link[Index];
    const FString Key=FString::Printf(TEXT("hca_%02d_%02d.tri"),Base,Index);
    const FString Path=Folder/Key;
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path,FILEREAD_Silent));
    if(!Reader||Reader->TotalSize()<=0||Reader->TotalSize()>FluxShapeData::MaxBytes)return false;
    FString Source;
    if(!FFileHelper::LoadFileToString(Source,*Reader))return false;
    Reader.Reset();
    auto& Batch=Out.Batch;
    Batch[0].Section.ProcVertexBuffer.Reserve(3*Link.Count);
    Batch[0].Section.ProcIndexBuffer.Reserve(3*Link.Count);
    FColor Swatch[14],Linear[14];
    for(int I=0;I<14;++I){
        Swatch[I]=Color(Card.Ink[I]);
        Linear[I]=FLinearColor::FromSRGBColor(Swatch[I]).ToFColor(false);
        if(Highcourt::Rival(Id)&&(I<4||I==6||I==7))Linear[I]=Rivals::Finish(Id,I);
        Linear[I].A=Coated&&I<12?uint8(Substrate[I]*32):0;
    }
    const double Pitch=96.*Card.Size;
    int Read=0;
    const bool Good=FluxShapeData::ForEachFace(Source.GetCharArray().GetData(),Source.Len(),[&](FColor Dye,const FVector* P){
        if(++Read>Link.Count)return false;
        int I=0;
        while(I<14&&Swatch[I]!=Dye)++I;
        if(I>=14)return false;
        for(int K=0;K<3;++K)if(P[K].GetAbsMax()>900.)return false;
        const FVector N=((P[2]-P[0])^(P[1]-P[0])).GetSafeNormal();
        if(N.IsNearlyZero())return false;
        const int Pass=I<12?0:I-11;
        Batch[Pass].Add(P,N,Pass?FColor::White:Linear[I],Pitch);
        return true;
    });
    if(!Good||Read!=Link.Count||Batch[0].Section.ProcIndexBuffer.IsEmpty())return false;
    Out.Faces=Read;
    for(int I=0;I<3;++I){
        if(Batch[I].Section.ProcIndexBuffer.IsEmpty())continue;
        Batch[I].Finish(I==0);
        ++Out.Sections;
    }
    return Out.Sections==Link.Sections;
}

struct FBodyFile
{
    FString Name;
    FluxShapeData::FParts Data;
};
struct FPanelJob
{
    int Id=INDEX_NONE;
    FString Folder;
    TArray<FPanel> Pieces;
    std::atomic_bool Cancelled{false},Complete{false};
    double Millis=0.;
    // Names are frozen before dispatch. Readers never access these
    // arrays before the independent body publication flag is raised.
    TArray<FBodyFile> Files;
    std::atomic_bool BodyDone{false},HaltBody{false};
    double BodyMillis=0.;
    void ReadBody()
    {
        if(Files.IsEmpty()||Cancelled.load()||HaltBody.load())return;
        const double At=FPlatformTime::Seconds();
        for(auto& File:Files)
        {
            if(Cancelled.load()||HaltBody.load())return;
            // Same bounded, value-only decoder as a synchronous ShapeList
            // miss. Neither the actor nor the shape cache exists here.
            ArsenalDraw::Decode(Folder/(File.Name+TEXT(".tri")),File.Data);
            if(File.Data.IsEmpty())
            {
                UE_LOG(LogTemp,Warning,TEXT("Highcourt body unavailable during preparation id=%d name=%s"),Id,*File.Name);
                return;
            }
        }
        BodyMillis=(FPlatformTime::Seconds()-At)*1000.;
        if(!Cancelled.load()&&!HaltBody.load())BodyDone.store(true);
    }
    bool Consume(const FString& Name,FluxShapeData::FParts& Out)
    {
        check(IsInGameThread());
        if(!BodyDone.load()||Cancelled.load()||HaltBody.load()||!Out.IsEmpty())return false;
        for(auto& File:Files)
        {
            if(File.Data.IsEmpty()||!File.Name.Equals(Name,ESearchCase::CaseSensitive))continue;
            Out=MoveTemp(File.Data);
            File.Data.Reset();
            return true;
        }
        return false;
    }
    void Read()
    {
        if(Cancelled.load()||!Highcourt::Valid(Id))return;
        const double At=FPlatformTime::Seconds();
        const auto& Card=Cards[Highcourt::Base(Id)];
        if(Card.Count<=0||Card.Count>FRig::Capacity)return;
        Pieces.SetNum(Card.Count);
        for(int I=0;I<Card.Count;++I)
        {
            if(Cancelled.load())return;
            if(!BuildPanel(Pieces[I],Folder,Id,I,true))
            {
                UE_LOG(LogTemp,Warning,TEXT("Highcourt panel unavailable during preparation id=%d part=%d"),Id,I);
                return;
            }
        }
        // Only publish the entire matching set. The other side never polls
        // individual mutable arrays and never waits for an unfinished read.
        Millis=(FPlatformTime::Seconds()-At)*1000.;
        if(Cancelled.load())return;
        Complete.store(true);
        // A slow or failed host must never defer the already usable armor.
        ReadBody();
    }
};

static bool Stamp(FRig& R,int Index,UMaterialInterface* GlazeMat,const FPanel* Panel)
{
    FPanel Local;
    if(!Panel)
    {
        if(!BuildPanel(Local,FPaths::ProjectContentDir()/TEXT("Models"),R.Id,Index,R.Finished))
        {
            UE_LOG(LogTemp,Warning,TEXT("Highcourt panel missing or malformed id=%d part=%d"),R.Id,Index);
            return false;
        }
        Panel=&Local;
    }
    auto* Mesh=R.Mesh[Index].Get();
    int Slot=0;
    for(int I=0;I<3;++I){
        const auto& Section=Panel->Batch[I].Section;
        if(Section.ProcIndexBuffer.IsEmpty())continue;
        Mesh->SetProcMeshSection(Slot,Section);
        Mesh->SetMaterial(Slot++,I?R.Light[I-1].Get():GlazeMat);
    }
    if(Slot!=Panel->Sections)return false;
    R.Sections+=Slot;
    R.Triangles+=Panel->Faces;
    return true;
}

static void Check(AField& F,FHostile& B,FRig& R,int Sector)
{
    const auto Box=Clearance(Cards[Highcourt::Base(R.Id)],Sector);
    const auto& Root=B.Actor->GetActorTransform();
    const auto Center=Root.TransformPosition(Point(Box.Center));
    const auto Half=Point(Box.Half)*Root.GetScale3D().GetAbs();
    FCollisionQueryParams Params(NAME_None,false,&F);
    Params.AddIgnoredActor(B.Actor);
    const bool Blocked=B.Actor->GetWorld()->OverlapBlockingTestByChannel(
        Center,Root.GetRotation(),ECC_Pawn,FCollisionShape::MakeBox(Half),Params);
    ++R.Queries;
    if(Blocked&&R.Goal[Sector]<.5f)++R.Folds;
    R.Goal[Sector]=Blocked?1.f:0.f;
}

static void Illuminate(const AField& F,FRig& R)
{
    const float Flash=FMath::Clamp(F.OutputCab.Applied.Flash*.01f,0.f,1.f);
    const auto& C=Cards[Highcourt::Base(R.Id)];
    const float Tell=R.Signal[0],Hit=R.Signal[1],Open=R.Signal[2],Surge=R.Signal[3];
    for(int I=0;I<2;++I){
        auto* Material=R.Light[I].Get();
        if(!Material)continue;
        const float Hot=I?Tell*.59f+Hit*.81f+Surge*.38f:Tell+Surge*.33f;
        const int Reveal=FMath::RoundToInt(Open*12.f);
        const int Level=FMath::RoundToInt(12.f*((I?1.67f:.96f)+R.Signal[4]*.27f+
            Flash*(Hot*1.31f+Open*.65f)));
        const int State=Level+Reveal*128;
        if(R.Last[I]==State)continue;
        R.Last[I]=State;
        const auto Paint=Highcourt::Rival(R.Id)?Highcourt::Tone(R.Id).GetClamped()*(I?.82f:1.f):
            FLinearColor::FromSRGBColor(Color(C.Ink[12+I]));
        const auto Cold=FLinearColor(.091f,.864f,1.f);
        const float Filter=Reveal*(I?.078f:.031f);
        FLinearColor Glow=(Paint*(1.f-Filter)+Cold*Filter)*(Level/12.f);
        Glow.A=1.f;
        Material->SetVectorParameterValue(TEXT("Color"),Glow);
    }
}
}

bool FLookahead::Matches(const AField& F)const
{
    check(IsInGameThread());
    return F.CourtLookahead.Get()==this&&Career.IsValid()&&Career.Get()==F.P.Get()&&
        !F.Practice&&Wave==F.P->Wave&&Seed==F.Seed&&Journey==F.P->JourneyId&&Highcourt::Select(F)==Id;
}

// The stack is strictly game-thread only and never captured by a worker.
// Clear the current owner even for nested ordinary actors. A re-entrant
// map or profile change makes Matches fail before any shape is transferred.
static const FHostBind* CurrentBodyScope=nullptr;
FHostBind::FHostBind(AField& F,const FHostile& Unit)
{
    check(IsInGameThread());
    Previous=CurrentBodyScope;
    CurrentBodyScope=this;
    const auto& Pending=F.CourtLookahead;
    if(!Pending||!Pending->BodyCount||Unit.Type!=F.BossType||!Unit.Principal()||
        !Pending->Matches(F)||!IsValid(Unit.Actor))return;
    for(const FHostBind* Outer=Previous;Outer;Outer=Outer->Previous)
        if(Outer->Job==Pending)return;
    Owner=&F;
    Target=Unit.Actor;
    Job=Pending;
    if(Studio::Measure())Job->BindAt=FPlatformTime::Seconds();
}
FHostBind::~FHostBind()
{
    check(IsInGameThread()&&CurrentBodyScope==this);
    CurrentBodyScope=Previous;
}
bool FHostBind::Take(const AActor* Body,const FString& Name,FluxShapeData::FParts& Out)
{
    check(IsInGameThread());
    const auto* Scope=CurrentBodyScope;
    if(!Scope||!Scope->Job||!Body||Scope->Target.Get()!=Body||!Out.IsEmpty())return false;
    const auto* F=Scope->Owner.Get();
    auto& Forecast=*Scope->Job;
    if(!F||!Forecast.Matches(*F)||!Forecast.Panels)return false;
    ++Forecast.Needed;
    if(!Forecast.Bodies||!Forecast.Panels->Consume(Name,Out))return false;
    ++Forecast.Served;
    return true;
}

void FLookahead::Launch(const AField& F)
{
    Career=F.P.Get();Wave=F.P->Wave;Seed=F.Seed;Journey=F.P->JourneyId;
    if(Studio::ClassicPanels()||!FPlatformProcess::SupportsMultithreading()||
        !GThreadPool||IsEngineExitRequested()||Panels||Task.IsValid())return;
    auto Packet=MakeShared<Studio::FPanelJob,ESPMode::ThreadSafe>();
    Packet->Id=Id;
    Packet->Folder=FPaths::ProjectContentDir()/TEXT("Models");
    // The ordinary campaign and expedition already have a measured
    // last-wave budget. Only forecast the other three delayed encounters.
    if(Journey==FluxJourney::Lifeline||Journey==FluxJourney::Swarm||Journey==FluxJourney::Outlands)
    {
        TArray<FString> Keys;
        DistrictWarm::DedicatedParts(Highcourt::Cards[Id].Host,Keys);
        BodyCount=Keys.Num();
        Bodies=BodyCount>0&&!Studio::ClassicHosts();
        if(Bodies)
        {
            const auto& Cache=ArsenalDraw::Shapes();
            for(auto& Key:Keys)
            {
                const auto* Prior=Cache.Find(Key);
                if(Prior&&*Prior&&!(*Prior)->IsEmpty())continue;
                Packet->Files.AddDefaulted_GetRef().Name=MoveTemp(Key);
            }
            Requested=Packet->Files.Num();
        }
    }
    Panels=Packet;
    // Only the packet survives an interrupted map or profile change. A
    // worker has no owner pointer or callback into a destroyed game world.
    Task=Async(EAsyncExecution::ThreadPool,[Packet](){Packet->Read();});
}

Studio::FPanelPtr FLookahead::Take(int Card,bool Coated)
{
    if(!Coated||Id!=Card||!Panels||Panels->Id!=Card||!Panels->Complete.load()||
        Panels->Cancelled.load())return {};
    Panels->HaltBody.store(true);
    return MoveTemp(Panels);
}

void FLookahead::Stop()
{
    if(Panels)Panels->Cancelled.store(true);
    Panels.Reset();
    if(Load&&Load->IsActive()&&!Load->HasLoadCompleted())Load->CancelHandle();
    Load.Reset();
}

FLookahead::~FLookahead()
{
    if(Panels)Panels->Cancelled.store(true);
}

static void CancelRequest(TSharedPtr<FLookahead>& Slot)
{
    // Clear the owner first. Loader activity cannot invalidate a new job
    // submitted reentrantly as the outgoing handle releases its assets.
    auto Job=MoveTemp(Slot);
    if(Job)Job->Stop();
}

void Reset(AField& F)
{
    F.PendingCourtHost=INDEX_NONE;
    CancelRequest(F.CourtLookahead);
}

void Prepare(AField& F,int Host)
{
    // Sector() also runs for title previews. A marker is cheap and an
    // abandoned slot cannot start work. Tick consumes it once on launch.
    if(IsInGameThread()&&FluxSilver::Enabled()&&F.P&&!F.Practice)
        F.PendingCourtHost=Host;
}

void Start(AField& F)
{
    if(!IsInGameThread()||!FluxSilver::Enabled()||!F.P||F.Practice)return;
    const int Host=F.PendingCourtHost;
    F.PendingCourtHost=INDEX_NONE;
    if(Host==INDEX_NONE||F.CourtLookahead)return;
    const int Id=Highcourt::SelectFor(F,Host);
    if(!Highcourt::Valid(Id))return;
    if(!UAssetManager::IsInitialized()){
        UE_LOG(LogTemp,Warning,TEXT("Highcourt lookahead unavailable id=%d asset manager not initialized"),Id);
        return;
    }
    // Do not cook or mount anything new. The matching foil and the three
    // shared assets are precisely the objects Fit will request. No completion
    // delegate holds an actor, world, profile or another streamable handle.
    auto Paths=Studio::Assets(Id);
    const bool Trace=Studio::Measure();
    const int Before=Trace?Studio::Resident(Paths):0;
    const double At=Trace?FPlatformTime::Seconds():0.;
    if(!Studio::Classic()){
        TSharedPtr<FLookahead> Job=MakeShared<FLookahead>();
        Job->Id=Id;
        UFluxSave* const Profile=F.P;
        const int AtWave=F.P->Wave,AtSeed=F.Seed,AtJourney=F.P->JourneyId;
        F.CourtLookahead=Job;
        Job->Load=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
        if(F.CourtLookahead!=Job){Job->Stop();return;}
        if(!F.P||F.P!=Profile||F.P->Wave!=AtWave||F.Seed!=AtSeed||F.P->JourneyId!=AtJourney||
            Highcourt::SelectFor(F,Host)!=Id)
        {
            CancelRequest(F.CourtLookahead);
            return;
        }
        if(Job->Load)Job->Launch(F);
        else
        {
            UE_LOG(LogTemp,Warning,TEXT("Highcourt lookahead request failed id=%d host=%d"),Id,Host);
        }
    }
    if(Trace)UE_LOG(LogTemp,Display,TEXT("FluxCourtPlan wave=%d seed=%d host=%d id=%d enabled=%d requested=%d prior=%d submitMs=%.4f"),
        int(F.P->Wave),int(F.Seed),Host,Id,int(!Studio::Classic()),int(F.CourtLookahead&&F.CourtLookahead->Load),
        Before,(FPlatformTime::Seconds()-At)*1000.);
}

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
static bool CheckHostFiles(const FString& Folder)
{
    int Files=0,Faces=0,Sections=0;
    for(const int Host:Highcourt::Original)
    {
        TArray<FString> Names;
        DistrictWarm::DedicatedParts(Host,Names);
        const bool LegacyTitan=FParse::Param(FCommandLine::Get(),TEXT("ClassicTitan"));
        const int Expected=Host==5&&!LegacyTitan?6:Host==30?11:Host==31?10:Host==32?8:0;
        if(Names.Num()!=Expected)return false;
        if(!Expected)continue;
        Studio::FPanelJob Job;
        Job.Id=Highcourt::Ticket(Host,1);
        Job.Folder=Folder;
        for(const auto& Name:Names)Job.Files.AddDefaulted_GetRef().Name=Name;
        FluxShapeData::FParts Sink;
        if(Job.Consume(Names[0],Sink))return false;
        Job.HaltBody.store(true);Job.ReadBody();
        if(Job.BodyDone.load()||!Job.Files[0].Data.IsEmpty())return false;
        Job.HaltBody.store(false);Job.ReadBody();
        if(!Job.BodyDone.load()||Job.Consume(TEXT("unrelated"),Sink))return false;
        Job.Cancelled.store(true);
        if(Job.Consume(Names[0],Sink))return false;
        Job.Cancelled.store(false);
        for(const auto& Name:Names)
        {
            FluxShapeData::FParts Reference,Got;
            ArsenalDraw::Decode(Folder/(Name+TEXT(".tri")),Reference);
            if(Reference.IsEmpty()||Job.Consume(Name,Reference)||
                !Job.Consume(Name,Got)||Job.Consume(Name,Sink)||Got.Num()!=Reference.Num())return false;
            for(const auto& Row:Reference)
            {
                const auto* Found=Got.Find(Row.Key);
                if(!Found||Found->V!=Row.Value.V||Found->Faces!=Row.Value.Faces||
                   Found->V.Num()!=3*Found->Faces.Num())return false;
                ++Sections;Faces+=Found->Faces.Num();
            }
            ++Files;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("FluxCourtBodies PASS files=%d faces=%d sections=%d stale=0"),Files,Faces,Sections);
    return Files>0&&Faces>0&&Sections>0;
}
bool CheckLookahead()
{
    const FString Folder=FPaths::ProjectContentDir()/TEXT("Models");
    if(!CheckHostFiles(Folder))return false;
    auto NewPacket=[&](int Id)
    {
        TSharedPtr<FLookahead> Slot=MakeShared<FLookahead>();
        Slot->Id=Id;
        Slot->Panels=MakeShared<Studio::FPanelJob,ESPMode::ThreadSafe>();
        Slot->Panels->Id=Id;
        Slot->Panels->Folder=Folder;
        return Slot;
    };
    // Hold the same reference a worker has while a profile is replaced.
    // Exercise both sides of publication without relying on thread timing.
    auto Current=NewPacket(36);
    auto Stale=Current->Panels;
    if(Current->Take(36,true))return false;
    CancelRequest(Current);
    Current=NewPacket(14);
    Stale->Read();
    if(!Stale->Cancelled.load()||Stale->Complete.load()||!Stale->Pieces.IsEmpty()||
        Current->Take(36,true)||Current->Take(14,true))return false;
    auto Finished=Current->Panels;
    Finished->Read();
    if(!Finished->Complete.load())return false;
    CancelRequest(Current);
    CancelRequest(Current);
    if(Current||!Finished->Cancelled.load())return false;
    Finished.Reset();
    int32 Compared=0;
    for(int Id=0;Id<Highcourt::Count;++Id)
    {
        Current=NewPacket(Id);
        Current->Panels->Read();
        if(Current->Take((Id+1)%Highcourt::Count,true)||Current->Take(Id,false))return false;
        auto Published=Current->Take(Id,true);
        if(!Published||Published->Cancelled.load()||Current->Take(Id,true))return false;
        CancelRequest(Current);
        const auto& Card=Motion::Cards[Highcourt::Base(Id)];
        if(Published->Pieces.Num()!=Card.Count)return false;
        int Faces=0,Sections=0;
        for(int I=0;I<Card.Count;++I)
        {
            const auto& Panel=Published->Pieces[I];
            Faces+=Panel.Faces;Sections+=Panel.Sections;
            if(Panel.Faces!=Card.Link[I].Count||Panel.Sections!=Card.Link[I].Sections)return false;
            // Compare the four hosts used by the five-mode timing fixture
            // against an independent synchronous decode of the same file.
            if(Id!=36&&Id!=26&&Id!=50&&Id!=14)continue;
            Studio::FPanel Direct;
            if(!Studio::BuildPanel(Direct,Folder,Id,I,true))return false;
            for(int J=0;J<3;++J)
            {
                const auto& A=Panel.Batch[J].Section;
                const auto& B=Direct.Batch[J].Section;
                if(A.ProcIndexBuffer!=B.ProcIndexBuffer||A.ProcVertexBuffer.Num()!=B.ProcVertexBuffer.Num()||
                    A.SectionLocalBox.Min!=B.SectionLocalBox.Min||A.SectionLocalBox.Max!=B.SectionLocalBox.Max||
                    A.bEnableCollision||A.bSectionVisible!=B.bSectionVisible)return false;
                for(int K=0;K<A.ProcVertexBuffer.Num();++K)
                {
                    const auto& V=A.ProcVertexBuffer[K];
                    const auto& W=B.ProcVertexBuffer[K];
                    if(V.Position!=W.Position||V.Normal!=W.Normal||V.Color!=W.Color||V.UV0!=W.UV0||
                        V.UV1!=W.UV1||V.UV2!=W.UV2||V.UV3!=W.UV3||
                        V.Tangent.TangentX!=W.Tangent.TangentX||V.Tangent.bFlipTangentY!=W.Tangent.bFlipTangentY)return false;
                    ++Compared;
                }
            }
        }
        if(Faces!=Card.Triangles||Sections!=Card.Sections)return false;
    }
    UE_LOG(LogTemp,Display,TEXT("FluxCourtPanels PASS forms=%d compared=%d cancel=2 stale=0"),Highcourt::Count,Compared);
    return Compared>0;
}
#endif

bool FRig::Bound() const
{
    if(!Motion::Valid(Highcourt::Base(Id))||!Light[0].IsValid()||!Light[1].IsValid())return false;
    if(Finished&&(!Studio::Tile(Stock.Get(),4096)||!Studio::Tile(Die.Get(),2048)))return false;
    const auto& Card=Motion::Cards[Highcourt::Base(Id)];
    const int Extra=Highcourt::Rival(Id)?Studio::Rivals::Links:0;
    if(Parts<=0||Parts>Capacity||Parts!=Card.Count+Extra||Sections!=Card.Sections+2*Extra||
       Triangles!=Card.Triangles+OverlayTriangles||(Extra>0)!=(OverlayTriangles>0))return false;
    const AActor* Host=nullptr;
    for(int I=0;I<Parts;++I){
        const auto* M=Mesh[I].Get();
        if(!M||!M->IsRegistered()||!IsValid(M->GetOwner())||!IsValid(M->GetAttachParent())||
           M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
           M->GetNumSections()!=(I<Card.Count?Card.Link[I].Sections:2)||M->GetComponentTransform().ContainsNaN())return false;
        if(!Host)Host=M->GetOwner();
        if(Host!=M->GetOwner())return false;
        const int Parent=I<Card.Count?Card.Link[I].Parent:-1;
        if(I>=Card.Count&&M->GetAttachParent()!=Host->GetRootComponent())return false;
        if(Parent>=0&&M->GetAttachParent()!=Mesh[Parent].Get())return false;
    }
    return true;
}

TSharedPtr<FRig> Fit(AField& F,FHostile& B,int Id)
{
    if(!Motion::Valid(Highcourt::Base(Id))||!IsInGameThread()||!IsValid(B.Actor)||
       !IsValid(B.Actor->GetRootComponent())||!B.Actor->GetWorld())return {};
    const auto& Card=Motion::Cards[Highcourt::Base(Id)];
    if(Card.Chassis!=B.Type||Card.Count<=0||Card.Count>FRig::Capacity)return {};
    auto R=MakeShared<FRig>();
    R->Id=Id;
    R->Started=F.Age;
    R->Side=Id%4;
    const bool Trace=Studio::Measure()&&FluxSilver::Enabled();
    const auto Forecast=F.CourtLookahead;
    const bool Matched=Forecast&&Forecast->Id==Id&&Forecast->Matches(F);
    const bool Ready=Trace&&Matched&&Forecast->Load&&Forecast->Load->HasLoadCompleted();
    const int Mask=Trace?Studio::Resident(Studio::Assets(Id)):0;
    const double At=Trace?FPlatformTime::Seconds():0.;
    auto* Signal=LoadObject<UMaterialInterface>(nullptr,Studio::SignalPath,nullptr,LOAD_NoWarn|LOAD_Quiet);
    auto* Plate=Studio::Glaze(B,*R);
    const double FinishedAt=Trace?FPlatformTime::Seconds():0.;
    // The MID now owns its two textures. The stock constructor above remains
    // authoritative on a late request, a missing asset or a different host.
    Studio::FPanelPtr Panels;
    if(Matched&&F.CourtLookahead==Forecast)
    {
        Panels=Forecast->Take(Id,R->Finished);
        Reset(F);
    }
    if(!Signal)UE_LOG(LogTemp,Warning,TEXT("Highcourt signal unavailable id=%d path=%s"),Id,Studio::SignalPath);
    if(!Signal||!Plate)return {};
    for(auto& Light:R->Light){
        Light=UMaterialInstanceDynamic::Create(Signal,B.Actor);
        if(!Light.IsValid())return {};
    }
    // Construction is transactional. Failure cannot disturb any host
    // component, weak point, hit body, aim transform or simulation state.
    auto Cancel=[&]()->TSharedPtr<FRig>{
        for(int I=FRig::Capacity-1;I>=0;--I)
            if(auto* M=R->Mesh[I].Get())M->DestroyComponent();
        return {};
    };
    for(int I=0;I<Card.Count;++I){
        const auto& Link=Card.Link[I];
        if(Link.Parent>=I)return Cancel();
        auto* Parent=Link.Parent<0?Studio::Mount(B,Link.Socket):R->Mesh[Link.Parent].Get();
        if(!IsValid(Parent)||Parent->GetOwner()!=B.Actor)return Cancel();
        auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
        R->Mesh[I]=M;
        M->SetupAttachment(Parent);
        M->SetRelativeLocation(Studio::Point(Link.At));
        M->SetCanEverAffectNavigation(false);
        M->SetGenerateOverlapEvents(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCastShadow(Link.Count>=680&&I<12);
        M->SetReceivesDecals(false);
        if(!Studio::Stamp(*R,I,Plate,Panels?&Panels->Pieces[I]:nullptr))return Cancel();
        ++R->Parts;
    }
    if(Highcourt::Rival(Id)&&!Studio::Rivals::Fit(B.Actor,*R,Plate))return Cancel();
    for(int I=0;I<R->Parts;++I){
        auto* Part=R->Mesh[I].Get();
        Part->RegisterComponent();
        if(!Part->IsRegistered())return Cancel();
    }
    Pose(F,B,*R,0.f,0.f,0.f,0);
    if(!R->Bound())return Cancel();
    if(Trace&&Matched&&Forecast->BodyCount)
    {
        const bool Published=Panels&&Panels->BodyDone.load();
        UE_LOG(LogTemp,Display,TEXT("FluxCourtBody wave=%d seed=%d host=%d id=%d enabled=%d files=%d requested=%d needed=%d used=%d ready=%d workerMs=%.4f bindMs=%.4f"),
            int(F.P->Wave),int(F.Seed),int(B.Type),Id,int(Forecast->Bodies),Forecast->BodyCount,
            Forecast->Requested,Forecast->Needed,Forecast->Served,int(Published),Published?Panels->BodyMillis:0.,
            Forecast->BindAt>0.?(At-Forecast->BindAt)*1000.:0.);
    }
    if(Trace)UE_LOG(LogTemp,Display,TEXT("FluxCourtMesh wave=%d seed=%d host=%d id=%d enabled=%d used=%d panels=%d workerMs=%.4f"),
        F.P?int(F.P->Wave):0,int(F.Seed),int(B.Type),Id,int(!Studio::Classic()&&!Studio::ClassicPanels()),
        int(Panels.IsValid()),int(Card.Count),Panels?Panels->Millis:0.);
    if(Trace)UE_LOG(LogTemp,Display,TEXT("FluxCourtFit wave=%d seed=%d host=%d id=%d enabled=%d matched=%d ready=%d mask=%d finish=%d parts=%d triangles=%d finishMs=%.4f fitMs=%.4f"),
        F.P?int(F.P->Wave):0,int(F.Seed),int(B.Type),Id,int(!Studio::Classic()),int(Matched),int(Ready),Mask,
        int(R->Finished),R->Parts,R->Triangles,(FinishedAt-At)*1000.,(FPlatformTime::Seconds()-At)*1000.);
    return R;
}

void Pose(AField& F,FHostile& B,FRig& Rig,float Tell,float Open,float Surge,int Phase)
{
    if(!Motion::Valid(Highcourt::Base(Rig.Id))||!IsValid(B.Actor)||!B.Actor->GetWorld())return;
    const auto& Card=Motion::Cards[Highcourt::Base(Rig.Id)];
    const int Extra=Highcourt::Rival(Rig.Id)?Studio::Rivals::Links:0;
    if(B.Type!=Card.Chassis||Rig.Parts!=Card.Count+Extra)return;
    const bool First=Rig.LastAge<0.f||F.Age<Rig.LastAge;
    const double Dt=First?0.:FMath::Clamp(double(F.Age-Rig.LastAge),0.,.2);
    Rig.LastAge=F.Age;
    if(First||F.Age>=Rig.Next){
        const int Count=First?4:1;
        for(int I=0;I<Count;++I){
            Studio::Check(F,B,Rig,Rig.Side);
            Rig.Side=(Rig.Side+1)%4;
        }
        Rig.Next=F.Age+.09f;
    }
    Motion::Follow(Rig.Signal,Rig.Cover,Rig.Goal,Tell,B.Strike/.27,Open,Surge,Phase,Dt,First);
    Rig.Rotor+=Dt*Motion::Rate(Rig.Signal);
    const double Time=double(F.Age-Rig.Started);
    const double Contact=F.Tune[6]>.5f?B.ArmorImpact.Amount(F.Age):0.;
    for(int I=0;I<Card.Count;++I){
        auto* Part=Rig.Mesh[I].Get();
        if(!Part)continue;
        auto At=Motion::Sample(Card.Link[I],Time,Rig.Rotor,Rig.Signal,Rig.Cover);
        BreakshoreReads::Compress(Card.Link[I],At,Rig.Cover,Contact,Tell,Open);
        Part->SetRelativeLocationAndRotation(FVector(At.X,At.Y,At.Z),FRotator(At.Pitch,At.Yaw,At.Roll),
                                            false,nullptr,ETeleportType::TeleportPhysics);
    }
    if(Extra)Studio::Rivals::Pose(Rig,Card,Time);
    Studio::Illuminate(F,Rig);
}
}
