#include "GroundKinetics.h"
#include "SkyPetMotion.h"
#include <iomanip>
#include <cassert>
#include <fstream>
#include <chrono>
#ifdef NDEBUG
#error Escort regression requires assertions
#endif
using namespace Escort;
using namespace FluxArena;
namespace PetNative
{
struct Box{FVector Pos,Half;};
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
 bool Empty(FVector A,FVector B,double R)const{
  const auto V=B-A;
  for(int y=Cell(std::min(A.Y,B.Y)-R);y<=Cell(std::max(A.Y,B.Y)+R);++y)
   for(int x=Cell(std::min(A.X,B.X)-R);x<=Cell(std::max(A.X,B.X)+R);++x)
    for(auto i:Cells[y*Count+x]){
      const auto& box=Shapes[i];
      const auto P=A-box.Pos,H=box.Half+FVector(R);
      double a=0,b=1;
      if(Slab(P.Z,V.Z,H.Z,a,b)&&Slab(P.X,V.X,H.X,a,b)&&Slab(P.Y,V.Y,H.Y,a,b))return false;
    }
  return true;
 }
};
struct World{
 const FFluxNav& Nav;int Id;
 const Obstructions& Blocks;
 int Queries=0;
 World(const FFluxNav& N,int I,const Obstructions& W):Nav(N),Id(I),Blocks(W){}
 double HeadingNow=0.;
 const FCourse* Motion=nullptr;
 bool Clear(FVector A,FVector B,double R){++Queries;return Blocks.Empty(A,B,R);}
 bool BoxSweep(FVector A,FVector B,FVector Half,double Heading){
  ++Queries;
  const auto U=Face(Heading),V=Right(U);
  for(const auto& Wall:Blocks.Shapes){
   double Start=0.,End=1.;
   bool Hit=true;
   for(auto Axis:{FVector(1,0,0),FVector(0,1,0),U,V,FVector(0,0,1)}){
    double R=std::abs(Dot(U,Axis))*Half.X+std::abs(Dot(V,Axis))*Half.Y+
      std::abs(Axis.Z)*(Half.Z+Wall.Half.Z)+std::abs(Axis.X)*Wall.Half.X+std::abs(Axis.Y)*Wall.Half.Y;
    if(!Obstructions::Slab(Dot(A-Wall.Pos,Axis),Dot(B-A,Axis),R,Start,End)){Hit=false;break;}
   }
   if(Hit)return false;
  }
  return true;
 }
 // HULL
 bool FloorHit(FVector P,double& Z){++Queries;Z=Nav.OnFloor(P).Z;return true;}
 bool Crowded(FVector)const{return false;}
 bool Obscures(FVector,double)const{return false;}
 FVector Avoid(FVector,FVector)const{return {};}
 void Refresh(){}
 void Probe(FVector,double,double,double){}
 double Toe(int,FVector P){++Queries;return Nav.OnFloor(P).Z;}
};
// The historical survey charged a floor query for each foot every tick.
// Newer rigs also sweep a lower hull and turn at rest. Follow the game's
// actual foot sampling cadence and final hull check on the current deck.
struct FootCache{
 // CONTACT STATE
};
struct LiveWorld:World{
 FootCache& Runtime;
 bool ProbeNow=false;
 LiveWorld(const FFluxNav& N,int I,const Obstructions& W,FootCache& Cache):
   World(N,I,W),Runtime(Cache){}
 // CONTACT PROBES
};
struct Stats{
 long long Frames=0,Shown=0,Placed=0,Sent=0,InView=0,Foot=0,Far=0,Near=0,Close=0,Lost=0,Armed=0,Jam=0,Blocked=0,Missed=0;
 int LastPeak=0,MaxQueries=0,Teleports=0,Stayed=0,Tot=0;
 double Error=0,Delta=0,Peak=0;
 void Log(const std::string& Label)const{
  double Den=std::max<long long>(1,Frames);
  std::cout<<Label<<" n "<<Tot<<" ticks "<<Frames<<" placing "<<100*Placed/Den<<"% shown "<<100*Shown/Den<<"% field "<<100*InView/Den<<"% jams "<<100*Jam/Den<<"% rear "<<100*Far/Den<<"% near "<<100*Near/Den<<"% close "<<100*Close/Den<<"% resets "<<Teleports<<" missed starts "<<Missed<<" settle "<<Stayed<<" peak "<<Peak<<" queries "<<Sent/Den<<" max "<<MaxQueries<<" foot mean "<<Error/std::max<long long>(1,Foot)<<" max "<<Delta<<" swept errors "<<Blocked<<std::endl;
 }
 template<class Scene>
 void Frame(FCourse& D,const FSense& X,TGround<Scene>& W,bool Prior,FVector Prev){
  ++Frames;Placed+=D.Placed;Shown+=D.Shown;Sent+=W.Queries;MaxQueries=std::max(MaxQueries,W.Queries);LastPeak=std::max(LastPeak,W.Queries);
  Jam+=D.Jam>0;
  if(!D.Placed)return;
  assert(Nan(D)==false);
  if(Prior){
   auto V=FVector::Dist2D(Prev,D.Feet)/X.Dt;
   Peak=std::max(Peak,V);
   assert(V<1511.);
   if(V>0&&!W.Shape(Prev,D.Feet))++Blocked;
   assert(Highline::LegalRise(Prev,D.Feet));
  }
  const auto Pivot=D.Feet+Lift(EyeHeight(W.Id));
  const auto View=Pivot-X.Eye;
  const double Along=Dot(X.Look,View);
  Far+=Along<0;Near+=Along>0&&Along<166;Close+=View.Size()<125.;
  InView+=D.Shown&&Along>.02&&std::abs(Dot(Right(X.Look),View))<Along*1.07&&std::abs(View.Z)<.60*Along;
  if(X.Armed||X.Focusing){
    ++Armed;
    if(D.Shown)assert(!InSightline(Sky(W.Id)?D.Root:Pivot,X.Eye,X.Look,Clearance(W.Id)+12.));
  }
  if(!Sky(W.Id)){
   assert(std::abs(D.Roll)<=8.001&&std::abs(D.Pitch)<=8.001);
   for(int i=0;i<Legs(W.Id);++i){
    auto p=Sole(W.Id,i);
    auto err=D.Root.Z+p.X*std::sin(D.Pitch*.01745329)-p.Y*std::sin(D.Roll*.01745329)+D.Pose.FootZ[i];
    auto world=D.Feet+Face(D.Yaw)*p.X+Right(Face(D.Yaw))*p.Y;
    auto z=W.Nav.OnFloor(world).Z;
    if(std::abs(z-D.Feet.Z)>24.)continue;
    err=std::abs(err-z);
    Error+=err;++Foot; Delta=std::max(Delta,err);
   }
  }else{
   assert(std::abs(D.Root.Z-D.Feet.Z-Height(W.Id))<=20.001&&std::abs(D.Roll)<=23.001&&std::abs(D.Pitch)<=20.001);
  }
 }
 bool Nan(const FCourse& D){return !std::isfinite(D.Root.Size()+D.Speed+D.Yaw+D.Pose.Pitch);}
};
struct Road{
 std::vector<FVector> P;
 double Length=0;
 void Load(FFluxNav& Nav,FVector From,FVector Destination){
  Nav.Update(Destination);
  FVector p=Nav.OnFloor(From);P.push_back(p);
  for(int i=0;i<9000&&(p-Destination).Size()>64.;++i){
   FVector q=Nav.OnFloor(p+Nav.Direction(p)*16.);
   assert(Nav.Walkable(q)&&Highline::LegalRise(p,q));
   P.push_back(q);p=q;
  }
  Length=(P.size()-1)*16.;
  assert(Length>0&&(p-Destination).Size()<=64.);
 }
 FVector At(double Dist)const{
  double r=std::clamp(Dist*.0625,0.,Length*.0625);
  size_t i=size_t(r);if(i+1>=P.size())return P.back();
  return P[i]+(P[i+1]-P[i])*(r-i);
 }
 void Run(Stats& S,int Id,int rate,const FFluxNav& N,const Obstructions& Blocks,bool Fast,bool Live)const{
  FCourse D;FSense X;X.Dt=1./rate;
  FootCache cache;
  double Dist=0,vel=0,Rest=0;
  X.Yaw=Bearing(At(100)-At(0));
  bool End=false;
  ++S.Tot;
  for(int k=0;k<rate*110;++k){
   double t=k*X.Dt;
   if(k==1&&!D.Placed)++S.Missed;
   End=Length-Dist<1.;
   const double Speed=t<.6||End?0.:Fast?1060.:610.;
   vel=Approach(vel,Speed,X.Dt*1900.);
   double st=std::min(Length,Dist+vel*X.Dt);
   const auto Before=At(Dist);
   X.Floor=At(st);
   X.Travel=(X.Floor-Before)/X.Dt;
   X.Armed=!End&&t>1.5&&std::sin(t*1.1)>.11;
   X.Focusing=!End&&t>1.2&&std::fmod(t,4.1)<.72;
   auto Heading=At(st+125)-At(st);
   if(Heading.Size2D()>1)X.Yaw=Turn(X.Yaw,Bearing(Heading),X.Dt,322.);
   X.Look=Face(X.Yaw);
   X.Eye=X.Floor+Lift(161.);
   X.Target=X.Eye+X.Look*1400.;
   auto P=D.Feet;auto Prior=D.Placed;
   if(Live){
    TGround<LiveWorld> Query(N,Id,Blocks,cache);
    auto& M=D;
    Query.HeadingNow=M.Yaw;
    Query.Motion=&M;
    // CONTACT TICK
    // The independent crossing audit replays the movement sweep at the
    // pre-turn angle. Do not count it as a production scene query.
    Query.Motion=nullptr;
    assert(Draw==D.Shown);
    if(Query.Queries>=36)
     std::cerr<<"peak "<<Query.Queries<<" Id "<<Id<<" tick "<<k<<" rate "<<rate
              <<" floor "<<X.Floor.X<<","<<X.Floor.Y<<" probe "<<Query.ProbeNow<<std::endl;
    S.Frame(D,X,Query,Prior,P);
   }else{
    TGround<World> W(N,Id,Blocks);
    D.Tick(W,X,Id);
    S.Frame(D,X,W,Prior,P);
   }
   Dist=st;
   if(End){
    Rest+=X.Dt;
    if(Rest>4.)break;
   }
  }
  assert(End&&Rest>4.);
  S.Teleports+=D.Recoveries;
  S.Stayed+=(D.Placed&&D.Speed<22&&D.Pose.Settle>.8);
 }
};
}
// FIELD TESTS
// Keep the exact first 162 historical draws. Select the full live deck
// independently so a district or species can't be missed in the totals.
void Survey(bool current){
 using namespace PetNative;
 static_assert(Breakshore::Count==450&&FieldPet::Count==20);
 constexpr int base=757;
 const int count=current?Breakshore::Count:162;
 const int species=current?FieldPet::Count:5;
 const char* label=current?"Breakshore":"Historical";
 Stats stats[FieldPet::Count];
 std::set<int> Used;
 auto start=std::chrono::steady_clock::now();
 std::ofstream Table(current?"Breakshore.csv":"Routes.csv");
 Table<<"wave,district,species,route,ticks,shown,recoveries,jam,settled,blocked,mean_proxy_queries,peak_queries\n";
 for(int s=1;s<=count;++s){
  const uint32 seed=uint32(base)+7919u*s;
  FYard yard(nullptr,int(seed),Biome(base,s),false,false,false,false,false,false,false,s,
             false,false,false,false,false,current,current);
  assert(!current||yard.District==Breakshore::Card(seed,s));
  const bool fresh=Used.insert(yard.District).second;
  assert(fresh);
  yard.Layout();yard.Perimeter();
  if(yard.SkyPlan.Present())for(int side=0;side<4;side++)yard.SkyStreets(side);
  if(yard.RailPlan.Present())for(int side=0;side<4;side++)yard.RailSidings(side);
  if(yard.Service.Present())yard.Guideway();
  FFluxNav nav;nav.Spans=yard.Spans;nav.Blocked.Init(0,nav.W*nav.W);
  Obstructions W;
  for(auto& [style,batch]:yard.Batches)if((style&Solid)&&!(style&HighDeck))for(auto& t:batch){
   nav.MarkCover(t);
   const auto extent=t.GetRotation().RotateVector(t.GetScale3D()*50.).GetAbs();
   if(t.P.Z+extent.Z>1)W.Add({t.P,extent});
  }
  if(!current&&s==1){
    nav.Update({});
    Footsteps();
    TestInput(nav,W);
    Stress(nav,W);
  }
  std::vector<FVector> interiors;
  for(auto& r:yard.Rects)if(r.Kind==2)interiors.push_back(r.Center);
  assert(!interiors.empty());
  auto high=yard.Cistern.Present()?yard.Cistern.Sites[2]:nav.Spans.empty()?yard.Sites[s%5]:nav.Spans.front().At(0,0,360);
  Road road,back;
  road.Load(nav,{},interiors[s%interiors.size()]);
  back.Load(nav,high,{});
  for(int Id=1;Id<=species;++Id){
   for(int Run=0;Run<2;++Run){
    auto& now=stats[Id-1];auto prev=now;now.LastPeak=0;
    if(!Run)road.Run(now,Id,60,nav,W,false,current);
    else back.Run(now,Id,(s%3==0?20:s%3==1?60:120),nav,W,true,current);
    if(now.Missed!=prev.Missed||now.Blocked!=prev.Blocked||now.LastPeak>=36)
     std::cerr<<label<<" draw "<<s<<" district "<<yard.District<<" species "<<Id
              <<" route "<<Run<<" missed "<<now.Missed-prev.Missed<<" blocked "<<now.Blocked-prev.Blocked
              <<" peak "<<now.LastPeak<<std::endl;
    Table<<s<<","<<yard.District<<","<<Id<<","<<Run<<","<<now.Frames-prev.Frames<<","<<now.Shown-prev.Shown<<","
       <<now.Teleports-prev.Teleports<<","<<now.Jam-prev.Jam<<","<<now.Stayed-prev.Stayed<<","<<now.Blocked-prev.Blocked<<","
       <<double(now.Sent-prev.Sent)/(now.Frames-prev.Frames)<<","<<now.LastPeak<<"\n";
   }
  }
 }
 Table.close();
 assert(Table.good()&&Used.size()==size_t(count));
 auto End=std::chrono::steady_clock::now();
 for(int i=1;i<=species;++i)stats[i-1].Log(std::string(label)+" Id "+std::to_string(i));
 std::cout<<label<<" distinct "<<Used.size()<<", wall "<<std::chrono::duration<double>(End-start).count()<<"s"<<std::endl;
 for(int i=0;i<species;++i){
  const auto& v=stats[i];
  assert(v.Tot==count*2);
  assert(v.Missed==0&&v.Blocked==0&&v.MaxQueries<36);
  assert(v.Teleports<v.Tot*.08&&v.Placed>v.Frames*.98&&v.Stayed>v.Tot*.95);
 }
}
int main(){
 std::cout<<std::fixed<<std::setprecision(3);
 InclineFixture();
 ShoulderFixture();
 Survey(false);
 Survey(true);
}
