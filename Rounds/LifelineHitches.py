"""Check district Warden lookahead and compare two isolated render captures.

python -B Rounds/LifelineHitches.py --check
python -B Rounds/LifelineHitches.py --compare Control/Trace.log Prepared/Trace.log
python -B Rounds/LifelineHitches.py --compare-mesh SurfaceOnly/Trace.log Prepared/Trace.log
python -B Rounds/LifelineHitches.py --compare-host PanelsOnly/Trace.log Prepared/Trace.log
Both captures use -FluxPlayMetrics. Apply the matching Classic switch to the control.
"""
from pathlib import Path
import argparse
import math
import re
import subprocess
import tempfile

from LifelineCheck import ROOT, SOURCE, compile_probe

PORTABLE = r"""
#include "BreakshoreRules.h"
#include "HighcourtRules.h"
#include "HighcourtArt.inl"
#include "LifelineRules.h"
#include "OutlandsAtlas.h"
#include <atomic>
#include <cstdlib>
#include <cstdio>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

#define NEED(c) do {if(!(c)){std::printf("lookahead FAIL line %d %s\n",__LINE__,#c);return 1;} ++Checks;}while(0)
#define UE_LOG(Type,Level,Format,...) Count(Format,__VA_ARGS__)
#define TEXT(x) x
#define check(c) do {if(!(c))std::abort();}while(0)
#define MoveTemp(value) std::move(value)
using TCHAR=char;
constexpr int INDEX_NONE=-1;
int Checks=0,Cancels=0,Orders=0,Warnings=0;
bool Game=true,Silver=true,Engine=true,Control=false,Telemetry=false,Fail=false;
template<class... A>void Count(const char* Fmt,A...){if(std::string(Fmt).find("Highcourt")==0)++Warnings;}
struct FString:std::string{
    using std::string::string;
    static FString Printf(const char* fmt,const char* a,const char* b){
        char buf[256]{};std::snprintf(buf,sizeof(buf),fmt,a,b);return buf;
    }
};
struct FSoftObjectPath{FString Key;explicit FSoftObjectPath(FString Key):Key(Key){}};
template<class T>using TArray=std::vector<T>;
template<class T>struct TSharedPtr:std::shared_ptr<T>{
    TSharedPtr(std::shared_ptr<T> P={}):std::shared_ptr<T>(P){}
    T* Get()const{return this->get();}
    void Reset(){this->reset();}
};
template<class T>struct TWeakObjectPtr{
    T* Value=nullptr;
    T* Get()const{return Value;}
    T* operator->()const{return Value;}
    operator T*()const{return Value;}
    bool IsValid()const{return Value!=nullptr;}
    void operator=(T* P){Value=P;}
};
template<class T>TSharedPtr<T> MakeShared(){return std::make_shared<T>();}
template<class T>struct TFuture{};
std::function<void()> DuringLoad;
struct FStreamableHandle{
    bool Done=false,Canceled=false;
    bool IsActive()const{return !Canceled;}
    bool HasLoadCompleted()const{return Done;}
    void CancelHandle(){Canceled=true;++Cancels;}
};
struct UAssetManager{
    TArray<FSoftObjectPath> Paths;
    static bool IsInitialized(){return Engine;}
    static UAssetManager& GetStreamableManager(){static UAssetManager One;return One;}
    TSharedPtr<FStreamableHandle> RequestAsyncLoad(TArray<FSoftObjectPath> P){
        ++Orders;Paths=P;if(DuringLoad)DuringLoad();
        return Fail?TSharedPtr<FStreamableHandle>{}:MakeShared<FStreamableHandle>();
    }
};
bool IsInGameThread(){return Game;}
namespace FluxSilver {bool Enabled(){return Silver;}}
struct FPlatformTime{static double Seconds(){return .1;}};
struct Flag{bool Value=false;bool Active()const{return Value;}};
struct Jobs{int Raw[Outland::Sites]{};bool IsValidIndex(int I)const{return Outland::Valid(I);}
    int operator[](int I)const{return Raw[I];}};
struct UFluxSave{int Wave=1,RainfrontWave=1,BreakshoreWave=1,HighcourtTicket=0,JourneyId=3;int64_t OutlandsTaken=0;Jobs OutlandsJobs;};
struct AActor{};
bool IsValid(AActor* a){return a!=nullptr;}
struct FHostile{
    AActor* Actor;int Type;bool Warden=true;
    bool Principal()const{return Warden;}
};
namespace FluxShapeData{struct FParts{bool Empty=true;bool IsEmpty()const{return Empty;}};}
namespace HighcourtArt{struct FLookahead;}
struct AField{
    TWeakObjectPtr<UFluxSave> P;UFluxSave* Story=nullptr;
    bool Practice=false,HasBoss=true;int Seed=757,BossType=5,PendingCourtHost=INDEX_NONE;
    Flag Dungeon,Lantern,Estuary,Opera,Passage,Redoubt,IsleRun,Aviary;
    struct Toggle{bool Active=false;}Proof,Vigil;
    struct CrownFlag{Flag Crown;}Trek;
    struct Trial{int TrialWave=1,TrialType=5,TrialFace=1;}Vault;
    struct SummitMode:Flag{struct Seat{int Zone=0,Threat=0;}Order;}Summit;
    TSharedPtr<HighcourtArt::FLookahead> CourtLookahead;
};
namespace Highcourt{
int SelectFor(const AField&,int);
// SELECTOR
}
namespace HighcourtArt{
namespace Studio{
struct FPanelJob{
    int Id=-1;std::atomic_bool Cancelled{false},Complete{false},HaltBody{false};
    bool Ready=false;
    bool Consume(const FString& Name,FluxShapeData::FParts& Parts){
        if(!Ready||HaltBody.load()||Cancelled.load()||Name!="beacon_hull")return false;
        Ready=false;Parts.Empty=false;return true;
    }
};
using FPanelPtr=TSharedPtr<FPanelJob>;
}
// HANDLE
namespace Studio{
bool Classic(){return Control;}
bool Measure(){return Telemetry;}
int Resident(const TArray<FSoftObjectPath>&){return 0;}
// PATHS
}
// OWNER
// BIND
void FLookahead::Launch(const AField& F){
    Career=F.P.Get();Wave=F.P->Wave;Seed=F.Seed;Journey=F.P->JourneyId;
    Panels=MakeShared<Studio::FPanelJob>();Panels->Id=Id;
    BodyCount=6;Bodies=true;
}
// QUEUE
void Enter(AField& F,int Host){Prepare(F,Host);Start(F);}
}
namespace Outland{
// HOME
struct SiteState{
    int Site=0;
    bool Paid(int64_t Mask)const{return Has(Mask,Site);}
};
void Enter(AField& F, SiteState& S){
    // ENTRY
    HighcourtArt::Start(F);
}
}
int main(){
    UFluxSave P;AField F;F.P=&P;
    using namespace Highcourt;
    using namespace HighcourtArt;
    std::set<int> Districts,Faces,Hosts,Base;
    std::set<std::string> Dies;
    const char* Expected[]={"Cinder","Arc","Brine","Sun","Void","Rime"};
    auto& Manager=UAssetManager::GetStreamableManager();
    for(int Host:Original){
        for(int Face=0;Face<Variants;++Face){
            F.BossType=Host;
            int Id=Ticket(Host,Face);
            if(!Valid(Id)) {NEED(!Face);Base.insert(Host);continue;}
            Faces.insert(Id);
            NEED(Cards[Id].Host==Host);
            auto Paths=Studio::Assets(Id);
            NEED(Paths.size()==4);
            NEED(Paths[0].Key=="/Game/Finish/M_Signal.M_Signal");
            NEED(Paths[1].Key=="/Game/Finish/M_Highcourt.M_Highcourt");
            NEED(Paths[2].Key=="/Game/Finish/T_Highcourt.T_Highcourt");
            std::string Foil=std::string("T_Highcourt_")+Expected[int(Cards[Id].Kind)];
            NEED(Paths[3].Key=="/Game/Finish/"+Foil+"."+Foil);Dies.insert(Foil);
        }
    }
    NEED(Base.size()==18&&Faces.size()==54&&Dies.size()==6);
    int Sorties=0,Regions=0;
    for(int Seed:{0,1,13,72,757,75037}){
        F.Seed=Seed;
        for(int W=1;W<=Breakshore::Count;++W){
            P.BreakshoreWave=P.RainfrontWave=P.Wave=W;
            Districts.insert(Breakshore::Card(unsigned(Seed)+W*7919u,W));
            for(int Host:Original){
                F.BossType=Host;
                int I=Identity(Host,Seed,W);
                NEED(Select(F)==I&&SelectFor(F,Host)==I);
                Enter(F,Host);
                NEED(bool(F.CourtLookahead)==Valid(I));
                if(Valid(I)){
                    NEED(F.CourtLookahead->Id==I&&Manager.Paths[3].Key==Studio::FoilPath(I));
                    auto Handle=F.CourtLookahead->Load;Handle->Done=(W%2)==0;
                    Reset(F);NEED(!F.CourtLookahead&&Handle->Canceled!=Handle->Done);
                }
                P.BreakshoreWave=0;NEED(Select(F)==PriorIdentity(Host,Seed,W));
                P.RainfrontWave=0;NEED(Select(F)<0);
                Enter(F,Host);NEED(!F.CourtLookahead);
                P.BreakshoreWave=P.RainfrontWave=W;
            }
            for(int Loss:{0,1,10}){
                int Host=LifelineOps::Plan(unsigned(Seed),W,Loss).Boss;
                F.BossType=Host;Hosts.insert(Host);
                Enter(F,Host);int ExpectedId=Identity(Host,Seed,W);
                NEED((F.CourtLookahead?F.CourtLookahead->Id:-1)==ExpectedId);
                Reset(F);++Sorties;
            }
        }
        for(int Region=0;Region<12;++Region)for(int Site=0;Site<Outland::Sites;++Site){
            P.BreakshoreWave=P.RainfrontWave=P.Wave=Site+1;
            F.BossType=Outland::Boss(Site,Region);
            Outland::SiteState S;S.Site=Site;
            P.OutlandsTaken=0;Outland::Enter(F,S);
            NEED((F.CourtLookahead?F.CourtLookahead->Id:-1)==Identity(F.BossType,Seed,P.Wave));Reset(F);
            P.OutlandsTaken=Outland::Bit(Site);Outland::Enter(F,S);NEED(!F.CourtLookahead);
            P.OutlandsTaken=Outland::All;P.OutlandsJobs.Raw[Outland::Home]=7;Outland::Enter(F,S);
            NEED((F.CourtLookahead?F.CourtLookahead->Id:-1)==(Site==Outland::Home?Identity(32,Seed,P.Wave):-1));
            Reset(F);P.OutlandsJobs.Raw[Outland::Home]=0;Outland::Enter(F,S);NEED(!F.CourtLookahead);
            ++Regions;
        }
    }
    NEED(Districts.size()==450&&*Districts.begin()==0&&*Districts.rbegin()==449&&Hosts.size()==15);
    F.Summit.Value=true;
    for(int Z=0;Z<3;++Z)for(int Face=1;Face<=3;++Face){
        int Id=Summit(Z,Face);
        F.Summit.Order.Zone=Z;F.Summit.Order.Threat=Face>2?2:Face;
        P.HighcourtTicket=Id+1;Enter(F,Cards[Id].Host);
        NEED(F.CourtLookahead&&F.CourtLookahead->Id==Id);
        Reset(F);Enter(F,5);NEED(!F.CourtLookahead);
    }
    F.Summit.Value=false;
    P.Wave=P.BreakshoreWave=P.RainfrontWave=1;F.Seed=757;F.BossType=5;
    NEED(Select(F)==36);
    for(bool* Off:{&Game,&Silver}){*Off=false;Enter(F,5);NEED(!F.CourtLookahead);*Off=true;}
    for(bool* On:{&Control,&F.Practice,&F.Dungeon.Value,&F.Proof.Active,&F.Trek.Crown.Value,&F.IsleRun.Value}){
        *On=true;Enter(F,5);NEED(!F.CourtLookahead);*On=false;
    }
    NEED(Warnings==0);
    Telemetry=true;Engine=false;Enter(F,5);NEED(!F.CourtLookahead&&Warnings==1);Engine=true;
    Fail=true;Enter(F,5);NEED(F.CourtLookahead&&!F.CourtLookahead->Load&&Warnings==2);Reset(F);Fail=false;
    const int Submitted=Orders,Stale=Cancels;
    Prepare(F,5);NEED(!F.CourtLookahead&&F.PendingCourtHost==5&&Submitted==Orders);
    Reset(F);Start(F);NEED(!F.CourtLookahead&&Submitted==Orders);
    DuringLoad=[&](){Reset(F);Prepare(F,6);};
    Enter(F,5);NEED(!F.CourtLookahead&&F.PendingCourtHost==6&&Cancels==Stale+1);
    DuringLoad={};Reset(F);Enter(F,5);NEED(F.CourtLookahead&&F.CourtLookahead->Load);
    auto Packet=F.CourtLookahead->Panels;
    NEED(Packet&&!F.CourtLookahead->Take(36,true));
    Reset(F);Reset(F);NEED(!F.CourtLookahead&&Packet->Cancelled.load());
    Enter(F,5);F.CourtLookahead->Panels->Complete.store(true);
    NEED(!F.CourtLookahead->Take(35,true)&&!F.CourtLookahead->Take(36,false));
    Packet=F.CourtLookahead->Panels;
    NEED(F.CourtLookahead->Take(36,true)&&!F.CourtLookahead->Take(36,true)&&Packet->HaltBody.load());Reset(F);
    UFluxSave Next=P;
    DuringLoad=[&](){F.P=&Next;};
    Enter(F,5);NEED(!F.CourtLookahead);F.P=&P;
    DuringLoad=[&](){F.P=nullptr;};
    Enter(F,5);NEED(!F.CourtLookahead);F.P=&P;
    DuringLoad=[&](){F.Seed=759;};
    Enter(F,5);NEED(!F.CourtLookahead);F.Seed=757;
    DuringLoad=[&](){++F.P->Wave;};
    Enter(F,5);NEED(!F.CourtLookahead);--F.P->Wave;
    DuringLoad=[&](){--F.P->JourneyId;};
    Enter(F,5);NEED(!F.CourtLookahead);++F.P->JourneyId;
    DuringLoad={};Enter(F,5);
    FluxShapeData::FParts Parts;
    AActor A,B;
    NEED(!FHostBind::Take(&A,"beacon_hull",Parts));
    {
        const FHostBind Bind(F,{&A,5});
        NEED(!FHostBind::Take(&A,"beacon_hull",Parts));
        auto First=F.CourtLookahead;
        First->Panels->Ready=true;
        NEED(!FHostBind::Take(&A,"unrelated",Parts));
        NEED(!FHostBind::Take(&B,"beacon_hull",Parts));
        NEED(!FHostBind::Take(nullptr,"beacon_hull",Parts));
        {const FHostBind Other(F,{&A,5,false});NEED(!FHostBind::Take(&A,"beacon_hull",Parts));}
        {const FHostBind Nested(F,{&B,5});NEED(!FHostBind::Take(&B,"beacon_hull",Parts));}
        {const FHostBind Wrong(F,{&B,32});NEED(!FHostBind::Take(&B,"beacon_hull",Parts));}
        F.P=&Next;NEED(!FHostBind::Take(&A,"beacon_hull",Parts));F.P=&P;
        ++P.Wave;NEED(!FHostBind::Take(&A,"beacon_hull",Parts));--P.Wave;
        ++F.Seed;NEED(!FHostBind::Take(&A,"beacon_hull",Parts));--F.Seed;
        ++P.JourneyId;NEED(!FHostBind::Take(&A,"beacon_hull",Parts));--P.JourneyId;
        F.Practice=true;NEED(!FHostBind::Take(&A,"beacon_hull",Parts));F.Practice=false;
        NEED(FHostBind::Take(&A,"beacon_hull",Parts)&&!Parts.IsEmpty()&&First->Served==1);
        Parts.Empty=true;NEED(!FHostBind::Take(&A,"beacon_hull",Parts));
        Reset(F);Enter(F,5);
        F.CourtLookahead->Panels->Ready=true;
        NEED(!FHostBind::Take(&A,"beacon_hull",Parts)&&F.CourtLookahead->Served==0);
        {const FHostBind Fresh(F,{&A,5});NEED(FHostBind::Take(&A,"beacon_hull",Parts));}
        NEED(First->Served==1&&F.CourtLookahead->Served==1);
    }
    Reset(F);NEED(!CurrentBodyScope);
    int Vertices=0;
    for(int Id:{14,26,36,50})
        Vertices+=3*HighcourtArt::Motion::Cards[Highcourt::Base(Id)].Triangles;
    for(int Id=0;Id<HighcourtArt::Motion::Cast;++Id){
        const auto& Card=HighcourtArt::Motion::Cards[Id];
        int Triangles=0,Sections=0;
        for(int J=0;J<Card.Count;++J){
            const auto& Link=Card.Link[J];
            Triangles+=Link.Count;Sections+=Link.Sections;
            std::printf("Panel %d %d %d %d",Id,J,Link.Count,Link.Sections);
            for(unsigned Dye:Card.Ink)std::printf(" %u",Dye);
            std::puts("");
        }
        NEED(Triangles==Card.Triangles&&Sections==Card.Sections);
    }
    std::printf("Decode parity expects %d vertices\n",Vertices);
    std::printf("Lookahead PASS checks=%d districts=%zu forms=%zu base=%zu foils=%zu sorties=%d sites=%d simulatedRequests=%d canceled=%d\n",
        Checks,Districts.size(),Faces.size(),Base.size(),Dies.size(),Sorties,Regions,Orders,Cancels);
}
"""


def require(test, reason):
    if not test:
        raise ValueError(reason)


def compile_check():
    """Exercise real cards, paths, scheduling and cancellation with a fake streamable manager."""
    read = lambda name: (SOURCE / name).read_text(encoding="utf-8-sig")
    art, court, isles = map(read, ("HighcourtArt.cpp", "Highcourt.cpp", "Outlands.cpp"))
    def between(text, start, end):
        pos = text.index(start)
        return text[pos:text.index(end, pos)]
    code = PORTABLE
    for key, block in (
        ("SELECTOR", between(court, "int Select(", "FString Title(")),
        ("HANDLE", between(art, "struct FLookahead", "namespace Studio")),
        ("OWNER", between(read("HighcourtArt.h"), "class FHostBind final", "// One asynchronous")),
        ("BIND", between(art, "bool FLookahead::Matches(", "void FLookahead::Launch(")),
        ("PATHS", between(art, "constexpr const TCHAR* Dies", "static bool Measure(")),
        ("QUEUE", between(art, "Studio::FPanelPtr FLookahead::Take(", "#if WITH_DEV_AUTOMATION_TESTS")),
        ("HOME", between(isles, "bool Crowned(", "const TCHAR* FleetName(")),
        ("ENTRY", between(isles, "const bool Finale=S.Site==Home", "return true;")),
    ):
        code = code.replace("// " + key, block)
    for label in ["M_Signal", "M_Highcourt", "T_Highcourt"] + [
        "T_Highcourt_" + name for name in ("Cinder", "Arc", "Brine", "Sun", "Void", "Rime")
    ]:
        item = ROOT / "Content" / "Finish" / (label + ".uasset")
        require(item.is_file() and item.stat().st_size > 0, f"Missing {item}")
    with tempfile.TemporaryDirectory(prefix="flux-court-", dir=ROOT/"Saved") as temp:
        path = Path(temp)
        src, exe = path/"lookahead.cpp", path/"lookahead.exe"
        src.write_text(code, encoding="utf-8")
        compile_probe(path, src, exe)
        proof = subprocess.run([str(exe)], cwd=path, timeout=30, text=True, capture_output=True)
        require(proof.returncode == 0, (proof.stdout+proof.stderr)[-500:])
        files = set()
        total = sections = 0
        for line in proof.stdout.splitlines():
            if not line.startswith("Panel "):
                print(line)
                continue
            actor, link, count, slots, *inks = map(int,line.split()[1:])
            panel = ROOT/"Content"/"Models"/f"hca_{actor:02d}_{link:02d}.tri"
            require(panel not in files and 0 < panel.stat().st_size <= 8*1024*1024, f"Invalid {panel}")
            files.add(panel)
            faces = panel.read_bytes().splitlines()
            require(len(faces) == count and len(inks) == 14, f"Bad panel count {panel}")
            passes = set()
            for raw in faces:
                data = raw.split()
                require(len(data) == 12, "Malformed panel row")
                channel = inks.index((int(data[0])<<16)+(int(data[1])<<8)+int(data[2]))
                passes.add(0 if channel<12 else channel-11)
            require(len(passes) == slots and 0 in passes, f"Wrong material sections {panel}")
            total += count
            sections += slots
        require(len(files) > 0, "No panel metadata")
        print(f"Lookahead art PASS parts={len(files)} faces={total} sections={sections}")


FIELDS = {
    "FluxCourtPlan": "wave seed host id enabled requested prior submitMs".split(),
    "FluxCourtFit": "wave seed host id enabled matched ready mask finish parts triangles finishMs fitMs".split(),
    "FluxCourtMesh": "wave seed host id enabled used panels workerMs".split(),
    "FluxCourtBody": "wave seed host id enabled files requested needed used ready workerMs bindMs".split(),
}
BODY_MODES = ("Lifeline", "Swarm", "Outlands")
BODY_FILES = {5: 6, 30: 11, 31: 10, 32: 8}
KEY = ("wave", "seed", "host", "id")
RECEIPTS = {
    "Campaign": "HarborRun complete PASS clear route=0 ",
    "Expedition": "HarborRun complete PASS clear route=1 ",
    "Swarm": "HarborRun complete PASS clear route=2 ",
    "Outlands": "FluxLinePlay complete PASS hero=37 class=97 seed=75037 ",
    "Lifeline": "LifelineDepth complete PASS wave=1 lean=0 result=lift ",
}
FAILURES = ("complete FAIL", "Fatal error:", "Assertion failed:", "Ensure condition failed",
            "Highcourt finish unavailable", "Highcourt signal unavailable",
            "Highcourt lookahead unavailable", "Highcourt lookahead request failed",
            "Highcourt panel missing or malformed", "Highcourt panel unavailable during preparation",
            "Highcourt body unavailable during preparation")


def check_bodies():
    """Cross-check the shared list with each rig and parse the complete set of loose shapes."""
    source = (SOURCE/"DistrictWarm.cpp").read_text(encoding="utf-8")
    groups = ((5, "Lamps", "TitanBeamRig", "beacon"), (32, "Root", "RootwakeRig", "rootwake"),
              (31, "Chimes", "CarillonRig", "carillon"), (30, "Orrery", "DriftOrrery", "orrery"))
    seen = set()
    triangles = sections = 0
    for host, name, rig, prefix in groups:
        block = re.search(r"\b"+name+r"\[\]\s*=\s*\{(.+?)\};", source, re.S)
        require(block is not None, "Missing base manifest for "+name)
        keys = re.findall(r'TEXT\("([a-z0-9_]+)"\)', block[1])
        binder = (SOURCE/(rig+".cpp")).read_text(encoding="utf-8")
        if host == 30:
            actual = {prefix+"_"+s for s in re.findall(r'Mount\(B,TEXT\("(\w+)"\)', binder)}
        else:
            actual = set(re.findall(r'TEXT\("('+prefix+r'_[a-z0-9_]+)"\)', binder))
        require(len(keys) == BODY_FILES[host] == len(actual) and set(keys) == actual and seen.isdisjoint(actual),
                "Mismatched base shape keys for "+rig)
        seen.update(actual)
        for key in keys:
            path = ROOT/"Content"/"Models"/(key+".tri")
            require(0 < path.stat().st_size <= 8*1024*1024, "Invalid size "+key)
            rows = path.read_text(encoding="ascii").splitlines()
            require(0 < len(rows) <= 100000, "Invalid triangle count "+key)
            inks = set()
            for row in rows:
                values = row.split()
                require(len(values) == 12 and all(len(v) <= 64 for v in values), "Bad triangle "+key)
                require(all(v.isdecimal() and 0 <= int(v) <= 255 for v in values[:3]), "Bad color "+key)
                require(all(math.isfinite(float(v)) for v in values[3:]), "Invalid coordinates "+key)
                inks.add(tuple(map(int,values[:3])))
            require(0 < len(inks) <= 256, "Invalid section count "+key)
            sections += len(inks)
            triangles += len(rows)
    print(f"Lookahead bodies PASS files={len(seen)} faces={triangles} sections={sections}")


def event(name, message):
    pairs = message.split()
    require(len(pairs) == len(FIELDS[name]), "Unexpected " + name + " schema")
    data = {}
    for field, pair in zip(FIELDS[name], pairs):
        prefix, _, token = pair.partition("=")
        require(prefix == field, f"Missing {field} in {name}")
        if field.endswith("Ms"):
            value = float(token)
            require(math.isfinite(value) and value >= 0, f"Invalid {field}")
        else:
            value = int(token)
        data[field] = value
    require(data["wave"] > 0 and 0 <= data["id"] < 54 and data["host"] > 0, "Invalid Warden identity")
    return data


def read_capture(text, enabled, panels=None, bodies=None):
    for key in FAILURES:
        require(key not in text, key)
    modes = [mode for mode, token in RECEIPTS.items() if token in text]
    require(len(modes) == 1 and text.count(RECEIPTS[modes[0]]) == 1, "Expected one completed route")
    clock = re.findall(r"FluxPlayClock ([^\r\n]+)", text)
    require(len(clock) == 1 and "width=" in clock[0] and "height=" in clock[0], "Missing viewport clock")
    cmd = re.findall(r"command line:\s*([^\r\n]*)", text, re.I)
    cmd = next((row for row in reversed(cmd) if "-FluxPlayMetrics" in row), "")
    require("-RenderOffscreen" in cmd and "-UseFixedTimeStep" in cmd, "Expected an offscreen fixed-step run")
    flags = set(cmd.split())
    require(("-ClassicCourtLookahead" in flags) == (not enabled), "Wrong lookahead switch")
    mesh = enabled and "-ClassicCourtMesh" not in flags
    host_enabled = mesh and "-ClassicCourtHost" not in flags and "-ColdDistricts" not in flags
    if panels is not None:
        require(mesh == bool(panels), "Wrong panel switch")
    if bodies is not None:
        require(modes[0] in BODY_MODES and host_enabled == bodies and mesh and "-ColdDistricts" not in flags,
                "Wrong route or base geometry switch")
    # Ignore user and output paths. Compare gameplay arguments, adapter, scaling, rate and effects.
    options = tuple(sorted(token for token in cmd.split() if token.startswith((
        "-FPS=", "-Flux", "-graphicsadapter=", "-NoSound", "-Classic", "-PlainFinish"
    )) and token not in ("-ClassicCourtLookahead", "-ClassicCourtMesh", "-ClassicCourtHost")))
    rates = [int(token[5:]) for token in options if token.startswith("-FPS=")]
    require(len(rates) == 1 and rates[0] > 0, "Invalid fixed rate")
    frames, plans, fits, flushes = [], [], [], set()
    pending = body = None
    for line in text.splitlines():
        if "FlushAsyncLoading(" in line:
            flushes.add(len(frames))
        elif "FluxPlayFrame " in line:
            row = tuple(map(float, line.split("FluxPlayFrame ", 1)[1].split()))
            require(len(row) == 11 and all(math.isfinite(v) for v in row), "Malformed frame")
            require(row[0] == len(frames)+1 and row[5] > 0 and row[6] >= 0, "Missing frame or interval")
            frames.append(row)
        elif "FluxCourtBody " in line:
            require(body is None and pending is None and mesh and modes[0] in BODY_MODES,
                    "Duplicate, misplaced or unexpected base geometry")
            body = event("FluxCourtBody", line.split("FluxCourtBody ", 1)[1])
            require(body["enabled"] == int(host_enabled) and body["files"] == BODY_FILES.get(body["host"]),
                    "Unexpected Warden base set")
            n = body["requested"]
            require(0 <= body["used"] <= body["needed"] <= body["files"] and
                    body["used"] <= n <= body["files"] * int(host_enabled), "Invalid base file counts")
            require(0 <= body["ready"] <= int(n > 0) and (body["workerMs"] > 0) == bool(body["ready"])
                    and (body["ready"] or not body["used"]) and body["bindMs"] > 0,
                    "Invalid base assembly timing")
            body["frame"] = len(frames)
        elif "FluxCourtMesh " in line:
            require(pending is None, "Duplicate panel receipt")
            pending = event("FluxCourtMesh", line.split("FluxCourtMesh ", 1)[1])
            require(pending["enabled"] == int(mesh) and 0 <= pending["used"] <= int(mesh),
                    "Unexpected worker state")
            require(pending["panels"] > 0 and bool(pending["used"]) == (pending["workerMs"] > 0),
                    "Invalid panel result")
            pending["frame"] = len(frames)
        elif "FluxCourtPlan " in line or "FluxCourtFit " in line:
            tag = "FluxCourtPlan" if "FluxCourtPlan " in line else "FluxCourtFit"
            item = event(tag, line.split(tag+" ", 1)[1])
            require(item["enabled"] == int(enabled), "Switch did not take effect")
            item["frame"] = len(frames)
            item["identity"] = tuple(item[k] for k in KEY)
            if tag == "FluxCourtPlan":
                require(item["requested"] == int(enabled) and 0 <= item["prior"] <= 15, "Invalid request")
                plans.append(item)
                continue
            require(plans and plans[-1]["identity"] == item["identity"], "Fit without matching forecast")
            plan = plans[-1]
            require("consumed" not in plan, "Duplicate fit")
            require(plan["frame"] < item["frame"], "No lead time")
            require(item["matched"] == int(enabled) and 0 <= item["ready"] <= int(enabled), "Incorrect handle")
            require(0 <= item["mask"] <= 15 and item["finish"] == 1, "Missing material")
            require(item["fitMs"] >= item["finishMs"] and item["parts"] > 0 and item["triangles"] > 0,
                    "Invalid assembly")
            if panels is not None:
                require(pending is not None, "Missing panel receipt")
            if bodies is not None:
                require(body is not None and pending is not None and pending["used"] == 1,
                        "Base comparison needs a prepared panel set on both sides")
                require(body["needed"] > 0 and (not bodies or
                        (body["ready"] and body["used"] == body["needed"])),
                        "No cold files or a missed body preparation")
            if body is not None:
                require(tuple(body[k] for k in KEY) == item["identity"] and body["frame"] == item["frame"]
                        and pending is not None, "Unmatched base assembly")
                item["body"] = body
                body = None
            if pending is not None:
                require(tuple(pending[k] for k in KEY) == item["identity"] and
                        pending["frame"] == item["frame"] and pending["panels"] <= item["parts"],
                        "Unmatched panels")
                item["geometry"] = pending
                pending = None
            plan["consumed"] = True
            item["plan"] = plan
            fits.append(item)
    require(len(frames) >= 60 and fits and pending is None and body is None,
            "Short run or incomplete Warden reveal")
    radius = rates[0]
    for item in fits:
        bind, queue = item["frame"], item["plan"]["frame"]
        require(bind+1 < len(frames), "Truncated reveal")
        # The initial scene can be costly. Report it separately and check
        # the following second for stalls displaced by asynchronous loading.
        item["frameMs"], item["gameMs"] = frames[bind][5:7]
        item["flush"] = int(bind in flushes)
        item["requestFrameMs"] = frames[queue][5]
        item["loadPeakMs"] = max(row[5] for row in frames[queue+1:min(queue+1+radius,bind+1)])
        item["revealPeakMs"] = max(row[5] for row in frames[max(0,bind-radius):bind+radius+1])
        item["lag"] = frames[bind][1] - frames[queue][1]
        item["postQueueStalls"] = sum(row[5] > 100/3 for row in frames[queue+1:bind])
    waves = [r[5] for i,r in enumerate(frames) if i and frames[i-1][2] != r[2]]
    # Outlands may cross a district border without fighting that district's
    # guardian. Keep those loading frames separate from a measured reveal.
    borders = [max(f[5] for f in frames[max(0,plan["frame"]-2):plan["frame"]+3])
               for plan in plans if modes[0] == "Outlands" and plan["frame"] > fits[0]["frame"]]
    return {"mode": modes[0], "options": options, "clock": clock[0], "fits": fits,
            "plans": len(plans), "waveMs": waves, "laterPlanPeakMs": borders}


def pair(control, prepared):
    for key in ("mode", "clock", "options"):
        require(control[key] == prepared[key], "Mismatched " + key)
    require(len(control["fits"]) == len(prepared["fits"]), "Different number of Warden reveals")
    for left, right in zip(control["fits"], prepared["fits"]):
        for key in ("identity", "parts", "triangles"):
            require(left[key] == right[key], "Changed encounter " + key)
        require(left.get("geometry",{}).get("panels") == right.get("geometry",{}).get("panels"),
                "Different geometry counts or capture versions")
        if "body" in left and "body" in right:
            require(left["body"]["needed"] == right["body"]["needed"], "Different cold Warden parts")
    return list(zip(control["fits"], prepared["fits"]))


def comparison(before, after, mesh=False, bodies=False):
    def capture(path, enabled, panels=None, base=None):
        path = path/"Trace.log" if path.is_dir() else path
        return read_capture(path.read_text(encoding="utf-8-sig", errors="replace"), enabled, panels, base)
    if bodies:
        a, b = capture(before, True, True, False), capture(after, True, True, True)
    else:
        a, b = capture(before, mesh, False if mesh else None), capture(after, True, True if mesh else None)
    rows = pair(a, b)
    print(f'{a["mode"]}  {b["clock"]}  plans={a["plans"]}/{b["plans"]} reveals={len(rows)}')
    for left, right in rows:
        wave, seed, host, card = left["identity"]
        print(f'wave={wave} seed={seed} host={host} form={card} lead={right["lag"]:.2f}s '
              f'ready={right["ready"]} mask={left["mask"]}/{right["mask"]} '
              f'parts={right["parts"]} triangles={right["triangles"]}')
        print(f'  control/prepared frames={left["frame"]+1}/{right["frame"]+1} '
              f'flush={left["flush"]}/{right["flush"]} submitMs={right["plan"]["submitMs"]:.3f}')
        for keys in (("finishMs","fitMs","frameMs","gameMs","revealPeakMs"), ("requestFrameMs","loadPeakMs")):
            print("  " + "  ".join(f'{k}={left[k]:.2f}/{right[k]:.2f}' for k in keys))
        print(f'  intervening frames over 33.3ms={left["postQueueStalls"]}/{right["postQueueStalls"]}')
        if "geometry" in right:
            m = right["geometry"]
            print(f'  prepared panels={m["panels"]} used={m["used"]} workerMs={m["workerMs"]:.2f}')
        if bodies:
            c, d = left["body"], right["body"]
            print(f'  body files={d["files"]} requested={d["requested"]} needed={d["needed"]} '
                  f'used={c["used"]}/{d["used"]} workerMs={d["workerMs"]:.2f} '
                  f'bindMs={c["bindMs"]:.2f}/{d["bindMs"]:.2f}')
    for name in ("waveMs", "laterPlanPeakMs"):
        if a[name] or b[name]:
            print(" ",name,[round(x,2) for x in a[name]],"/",[round(x,2) for x in b[name]])
    require(all(r["ready"] and r["mask"] == 15 for l,r in rows), "At least one request was late or incomplete")
    if mesh or bodies:
        require(all(l["ready"] and l["mask"] == 15 for l,r in rows), "Control finish was not ready")
    require(all(r.get("geometry",{}).get("used",1) == 1 for l,r in rows), "At least one panel set was late")


def parser_checks():
    def sample(mode, active):
        flag = "" if active else " -ClassicCourtLookahead"
        text = "Command Line: -UseFixedTimeStep -FPS=30 -RenderOffscreen -FluxPlayMetrics"+flag+"\n"
        text += "FluxPlayClock width=1920 height=1080 scale=0.00 aa=4 effects=3 pool=1000\n"
        who = f"wave=1 seed=757 host=5 id=36 enabled={active}"
        for i in range(1, 101):
            if i == 4:
                text += f"FluxCourtPlan {who} requested={active} prior=1 submitMs=0.125\n"
            if i == 55:
                if not active:
                    text += "LogStreaming: Display: FlushAsyncLoading(123): 1 QueuedPackages\n"
                text += f"FluxCourtFit {who} matched={active} ready={active} mask={15 if active else 1} "
                text += "finish=1 parts=14 triangles=2700 finishMs=1.1 fitMs=4.9\n"
            wall = 58 if i == 55 and not active else 12 if i == 55 else 5
            text += f"FluxPlayFrame {i} {i/30:.4f} 1 4 3 {wall} 5 2 3 1405 199999\n"
        return text + RECEIPTS[mode]+"done\n"

    invalid = 0
    for mode in RECEIPTS:
        first, second = sample(mode, 0), sample(mode, 1)
        control = read_capture(first, False)
        a, b = pair(control, read_capture(second, True))[0]
        require(a["frameMs"] == 58 and b["frameMs"] == 12 and a["flush"] and not b["flush"], "Frame offset")
        def with_mesh(active):
            flags = "" if active else " -ClassicCourtMesh"
            stamp = f"FluxCourtMesh wave=1 seed=757 host=5 id=36 enabled={active} used={active} "
            stamp += "panels=8 workerMs=" + ("12.67" if active else "0.00")
            return second.replace("-FluxPlayMetrics", "-FluxPlayMetrics"+flags).replace(
                "FluxCourtFit ",stamp+"\nFluxCourtFit ")
        mesh_control = read_capture(with_mesh(0),True,False)
        upgraded = with_mesh(1)
        a, b = pair(mesh_control,read_capture(upgraded,True,True))[0]
        require(not a["geometry"]["used"] and b["geometry"]["used"], "Worker switch")
        if mode in BODY_MODES:
            def with_parts(active):
                flag = "" if active else " -ClassicCourtHost"
                stamp = f"FluxCourtBody wave=1 seed=757 host=5 id=36 enabled={active} files=6 "
                stamp += f"requested={active*6} needed=5 used={active*5} ready={active} "
                stamp += "workerMs=" + ("6.21" if active else "0.00") + " bindMs=8.46"
                return upgraded.replace("-FluxPlayMetrics", "-FluxPlayMetrics"+flag).replace(
                    "FluxCourtMesh ", stamp+"\nFluxCourtMesh ")
            cached = read_capture(with_parts(0), True, True, False)
            full = with_parts(1)
            before, after = pair(cached,read_capture(full,True,True,True))[0]
            require(not before["body"]["used"] and after["body"]["used"] == 5, "Cold Warden set")
            for old,new in (
                ("FluxCourtBody ","SkipBody "), ("files=6","files=7"), ("requested=6","requested=4"),
                ("needed=5","needed=0"), ("needed=5","needed=6"), ("used=5","used=0"),
                ("used=5","used=6"), ("workerMs=6.21","workerMs=0"), ("bindMs=8.46","bindMs=nan"),
                ("bindMs=8.46","bindMs=0"), ("id=36 enabled=1 files","id=35 enabled=1 files"),
                ("FluxCourtBody wave=1","FluxCourtBody wave=2"), ("ready=1 workerMs","ready=0 workerMs"),
                ("-FluxPlayMetrics","-FluxPlayMetrics -ClassicCourtHost"),
                ("-FluxPlayMetrics","-FluxPlayMetrics -ColdDistricts"),
                ("-FluxPlayMetrics","-FluxPlayMetrics -ClassicCourtMesh"),
                ("done","Highcourt body unavailable during preparation"),
                ("needed=5 used=5","needed=6 used=6"),
            ):
                try:
                    pair(cached,read_capture(full.replace(old,new),True,True,True))
                except ValueError:
                    invalid += 1
                else:
                    raise ValueError("Accepted bad Warden body receipt for "+old)
        for old,new in (("panels=8","panels=10"),("panels=8","panels=25"),("used=1","used=0"),
                        ("workerMs=12.67","workerMs=nan"),("workerMs=12.67","workerMs=0"),
                        ("FluxCourtMesh ","OtherMesh "),("FluxCourtMesh wave=1","FluxCourtMesh wave=2"),
                        ("-FluxPlayMetrics","-FluxPlayMetrics -ClassicCourtMesh")):
            try:
                pair(mesh_control,read_capture(upgraded.replace(old,new),True,True))
            except ValueError:
                invalid += 1
            else:
                raise ValueError("Accepted bad worker evidence for "+old)
        for old, new in (
            ("PASS", "FAIL"), ("1920", "1780"), ("id=36", "id=200"), ("wave=1 seed=757", "wave=2 seed=757"),
            ("enabled=1", "enabled=0"), ("requested=1", "requested=0"), ("matched=1", "matched=0"),
            ("host=5", "host=6"), ("parts=14", "parts=15"), ("triangles=2700", "triangles=3200"),
            ("finish=1", "finish=0"), ("mask=15", "mask=16"), ("fitMs=4.9", "fitMs=nan"),
            ("submitMs=0.125", "submitMs=-1"), ("FluxPlayFrame 65 ", "FluxPlayFrame 66 "),
            ("FluxCourtPlan ", "OtherPlan "), ("FluxCourtFit ", "OtherFit "), ("-FPS=30", "-FPS=60"),
            ("-FluxPlayMetrics", "-FluxPlayMetrics -ClassicCourtLookahead"), ("done", "Highcourt finish unavailable"),
        ):
            try:
                pair(control, read_capture(second.replace(old,new), True))
            except ValueError:
                invalid += 1
            else:
                raise ValueError("Accepted corrupt receipt for " + old)
    print(f"Lookahead parser PASS routes={len(RECEIPTS)} malformed={invalid}")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--check", action="store_true", help="Run portable scheduling and parser fixtures")
    cli.add_argument("--compare", type=Path, nargs=2, action="append", metavar=("CONTROL", "PREPARED"))
    cli.add_argument("--compare-mesh", type=Path, nargs=2, action="append", metavar=("SURFACE", "PREPARED"))
    cli.add_argument("--compare-host", type=Path, nargs=2, action="append", metavar=("PANELS", "PREPARED"))
    args = cli.parse_args()
    if args.check or not (args.compare or args.compare_mesh or args.compare_host):
        compile_check()
        check_bodies()
        parser_checks()
    for paths in args.compare or []:
        comparison(*paths)
    for paths in args.compare_mesh or []:
        comparison(*paths, mesh=True)
    for paths in args.compare_host or []:
        comparison(*paths, bodies=True)
