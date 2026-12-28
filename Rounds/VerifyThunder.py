"""Thunder combat and approach rehearsal for Windows MSVC, standard library only.

python -B Rounds/VerifyThunder.py
python -B Rounds/VerifyThunder.py --observed PATH_TO_FIRSTLIGHT_OR_PILGRIMAGE_LOG

Uses the live procedural geometry adapter, four actual weapon base rows and the
Thunder encounter sources. No game launches, device/slot reads or account data.
Output lives under Saved/Verification/Thunder. A Kestrel snapshot sampled by
the controller trial is optional. Never mistake modelled accuracy for engine data.
"""
import argparse,csv,statistics,os,subprocess,sys,re
from pathlib import Path

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--observed',type=Path,action='append',default=[],help='FirstLight or Pilgrimage QA log, may repeat')
parser.add_argument('--check-stage',action='store_true',help=argparse.SUPPRESS)
args=parser.parse_args()
project=Path(__file__).resolve().parents[1]
root=project/'Source/Flux'
stage=project.parent
srcpath=stage/'Base/Source/Flux' if args.check_stage else root
harness=(stage/'Geometry.py' if args.check_stage else project/'Rounds/VerifyFrontiers.py')
tmp=stage/'Native' if args.check_stage else project/'Saved/Verification/Thunder'
tmp.mkdir(parents=True,exist_ok=True)
adapter=harness.read_text('utf-8-sig')
adapter=adapter[:adapter.index("with tempfile.TemporaryDirectory")]
if args.check_stage:
 adapter=adapter.replace('Path(__file__).resolve().parents[1] / "Source"', 'Path(__file__).resolve().parent / "Base"/"Source"')
 adapter=adapter.replace("path=root.parents[1]/'Content'", "path=stage.parents[2]/'Content'")
data={'__file__':str(harness)}
exec(adapter,data)
assert srcpath==data['root']
rows=[]
for name in ('Kestrel AR','P9 Courier','Lynx DMR','Anvil GPMG'):
 text=(srcpath/'Progress.cpp').read_text('utf-8-sig')
 raw=next(line for line in text.splitlines() if 'TEXT("'+name+'")' in line).split(',')
 power,delay,reload,mag=[raw[i].strip() for i in (2,3,5,6)]
 assert all(float(k.removesuffix('f'))>0 for k in (power,delay,reload,mag))
 rows.append('{'+','.join([power,delay,reload,mag])+'}')
observed={}
for report in args.observed:
 count=0
 for line in report.read_text('utf-8-sig',errors='ignore').splitlines():
  if 'ThunderGear wave=' not in line:continue
  values=dict(re.findall(r'([a-z]+)=([0-9.]+)',line.partition('ThunderGear ')[2]))
  w,l,m,g,i,a=[int(values[k]) for k in ('wave','level','mark','grade','item','mag')]
  p,d,r=[float(values[k]) for k in ('power','delay','reload')]
  if w not in (2,3) or min(l,m,i,a,p,d,r)<=0 or min(g,11-g)<0:continue
  observed[w,l,m,g,i,p,d,r,a]='{%d,%d,%d,%d,%d,%.7ff,%.7ff,%.7ff,%d}'%(w,l,m,g,i,p,d,r,a)
  count+=1
 if not count:raise ValueError('No valid W2/3 Kestrel encounter samples in '+str(report))
if len(observed)>64:raise ValueError('Pass no more than 64 distinct snapshots')
print('Kestrel encounter snapshots:',len(observed),'(0 = model only)',flush=True)
data_box={}
data_box['Balance.inl']=r'''namespace Exercise {
struct Stock{float Power,Delay,Reload;int Mag;};
const Stock Arsenal[]={/*TABLE*/};
struct Metric{int W,L,M,G,I;float P,D,R;int A;};
const Metric Observed[]={{},/*OBSERVED*/};
struct Weapon{
 int Id,Level,Mark,Tier,Item;
 const Metric& Stats;
 // Power/Mag/interval/reload read from Kestrel, P9 Courier,
 // Lynx DMR and Anvil GPMG. Assume ideal trigger cadence.
 float Damage(bool Crit,double D)const {
   const float Base=Arsenal[Id].Power;
   int bonus=Mark>=12?4:Mark>=7?3:Mark>=3?2:1;
   const auto Sign=Id!=0&&Id!=2?1.f:1.f+.01f*((Id!=2||D>1600?5+bonus*3:0)+(bonus>=2&&Crit?3*bonus:0));
   const float Spec=Level>=6?1.15f:1.f;
   if(Stats.W)return Stats.P*Sign*(Crit?1.8f:1.f);
   return Base*(1.f+.035f*(Level-1)+.04f*(Mark-1))*Spec*
       std::pow(1.+.06*(Item-1),.065)*(1.+.032*Tier)*Sign*(Crit?1.8:1.);
 }
 float Delay()const{return Stats.W?Stats.D:Arsenal[Id].Delay;}
 float Reload()const{return Stats.W?Stats.R:Arsenal[Id].Reload*std::max(.65f,1.f-.025f*(Mark-1));}
 int Mag()const{if(Stats.W)return Stats.A;const int base=Arsenal[Id].Mag;return base+std::min((Mark-1)/2,6)*std::max(1,base/12);}
};
void Balance(FFluxNav& Nav,const Obstructions& Hull){
 auto Start=std::chrono::steady_clock::now();
 std::ofstream T("Balance.csv");int Count=0;
 T<<"experiment,kind,weapon,control,level,mk,hz,wave,hp,seconds,loss,tells,hits,breaks,releases,reloads,observed,grade,item,defeated,attempts,crits\n";
 for(int W:{2,3,8,18,34,58,128})for(int K:{1,2}){
  int Wave=WaveFor(K,W);
  if(W<4&&Wave!=W)continue;
  for(const auto& Row:Observed){
  if(Row.W&&Row.W!=Wave)continue;
  int L=Row.W?Row.L:Wave<=2?2:Wave==3?4:Wave<12?11:Wave<24?29:Wave<48?52:Wave<80?90:180;
  int MK=Row.W?Row.M:Wave<=2?3:Wave==3?5:Wave<12?9:12;
  for(int I:{0,1,2,3})for(int skill:{0,1,2,3})for(int hz:{30,60,120})for(int sample=0;sample<10;++sample) {
   if(Row.W&&I)continue;
   if(Wave<4&&I>1)continue;
   if(Wave>=4&&skill>2&&I!=0)continue;
   for(int base:{385,610,890,1180,1450,0}) {
    if(Row.W&&base)continue;
    if(Wave>=4&&base!=0&&base!=890)continue;
    int key=sample+skill*11+I*919+K*745+Wave*717;
    auto random=[&](){key=int(Thunder::Scramble(unsigned(key)+35u));return (unsigned(key)%100000)*.00001;};
    auto F=Make(Nav,Hull,K,{},W);F.P=&F.Local;FRun R;const float dt=1.f/hz;
    F.P->Level=L;assert(Roll(F,R,dt));
    auto& B=F.Bots.Last();auto& S=B.Pursuit;
    const float Ratio=base==385?435.f:base==610?675.f:base==890?960.f:base*1.08f;
    if(base)B.Max=B.HP=(K==2?float(base):Ratio)*(1+.105*(Wave-2)+.055*std::max(0,Wave-12));
    Weapon G{I,L,MK,Row.W?Row.G:Wave<4?0:Wave<12?1:3,Row.W?Row.I:Wave,Row};
    const double Accuracy=skill==0?.42:skill==1?.62:skill==2?.84:.98;
    const double Precision=skill==0?.06:skill==1?.16:skill==2?.43:.84;
    const double React=skill==0?.85:skill==1?.59:skill==2?.31:.16;
    int Ammo=G.Mag(),N=0,Mags=0,Stride=0,Attempts=0,Crits=0;
    double Ready=React+.05+random()*.34,Move=0,Direction=0,t=0;
    for(int i=0;i<hz*85;i++){
     t=i*double(dt);Marker(F,dt);R.Tick(F,B,dt);
     if((skill>0&&S.Tell>.53)&&Stride!=R.Cycle.Index){
       Stride=R.Cycle.Index;Move=.7;Direction=F.Loc.Y>0?-1:1;
     }
     if(Move>0){F.Loc.Y+=Direction*405*dt;Move-=dt;}
     if(t<Ready)continue;
     assert(Ammo>0);++Attempts;
     Ready+=G.Delay();
     if(!--Ammo){Ammo=G.Mag();Ready+=G.Reload();++Mags;}
     // Controller recovery and target switching cost. No hand-tuned
     // intervention on a miss, no spells or party members.
     if(random()>.91)Ready+=skill>=2?.09:.18;
     if(random()>=Accuracy*(S.Rush>0?.68:1.))continue;
     bool crit=random()<Precision;Crits+=crit;
     if(S.Tell&&B.WindMax-B.Wind>React&&crit&&skill>=1)R.Cut(F,B,S.Side);
     B.HP-=G.Damage(crit,FVector::Dist2D(B.Pos,F.Loc))*(S.Broken?1.35f:1.f);
     ++N;
     if(B.HP<=0)break;
    }
    T<<base<<","<<K<<","<<I<<","<<skill<<","<<L<<","<<MK<<","<<hz<<","<<Wave<<","<<B.Max<<","<<t<<","<<F.Loss/(96+4*L)<<","<<R.Cycle.Index<<","<<N<<","<<S.Breaks<<","<<R.BeatCount<<","<<Mags<<","<<int(Row.W>0)<<","<<G.Tier<<","<<G.Item<<","<<int(B.HP<=0)<<","<<Attempts<<","<<Crits<<"\n";
    ++Count;
    }
   }
  }
 }
 std::cout<<"TTK runs "<<Count<<" in "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-Start).count()<<"s"<<std::endl;
}
}
'''
data_box['Boxes.inl']=r'''struct Box{FVector Pos,Half;};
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
data_box['Sandbox.inl']=r'''// Geometry uses the project's native verifier first. The movement, scheduler,
// cut and attack implementations follow after this display/IO adapter.
using namespace FluxArena;

#define TEXT(A) A
#define AActor ReplayActor
#define SCENE_QUERY_STAT(T) 0
#define MoveTemp(T) std::move(T)
const FVector FVector::UpVector(0,0,1);
double FMath::PointDistToSegmentSquared(FVector P,FVector A,FVector B){
 auto D=B-A,R=P-A;
 double T=(R.X*D.X+R.Y*D.Y+R.Z*D.Z)/std::max(1e-10,D.SizeSquared());
 return (R-D*std::clamp(T,0.,1.)).SizeSquared();
}
struct USceneComponent{void RegisterComponent(){}void SetCanEverAffectNavigation(bool){}};
struct AActor{
 USceneComponent Root;
 bool Dead=false;
 void SetRootComponent(USceneComponent*){}void SetActorEnableCollision(bool){}
 void SetActorLocationAndRotation(FVector,FRotator){}
 void Destroy(){Dead=true;}
};
template<class T> T* NewObject(AActor* a){return &a->Root;}
struct FCollisionShape{
 FVector D;
 static FCollisionShape MakeBox(FVector P){return {P};}
};
enum{NAME_None,ECC_Visibility};
struct FCollisionQueryParams{FCollisionQueryParams(int,bool,AField*){}};
struct FHitResult{bool bStartPenetrating=false;FVector ImpactPoint;};
struct WorldProxy{
 const FFluxNav* Nav;
 const Obstructions* Hull;
 AActor Actor;
 bool Shut=false,Failed=false;
 int Tests=0;
 template<class T> T* SpawnActor(){Actor={};return &Actor;}
 bool SweepTestByChannel(FVector A,FVector B,FQuat,int,FCollisionShape R,FCollisionQueryParams){
  Tests++;return Shut||!Hull->Empty(A,B,R.D.X,R.D.Z);
 }
 bool OverlapBlockingTestByChannel(FVector A,FQuat Q,int X,FCollisionShape R,FCollisionQueryParams P){return SweepTestByChannel(A,A,Q,X,R,P);}
 bool LineTraceSingleByChannel(FHitResult& H,FVector A,FVector B,int,FCollisionQueryParams){
  H.ImpactPoint=Nav->OnFloor(B);Tests++;
  return !Shut&&A.Z>=H.ImpactPoint.Z&&B.Z<=H.ImpactPoint.Z;
 }
};
struct ActiveFlag {bool Used=false;bool Active()const{return Used;}bool IsRunning()const{return Used;}bool Escort()const{return Used;}bool Work()const{return Used;}};
struct FHostile {
 int Type=0;
 float HP=100,Max=100,Lift=0,Attack=0,Scale=1,Turn=0,Strike=0,Wind=0,WindMax=0,Flash=0,Exposure=0,Stun=0,Disrupt=0;
 bool Enraged=false;
 FVector Pos,Prev,Lock;
 FPursuitState Pursuit;
 AActor* Actor=nullptr;
 struct{int Kind=0;} Caravan,Patrol;
 bool Boss()const{return Type==13||Type==14;}
 FVector At(double H)const{return Pos+FVector(0,0,Lift+H*Scale);}
};
struct Player {
 int Wave=2,JourneyId=0,CampaignSeed=757;
 int PursuitWave=0,Level=0;
 bool Locked=false;bool ReadOnly()const{return Locked;}
 float MaxHP()const{return Level>0?96+4*Level:100+4*Wave;}
 bool Signed=true;
};
namespace Driftbound {bool Signed(const Player& P){return P.Signed;}}
namespace Tempest {struct Rate{float MobHP=1;};Rate Rules(int){return {};}}
namespace Wildhunt {struct FBodySample{FVector Center;float Radius;bool Critical;};bool New(int){return false;}}
struct Region {bool Thunder=false;Sunforge::EMark Element;FVector At;float R,D,Time;};
struct Bolt {bool Thunder=false;FVector Pos,Velocity;float D,Life;};
namespace FluxRun{/*WARDEN*/}
struct AField {
 int Seed=757;
 FFluxNav& Nav;
 WorldProxy Scene;
 FVector Loc;
 FRotator Look;
 Player Local;
 Player* P=&Local;
 bool Ready=true,Practice=false,HasBoss=false,Dead=false,Clear=false,BossPending=true,Story=false;float Bind=0;
 int Left=3,ChallengeTier=0;
 float HP=100,Spawn=0,SinceHit=2;
 TArray<FHostile> Bots;
 TArray<Region> Zones;
 TArray<struct Bolt> Bolts;
 ActiveFlag Dungeon,Aviary,Summit,Lantern,Estuary,Opera,Redoubt,Passage,Skiff;
 struct{bool Active=false;} Vigil,Proof;
 struct{bool Pending=false;int Room=2;bool Mode(const AField&)const{return true;}}Trek;
 struct{bool Pending=false;int District=2;bool Active(const AField&)const{return true;} struct{int Surge=1,Issued=6;bool Rest=false;}Clock;}Swarm;
 struct{ActiveFlag Run;} Rescue;
 struct{ActiveFlag Heat;}Foundry;
 struct{ActiveFlag Orb;}Squad;
 struct{struct{int Flash=100;}Applied;}OutputCab;
 float Tune[7]={0,0,0,0,0,0,1};
 struct{void Fire(AField&,FVector,float,FVector={},bool=false){}void Arc(AField&,FVector,FVector,float,bool=false){}}Pyro;
 int Claims=0,Breaks=0,CameraCues=0,Blows=0,BoltsFired=0,Dangers=0;
 float Loss=0;
 FVector GetActorLocation()const{return Loc;}
 FRotator GetControlRotation()const{return Look;}
 WorldProxy* GetWorld(){return &Scene;}
 void Burst(FVector,int,bool){}
 void TraceLight(FVector,FVector,int,float,float){++CameraCues;}
 void Zone(FVector P,float R,float D,float T){Dangers++;Zones.Add({false,{},Nav.OnFloor(P),R,D,T});}
 void Bolt(FVector A,FVector B,float Speed,float Damage){BoltsFired++;Bolts.Add({false,A,(B-A).GetSafeNormal()*Speed,Damage,5});}
 void TakeHit(float D){if(SinceHit>=.26f){SinceHit=0;Loss+=D*(1.032f+.05f*(P->Wave-1)+.078f*std::max(0,P->Wave-15));Blows++;}}
};
namespace Thunder {
 bool Project(AField&,FHostile&,const FFront& M){return M.Mask!=0;}
 void Extinguish(FHostile&){}
 bool PrepareTwin(AField&,FHostile&,FRun&){return true;}
 bool ChangeForm(AField&,FHostile& B,FRun& R){
  R.Kind=B.Pursuit.Kind=3-R.Kind;B.Type=R.Kind==Furnaceback?13:14;B.Lift=0;return true;
 }
 void Iris(AField&,FHostile&,FRun&){}
}
namespace PursuitLoot {void Claim(AField& F,int K,int N,FVector At){assert(!At.ContainsNaN()&&At.Z>0);assert(K==1||K==2);assert(!F.P->Locked&&F.P->PursuitWave<F.P->Wave);F.P->PursuitWave=F.P->Wave;++F.Claims;F.Breaks=N;}}
void FluxSoundAtGain(WorldProxy*,int Id,float){assert((Id>=824&&Id<=847)||(Id>=874&&Id<=885));}
void FluxWorldSound(WorldProxy*,int Id,FVector,float,float){assert((Id>=824&&Id<=847)||(Id>=874&&Id<=885));}
namespace FluxContact{
bool Path(AField* F,FVector A,FVector B){++F->Scene.Tests;return !F->Scene.Shut&&F->Scene.Hull->Empty(A,B,0);}
bool GroundPath(AField* F,FVector A,FVector B){return Path(F,A+FVector(0,0,30),B+FVector(0,0,30));}
}
namespace FurnacebackVisual{
bool Bind(AField& F,FHostile&){return !F.Scene.Failed;}
void Pose(AField&,FHostile&,float,float){}
void Release(FHostile&){}
FVector Tip(const FHostile& B,int Side){
 auto Axis=FRotator(0,B.Turn,0).Vector(),Right=FVector(-Axis.Y,Axis.X,0.);
 const bool Forge=B.Type==13;
 return B.At(Side&&Forge?48.:156.)+Axis*(Forge?82.:91.)+Right*((Forge?42.:110.)*(Side==0?0:Side==1?-1:1));
}
bool Body(const FHostile& B,int I,FVector& At,float& R){At=Tip(B,I);R=24;return true;}
}
namespace RayvoltVisual {using namespace FurnacebackVisual;}
'''
data_box['Proof.inl']=r'''using namespace Thunder;
namespace Exercise {
int Species[3]={};
int WaveFor(int Kind,int Depth,int Journey=0){
 for(int w=Depth;w<Depth+16;++w){
  int base=(w-1)/8*8;
  if(Scheduled(757,w,Journey==1?4:FluxRun::NextBoss(757,base+1)-base)==Kind)return w;
 }
 assert(false);return 0;
}
AField Make(FFluxNav& Nav,const Obstructions& World,int K,FVector Feet={},int Level=2,int Journey=0){
 AField F{757,Nav,{&Nav,&World}};
 F.Loc=Feet+FVector(0,0,94);
 F.P=&F.Local;
 F.Local.Wave=F.Trek.Room=F.Swarm.District=WaveFor(K,Level,Journey);
 F.Local.JourneyId=Journey;
 F.Swarm.Clock.Issued=Endless::Quota(F.Local.Wave,1)/2;
 F.Left=FOpeningRanks::Regulars(F.Local.Wave)/2;
 return F;
}
bool Roll(AField& F,FRun& Run,double Step=1./60){
 F.P=&F.Local;
 for(int i=0;i<6./Step&&!Run.Active();i++)if(!Run.Stop(F,float(Step)))break;
 return Run.Active();
}
void Boundaries(FFluxNav& Nav,const Obstructions& World) {
 for(unsigned Seed=0;Seed<1024;++Seed)for(int W=1;W<=1024;W+=4){
  int mask=0;
  for(int i=W;i<=W+3;++i){
   int J=Ticket(Seed,i);assert(J>=0&&J<=2&&((i!=1&&i%4)||!J));mask|=1<<J;
  }
  assert(mask==7);
  if((W-1)%8==0)for(int Slot:{3,4,5,FluxRun::NextBoss(Seed,W)-W+1}){
   assert(Slot>=3&&Slot<=5);int Got[3]={};
   for(int i=0;i<8;++i){int k=Scheduled(Seed,W+i,Slot);++Got[k];if(i+1==Slot||i==7)assert(!k);}
   assert(Got[0]==4&&Got[1]==2&&Got[2]==2);
  }
 }
 for(int l:{1,2,10,70,150,1000})for(int w:{2,3,7,19,68,128,700,4096})for(float raw:{11.f,13.f,14.f,15.f,17.f}){
  double hp=96.+4*l;
  double scaled=Power(w,float(hp),raw)*(1.032+.05*(w-1)+.078*std::max(0,w-15));
  assert(scaled<=hp*(w<=4?.13901:w<=12?.18501:.23501));
 }
 for(int K:{1,2}){
  for(int j:{0,1,2}){
   auto F=Make(Nav,World,K,{},2,j);
   F.P=&F.Local;FRun R;
   assert(Eligible(F));
   if(j==1){F.P->Signed=false;assert(!Eligible(F));F.P->Signed=true;F.Trek.Pending=true;assert(!Eligible(F));F.Trek.Pending=false;}
   if(j==2){F.Swarm.Clock.Surge=2;assert(!Eligible(F));F.Swarm.Clock.Surge=1;F.Swarm.Pending=true;assert(!R.Stop(F,.016f));F.Swarm.Pending=false;}
   for(bool* flag:{&F.Practice,&F.Proof.Active,&F.Vigil.Active,&F.Summit.Used,&F.Aviary.Used,&F.Dungeon.Used,&F.Lantern.Used,&F.Passage.Used,&F.Redoubt.Used,&F.Estuary.Used,&F.Opera.Used,&F.HasBoss,&F.Story}){
    *flag=true;assert(!Eligible(F));*flag=false;
   }
   for(bool* flag:{&F.Rescue.Run.Used,&F.Skiff.Used,&F.Foundry.Heat.Used}){
    *flag=true;assert(!R.Stop(F,.016f));*flag=false;
   }
   F.Bots.Add({});F.Bots.Last().Caravan.Kind=2;
   for(int i=0;i<10;i++){assert(R.Stop(F,.05f));assert(!R.Warning()&&!R.Active());}
   F.Bots.Reset();assert(Roll(F,R));assert(F.Bots.Num()==1&&F.Bots.Last().Pursuit.Kind==K);
   const int Left=F.Left;
   // Positive root suppresses charge. Zero and expired negative durations permit it.
   auto& Host=F.Bots.Last();
   F.Bind=1.f;
   for(int i=0;i<61;++i)R.Tick(F,Host,1.f/60);
   assert(Host.Wind==0&&R.Cycle.Index==0);
   F.Bind=-.001f;
   R.Tick(F,Host,1.f/60);
   assert(Host.Wind>0&&R.Cycle.Index==1);
   assert(F.Bots.Last().Boss());F.Bots.Last().HP=0;
   R.Down(F,0);
   assert(F.P->PursuitWave==F.P->Wave);
   for(int blocked:{0,1,2}){
    auto Other=Make(Nav,World,K,{},2,j);
    Other.Local.PursuitWave=blocked==2?0:F.P->PursuitWave+blocked;
    Other.Local.Locked=blocked==2;
    FRun Retry;assert(Roll(Other,Retry));Other.Bots.Last().HP=0;Retry.Down(Other,0);
    assert(Retry.Victory&&Other.Claims==0&&Other.Bots.IsEmpty());
   }
   assert(F.Claims==1&&R.Victory&&!R.Stop(F,.05f)&&!R.Active()&&F.Bots.IsEmpty()&&F.Left==Left&&F.BossPending);
  }
  for(int failure=0;failure<6;++failure){
   auto F=Make(Nav,World,K);FRun R;
   if(failure==0){F.Scene.Failed=true;assert(!Roll(F,R)&&R.State==3&&F.Bots.IsEmpty());}
   else if(failure==1){F.Scene.Shut=true;assert(!Roll(F,R)&&R.State==4&&F.Bots.IsEmpty());F.Loc.X+=620;assert(!Roll(F,R)&&R.State==3&&F.Bots.IsEmpty());}
   else{
    assert(Roll(F,R));
    if(failure==2){F.HP=0;F.Bots.Last().HP=0;R.Down(F,0);}
    if(failure==3){
     F.Scene.Shut=true;
     for(int i=0;i<380&&R.Stop(F,1.f/30);++i)R.Tick(F,F.Bots.Last(),1.f/30);
    }
    if(failure==4){F.Local.Wave+=4;F.Bots.Last().HP=0;R.Down(F,0);}
    if(failure==5){F.Local.JourneyId=7;assert(!R.Stop(F,.05f));}
    assert(!R.Active()&&!R.Victory&&F.Bots.IsEmpty()&&F.Claims==0&&F.Zones.IsEmpty()&&F.Bolts.IsEmpty());
   }
  }
 }
 std::cout<<"schedule=262144 chapters x4, real campaign slots, incoming cap, eligibility / vetoes, isolation, obstructed exit, missed bind, loss, stale sector, duplicate protection PASS\n";
}
struct Count{int n=0,Pass=0;long long Frames=0,Queries=0;double Mean=0,Lost=0;};
void Marker(AField& F,float Dt){
 F.SinceHit+=Dt;F.Bind-=Dt; // Abilities.cpp continues past zero.
 for(int i=F.Zones.Num()-1;i>=0;i--){
  auto& Z=F.Zones[i];assert(Z.Thunder&&Z.Element!=Sunforge::EMark::Plain);
  Z.Time-=Dt;
  if(Z.Time<=0){
   if(FVector::Dist2D(F.Loc,Z.At)<Z.R&&FluxContact::Path(&F,Z.At+FVector(0,0,60),F.Loc))F.TakeHit(Z.D);
   F.Zones.RemoveAtSwap(i);
  }
 }
 for(int i=F.Bolts.Num()-1;i>=0;i--){
  auto& B=F.Bolts[i];assert(B.Thunder);
  const FVector End=B.Pos+B.Velocity*Dt;
  bool Hit=FMath::PointDistToSegmentSquared(F.Loc,B.Pos,End)<50.*50.;
  if(Hit)F.TakeHit(B.D);
  B.Life-=Dt;
  if(Hit||B.Life<=0||!FluxContact::Path(&F,B.Pos,End))F.Bolts.RemoveAtSwap(i);
  else B.Pos=End;
 }
}
void Combat(FFluxNav& Nav,const Obstructions& Hull){
 std::ofstream Table("Combat.csv");
 Table<<"kind,wave,hz,role,seconds,breaks,releases,bolts,rings,hits,hpLost,travel,claims,queries\n";
 Count C[4]{};
 int Bouts=0;
 auto start=std::chrono::steady_clock::now();
 for(int K:{1,2})for(int Depth:{2,6,10,18,34,58})for(int hz:{20,24,30,45,60,75,90,120,144,165,240})for(int role:{0,1,2,3}){
  auto F=Make(Nav,Hull,K,{},Depth);F.P=&F.Local;FRun R;
  float Dt=1.f/hz;
  assert(Roll(F,R,Dt));auto& B=F.Bots.Last();auto& S=B.Pursuit;
  double Elapsed=0,Travel=0,NextShot=.85;
  int PrevStep=0;double Direction=0,Moving=0;
  int V=0;int Bad=0;
  for(int i=0;i<75*hz;i++){
   F.Look=(B.Pos-F.Loc).Rotation();Elapsed=(i+1)*double(Dt);
   auto P=B.Pos;
   assert(R.Stop(F,Dt));
   if(role==1&&S.Tell>=.54&&PrevStep!=R.Cycle.Index){
    Moving=.91;Direction=F.Loc.Y>0?-1:1;PrevStep=R.Cycle.Index;
   }
   if(Moving>0){F.Loc.Y+=Direction*530.*Dt;Moving-=Dt;}
   Marker(F,Dt);
   R.Tick(F,B,Dt);
   Travel+=FVector::Dist2D(P,B.Pos);
   assert(S.Broken>=0&&S.Broken<=1&&S.Rush>=0&&S.Rush<=1&&S.Tell>=0&&S.Tell<=1);
   if(role>=2&&S.Tell>.64){
    auto Slot=S.Side;auto Wrong=Slot==1?2:1;
    assert(!R.Cut(F,B,Wrong)&&!R.Cut(F,B,0));
    assert(R.Cut(F,B,Slot));assert(!R.Cut(F,B,Slot));++V;
   }
   if(role==3&&Elapsed>=NextShot){
    NextShot+=.78;
    B.HP-=103.*(1.+.035*(F.P->Wave-1)+.04*std::min(12,F.P->Wave-1))*(S.Broken?1.35:1.);
   }else if(role<3&&Elapsed>16.)B.HP=0;
   if(role<3&&Elapsed>=7.5&&B.HP>0)B.HP=B.Max*.43f;
   if(B.HP<=0)break;
  }
  assert(B.HP<=0);
  const auto Breaks=S.Breaks;assert(Breaks==V);
  if(role>=2)assert(F.Blows==0&&R.BeatCount==0);
  else assert(R.BeatCount>=2);
  R.Down(F,0);assert(F.Claims==1&&F.Breaks==V&&R.FinalBreaks==V);
  Table<<K<<","<<F.P->Wave<<","<<hz<<","<<role<<","<<Elapsed<<","<<Breaks<<","<<R.BeatCount<<","<<F.BoltsFired<<","<<F.Dangers<<","<<F.Blows<<","<<F.Loss<<","<<Travel<<","<<F.Claims<<","<<F.Scene.Tests<<"\n";
  auto& c=C[role];c.n++;c.Mean+=Elapsed;c.Lost+=F.Loss/F.P->MaxHP();c.Frames+=int(std::round(Elapsed*hz));c.Queries+=F.Scene.Tests;++Bouts;
 }
 double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();long long frames=0;
 for(int i=0;i<4;i++){auto& c=C[i];frames+=c.Frames;std::cout<<"role="<<i<<" n="<<c.n<<" mean_s="<<c.Mean/c.n<<" hp_pct="<<100*c.Lost/c.n<<" queries_per_frame="<<double(c.Queries)/c.Frames<<"\n";}
 std::cout<<"fights="<<Bouts<<" total frames="<<frames<<" us/frame="<<elapsed*1e6/frames<<std::endl;
}
}
// BALANCE
int main(){
 using namespace Exercise;
 std::cout<<std::fixed<<std::setprecision(4);
 std::set<int> Seen;
 const int base=757;Exercise::Count Tests[4]{};
 std::ofstream Csv("Approaches.csv");Csv<<"wave,district,kind,point,bearing,attempts,found,queries,x,y,z\n";
 auto start=std::chrono::steady_clock::now();
 for(int s=1;s<=162;++s){
  FYard yard(nullptr,int(uint32(base)+7919u*s),Biome(base,s),false,false,false,false,false,false,false,s);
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
  if(s==1){
    Boundaries(nav,W);
    Combat(nav,W);
    Balance(nav,W);
  }
  std::vector<FVector> rooms;
  for(auto& r:yard.Rects)if(r.Kind==2)rooms.push_back(r.Center);
  const auto high=yard.Cistern.Present()?yard.Cistern.Sites[2]:nav.Spans.empty()?yard.Sites[s%5]:nav.Spans.front().At(0,0,360);
  const FVector spot[4]={{},yard.Sites[(s*3)%5],high,rooms[s%rooms.size()]};
  for(int J:{0,1,2,3})for(int K:{1,2})for(int V:{0,60,120,180,240,300}){
    const auto Feet=nav.OnFloor(spot[J]);auto F=Make(nav,W,K,Feet);
    F.P=&F.Local;F.Look=FRotator(0,V,0);FRun R;
    auto clear=Roll(F,R);
    auto& S=Tests[J];
    S.Pass+=clear;S.n++;S.Queries+=F.Scene.Tests;
    if(clear){
     const double Range=FVector::Dist2D(Feet,R.Beacon);
     assert(Range>=1250&&Range<3380);
     assert(F.Bots.Last().Type==K+12);
     assert(FSite::Room(nav,R.Beacon,K));
    }else assert(F.Bots.IsEmpty()&&R.State==4);
    Csv<<s<<","<<yard.District<<","<<K<<","<<J<<","<<V<<","<<R.Attempts<<","<<clear<<","<<F.Scene.Tests<<","<<Feet.X<<","<<Feet.Y<<","<<Feet.Z<<"\n";
  }
 }
 assert(Seen.size()==162);
 for(int J:{0,1,2,3}){
   auto& S=Tests[J];
   std::cout<<"point "<<J<<" found "<<S.Pass<<"/"<<S.n<<" pct="<<100.*S.Pass/S.n<<" checks/ticket="<<double(S.Queries)/S.n<<std::endl;
 }
 std::cout<<"distinct "<<Seen.size()<<" total seconds="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<std::endl;
 return 0;
}
'''
campaign=(srcpath/'Campaign.h').read_text('utf-8-sig')
block=campaign[campaign.index('inline int32 NextBoss('):campaign.index('inline int32 Biome(')]
data_box['Sandbox.inl']=data_box['Sandbox.inl'].replace('/*WARDEN*/',block)
data_box['Balance.inl']=data_box['Balance.inl'].replace('/*TABLE*/',','.join(rows)).replace('/*OBSERVED*/',','.join(observed.values()))
src=data['adapter'].replace('struct FMath{','struct FMath{ static double Exp(double x){return std::exp(x);}')+data['api']+data['world']+"\nnamespace Galleria{ void StationThresholds(void*,const FVector&,double,bool){} }\n"
src+=re.sub(r'(?m)^#(?:pragma|include).*$', '',(data['root']/'BreadcrumbPath.h').read_text('utf-8-sig'))
src+='\n'+data['main'].split('int main(')[0]
src=src.replace("AField","WindTestPawn")
src+='\n'+(data['root']/'OpeningRanks.h').read_text('utf8')+'\n'+(data['root']/'SwarmRules.h').read_text('utf8')+'\nusing TCHAR=char;template<class T>using TSharedPtr=std::shared_ptr<T>;namespace Sunforge{enum class EMark{Plain,Fire,Storm};}\n'
src=re.sub(r'(?m)^#(?:pragma once|include "CoreMinimal.h").*$', '',src)
for p in ('Pursuit.h','ThunderRules.h','ThunderSite.h','ThunderRun.h','../Boxes.inl','../Sandbox.inl','ThunderRun.cpp','../Proof.inl'):
 content=data_box[p[3:]] if p.startswith('../') else (root/p).read_text('utf-8-sig')
 src+='\n'+re.sub(r'(?m)^#(?:pragma|include).*$', '',content)
src=src.replace('// BALANCE',data_box['Balance.inl'])
src='#include <cassert>\n#undef assert\n#define assert(v) do { if(!(v)){std::cerr<<__LINE__<<\" FAILED \"<<#v<<std::endl;std::exit(1);} } while(0)\n#include <iomanip>\n#include <fstream>\n#include <chrono>\n#include <memory>\n'+src
src=src.replace('struct FMath{','struct FMath{ static float FixedTurn(float a,float b,float t){return a+std::clamp(FindDeltaAngleDegrees(a,b),-t,t);} static float FindDeltaAngleDegrees(float a,float b){return std::remainder(b-a,360.f);} static int CeilToInt(double x){return int(std::ceil(x));} static double PointDistToSegmentSquared(struct FVector p,struct FVector a,struct FVector b);')
src=src.replace(' FRotator Rotation()const;', ' FRotator Rotation()const; double SizeSquared()const{return X*X+Y*Y+Z*Z;} bool ContainsNaN()const{return !std::isfinite(X+Y+Z);} bool IsNearlyZero()const{return Size()<.0001;} bool Equals(FVector a,double D)const{return (*this-a).Size()<D;} static const FVector UpVector; FVector operator-()const{return FVector(-X,-Y,-Z);}')
src=src.replace(' int Num()const{return int(this->size());}', ' int Num()const{return int(this->size());} bool IsEmpty()const{return this->empty();} T& Last(){return this->back();} void RemoveAtSwap(int i){(*this)[i]=this->back();this->pop_back();} template<class F> int IndexOfByPredicate(F fn)const{int i=0;for(auto& b:*this){if(fn(b))return i;i++;}return -1;} template<class F> bool ContainsByPredicate(F fn)const{return IndexOfByPredicate(fn)>=0;}')
src=src.replace('struct FQuat{','struct FQuat{ static const FQuat Identity;')
(tmp/'Check.cpp').write_text(src,encoding='utf8')
vc=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
(tmp/'Probe.cmd').write_text('@echo off\ncall "'+str(vc)+'" >nul || exit /b 1\ncl /nologo /O2 /EHsc /std:c++20 /utf-8 /I. Check.cpp /Fe:Check.exe || exit /b 1\n')
subprocess.run(['cmd','/d','/c','Probe.cmd'],cwd=tmp,env=dict(os.environ,TEMP=str(tmp),TMP=str(tmp)),check=True)

subprocess.run([str(tmp/'Check.exe')],check=True,cwd=tmp)
from collections import defaultdict
cohorts=defaultdict(list)
with (tmp/'Balance.csv').open() as f:
 for x in csv.DictReader(f):
  if int(x['weapon']) or int(x['control']) not in (1,2):continue
  w=int(x['wave']); obs=int(x['observed'])
  if int(x['experiment']) and w>3:continue
  key=(obs,x['experiment'],w,int(x['kind']),x['control'],x['level'],x['mk'],x['grade'])
  cohorts[key].append(x)
print('Kestrel. HP test 0 uses current curve, controls 1 competent, 2 skilled. 85s timeout.')
print('source   test wave kind ctl level mk grade  ttk p10/med/p90  contact crit/hit hp_loss first_tell killed')
for (obs,exp,w,k,c,l,m,g),v in sorted(cohorts.items()):
 times=sorted(float(r['seconds'])for r in v)
 ratio=lambda col,den:sum(float(r[col])for r in v)/max(1,sum(float(r[den])for r in v))
 mean=lambda col:statistics.mean(float(r[col])for r in v)
 print('%8s %4s %4d %4d %3s %4s %3s %3s      %4.1f/%4.1f/%4.1f %5.1f%% %5.1f%% %6.1f%% %6.1f%% %6.1f%%'%(
   'captured' if obs else 'model',exp,w,k,c,l,m,g,times[len(v)//10],statistics.median(times),times[-len(v)//10],
   100*ratio('hits','attempts'),100*ratio('crits','hits'),100*mean('loss'),
   100*statistics.mean(int(r['tells'])>0 for r in v),100*mean('defeated')))
print('Approaches, Combat and Balance CSVs:',tmp)
