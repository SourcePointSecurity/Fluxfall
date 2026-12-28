"""Test alternate pack movement using the original generated layouts, nav and steering.
Run python Rounds/VerifyBreakaway.py with Python 3.10+ and MSVC 2022 Build Tools.
Uses VerifyFrontiers.py for the common portable arena factory. No Unreal, player
slots or hardware probes. Outputs remain under Saved/Verification/Breakaway.

The drill compares runner angles with fixed supporters. Synthetic crowds exercise
real role draws, mixed movement, pressure caps and cancellation, not damage or
full missions. The trial proxy also uses simulated shots against moving targets.
Run -FluxTrial -FluxBreakaway -NoGamepad -RenderOffscreen separately in Unreal.
"""
import csv,os,sys,re,subprocess,statistics,collections
from pathlib import Path
H=Path(__file__).resolve().parent
stage='--check-stage' in sys.argv
base=H.parents[1]/'Base/Source/Flux' if stage else H.parent/'Source/Flux'
run=H.parent/'Source/Flux'
tmp=H.parents[1]/'Native' if stage else H.parent/'Saved/Verification/Breakaway'
tmp.mkdir(parents=True,exist_ok=True)
def read(f):return f.read_text('utf-8-sig')
def part(a,x,y):
 i=a.index(x)
 return a[i:a.index(y,i)]
def source(name):
 p=run/name if (run/name).exists() else base/name
 return re.sub(r'(?m)^#(?:pragma|include).*$','',read(p))
g=H.parents[1]/'Geometry.py' if stage else H/'VerifyFrontiers.py'
adapter=read(g).split("with tempfile.TemporaryDirectory")[0]
if stage:adapter=adapter.replace('Path(__file__).resolve().parents[1] / "Source"', 'Path(__file__).resolve().parent / "Base"/"Source"')
if stage:adapter=adapter.replace("path=root.parents[1]/'Content'", "path=stage.parents[2]/'Content'")
data={'__file__':str(g)}
exec(adapter,data)
assert data['root']==base
src=data['adapter'].replace('struct FMath{','struct FMath{ static double Exp(double x){return std::exp(x);}')+data['api']+data['world']+"\nnamespace Galleria{ void StationThresholds(void*,const FVector&,double,bool){} }\n"
src+=re.sub(r'(?m)^#(?:pragma|include).*$', '',(data['root']/'BreadcrumbPath.h').read_text('utf-8-sig'))
src+='\n'+data['main'].split('int main(')[0]
src=src.replace("AField","WindTestPawn")
src+='\n'+(data['root']/'OpeningRanks.h').read_text('utf8')+'\n'+(data['root']/'SwarmRules.h').read_text('utf8')+'\nusing TCHAR=char;namespace Sunforge{enum class EMark{Plain,Fire,Storm};}\n'
src=re.sub(r'(?m)^#(?:pragma once|include "CoreMinimal.h").*$', '',src)
src='#include <cassert>\n#undef assert\n#define assert(v) do { if(!(v)){std::cerr<<__LINE__<<\" FAILED \"<<#v<<std::endl;std::exit(1);} } while(0)\n#include <iomanip>\n#include <fstream>\n#include <chrono>\n#include <memory>\n'+src
src=src.replace('struct FMath{','struct FMath{ static float FixedTurn(float a,float b,float t){return a+std::clamp(FindDeltaAngleDegrees(a,b),-t,t);} static float FindDeltaAngleDegrees(float a,float b){return std::remainder(b-a,360.f);} static int CeilToInt(double x){return int(std::ceil(x));} static double PointDistToSegmentSquared(struct FVector p,struct FVector a,struct FVector b);')
src=src.replace(' FRotator Rotation()const;', ' FRotator Rotation()const; double SizeSquared()const{return X*X+Y*Y+Z*Z;} bool ContainsNaN()const{return !std::isfinite(X+Y+Z);} bool IsNearlyZero()const{return Size()<.0001;} bool Equals(FVector a,double D)const{return (*this-a).Size()<D;} static const FVector UpVector; FVector operator-()const{return FVector(-X,-Y,-Z);}')
src=src.replace(' int Num()const{return int(this->size());}', ' int Num()const{return int(this->size());} bool IsEmpty()const{return this->empty();} T& Last(){return this->back();} void RemoveAtSwap(int i){(*this)[i]=this->back();this->pop_back();} template<class F> int IndexOfByPredicate(F fn)const{int i=0;for(auto& b:*this){if(fn(b))return i;i++;}return -1;} template<class F> bool ContainsByPredicate(F fn)const{return IndexOfByPredicate(fn)>=0;}')
src=src.replace('struct FQuat{','struct FQuat{ static const FQuat Identity;')
src=src.replace('namespace Wildhunt{constexpr int Sentry=29;}',source('HuntProfiles.h'))
src=src.replace('struct FMath{', 'struct FMath{static int FloorToInt(double x){return int(std::floor(x));}')
if '    struct FShelterData' in src:src=src.replace(part(src,'    struct FShelterData','    bool Sheltered('),'')
src=src.replace('bool IsValid()const{return value!=nullptr;}','bool IsValid()const{return value!=nullptr;}void Reset(){value=nullptr;}')
src=src.replace('static const FVector UpVector;', '''static const FVector UpVector;
double SizeSquared2D()const{return X*X+Y*Y;}
double operator|(FVector p)const{return X*p.X+Y*p.Y+Z*p.Z;}
static FVector CrossProduct(FVector A,FVector B){return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};}
static double DotProduct(FVector A,FVector B){return A|B;}''')
src+='\nusing namespace FluxArena;\n'+r'''struct Box{FVector Pos,Half;};
struct Obstructions{
 static constexpr int Count=45;
 std::vector<Box> Shapes;
 std::vector<int> Cells[Count*Count];
 static int Cell(double X){return std::clamp(int(X/512.+22.),0,Count-1);}
 void Add(Box box){
  int i=int(Shapes.size());
  Shapes.push_back(box);
  auto a=box.Pos-box.Half,b=box.Pos+box.Half;
  for(int y=Cell(a.Y);y<=Cell(b.Y);++y)
   for(int x=Cell(a.X);x<=Cell(b.X);++x)
    Cells[y*Count+x].push_back(i);
 }
 static bool Slab(double p,double d,double h,double& A,double&B){
   if(std::abs(d)<.00001)return std::abs(p)<h;
   double lo=(-h-p)/d,hi=(h-p)/d;
   A=std::max(A,std::min(lo,hi));
   B=std::min(B,std::max(lo,hi));
   return A<=B;
 }
 bool Empty(FVector A,FVector B,double R,double VHeight=0.)const{
  const auto V=B-A;
  for(int y=Cell(std::min(A.Y,B.Y)-R);y<=Cell(std::max(A.Y,B.Y)+R);++y)
   for(int x=Cell(std::min(A.X,B.X)-R);x<=Cell(std::max(A.X,B.X)+R);++x)
    for(auto i:Cells[y*Count+x]){
      const auto& box=Shapes[i];
      const auto P=A-box.Pos,H=box.Half+FVector(R,R,VHeight);
      double a=0,b=1;
      if(Slab(P.Z,V.Z,H.Z,a,b)&&Slab(P.X,V.X,H.X,a,b)&&Slab(P.Y,V.Y,H.Y,a,b))return false;
    }
  return true;
 }
};
'''
src+='\nconst FVector FVector::UpVector(0,0,1);\n'
src+='''
#include <functional>
#define UE_BUILD_SHIPPING 1
#include <random>
#include <map>
template<class T>using TFunctionRef=std::function<T>;
using std::swap;
#define Swap std::swap
#define TEXT(t) t
namespace FCommandLine{const char* Get(){return "";}}
namespace FParse{bool Param(const char*,const char*){return false;}}
'''
for name in ('Tactics.h','DoorPlay.h','Breakaway.h'):
 src+='\n'+source(name).replace('class AActor;','')
src+='\n'+r'''
#include <array>
struct Switch{bool State=false;bool Active()const{return State;}bool Warning()const{return false;}bool Work()const{return State;}bool IsRunning()const{return State;}bool Escort()const{return State;}};
struct UProgress{int Wave=14,JourneyId=1;bool Valid=true;};
namespace Driftbound{bool Signed(const UProgress& P){return P.Valid;}}
namespace FieldOrders{enum class EPhase{Rest,Move};}
struct FHostile{
 int Type=0,Pattern=0,Lane=1,Captain=-1,VaultGuard=-1;
 DoorPlay::FUnit Door;
 Breakaway::FMember Pack;
 struct {int Kind=0;} Patrol,Caravan;
 struct {int Kind=0;bool Casting=false;} Court;
 bool Frozen=false,Cloaked=false,OrderWind=false,Chorus=false;
 AActor* Actor=nullptr;
 FVector Pos,Prev;
 float Scale=1,HP=300,Lift=0,Stun=0,Disrupt=0,Guard=0,Blocked=0,Dash=0,Strike=0,Wind=0,Attack=0,EvadeTime=0,Readiness=0;
 bool Boss()const{return Type==13;}
 FVector At(float Z)const{return Pos+FVector(0,0,Z*Scale+Lift);}
};
struct AField{
 FFluxNav& Nav;
 Obstructions& W;
 UProgress P0;
 UProgress* P=&P0;
 FVector Here;
 FRotator View;
 int Shots=0;
 bool Ready=true,Menu=false,Dead=false,Clear=false,BossPending=true,Practice=false,HasBoss=false,Story=false;
 float Aim=0,Wait=0,HP=100,SinceHit=9,Age=5,Bind=-.1f;
 struct {bool Active=false;} Proof,Vigil;
 Switch Dungeon,Aviary,Summit,Lantern,Estuary,Opera,Redoubt,Passage,Pursuers,Skiff;
 struct {bool Pending=false;int Room=14;bool Mode(const AField&)const{return true;}} Trek;
 struct {int District=14;struct{int Surge=1;bool Rest=false;} Clock;bool Active(const AField&)const{return true;}} Swarm;
 struct {Switch Heat;} Foundry;
 struct {Switch Run;} Rescue;
 struct {struct {FieldOrders::EPhase Phase=FieldOrders::EPhase::Rest;}State;} Orders;
 struct {Switch Orb,Panel;} Squad;
 TArray<FHostile> Bots;
 FDoorPlay Doorways;
 FVector GetActorLocation()const{return Here;}
 FRotator GetControlRotation()const{return View;}
 int Bodies[20]{};
 FHostile& Add(int T,FVector Where){
  FHostile B;B.Type=T;B.Actor=&Bodies[Bots.Num()];B.Pack.Natural=true;
  B.Pos=Nav.OnFloor(Where);B.Prev=B.Pos;B.Lane=Bots.Num()%2?1:-1;
  B.Lift=Endless::FCensus::Flyer(T)?85:0;
  B.Scale=T==1?.95f:T==2?1.22f:1.f;
  Bots.Add(B);return Bots.Last();
 }
};
namespace FluxContact{bool Path(AField* F,FVector A,FVector B){F->Shots++;return F->W.Empty(A,B,0.);}}
'''
enc=source('Encounter.cpp')
src+='\nnamespace FluxContact {\n'+part(enc,' bool ClearStep(', ' // A medic')+'\n}\n'
src+='\n'+source('Breakaway.cpp')
pick=source('Field.cpp').split('B.Type=Override>=0?Override:')[1].split(';')[0]
crowd=r'''
namespace Crowd
{
using namespace Breakaway;
using namespace FluxTactics;
using namespace Lesson;
int Crowds=0;
int PickOne(int Pick){
 return /*SHOT*/;
}
struct Counts{
 long long Trials=0,Started=0,Finished=0,Changed=0,Shots=0,Pulses=0,Contact=0,Paused=0,Cuts=0,Max=0,Hits=0,Doors=0,Total=0;
 int Stops[6]{};
 int LostSight=0,Wall=0,Left=0,Trigger=0;
} Compare[2];
// Simulates repeated approach decisions and a simplified pressure budget.
// Includes no actual damage or projectiles and no special monster powers.
// This checks interference and reacquisition, not encounter completion rate.
void Play(AField& F,int Base,int Step,int Card,int Activity,int Hz,int Moving,bool Live)
{
 FTeam Team;Team.Enabled=Live;
 const float Dt=1.f/Hz;
 const int W=F.P->Wave;
 auto& Count=Compare[Live];
 ++Count.Trials;
 int Attacks=0,Passes=0,Shooting=0,Held=0,Evasive=0;
 float Next=5.7f;
 int Trigger=0;
 int Kill=0;
 FVector Last=F.Here;
 for(int Turn=0;Turn<Hz*8;++Turn){
    const float Elapsed=Turn*Dt;
    F.Age=Elapsed+5;
    F.SinceHit+=Dt;
    if(Moving){
        const double Stop=Moving==1?168.:225.;
        auto P=Last+FVector(Stop*std::sin(Elapsed*1.32),Stop*.82*std::sin(Elapsed*1.78),0);
        P=F.Nav.OnFloor(P)+FVector(0,0,92);
        if(FluxContact::ClearStep(F.Nav,F.Here,P-F.Here))F.Here=P;
        F.View=FRotator(0,22.*std::sin(Elapsed*1.92),0);
    }
    if(F.Age>Next){
        Next=F.Age+1.61f;
        ++Trigger;
        if((Step+Trigger)%4==0)F.SinceHit=0;
        for(auto& B:F.Bots)if(B.Type==1)B.HP-=3;
    }
    if(((Turn+Step)%53)==27&&Moving==2)
        for(auto& B:F.Bots)if(B.Type==1)B.HP-=4;
    if(Moving==2&&Team.Live&&F.Age>Team.Called+.45&&Kill==0){
        auto* B=Detail::Lookup(F,Team.Runner.Get());if(B)--B->HP;
        ++Kill;
    }
    Teach(Team,F,Dt);
    FPressure Pressure;
    for(const auto& B:F.Bots)if(B.Wind>0)Pressure.Reserve(Profiles[B.Type].Role,.2f);
    Count.Max=std::max(Count.Max,(long long)Pressure.Far);
    for(auto& B:F.Bots){
        const auto Profile=Profiles[B.Type];
        const auto Role=Profile.Role;
        const auto Forward=(F.Here-B.Pos).GetSafeNormal2D(),Right=FVector::CrossProduct(FVector::UpVector,Forward);
        const double Range=FVector::Dist2D(F.Here,B.Pos);
        B.Attack-=Dt;B.Strike-=Dt;
        DoorPlay::Scan(B.Door,F.Doorways.Gates,B.Pos,Dt);
        if(B.Wind>0){
            B.Wind-=Dt;
            if(B.Wind<=0){
                B.Attack=B.Type==1?1.75f:B.Type==3?1.25f:B.Type==2?1.7f:B.Type==0?.95f:1.55f;
                B.Strike=.34f;B.Pattern++;
            }
            continue;
        }
        if(B.Strike>.12f)continue;
        bool Visible=Range<Profile.Reach&&F.W.Empty(B.At(115),F.Here,0.);
        if(Visible&&B.Attack<=0&&Pressure.Available(Role,W)){
            if(!Team.Holds(B,F.Age)){
                B.Wind=Warning(B.Type);++Attacks;Pressure.Reserve(Role,0);
                if(Tail(B.Type))++Passes;
                if(B.Type==1)++Shooting;
                continue;
            }
            ++Held;
        }
        auto Move=Reposition(Role,float(Range/Profile.Reach),B.Lane,B.Pattern);
        bool Pursuing=!Visible;
        FVector Assigned;
        float Rate=Pursuing?1.f:Move.Pace;
        const bool Split=Team.Route(F,B,Assigned,Rate);
        if(Split)Pursuing=false;
        if(Rate<=0)continue;
        auto Route=Split?Assigned:Pursuing?F.Nav.Direction(B.Pos):Forward*Move.Advance+Right*Move.Side;
        auto D=Route;
        bool ThroughDoor=Pursuing&&B.Door.Narrowing;
        if(Pursuing&&!ThroughDoor&&B.Blocked<.45f&&(Forward|Route)>.91){
             float Bias=Flank(Role,float(Range))*B.Lane;
             if(Bias&&FluxContact::ClearStep(F.Nav,B.Pos,(Route+Right*Bias)*120))D+=Right*Bias;
        }
        if(B.Blocked<.65f)for(const auto& Other:F.Bots)if(&B!=&Other){
            auto Gap=B.Pos-Other.Pos;
            float Repel=Spacing(B.Scale,Other.Scale,float(Gap.Size2D()));
            if(ThroughDoor)Repel*=DoorPlay::PassageWeight(true,float(Gap.Size2D()));
            if(Repel>0)D+=(Gap.IsNearlyZero()?Right*B.Lane:Gap.GetSafeNormal2D())*Repel;
        }
        const auto Pace=Profile.Speed*Rate*FMath::Min(1.5f,1+.018f*W);
        auto Delta=FluxContact::SafeStep(F.Nav,B.Pos,D,Route.GetSafeNormal2D(),Dt*Pace);
        const auto New=F.Nav.OnFloor(B.Pos+Delta);
        if(Split){
             assert(Team.Holds(B,F.Age)&&B.Wind<=0);
             assert(F.Nav.Walkable(New)&&std::abs(New.Z-B.Pos.Z)<40.);
             ++Evasive;
        }
        B.Pos=New;
        if(Pursuing&&FVector::DistSquared2D(B.Prev,B.Pos)<6400.)B.Blocked+=Dt;
        else{B.Blocked=0;B.Prev=B.Pos;}
        if(B.Blocked>2.5)++Count.Doors;
        ++Count.Total;
    }
 }
 ++Crowds;
 Count.Started+=Team.Audit.Launches;
 Count.Finished+=Team.Audit.Ends[0];
 Count.Cuts+=Team.Audit.Ends[1];
 Count.Pulses+=Team.Audit.Peels;
 Count.Shots+=Attacks;Count.Contact+=Passes;Count.Paused+=Held;Count.Changed+=Evasive;
 int Ends=0;
 for(int I=0;I<6;++I){Count.Stops[I]+=Team.Audit.Ends[I];Ends+=Team.Audit.Ends[I];}
 assert(Team.Audit.Launches==Ends+Team.Live);
 assert(Team.Audit.Launches<=2);
 Teams<<Base<<","<<Step<<","<<Card<<","<<W<<","<<Activity<<","<<Moving<<","<<Hz<<","<<Live<<","<<F.Bots.Num()
     <<","<<Team.Audit.Searches<<","<<Team.Audit.Candidates<<","<<Team.Audit.Clear<<","<<Team.Audit.Paths
     <<","<<Team.Audit.Launches<<","<<Team.Audit.Peels<<","<<Team.Audit.Ends[0]<<","<<Team.Audit.Ends[1]
     <<","<<Team.Audit.Ends[2]<<","<<Team.Audit.Ends[3]<<","<<Team.Audit.Ends[4]<<","<<Team.Audit.Ends[5]
     <<","<<Team.Live<<","<<Evasive<<","<<Attacks<<","<<Passes<<","<<Shooting<<","<<Held<<"\n";
}

void Samples(FFluxNav& Nav,Obstructions& W,const FDoorPlay& Gates,int Seed,int Step,int District)
{
 if(!Crowds)Teams<<"seed,slot,district,wave,journey,movement,hz,split,bots,checks,guards,pairs,paths,routes,peels,finish,hits,lost,blocked,changed,timeout,running,travelFrames,tells,melee,gunners,holds\n";
 for(int Mode=0;Mode<3;++Mode){
    FRandomStream G(Seed+Step*7919+Mode*113);
    auto Wave=std::array{9,14,21,29,41,66}[(Step+Mode)%6];
    const int Surge=(Seed+Step)%2;
    const int Size=Mode==2?Endless::Cap(Wave,Surge,false):FMath::Min(18,6+Wave);
    AField F{Nav,W};
    F.Here=FVector(0,0,92);F.Doorways=Gates;
    F.P->Wave=Wave;F.Trek.Room=Wave;F.Swarm.District=Wave;F.P->JourneyId=Mode;F.Swarm.Clock.Surge=Surge;
    Endless::FCensus Counts;
    for(int I=0;I<Size;++I){
        const int Type=Mode==2?Endless::Role(Seed,Wave,Surge,I,false,Counts):PickOne(G.RandRange(0,99));
        for(int Attempt=0;Attempt<16;++Attempt){
            const auto Range=G.FRandRange(1950.f,3800.f),Yaw=G.FRandRange(-180.f,180.f);
            auto X=FRotator(0,Yaw,0).Vector()*Range;
            if(!Nav.Connected(X)||Highline::Reserved(Nav.Spans,X))continue;
            auto& B=F.Add(Type,X);B.Pack.Natural=Natural(-1,Mode==2,Wave,Surge,I);B.Attack=G.FRandRange(.55f,1.5f);Counts.Add(B.Type);break;
        }
    }
    auto Hz=std::array{24,30,60}[(Seed+Step+Mode)%3];
    int Moving=(Step+Mode*2+Seed/7)%3;
    for(bool Enabled:{false,true}){
        auto Trial=F;Trial.P=&Trial.P0;
        Play(Trial,Seed,Step,District,Mode,Hz,Moving,Enabled);
    }
 }
}
void Summary()
{
 for(auto& C:Compare){
    std::cout<<"packs "<<C.Trials<<" starts "<<C.Started<<" end "<<C.Finished<<" steps "<<C.Changed
        <<" reactions "<<C.Cuts<<" peel "<<C.Pulses<<" tells "<<C.Shots<<" melee "<<C.Contact
        <<" peakFire "<<C.Max<<" stall_pct "<<100.*C.Doors/C.Total<<" ends ";
    for(int N:C.Stops)std::cout<<N<<" ";
    std::cout<<std::endl;
 }
}
}
'''.replace('/*SHOT*/',pick)
trail=source('BreakawayTrial.cpp')
src+="""
struct FBreakawayAttention{bool RunTest(const std::string&);bool TestTrue(const char*,bool B){return B;}};
using FString=std::string;
"""
src+=part(trail,'bool FBreakawayAttention::RunTest','#endif')
proof=r'''
namespace Theater
{
using namespace Lesson;
using namespace Breakaway;
using namespace FluxTactics;
void Playback(FFluxNav& Grid,Obstructions& W,const FDoorPlay& Door)
{
 std::ofstream Report("Witnesses.csv");
 Report<<"scene,hz,delay,aim,hostile,ready,elapsed,travel,step,marks,shots,why,peel\n";
 int Total=0,Failed=0;
 for(int Room=0;Room<=3;++Room)for(int Hz:{20,24,30,45,60,75,90,120,144,165,240})for(int Delay:{0,1,2})
 for(double LookJitter:{-.3,.3}){
    FRandomStream G(313);
    AField F{Grid,W};F.Age=4.12f;F.Here=FVector(0,0,92);F.Doorways=Door;
    FTeam Team;Team.Enabled=Room<3;
    auto Spawn=[&](int Type,double X,double Y,bool Free,float First){
       auto& B=F.Add(Type,{X,Y,0});B.Pack.Natural=Free;B.Attack=First;
       assert(Grid.Connected(B.Pos));
    };
    bool Peel=Room==2;int Side=Peel?1:-1;
    /*SPAWN*/
    auto& Target=F.Bots[1];
    const auto Initial=Target.Pos;
    const float Dt=1.f/Hz;
    float FireAt=0,T=0,Travel=0;
    int Rounds=0,Shots=0,Frames=0,Attacks=0,Shooting=0,Held=0,Evasive=0,Passes=0;
    int Hostile=0;
    bool Warned=false,Ran=false;
    std::array<bool,3> RT{};
    for(F.Age=4.12f;F.Age<8.85f;F.Age+=Dt,T+=Dt){
       bool Fire=false;
       Travel=float(FVector::Dist2D(Target.Pos,Initial));
       if(Room==3&&T>1.38)break;
       if(Room==1||Room==2){
         F.Aim=std::min(1.f,F.Aim+12.f*Dt);
         auto Aim=(Target.Pos-F.Here).Rotation();F.View=FRotator(0,Aim.Yaw+LookJitter,0);
         if(Peel&&T>.12&&Shots<2)Fire=true;
       }
       if(!Room&&Team.Live&&F.Age-Team.Called>.87f&&F.Here.Y<155.)F.Here.Y+=460.*Dt;
       if(Team.Live){
         const auto Elapsed=F.Age-Team.Called;
         assert(Team.Runner.Get()==Target.Actor&&Target.Wind<=0&&Team.Holds(Target,F.Age));
         if(!Warned&&Elapsed>.13){assert(Travel<170.);Warned=true;}
         if(Room==1&&Elapsed>.68&&Shots==0)Fire=true;
         if(Elapsed>.55&&Travel>44)Ran=true;
       }else if(Team.Audit.Launches)break;
       RT[Frames%3]=Fire;
       if(RT[(Frames+3-Delay)%3]&&FireAt<=T+.00005){
         ++Shots;FireAt=T+.103f;
         // Worst-case ADS horizontal spread plus a half-frame of lag.
         auto D=FRotator(0,F.View.Yaw+.2624*(LookJitter>0?1:-1),0).Vector();
         auto Vector=Target.Pos-F.Here;
         if((Vector-D*(D|Vector)).Size2D()<=39*Target.Scale&&W.Empty(F.Here+FVector(0,0,66),Target.At(83),0))Target.HP-=35.f;
       }
       ++Frames;
       /*MOVE*/
       if(F.Bots[0].Wind>0)++Hostile;
       if(Team.Live)Team.Show(F,[](FVector,FVector,int,double){});
    }
    const int Stop=Reason(Team);
    const bool OK=Room==3?(Travel>280&&!Team.Audit.Marks):(Warned&&Ran&&Hostile&&Team.Holds(Target,F.Age)&&
       (Room==1?Stop==1:(Stop==0&&(Peel?(Shots==2&&Team.Peel):(F.Here.Y>100)))));
    Report<<Room<<","<<Hz<<","<<Delay<<","<<LookJitter<<","<<Hostile<<","<<Team.Holds(Target,F.Age)<<","<<T<<","<<Travel<<","<<F.Here.Y<<","<<Team.Audit.Marks<<","<<Shots<<","<<Stop<<","<<Team.Peel<<"\n";
    ++Total;
    if(!OK){
       if(Failed<3)std::cout<<"FAIL Fixture: "<<Room<<" hz "<<Hz<<" delay "<<Delay<<" T "<<T<<" stop "<<Stop<<" calls "<<Team.Audit.Launches<<" ran "<<Ran<<" shots "<<Shots<<" travel "<<Travel<<" Leader tells "<<Hostile<<" peak "<<Team.Audit.PeakShapes<<std::endl;
       ++Failed;
    }
 }
 std::cout<<"proxy fixtures "<<Total<<" miss "<<Failed<<std::endl;
 assert(!Failed);
}
}
'''.replace('/*SPAWN*/',part(trail,'        Spawn(1,1380','        for(const auto& B:F.Bots)')).replace('/*MOVE*/',part(crowd,'    Teach(Team,F,Dt);','\n }\n ++Crowds;').replace('++Count.','++Dummy.').replace('    Count.Max=','    Dummy.Max=').replace('Count.Max,','Dummy.Max,'))
proof=proof.replace('Role,W)','Role,F.P->Wave)').replace('.018f*W)', '.018f*F.P->Wave)').replace('       bool Fire=false;', '       Crowd::Counts Dummy;bool Fire=false;')
src+='\n'+r'''
namespace Lesson
{
using namespace Breakaway;
using namespace FluxTactics;
using Clock=std::chrono::steady_clock;
std::ofstream Results("Drills.csv"),Teams("Packs.csv"),Cuts("Timing.csv");
struct Measures{
 long long ThinkNanos=0,Calls=0,Checks=0,Release=0;
 int Peak=0,Shapes=0,Frames=0,Trial=0,Routes=0,Ends=0,Veto=0,Undo=0;
 std::vector<int> Micros;
} T;
void Teach(FTeam& Team,AField& F,float Dt)
{
 int Lines=F.Shots;
 const auto A=Clock::now();
 Team.Think(F,Dt);
 auto N=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-A).count();
 T.ThinkNanos+=N;++T.Calls;
 if(Team.Audit.Rays)T.Micros.push_back(int(N));
 assert(F.Shots-Lines==Team.Audit.Rays);
 T.Checks+=F.Shots-Lines;
 T.Peak=std::max(T.Peak,Team.Audit.PeakRays);
 T.Shapes=std::max(T.Shapes,Team.Audit.PeakShapes);
 assert(T.Peak<=MaxRays&&T.Shapes<=MaxShapes);
}
bool Place(AField& F,FVector At,double Yaw,int Kind,int Mirror)
{
 F.Here=At+FVector(0,0,92);F.View=FRotator(0,Yaw,0);
 auto X=F.View.Vector(),Y=FVector(-X.Y,X.X,0.)*Mirror;
 auto& A=F.Add(Kind==1?3:1,At+X*1380-Y*186);A.Attack=.24;
 auto& B=F.Add(Kind,At+X*1540+Y*127);B.Attack=.42;
 if(Kind==1)for(int I=0;I<3;++I)B.Pack.Observe(F.Age-.43f+I*.167f,B.HP+20-10*I);
 F.Add(4,At-X*1780+Y*410);
 F.Add(8,At-X*1850-Y*410);
 for(int I=0;I<2;++I){
    auto& C=F.Bots[I];
    if(!F.Nav.Connected(C.Pos)||std::abs(C.Pos.Z-At.Z)>84.)return false;
    DoorPlay::Scan(C.Door,F.Doorways.Gates,C.Pos,.016f);
 }
 return true;
}

double DegreesAt(const AField& F)
{
 auto Ray=[&](int I){return (F.Bots[I].Pos-F.Here).GetSafeNormal2D();};
 return std::acos(std::clamp(Ray(0)|Ray(1),-1.,1.))*180./3.141592653589793;
}
// Use the shipped steering, collision step, actor spacing, role bands and
// door priorities on the selected runner. The other three are fixed posts.
void Travel(AField& F,FTeam& Team,float Dt)
{
 auto& B=F.Bots[1]; auto Start=B.Pos;
 auto D=(F.Here-B.Pos);auto Forward=D.GetSafeNormal2D(),Right=FVector::CrossProduct(FVector::UpVector,Forward);
 auto Profile=Profiles[B.Type];
 B.Attack-=Dt;
 DoorPlay::Scan(B.Door,F.Doorways.Gates,B.Pos,Dt);
 bool Visible=D.Size2D()<Profile.Reach&&F.W.Empty(B.At(115),F.Here,0);
 if(Visible&&B.Attack<=0&&!Team.Holds(B,F.Age))return; // first eligible attack
 bool Pursuing=!Visible;
 auto FireStep=Reposition(Profile.Role,float(D.Size2D()/Profile.Reach),B.Lane,B.Pattern);
 FVector Assigned;
 float Rate=Pursuing?1.f:FireStep.Pace;
 const bool AssignedMove=Team.Route(F,B,Assigned,Rate);
 if(AssignedMove)Pursuing=false;
 if(Rate>0){
    FVector Route=AssignedMove?Assigned:Pursuing?F.Nav.Direction(B.Pos):Forward*FireStep.Advance+Right*FireStep.Side;
    auto Wanted=Route;
    if(Pursuing&&!B.Door.Narrowing&&B.Blocked<.45f&&(Forward|Route)>.91){
      float Offset=Flank(Profile.Role,float(D.Size2D()))*B.Lane;
      if(Offset&&FluxContact::ClearStep(F.Nav,B.Pos,(Route+Right*Offset)*120))Wanted+=Right*Offset;
    }
    for(auto& Other:F.Bots)if(&Other!=&B){
      auto Gap=B.Pos-Other.Pos;
      float Repel=Spacing(B.Scale,Other.Scale,float(Gap.Size2D()));
      Wanted+=Gap.GetSafeNormal2D()*Repel;
    }
    auto Step=FluxContact::SafeStep(F.Nav,B.Pos,Wanted,Route.GetSafeNormal2D(),
        Dt*Rate*Profile.Speed*FMath::Min(1.5f,1+.018f*F.P->Wave));
    assert(Step.Size2D()<=Dt*Profile.Speed*1.501);
    if(Step.Size2D()>0)B.Pos=F.Nav.OnFloor(B.Pos+Step);
    if(AssignedMove){
       assert(F.Nav.Connected(B.Pos));assert(std::abs(B.Pos.Z-Start.Z)<30.);
       assert(!Team.Holds(B,F.Age)||!Visible||B.Wind<=0);
    }
 }
 if(Pursuing&&FVector::DistSquared2D(B.Prev,B.Pos)<6400.)B.Blocked+=Dt;
 else{B.Blocked=0;B.Prev=B.Pos;}
}
void Init(AField& F,FVector At,double Heading,int K,int Side,const FDoorPlay& Gates)
{
 F.Doorways=Gates;
 assert(Place(F,At,Heading,K,Side));
}
int Reason(const FTeam& Team)
{
 for(int I=0;I<6;++I)if(Team.Audit.Ends[I])return I;
 return -1;
}
void Run(AField& F,int Seed,int Wave,int District,int Spot,int K,int Hz,int Bearing,int Side)
{
 ++T.Trial;
 AField Base=F; Base.P=&Base.P0;
 FTeam Team,Classic; Team.Enabled=true;
 float Dt=1.f/Hz;
 Teach(Team,F,Dt);
 if(!Team.Live)return;
 assert(Team.Runner.Get()==F.Bots[1].Actor&&Team.Guard.Get()==F.Bots[0].Actor);
 ++T.Routes;
 auto Old=DegreesAt(F);
 int Frames=0;
 auto Start=F.Bots[1].Pos;
 float Elapsed=0;
 for(int I=0;Team.Live&&I<Hz*4;++I){
   ++Frames;
   assert(Team.Holds(F.Bots[1],F.Age)&&!Team.Holds(F.Bots[0],F.Age));
   Travel(F,Team,Dt);
   Travel(Base,Classic,Dt);
   if(Elapsed<Warn-.001f)assert((F.Bots[1].Pos-Start).Size()<.01);
   Elapsed+=Dt;F.Age+=Dt;Base.Age=F.Age;
   Teach(Team,F,Dt);
 }
 assert(!Team.Live);
 if(Reason(Team)==0){
    assert(FVector::Dist2D(F.Bots[1].Pos,Team.Track.Post)<=37.1);
    assert(DegreesAt(F)>Old);
    ++T.Ends;
 }
 assert(Team.Holds(F.Bots[1],F.Age));
 assert(!Team.Holds(F.Bots[1],F.Age+Reacquire+.001));
 T.Frames+=Frames;
 Results<<Seed<<","<<Wave<<","<<District<<","<<Spot<<","<<K<<","<<Hz<<","<<Bearing<<","<<Side<<","<<Reason(Team)<<","<<Elapsed<<","<<Old<<","<<DegreesAt(Base)<<","<<DegreesAt(F)<<","<<FVector::Dist2D(Base.Here,Base.Bots[1].Pos)<<","<<FVector::Dist2D(F.Here,F.Bots[1].Pos)<<","<<Team.Audit.PeakRays<<"\n";
}

void Cases(FFluxNav& Nav,Obstructions& W,const FDoorPlay& Gates,int Seed,int Wave)
{
 for(int Mode:{0,1,2})for(int K:{0,1,2})for(int Side:{1,-1})for(int Hz:{20,30,60,120,240}){
    for(int Reason=0;Reason<41;++Reason){
       AField F{Nav,W};Init(F,{},0,K,Side,Gates);
       F.P->JourneyId=Mode;
       FTeam Team;Team.Enabled=true;
       float Dt=1.f/Hz;
       auto& G=F.Bots[0];auto& B=F.Bots[1];
       switch(Reason){
         case 0:Team.Enabled=false;break;
         case 1:F.P->Wave=7;break;
         case 2:F.Age=3.99f;break;
         case 3:F.Proof.Active=true;break;
         case 4:F.Practice=true;break;
         case 5:F.HasBoss=true;break;
         case 6:F.BossPending=false;break;
         case 7:F.Vigil.Active=true;break;
         case 8:F.Aviary.State=true;break;
         case 9:F.Dungeon.State=true;break;
         case 10:F.Summit.State=true;break;
         case 11:F.Lantern.State=true;break;
         case 12:F.Estuary.State=true;break;
         case 13:F.Opera.State=true;break;
         case 14:F.Redoubt.State=true;break;
         case 15:F.Passage.State=true;break;
         case 16:F.Pursuers.State=true;break;
         case 17:F.Foundry.Heat.State=true;break;
         case 18:F.Rescue.Run.State=true;break;
         case 19:F.Skiff.State=true;break;
         case 20:G.Caravan.Kind=3;break;
         case 21:G.Patrol.Kind=1;break;
         case 22:G.Captain=0;break;
         case 23:G.VaultGuard=1;break;
         case 24:G.Chorus=true;break;
         case 25:F.Bind=.01f;break;
         case 26:B.Pack.Natural=false;break;
         case 27:G.Pack.Natural=false;break;
         case 28:B.Door.Narrowing=true;break;
         case 29:G.Door.Backing=true;break;
         case 30:B.Blocked=2.6f;break;
         case 31:B.Stun=.24f;break;
         case 32:B.Wind=.2f;break;
         case 33:G.Disrupt=.35f;break;
         case 34:F.Bots[3].Type=13;break;
         case 35:F.Orders.State.Phase=FieldOrders::EPhase::Move;break;
         case 36:F.Squad.Orb.State=true;break;
         case 37:F.Squad.Panel.State=true;break;
         case 38:F.View=FRotator(0,180,0);break;
         case 39:F.SinceHit=.31f;break;
         case 40:if(Mode==2)F.Swarm.Clock.Surge=2;else if(Mode==1)F.P->Valid=false;else F.Story=true;break;
       }
       Teach(Team,F,Dt);assert(!Team.Live&&!Team.Audit.Launches);
       ++T.Veto;
    }
    for(int Drop=0;Drop<=12;++Drop){
       AField F{Nav,W};Init(F,{},0,K,Side,Gates);F.P->JourneyId=Mode;
       FTeam Team;Team.Enabled=true;
       float Dt=1.f/Hz;
       Teach(Team,F,Dt);
       assert(Team.Live);
       auto& G=F.Bots[0];auto& B=F.Bots[1];
       int Lines=0;Team.Show(F,[&](FVector A,FVector C,int Channel,double Gauge){
          assert((Channel==7&&Gauge==10.)||(Channel==0&&Gauge==4.));
          assert(A.Z>=26.&&A.Z<=64.&&C.Z==45.);++Lines;
       });assert(Lines==8);
       switch(Drop){
        case 0:--B.HP;break;
        case 1:G.HP=0;break;
        case 2:G.Stun=.8f;break;
        case 3:B.Disrupt=.8f;break;
        case 4:F.Here.X+=580;break;
        case 5:F.View=FRotator(0,180,0);break;
        case 6:F.Dead=true;break;
        case 7:F.Pursuers.State=true;break;
        case 8:F.Orders.State.Phase=FieldOrders::EPhase::Move;break;
        case 9:B.Door.Backing=true;break;
        case 10:F.Bots.RemoveAtSwap(0);break;
        case 11:B.Pos.Z+=512.;break;
        case 12:break;
       }
       int Frames=0;
       while(Team.Live&&Frames<Hz){F.Age+=Dt;Teach(Team,F,Dt);++Frames;}
       assert(Frames<=1||Drop==12);
       if(Drop==6||Drop==7||Drop==8)assert(!Team.Holds(F.Bots[1],F.Age));
       assert(!Team.Live&&Team.Next>=F.Age+Rest-.0001f);
       if(Drop==12)assert(Reason(Team)==int(EStop::Blocked)&&Frames*Dt<.78f);
       ++T.Undo;
    }
    Cuts<<Seed<<","<<Wave<<","<<Mode<<","<<K<<","<<Side<<","<<Hz<<"\n";
 }
}
}
int main(){
 using namespace Lesson;
 std::cout<<std::fixed<<std::setprecision(4);
 Results<<"seed,wave,layout,point,type,hz,yaw,side,stop,time,oldAngle,classicAngle,breakawayAngle,classicRange,splitRange,rays\n";
 Cuts<<"seed,wave,mode,type,side,hz\n";
 for(int base:{757,8012,94237}){
 std::set<int> Seen;
 for(int s=1;s<=162;++s){
 /*FIELD*/
 FDoorPlay Gates;DoorPlay::Discover(yard.Rects,nav,Gates.Gates);
 if(base==757&&s==14)Theater::Playback(nav,W,Gates);
 Crowd::Samples(nav,W,Gates,base,s,yard.District);
 if(base==757&&s==14)Cases(nav,W,Gates,base,s);
 std::vector<FVector> rooms;
 for(auto& r:yard.Rects)if(r.Kind==2)rooms.push_back(r.Center);
 const auto high=yard.Cistern.Present()?yard.Cistern.Sites[2]:nav.Spans.empty()?yard.Sites[s%5]:nav.Spans.front().At(0,0,360);
 const FVector spot[4]={{},yard.Sites[(s*3)%5],high,rooms[s%rooms.size()]};
 for(int J=0;J<4;++J){
    auto Feet=nav.OnFloor(spot[J]);nav.Update(Feet);
    for(int K:{0,1,2})for(int Heading:{0,45,90,135,180,225,270,315}){
        const auto Side=(s+K+Heading+J)%2?1:-1;
        AField F{nav,W};F.Doorways=Gates;
        if(!Place(F,Feet,Heading,K,Side))continue;
        Run(F,base,s,yard.District,J,K,std::array{20,30,60,120,240}[(s+K+J)%5],Heading,Side);
    }
 }
 }
 assert(Seen.size()==162);
 std::cout<<"seed "<<base<<" layouts "<<Seen.size()<<" cumulative reachable "<<T.Trial<<" launches "<<T.Routes<<" finishes "<<T.Ends<<std::endl;
 }
 Crowd::Summary();
 assert(T.Routes>0&&T.Ends*10>=T.Routes*8&&T.Undo==1170&&T.Veto==3690);
 auto& V=T.Micros;std::sort(V.begin(),V.end());
 std::cout<<"think "<<T.Calls<<" mean_us "<<T.ThinkNanos*.001/T.Calls<<" with_rays_p99_us "<<V[V.size()*99/100]*.001<<" rays "<<T.Checks<<" peak "<<T.Peak<<" shapes "<<T.Shapes<<" gates "<<T.Veto<<" cuts "<<T.Undo<<std::endl;
}
'''.replace('int main(){',crowd+proof+'\nint main(){assert(FBreakawayAttention{}.RunTest(\"\"));').replace('/*FIELD*/',r'''  FYard yard(nullptr,int(uint32(base)+7919u*s),Biome(base,s),false,false,false,false,false,false,false,s);
  Seen.insert(yard.District);
  yard.Layout();yard.Perimeter();
  if(yard.SkyPlan.Present())for(int side=0;side<4;side++)yard.SkyStreets(side);
  if(yard.RailPlan.Present())for(int side=0;side<4;side++)yard.RailSidings(side);
  if(yard.Service.Present())yard.Guideway();
  FFluxNav nav;nav.Spans=yard.Spans;nav.Blocked.Init(0,nav.W*nav.W);
  Obstructions W;
  for(auto& [style,batch]:yard.Batches)if(style&Solid)for(auto& t:batch){
   if(!(style&HighDeck))nav.MarkCover(t);
   const auto extent=t.GetRotation().RotateVector(t.GetScale3D()*50.).GetAbs();
   if(t.P.Z+extent.Z>1)W.Add({t.P,extent});
  }
  nav.Update({});
''')
(tmp/'Packs.cpp').write_bytes(src.encode('utf8'))
vc=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
(tmp/'Probe.cmd').write_text('@echo off\ncall "'+str(vc)+'" >nul || exit /b 1\ncl /nologo /O2 /EHsc /std:c++20 /utf-8 /I. Packs.cpp /Fe:Packs.exe || exit /b 1\n')
subprocess.run(['cmd','/d','/c','Probe.cmd'],cwd=tmp,env=dict(os.environ,TEMP=str(tmp),TMP=str(tmp)),check=True)
subprocess.run([str(tmp/'Packs.exe')],check=True,cwd=tmp)

def load(stem):
 with (tmp/(stem+'.csv')).open() as f:
  return [{k:float(v) for k,v in r.items()} for r in csv.DictReader(f)]
drills=load('Drills')
for role in range(3):
 rows=[r for r in drills if r['type']==role]
 completed=[r for r in rows if not r['stop']]
 layouts={r['layout'] for r in completed}
 assert len(layouts)==162 and len(completed)>=.97*len(rows)
 med=lambda key:statistics.median(r[key] for r in completed)
 assert med('breakawayAngle')>=med('classicAngle')+4.
 print('role=%d arrivals=%d/%d cards=%d median classic=%.1f split=%.1f degrees, travel=%.2fs incl warning'%(
  role,len(completed),len(rows),len(layouts),med('classicAngle'),med('breakawayAngle'),med('time')))
crowds=load('Packs')
assert len(crowds)==2916
old=crowds[0::2];new=crowds[1::2]
for a,b in zip(old,new):
 assert not a['split'] and b['split'] and not a['routes']
 assert all(a[k]==b[k] for k in ['seed','slot','district','wave','journey','movement','hz','bots'])
 assert b['routes']==sum(b[k] for k in ['finish','hits','lost','blocked','changed','timeout','running'])
 assert not b['blocked'] and not b['timeout']
def total(L,k):return sum(r[k] for r in L)
assert .95<=total(new,'tells')/total(old,'tells')<=1.01
for mode in range(3):
 rows=[r for r in new if r['journey']==mode]
 totals=[int(total(rows,k)) for k in ['routes','peels','finish','hits','lost','running']]
 assert min(totals[:4])>0
 print('mode=%d calls=%d peels=%d arrivals=%d suppressed=%d lost=%d pending=%d'%(mode,*totals))
witness=load('Witnesses')
assert len(witness)==264
for scene in range(4):
 rows=[x for x in witness if x['scene']==scene]
 assert {r['why'] for r in rows}=={(0,1,0,-1)[scene]}
 print('fixture=%d n=%d travel=%.0f..%.0f cm elapsed=%.2f..%.2f s'%(scene,len(rows),
   min(x['travel'] for x in rows),max(x['travel'] for x in rows),
   min(x['elapsed'] for x in rows),max(x['elapsed'] for x in rows)))
print('Breakaway PASS',tmp)
