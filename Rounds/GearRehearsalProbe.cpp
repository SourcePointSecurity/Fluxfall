// cl /std:c++17 /EHsc /I Source\Flux Rounds\GearRehearsalProbe.cpp
#include "GearRehearsal.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <climits>
#include <initializer_list>
namespace Plan=GearRehearsal;
static int Count=0;
static void Check(bool OK,int Line){++Count;if(!OK){std::printf("FAIL line %d\n",Line);std::exit(1);}}
#define VERIFY(N) Check((N),__LINE__)
int main(){
 for(int N=-2;N<Plan::Count+2;++N){
  for(int K=-2;K<=Plan::Count+2;++K)VERIFY(Plan::ValidRange(N,K)==(N>=0&&K>=1&&K+N<=Plan::Count));
  VERIFY(!Plan::ValidRange(N,INT_MIN)&&!Plan::ValidRange(N,INT_MAX));
  if(!Plan::Valid(N))continue;
  const int Model=Plan::Gun(N,Plan::Models*3,[](int I){return I/3;});
  VERIFY(Model==(Plan::Edge(N)?-1:N*3));
  if(Plan::Edge(N)){
   const int Blade=Plan::Example(N);
   VERIFY(EdgeLaw::Valid(Blade)&&EdgeLaw::Family(Blade)==Plan::Family(N));
   const auto S=EdgeLaw::Sheet(Blade,50,0,1,EdgeLaw::Ranks[EdgeLaw::LastRank-1],0);
   const auto M=Plan::Mark(N,0);
   VERIFY(S.Seconds*(2+1.28f)+.25f<Plan::Length);
   VERIFY(std::hypot(M.X,60.f)<S.Reach);
  }
  for(int Slot=0;Slot<3;++Slot){
   const auto M=Plan::Mark(N,Slot);
   VERIFY(M.X>130&&M.X<1320&&std::abs(M.Y)<300);
  }
 }
 for(int Hz:{24,30,36,60,120}){
  float Clock=0;
  const float Dt=1.f/Hz;
  while(Clock<.32f)Clock+=Dt;
  for(int N=0;N<Plan::Count;++N){
   int Captures=0,Pulls=0,Confirmations=0;
   while(int((Clock-.32f)/Plan::Period)==N){
    const float T=Clock-(.32f+Plan::Period*N)-Plan::Lead;
    if(T*Plan::Rate>=Captures&&Captures<Plan::Frames)++Captures;
    if(T>=Plan::Length+.105f){VERIFY(Captures==Plan::Frames);++Confirmations;}
    const bool Press=Plan::Pull(N,T,.131f);
    if(Press)++Pulls;
    if(T<0||T>=3.34f)VERIFY(!Press&&!Plan::Sight(N,T));
    if(Plan::Edge(N))VERIFY(!Press&&!Plan::Sight(N,T));
    VERIFY(Plan::Target(N,T)>=0&&Plan::Target(N,T)<3);
    Clock+=Dt;
   }
   VERIFY((Pulls>0)==!Plan::Edge(N));
   VERIFY(Captures==Plan::Frames&&Confirmations>0);
  }
 }
 std::printf("GearRehearsal PASS %d checks. %d clips at 24, 30, 36, 60 and 120 Hz.\n",Count,Plan::Count);
}
