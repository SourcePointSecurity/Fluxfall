// Run with MSVC /std:c++17 /O2 /W4 /WX /I Source\Flux
#include "BenchTiming.h"
#include <array>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <set>
#include <string>
using namespace BenchRules;
static unsigned Tests=0;
static void Require(bool Good,const char* Label){
 ++Tests;
 if(!Good){std::printf("FAIL %s (check %u)\n",Label,Tests);std::exit(1);}
}

// Exhaustively compute the largest uncoupled pellet power x firing speed.
// For a fixed cost and power only the fastest cadence can win. Clamp once,
// after all penalties and gains, exactly like BenchRules::FStats.
static void Ceiling(int Count,int Budget){
 constexpr int Half=250,Bounds=Half*2+1;
 struct FCandidate { int Rate=-999; FitCode Code=0; };
 using SetByPoints=std::array<std::array<FCandidate,Bounds>,Cap+1>;
 SetByPoints Picks{};
 Picks[0][Half]={0,0};
 for(int S=0;S<Count;++S){
  auto Updated=Picks;
  for(int Cost=0;Cost<Budget;++Cost)for(int D=0;D<Bounds;++D){
   const auto& Last=Picks[Cost][D];if(Last.Rate==-999)continue;
   for(int I=1;I<=Items;++I){
    const auto& Part=Guide[S][I-1];const int Paid=Cost+Part.Cost;
    if(Paid>Budget)continue;
    FStats M{};M.Add(Part,Tiers);
    const int Next=D+M.Points[Power],R=Last.Rate+M.Points[Cycle];
    Require(Next>=0&&Next<Bounds,"forecast remains inside exact DP state");
    auto& Entry=Updated[Paid][Next];
    if(Entry.Rate<R)Entry={R,Set(Last.Code,S,I)};
   }
  }
  Picks=Updated;
 }
 float Peak=0;FitCode Best=0;int Pellet=0,Haste=0;
 for(const auto& Row:Picks)for(int D=0;D<Bounds;++D){
  const auto& Entry=Row[D];if(Entry.Rate==-999)continue;
  FStats M{};
  for(int S=0;S<Count;++S)if(int I=Read(Entry.Code,S))M.Add(Guide[S][I-1],Tiers);
  Require(M.Points[Power]==D-Half&&M.Points[Cycle]==Entry.Rate,"certificate");
  const auto Rate=M.Damage()/M.Interval();
  if(Rate>Peak){Peak=Rate;Pellet=M.Points[Power];Haste=M.Points[Cycle];Best=Entry.Code;}
 }
 Require(Peak<=1.55f*1.52f+.0001f&&Spend(Best)<=Budget,"power x cadence bound");
 std::printf("%2d sockets, %2d points, all Astral, peak power x cadence %.4f (%+d%% / %+d%%), picks ",Count,Budget,Peak,Pellet,Haste);
 for(int S=0;S<Count;++S)std::printf("%d",Read(Best,S));std::puts("");
}
int main(){
 unsigned Effects=0;std::set<int> Targets;std::set<std::string> Names;
 for(int S=0;S<Sockets;++S){
  for(int I=1;I<=Items;++I){
   if(Collectible(S,I)){
    const int K=Key(S,I);
    Require(TargetSlot(K)==S&&K%Items+1==I&&Targets.insert(K).second,"unique saved quest pin");
   }
   if(S>=Functional)continue;
   const auto& Part=Guide[S][I-1];
   Require(Part.Name[0]&&Part.Gain!=Part.Lose&&Part.Cost>=1&&Part.Cost<=3&&Part.Drawback>0,"real choice");
   if(S>=Legacy)Require(Names.insert(Part.Name).second,"unique field name");
   Require(GradeBonus(Part,1)==Part.Bonus&&GradeBonus(Part,6)>Part.Bonus,"rank progression");
   for(int Level=1;Level<=30;++Level)if(Level>=Unlock(I))Require(GradeCap(Level)>=GradeFloor(I),"rank gate vs rarity");
   Effects|=1u<<Part.Effect;
  }
 }
 Require(Effects==(1u<<Events)-1&&Targets.size()==Inventory+Items,"all events used");
 Require(!Shape(-1)&&!Shape(INT64_MAX)&&!Shape(Extension)&&!Shape(Extension+Places.At[Sockets])&&
  !Shape(Extension+Places.At[Tint])&&Shape(Extension+Places.At[Sockets]-1)&&!Shape(0x9000),"noncanonical values rejected");
 for(int Cost=0;Cost<20;++Cost)for(int Mark=1;Mark<=40;++Mark){
  const int Budget=Capacity(Mark,Cost),Next=NextMark(Mark,Cost);
  Require(Budget>=2&&Budget<=12&&Budget>=Capacity(Mark-1,Cost),"unlocks monotonic");
  Require((Mark>=18)==(Budget==12)&&(Mark>=12)==(Budget>=11),"mastery boundaries");
  Require(!Next?Budget==12:Next>Mark&&Capacity(Next,Cost)==Budget+1&&Capacity(Next-1,Cost)==Budget,"next mastery label");
 }
 for(int N=0;N<180000;++N){
  int Digits[Sockets]{};int Cost=0;
  FitCode C=0,Original=0;
  for(int I=0;I<OldSlots;++I){
   int S=OldSocket(I);int Item=Noise(541,N,I)%9;
   Digits[S]=Item;
   Original|=FitCode(Item)<<(4*I);
   C=Set(C,S,Item);Cost+=Price(S,Item);
  }
  Require(Shape(Original)&&Original==C,"legacy integer unchanged");
  for(int I=0;I<Functional-Legacy;++I){
   const int S=Legacy+(I+N)%(Functional-Legacy);
   C=Set(C,S,Digits[S]=Noise(231,N,I)%9);Cost+=Price(S,Digits[S]);
  }
  Require(Shape(C)&&Spend(C)==Cost,"extension pricing");
  FitCode Reversed=0;
  for(int S=Sockets-1;S>=0;--S){
   Require(Read(C,S)==Digits[S],"mixed digits");
   Reversed=Set(Reversed,S,Digits[S]);
  }
  Require(Reversed==C,"unique canonical encoding");
  for(int S=Legacy;S<Functional;++S)C=Set(C,S,0);
  Require(C==Original,"reversible migration");
 }
 using namespace BenchTiming;
 FClock Clock{};
 constexpr unsigned All=(1u<<Events)-1;
 Clock.Tick(1.f,false,false);
 Require((Clock.Release(All,1.f,.2f,false,false)&Motion)==Flag(SideSight),"no free landing on first tick");
 Clock.Tick(1.1f,true,true);Clock.Tick(1.2f,false,false);
 unsigned Released=Clock.Release(All,1.2f,.55f,false,false);
 Require((Released&Motion)==(Flag(RollShot)|Flag(Grounded)|Flag(Measured)),"timing windows");
 Require((Clock.Release(All,1.25f,.31f,false,true)&Motion)==(Flag(RollShot)|Flag(AirTime)),"single flight state");
 Clock.Tick(5.f,false,false);
 Require((Clock.Release(All,5,.4f,false,false)&Motion)==0&&Impact(Released,0,5,100.f,false,false)==PowerLimit,"delayed release keeps bonuses");
 Require(!Clock.Reload(All,5,7,3)&&Clock.Reload(All,5,7,4)&&!Clock.Reload(All,10.9f,7,6)&&Clock.Reload(All,11,1,1),"reload threshold and cooldown");
 Clock.Tick(.1f,false,false);
 Require(!Clock.ShieldUntil&&!Clock.RollUntil&&!Clock.LandUntil,"zone clock reset");
 Require(Impact(Flag(FirstRound),0,1,0,false,false)==9&&Impact(Flag(FirstRound),0,10,0,false,false)==0,"single and multi round opener");
 Require(Impact(Flag(Measured),0,1,1200,false,false)==0&&Impact(Flag(Measured),0,1,1201,false,false)==9,"distance cutoff");
 Require(Impact(Flag(Overwatch),0,1,0,false,false)==0&&Impact(Flag(Overwatch),0,1,0,true,false)==12,"telegraph");
 Require(Impact(Flag(Predator),0,1,0,false,false)==0&&Impact(Flag(Predator),0,1,0,false,true)==11,"mark");
 Require(Impact(Flag(SideSight),0,1,900,false,false)==0&&Impact(Flag(SideSight),0,1,899,false,false)==9,"hip fire");
 Require(!Discharge(All,true,false,1)&&!Discharge(All,false,true,1)&&!Discharge(All,true,true,0)&&Discharge(All,true,true,1),"arc release");
 Ceiling(Legacy,10);Ceiling(Functional,10);Ceiling(Functional,11);Ceiling(Functional,12);
 std::printf("PASS %u checks, %u targets, %d events, %zu new parts\n",Tests,unsigned(Targets.size()),int(Events),Names.size());
}
