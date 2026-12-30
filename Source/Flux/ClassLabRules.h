#pragma once
#include "CrewRules.h"
#include "VocationRules.h"
#include <cmath>

// The class lab uses a third, isolated scorecard. Neither its training
// impacts nor its timed samples ever enter a normal A/B range result.
namespace FluxClassLab
{
 constexpr int Focus=0,Close=1,Cluster=2,Flanks=3,Line=4,Layouts=5;
 constexpr int Sources=2,Seats=2,Rows=5,MaxTargets=5;
 constexpr int Custom=FluxClasses::Cols;
 constexpr double Duration=15.;
 constexpr int Cycle(int V,int Step,int Count){return (V+Count+Step%Count)%Count;}
 constexpr int Count(int Layout){return Layout==Focus?1:Layout==Close||Layout==Line?3:5;}
 constexpr bool OnDeck(int Layout){return Layout>=0&&Layout<Layouts;}
 constexpr const char* Title(int Layout){
  return Layout==Focus?"Focus":Layout==Close?"Counter drill":Layout==Cluster?"Cluster":
   Layout==Flanks?"Crossing flanks":"Piercing line";
 }
 constexpr const char* Tip(int Layout){
  return Layout==Focus?"One distant plate. Test a mark, a duel or aimed shots.":
   Layout==Close?"Practice hits every 3s trigger guards without costing HP.":
   Layout==Cluster?"Five close plates. Try fields, chains or area damage.":
   Layout==Flanks?"Moving targets. Track a pair or sweep them all.":
   "Three aligned plates. Try penetration or a lane of flame.";
 }
 struct FLocation{double X,Y;};
 inline FLocation Place(int Layout,int N,double T){
  // Metres on screen are horizontal distances. Plate origins are in cm.
  if(Layout==Focus)return {2200.,0.};
  const double Sign=N%2?-1.:1.;
  if(Layout==Close)return N?FLocation{224.,Sign*158.}:FLocation{200.,0.};
  if(Layout==Line)return {610.+N*452.,0.};
  if(Layout==Flanks){
   if(!N)return {1310.,std::sin(T*1.4)*235.};
   const bool Back=N>2;
   const double Phase=T*(Back?1.29:1.08)+(Back?1.67:0.);
   return {(Back?1670.:852.)+std::sin(Phase)*95.,Sign*((Back?257.:195.)+std::cos(Phase)*(Back?90.:113.))};
  }
  return N?FLocation{N>2?425.:436.,Sign*(N>2?297.:144.)}:FLocation{328.,0.};
 }
 struct FCard
 {
  int Role=FluxClasses::Gunner,Hero=0,Branch=0,Layout=Cluster;
  FluxClasses::Code Manual[FluxClasses::Count]{};
  int Pins[FluxClasses::Count]{};
  constexpr bool Valid()const{
   return FluxClasses::Valid(Role)&&Crew::Valid(Hero)&&Branch>=0&&Branch<=Custom&&OnDeck(Layout);
  }
  constexpr void Pick(int Row,int Step){
   if(!Valid())return;
   if(Row==1)Hero=Cycle(Hero,Step,Crew::Count);
   if(Row==2)Role=Cycle(Role,Step,FluxClasses::Count);
   if(Row==3)Branch=Cycle(Branch,Step,Custom+1);
   if(Row==4)Layout=Cycle(Layout,Step,Layouts);
  }
  constexpr FluxClasses::Code Build(int Budget)const{
   return !Valid()?0:Branch==Custom?FluxClasses::Trim(Manual[Role],Budget):FluxClasses::Plan(Branch,Budget);
  }
  constexpr int Focus(int Budget)const{
   return Valid()?FluxClasses::CleanFocus(Build(Budget),Pins[Role]):0;
  }
 };
 struct FDesk
 {
  int Seat=0,Cursor=2;
  int Kit[Seats]={0,1};
  FCard Cards[Seats*Sources]{};
  constexpr int Index()const{return Seat*Sources+Kit[Seat];}
  constexpr bool Loan()const{return Kit[Seat]==0;}
  constexpr FCard& Current(){return Cards[Index()];}
  constexpr const FCard& Current()const{return Cards[Index()];}
  constexpr void Switch(){Seat=1-Seat;}
  constexpr void Pick(int Row,int Step){
   if(!Row)Kit[Seat]=Cycle(Kit[Seat],Step,Sources);
   else Current().Pick(Row,Step);
  }
 };
 struct FFeedback
 {
  int Procs=0,Links=0,Apex=0,Breaks=0,Impacts=0,Last=-1;
  double LastTime=-99.;
  constexpr void Award(unsigned Mask,double Time){
   for(int N=3;N<FluxClasses::Nodes;++N){
    if(!(Mask&(1u<<N))||N/3==2)continue;
    Last=N;LastTime=Time;++Procs;
    if(N/3==3)++Links;
    if(N/3==5)++Apex;
   }
  }
 };
 struct FRun
 {
  FFeedback Feedback{};
  double Damage[MaxTargets]{},Unlock[MaxTargets]{};
  double Threshold=100.,Next=1.5;
  bool Dispatching=false;
  bool Hit(int Target,double Amount,double Time){
   if(Dispatching||Target<0||Target>=MaxTargets||!(Amount>0)||!std::isfinite(Amount)||
      !(Time>=Unlock[Target]&&Time<Duration))return false;
   Damage[Target]+=Amount;
   if(Damage[Target]<Threshold)return false;
   Damage[Target]=0;
   Unlock[Target]=Time+1.;
   ++Feedback.Breaks;
   return true;
  }
  constexpr bool Counter(int Layout,double Time){
   if(Dispatching||Layout!=Close||!(Time>=Next&&Time<Duration))return false;
   Next+=3.;++Feedback.Impacts;return true;
  }
 };
 static_assert(FDesk{}.Index()==0&&FCard{}.Valid());
}
