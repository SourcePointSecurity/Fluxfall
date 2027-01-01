#include "ArsenalDraw.h"
#include "ArsenalBudget.h"
#include "ArsenalMetal.h"
#include "PrismRules.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Misc/App.h"
#include "Field.h"
#include "Chasing.h"
#include "Finish.h"
#include "Gunplay.h"
#include "HAL/PlatformProcess.h"
#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeLock.h"
#include "Serialization/Archive.h"
#include <atomic>

namespace ArsenalDraw
{
FCache& Shapes()
{
    check(IsInGameThread());
    static FCache Cache;
    return Cache;
}

// Identical bounded decoder on a speculative read and a cache miss. Only
// private strings and value types here. No renderer, profiles or UObject API.
void Decode(const FString& Path,FluxShapeData::FParts& Parts)
{
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path,FILEREAD_Silent));
    if(Reader&&Reader->TotalSize()>0&&Reader->TotalSize()<=FluxShapeData::MaxBytes)
    {
        FString Data;
        if(FFileHelper::LoadFileToString(Data,*Reader)&&!Data.IsEmpty())
            FluxShapeData::Read(Data.GetCharArray().GetData(),Data.Len(),Parts);
    }
}

#if !UE_BUILD_SHIPPING
static FMeasure* Active=nullptr;
static bool GrainReady(int32 Model);
static bool FinishReady(int32 Model);
bool Original()
{
    static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ClassicGunDraw"));
    return Legacy;
}
FMeasure::FMeasure(int32 Model):Family(Model)
{
    if(!ArsenalBudget::Measure())return;
    Grain=int32(GrainReady(Model));
    Primer=int32(FinishReady(Model));
    Before=Active;
    Active=this;
    Start=FPlatformTime::Seconds();
}
void FMeasure::Receiver(){if(Start>0)Core=FPlatformTime::Seconds();}
void FMeasure::Rig(){if(Start>0)Mechanism=FPlatformTime::Seconds();}
FMeasure::~FMeasure()
{
    if(!Start)return;
    const double End=FPlatformTime::Seconds();
    Active=Before;
    UE_LOG(LogTemp,Display,TEXT("GearStage gun model=%d baseline=%d readMS=%.4f buildMS=%.4f coreMS=%.4f rigMS=%.4f dressMS=%.4f totalMS=%.4f cold=%d prepared=%d dieReady=%d primerReady=%d"),
        Family,int32(Original()),Read*1000.,(Assembly-Read)*1000.,(Core-Start)*1000.,
        (Mechanism-Core)*1000.,(End-Mechanism)*1000.,(End-Start)*1000.,Cold,Ready,Grain,Primer);
    if(Peak>.004)
        UE_LOG(LogTemp,Display,TEXT("GearHitch gun model=%d part=%s sectionMS=%.4f"),Family,*Slowest,Peak*1000.);
}
FSectionTime::FSectionTime(bool Shape,const FString* Part):Live(Active),Binding(Shape),Label(Part)
{
    if(Live)At=FPlatformTime::Seconds();
}
FSectionTime::~FSectionTime()
{
    if(!Live)return;
    const double Time=FPlatformTime::Seconds()-At;
    (Binding?Live->Assembly:Live->Read)+=Time;
    if(Binding&&Label&&Time>Live->Peak)
    {
        Live->Peak=Time;
        if(Time>.004)Live->Slowest=*Label;
    }
}
#endif

// Visit only the selected hardware, including a single shared shoe even
// when both rail and coupler are fitted. A bare slot needs no extra mesh.
template<class Visitor>
static void Fittings(int32 Kit,Visitor Accept)
{
    const int32 Rail=Prism::Part(Kit,0),Coupler=Prism::Part(Kit,1);
    if(!Rail&&!Coupler)return;
    if(Rail)Accept(FString::Printf(TEXT("prism%d"),Rail));
    if(Coupler)Accept(FString::Printf(TEXT("prism%d"),Coupler));
    Accept(FString(TEXT("prism_shoe")));
}

// One bounded packet. Its work list is immutable after dispatch. Publish
// each finished piece under a short lock so a rushed draw can use an early
// frame without ever waiting for matching pawls, lever or pendant.
struct FPacket
{
    TArray<FString> Files;
    FString Folder;
    FCriticalSection Guard;
    TMap<FString,FluxShapeData::FParts> Done;
    std::atomic_bool Cancelled{false};
    void Read()
    {
        for(const FString& File:Files)
        {
            if(Cancelled.load())break;
            FluxShapeData::FParts Built;
            Decode(Folder/(File+TEXT(".tri")),Built);
            if(Built.Num())
            {
                FScopeLock Publish(&Guard);
                Done.Add(File,MoveTemp(Built));
            }
        }
    }
    bool Take(const FString& File,FluxShapeData::FParts& Destination)
    {
        if(Cancelled.load())return false;
        FScopeLock Claim(&Guard);
        return Done.RemoveAndCopyValue(File,Destination);
    }
    void Add(const FString& File)
    {
        const FString Path=FluxChasing::File(File);
        const auto* Previous=Shapes().Find(Path);
        if(!Previous||!Previous->IsValid()||!(*Previous)->Num())Files.AddUnique(Path);
    }
    void Legacy(int32 Model,const FString& Name,bool Service,int32 Keepsake)
    {
        auto Link=[this,&Name](const TCHAR* Suffix){Add(Name+Suffix);};
        if(Service)
        {
            if(Model==2){Link(TEXT("_pump"));Link(TEXT("_shell"));}
            if(Model==3){Link(TEXT("_belt"));Link(TEXT("_roller"));}
            if(Model==4)Link(TEXT("_grip"));
        }
        if(Model>=5&&Model<=12&&!FRivetAction::Classic())
        {
            const FString Stem=FString::Printf(TEXT("rivet_%d_"),Model);
            Add(Stem+TEXT("rail"));Add(Stem+TEXT("drive"));
            if(FRivetAction::Machined(Model))
            {
                Link(TEXT("_machined_jacket"));Link(TEXT("_machined_dial"));
            }
        }
        if(Model>=30&&Model<=34)Link(TEXT("_rotor"));
        if(Model>=43&&Model<=52)Link(TEXT("_trigger"));
        if(Model>=47&&Model<=52)Link(TEXT("_iron"));
        switch(Model)
        {
        case 26:Link(TEXT("_cam"));Link(TEXT("_string"));Link(TEXT("_bolt"));Link(TEXT("_carrier"));break;
        case 28:case 29:Link(TEXT("_rotor"));break;
        case 32:Link(TEXT("_cam"));break;
        case 36:Link(TEXT("_pawl_l"));Link(TEXT("_pawl_r"));Link(TEXT("_round"));break;
        case 37:Link(TEXT("_blade"));break;
        case 38:Link(TEXT("_orbit"));Link(TEXT("_mote"));break;
        case 39:Link(TEXT("_rotor"));Link(TEXT("_sleeve"));break;
        case 40:Link(TEXT("_cradle"));Link(TEXT("_vent_l"));Link(TEXT("_vent_r"));break;
        case 41:Link(TEXT("_petal0"));Link(TEXT("_petal1"));Link(TEXT("_petal2"));Link(TEXT("_seed"));break;
        case 42:Link(TEXT("_fin_l"));Link(TEXT("_fin_r"));Link(TEXT("_rotor"));break;
        case 43:Link(TEXT("_spindle"));Link(TEXT("_shuttle"));break;
        case 44:Link(TEXT("_pump"));Link(TEXT("_cam"));break;
        case 45:Link(TEXT("_belt"));Link(TEXT("_cover"));Link(TEXT("_roller"));break;
        case 46:Link(TEXT("_fin_l"));Link(TEXT("_fin_r"));Link(TEXT("_rocket"));break;
        case 47:
            Link(TEXT("_bow_l"));Link(TEXT("_bow_r"));Link(TEXT("_nock"));
            if(Keepsake==AuroraBook::Sunspoke)Link(TEXT("_sunspoke"));
            break;
        case 48:
            Link(TEXT("_pump"));Link(TEXT("_pistons"));Link(TEXT("_gauge"));
            if(Keepsake==415){Link(TEXT("_breaksong_frame"));Link(TEXT("_breaksong_choir"));}
            break;
        case 49:
            Link(TEXT("_coil"));Link(TEXT("_jaw_l"));Link(TEXT("_jaw_r"));
            if(Keepsake==AuroraBook::Counterflow)Link(TEXT("_counterflow"));
            break;
        case 50:
            Link(TEXT("_loop"));Link(TEXT("_hammer"));Link(TEXT("_lifter"));
            if(Keepsake==431){Link(TEXT("_northglass_frame"));Link(TEXT("_northglass_rose"));}
            break;
        case 51:
            Link(TEXT("_tape"));Link(TEXT("_hub"));
            if(Keepsake==AuroraBook::Lockwing){Link(TEXT("_fin_l"));Link(TEXT("_fin_r"));}
            break;
        case 52:
            Link(TEXT("_bridge"));
            if(Keepsake==447)
            {
                Link(TEXT("_twinflash_frame"));Link(TEXT("_twinflash_key"));
                Link(TEXT("_twinflash_mirror_l"));Link(TEXT("_twinflash_mirror_r"));
            }
            else{Link(TEXT("_fork_l"));Link(TEXT("_fork_r"));}
            break;
        default:break;
        }
    }
    void Ejector(int32 Model)
    {
        if(FRivetAction::Classic()||!Rivet::Valid(Model))return;
        if(Rivet::Gas(Model)){Add(TEXT("rivet_valve"));Add(TEXT("rivet_vapor"));return;}
        using EFeed=Rivet::EFeed;
        switch(Rivet::Ports[Model].Feed)
        {
        case EFeed::Short:case EFeed::Hold:Add(TEXT("rivet_short"));break;
        case EFeed::Hull:case EFeed::Double:Add(TEXT("rivet_hull"));break;
        case EFeed::Belt:Add(TEXT("rivet_link"));Add(TEXT("rivet_rifle"));break;
        default:Add(TEXT("rivet_rifle"));break;
        }
    }
    void Choose(int32 Model,int64 Fit,int32 Keepsake)
    {
        Folder=FPaths::ProjectContentDir()/TEXT("Models");
        const FString Name=FFluxVectorRig::Asset(Model);
        Add(Name+TEXT("_frame"));
        const bool Service=Enamel::ServiceReady(Model);
        if(Model>=13||Enamel::HeroReady(Model)||Service)Add(Name+TEXT("_action"));
        if((Model!=1&&(Model!=2||Service))||(Model==1&&!Gunplay::Classic()&&Enamel::HeroReady(1)))Add(Name+TEXT("_mag"));
        if(Highwater::SharedRig(Model))
        {
            static const TCHAR* const Links[]={TEXT("_rotor"),TEXT("_pawl_l"),TEXT("_pawl_r"),TEXT("_trigger"),TEXT("_cam"),TEXT("_iron")};
            for(const auto* Link:Links)Add(Name+Link);
        }
        else Legacy(Model,Name,Service,Keepsake);
        Ejector(Model);
        if(!Fit)return;
        const int32 Charm=BenchRules::Read(Fit,BenchRules::Charm);
        if(Charm>0&&Charm<=FCharmRig::Count)
            for(int32 I=0;I<FCharmRig::Parts;++I)Add(FCharmRig::Asset(Charm,I));
        for(int32 I=0;I<FWorkshopRig::AuxCount;++I)
        {
            const int32 V=BenchRules::Read(Fit,BenchRules::Legacy+I);
            if(V>0&&V<=FWorkshopRig::Variants)Add(FString::Printf(TEXT("fit_motion_%d_%d"),I,V));
        }
        for(int32 I=0;I<FWorkshopRig::Count;++I)
        {
            const int32 V=BenchRules::Read(Fit,I);
            if(V>0&&V<=FWorkshopRig::Variants)Add(FWorkshopRig::Asset(I,V));
            if(I==FWorkshopRig::Grip&&V==3)Add(TEXT("fit_grip_sleeve"));
        }
    }
};

struct FQueue
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UFluxSave> Save;
    TSharedPtr<FPacket,ESPMode::ThreadSafe> Batch;
    TFuture<void> Task;
    int32 Model=INDEX_NONE,Selected=INDEX_NONE,Cycle=INDEX_NONE;
    int32 From=INDEX_NONE,Items=0,Special=INDEX_NONE,Fitment=INDEX_NONE;
    TSharedPtr<FStreamableHandle> Die,Primer;
    void DropPrimer()
    {
        if(Primer&&Primer->IsActive())Primer->CancelHandle();
        Primer.Reset();
    }
    void SightFinish(int32 M)
    {
        // Iron sights use M_Enamel independently of the receiver die.
        // Retain at most one shared surface, without a completion callback.
#if !UE_BUILD_SHIPPING
        static const bool Disabled=FParse::Param(FCommandLine::Get(),TEXT("ClassicGunPrimer"));
        if(Disabled)return;
#endif
        if(!Highwater::SharedRig(M)){DropPrimer();return;}
        if(Primer||!FApp::CanEverRender()||!UAssetManager::IsInitialized())return;
        const FSoftObjectPath Surface{FString(TEXT("/Game/Finish/M_Enamel.M_Enamel"))};
        Primer=UAssetManager::GetStreamableManager().RequestAsyncLoad(Surface);
    }
    int32 House=INDEX_NONE;
    void DropGrain()
    {
        if(Die&&Die->IsActive())Die->CancelHandle();
        Die.Reset();
        House=INDEX_NONE;
    }
    // The handle only retains an asset. No completion callback can mutate a
    // receiver or apply a finish to a new weapon after a profile switch.
    void Etching(int32 M)
    {
        static const bool Enabled=!FParse::Param(FCommandLine::Get(),TEXT("ClassicAtelier"))&&
            !FParse::Param(FCommandLine::Get(),TEXT("NoSurfaceFinish"))
#if !UE_BUILD_SHIPPING
            &&!FParse::Param(FCommandLine::Get(),TEXT("ClassicGunDie"))
#endif
            ;
        const int32 Next=Enabled&&Arsenal::Handles(M)?int32(Arsenal::Design(M).House):INDEX_NONE;
        if(Next==House)return;
        DropGrain();
        if(Next<0||Next>=ArsenalMetal::DieCount||!FApp::CanEverRender()||!UAssetManager::IsInitialized())return;
        House=Next;
        Die=UAssetManager::GetStreamableManager().RequestAsyncLoad(FSoftObjectPath(ArsenalMetal::DiePath(House)));
    }
    int64 Code=0;
    float Dwell=0,Refresh=0;
    void Reset()
    {
        if(Batch)Batch->Cancelled.store(true);
        Batch.Reset();
        DropGrain();DropPrimer();
        Model=Selected=Cycle=From=Special=Fitment=INDEX_NONE;
        Dwell=Refresh=0;
        Save.Reset();
        Owner.Reset();
    }
    void Profile(AField& F)
    {
        if(Owner.Get()==&F&&Save.Get()==F.P.Get())return;
        Reset();
        Owner=&F;
        Save=F.P.Get();
    }
    void Request(int32 M,int64 Fit,int32 Gun=INDEX_NONE,int32 Planned=INDEX_NONE)
    {
        const int32 Sockets=Planned>=0?Planned:
            Gun>=0&&Save.IsValid()&&Gun<Save->GunCount()?Save->PrismKit(Gun):0;
        const int32 Edition=Gun>=0&&AuroraBook::Handles(M)&&Save.IsValid()&&
            (AuroraBook::Zone(Gun)>=0||FAuroraRig::InstrumentPreview(*Save.Get(),Gun))?Gun:INDEX_NONE;
        if(M==Model&&Fit==Code&&Special==Edition&&Fitment==Sockets)return;
        if(Batch)Batch->Cancelled.store(true);
        // A quick sweep can change selection several times in one read.
        // Retry the newest pick next tick. Never enqueue obsolete requests.
        if(Task.IsValid()&&!Task.IsReady()){Model=INDEX_NONE;return;}
        Batch.Reset();
        Model=M;Code=Fit;Special=Edition;Fitment=Sockets;
        if(M<0||M>=Arsenal::ModelCount||!FPlatformProcess::SupportsMultithreading()||
            IsEngineExitRequested()||!GThreadPool)return;
        Etching(M);
        SightFinish(M);
        auto Job=MakeShared<FPacket,ESPMode::ThreadSafe>();
        Job->Choose(M,Fit,Edition);
        // The equipped pair is already known while the armory card is
        // selected. Post only filenames to the reader, never the profile.
        Fittings(Sockets,[&Job](const FString& File){Job->Add(File);});
        if(!Job->Files.Num())return;
        Batch=Job;
        Task=Async(EAsyncExecution::ThreadPool,[Job](){Job->Read();});
    }
};
static FQueue& State()
{
    check(IsInGameThread());
    static FQueue Queue;
    return Queue;
}

#if !UE_BUILD_SHIPPING
static bool FinishReady(int32 Model)
{
    const auto& Handle=State().Primer;
    return Highwater::SharedRig(Model)&&Handle&&Handle->HasLoadCompleted()&&Handle->GetLoadedAsset()!=nullptr;
}
static bool GrainReady(int32 Model)
{
    const auto& Q=State();
    return Arsenal::Handles(Model)&&Q.House==int32(Arsenal::Design(Model).House)&&
        Q.Die&&Q.Die->HasLoadCompleted()&&Q.Die->GetLoadedAsset()!=nullptr;
}
#endif
bool Take(const FString& Name,FluxShapeData::FParts& Destination)
{
    auto& Q=State();
    const auto& Batch=Q.Batch;
    bool Hit=false;
    if(Batch&&Q.Owner.IsValid()&&Q.Owner->P.Get()==Q.Save.Get())
        Hit=Batch->Take(Name,Destination);
#if !UE_BUILD_SHIPPING
    if(Active){Active->Ready+=int32(Hit);Active->Cold+=int32(!Hit);}
#endif
    return Hit;
}
void Close(const AField& F)
{
    auto& Q=State();
    if(Q.Owner.Get()!=&F&&Q.Owner.IsValid())return;
    Q.Reset();
    // A normal EndPlay, reconnect or profile transition never waits on IO.
    // Only drain before actual engine shutdown, while dependencies still exist.
    if(IsEngineExitRequested()&&Q.Task.IsValid()){Q.Task.Wait();Q.Task=TFuture<void>();}
}

#if !UE_BUILD_SHIPPING
void Preview(AField& F,int32 Model,int64 Fit,int32 Sockets)
{
    if(Original())return;
    auto& Q=State();
    Q.Profile(F);
    Q.Request(Model,Fit,INDEX_NONE,Sockets);
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
bool AuditPacket()
{
    // A private packet exercises the live decoder even after the real
    // receiver has already been cached. No test entries enter Shapes().
    const int32 Model=Arsenal::ModelCount-1;
    auto Job=MakeShared<FPacket,ESPMode::ThreadSafe>();
    Job->Folder=FPaths::ProjectContentDir()/TEXT("Models");
    const FString Key=FFluxVectorRig::Asset(Model);
    Job->Files={Key+TEXT("_frame"),Key+TEXT("_pawl_l"),Key+TEXT("_mag"),FCharmRig::Asset(3,1),TEXT("fit_motion_4_3")};
    // Audit every legal pair, as well as corrupt input. The files that
    // follow are decoded once per unique name and compared vertex by vertex.
    for(int32 Kit=-1;Kit<=25;++Kit)
    {
        TArray<FString> Pack;
        Fittings(Kit,[&Pack](const FString& File){Pack.Add(File);});
        if(Kit<1||Kit>24){if(!Pack.IsEmpty())return false;continue;}
        const int32 A=Kit%5,B=Kit/5;
        if(Pack.Num()!=1+int32(A!=0)+int32(B!=0)||Pack.Last()!=TEXT("prism_shoe"))return false;
        if(A&&Pack[0]!=FString::Printf(TEXT("prism%d"),A))return false;
        if(B&&Pack[int32(A!=0)]!=FString::Printf(TEXT("prism%d"),4+B))return false;
        for(const FString& File:Pack)Job->Files.AddUnique(File);
    }
    if(Job->Files.Num()!=14)return false;
    if(FPlatformProcess::SupportsMultithreading())
    {
        auto Runner=Async(EAsyncExecution::ThreadPool,[Job](){Job->Read();});
        Runner.Wait();
    }
    else Job->Read();
    FluxShapeData::FParts Output;
    if(Job->Take(Key+TEXT("_rotor"),Output))return false;
    for(const FString& File:Job->Files)
    {
        FluxShapeData::FParts Truth;
        Decode(Job->Folder/(File+TEXT(".tri")),Truth);
        if(!Truth.Num()||!Job->Take(File,Output)||Truth.Num()!=Output.Num())return false;
        auto Actual=Output.CreateConstIterator();
        for(const auto& Part:Truth)
        {
            if(!Actual||Actual.Key()!=Part.Key||Actual.Value().V!=Part.Value.V||
                Actual.Value().Faces!=Part.Value.Faces)return false;
            ++Actual;
        }
        if(Job->Take(File,Output))return false;
    }
    FQueue Sandbox;
    Sandbox.Batch=Job;
    Job->Read();
    if(!Job->Done.Num())return false;
    Sandbox.Reset();
    if(Job->Take(Job->Files[0],Output))return false;
    Job->Done.Reset();
    Job->Read();
    return Job->Done.IsEmpty()&&!Sandbox.Save.IsValid()&&!Sandbox.Owner.IsValid();
}
#endif

void Tick(AField& F,float Dt)
{
#if !UE_BUILD_SHIPPING
    if(Original()||F.TrialMode)return;
#endif
    auto& Q=State();
    if(!F.Rejoin.Foreground||F.Rejoin.BlockPad)
    {
        if(Q.Owner.Get()==&F)Q.Reset();
        return;
    }
    Q.Profile(F);
    if(!F.P||!F.Ready||F.Dead||F.Clear)return;
    const auto& P=*F.P;
    int32 Pick=INDEX_NONE;
    bool Hover=true;
    if(F.Quick.Active)Pick=F.Quick.Setup?F.Quick.Candidate:P.QuickId(F.Quick.At);
    else if(F.GearStudio.Active&&!F.GearStudio.Blade())Pick=F.GearStudio.Item(F);
    else if(F.BenchDesk.Active)Pick=F.BenchDesk.Gun;
    else if(F.Menu&&!F.Tree&&!F.Settings&&!F.HeroPage&&!F.Chart&&P.Owned.IsValidIndex(F.Cursor))
        Pick=P.Owned[F.Cursor];
    else if(!F.Menu)
    {
        Hover=false;
        Q.Refresh-=Dt;
        if(Q.Refresh<=0||Q.From!=P.Equipped||Q.Items!=P.Owned.Num())
        {
            Q.Cycle=P.CycleId(1);
            Q.From=P.Equipped;Q.Items=P.Owned.Num();Q.Refresh=1.f;
        }
        Pick=Q.Cycle;
    }
    if(Pick!=Q.Selected){Q.Selected=Pick;Q.Dwell=0;}
    Q.Dwell+=Dt;
    if(Pick<0||Pick>=P.GunCount()||Pick==P.Equipped)return;
    if(Q.Dwell<(Hover?.066f:.2f))return;
    Q.Request(P.Gun(Pick).Model,P.Bench.Get(Pick),Pick);
}
}
