#include "GroundKinetics.h"
#include "SkyPetMotion.h"
#include <iomanip>
#include <cassert>
#include <fstream>
#include <chrono>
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
 bool Clear(FVector A,FVector B,double R){++Queries;return Blocks.Empty(A,B,R);}
 bool FloorHit(FVector P,double& Z){++Queries;Z=Nav.OnFloor(P).Z;return true;}
 bool Crowded(FVector)const{return false;}
 bool Obscures(FVector,double)const{return false;}
 FVector Avoid(FVector,FVector)const{return {};}
 void Refresh(){}
 void Probe(FVector,double,double,double){}
 double Toe(int,FVector P){++Queries;return Nav.OnFloor(P).Z;}
};
struct Stats{
 long long Frames=0,Shown=0,Placed=0,Sent=0,InView=0,Foot=0,Far=0,Near=0,Close=0,Lost=0,Armed=0,Jam=0,Blocked=0,Missed=0;
 int LastPeak=0,MaxQueries=0,Teleports=0,Stayed=0,Tot=0;
 double Error=0,Delta=0,Peak=0;
 void Log(const std::string& Label)const{
  double Den=std::max<long long>(1,Frames);
  std::cout<<Label<<" n "<<Tot<<" ticks "<<Frames<<" placing "<<100*Placed/Den<<"% shown "<<100*Shown/Den<<"% field "<<100*InView/Den<<"% jams "<<100*Jam/Den<<"% rear "<<100*Far/Den<<"% near "<<100*Near/Den<<"% close "<<100*Close/Den<<"% resets "<<Teleports<<" missed starts "<<Missed<<" settle "<<Stayed<<" peak "<<Peak<<" queries "<<Sent/Den<<" max "<<MaxQueries<<" foot mean "<<Error/std::max<long long>(1,Foot)<<" max "<<Delta<<" swept errors "<<Blocked<<std::endl;
 }
 void Frame(FCourse& D,const FSense& X,TGround<World>& W,bool Prior,FVector Prev){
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
  assert((p-Destination).Size()<=64.);
 }
 FVector At(double Dist)const{
  double r=std::clamp(Dist*.0625,0.,Length*.0625);
  size_t i=size_t(r);if(i+1>=P.size())return P.back();
  return P[i]+(P[i+1]-P[i])*(r-i);
 }
 void Run(Stats& S,int Id,int rate,const FFluxNav& N,const Obstructions& Blocks,bool Fast)const{
  FCourse D;FSense X;X.Dt=1./rate;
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
   TGround<World> W(N,Id,Blocks);
   auto P=D.Feet;auto Prior=D.Placed;
   D.Tick(W,X,Id);
   S.Frame(D,X,W,Prior,P);
   Dist=st;
   if(End){
    Rest+=X.Dt;
    if(Rest>4.)break;
   }
  }
  S.Teleports+=D.Recoveries;
  S.Stayed+=(D.Placed&&D.Speed<22&&D.Pose.Settle>.8);
 }
};
}
// FIELD TESTS
int main(int argc,char**argv){
 using namespace PetNative;
 std::cout<<std::fixed<<std::setprecision(3);
 int count=argc>1?std::atoi(argv[1]):162,base=757;
 Stats stats[5];
 InclineFixture();
 std::set<int> Used;
 auto start=std::chrono::steady_clock::now();
 std::ofstream Table("Routes.csv");
 Table<<"wave,district,species,route,ticks,shown,recoveries,jam,settled,blocked,mean_proxy_queries,peak_queries\n";
 for(int s=1;s<=count;++s){
  FYard yard(nullptr,int(uint32(base)+7919u*s),Biome(base,s),false,false,false,false,false,false,false,s);
  Used.insert(yard.District);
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
  if(s==1){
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
  for(int Id=1;Id<=5;++Id){
   for(int Run=0;Run<2;++Run){
    auto& now=stats[Id-1];auto prev=now;now.LastPeak=0;
    if(!Run)road.Run(now,Id,60,nav,W,false);
    else back.Run(now,Id,(s%3==0?20:s%3==1?60:120),nav,W,true);
    Table<<s<<","<<yard.District<<","<<Id<<","<<Run<<","<<now.Frames-prev.Frames<<","<<now.Shown-prev.Shown<<","
       <<now.Teleports-prev.Teleports<<","<<now.Jam-prev.Jam<<","<<now.Stayed-prev.Stayed<<","<<now.Blocked-prev.Blocked<<","
       <<double(now.Sent-prev.Sent)/(now.Frames-prev.Frames)<<","<<now.LastPeak<<"\n";
   }
  }
 }
 assert(Used.size()==std::min(162,count));
 for(const auto& v:stats){
  assert(v.Missed==0&&v.Blocked==0&&v.MaxQueries<36);
  if(count>=162){assert(v.Teleports<v.Tot*.08&&v.Placed>v.Frames*.98&&v.Stayed>v.Tot*.95);}
 }
 auto End=std::chrono::steady_clock::now();
 for(int i=1;i<=5;++i)stats[i-1].Log("Id "+std::to_string(i));
 std::cout<<"Distinct "<<Used.size()<<", wall "<<std::chrono::duration<double>(End-start).count()<<"s"<<std::endl;
}
