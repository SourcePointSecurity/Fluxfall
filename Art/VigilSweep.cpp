#include "VigilRules.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <climits>
#include <cmath>
using namespace ZenithRun;
static void verify(bool ok,int at){if(!ok){std::printf("Failure at %d\n",at);std::exit(1);}}
#define REQUIRE(x) verify(bool(x),__LINE__)
struct Visit{
 int Hall=0,Threat=0,Aid=0,Cleared=0,Counters=0,Seals=0,Lost=0;
 int Paid=0,Wins=0,Best=0,Peak=0,Crowns=0;
 bool operator==(const Visit&)const=default;
};
int main(){
 long long rooms=0,runs=0,attempts=0,flips=0,damage=0,tricks=0;
 for(int Seed=0;Seed<128;++Seed)for(int H=1;H<=200;++H){
  int Mask=0;
  for(int I=0;I<3;++I){
   int K=Role(Seed,H,I);
   Mask|=1<<K;REQUIRE(Valid(K)&&Type(K)>0);
   if(I==0||H%3)REQUIRE(Role(Seed,H+1,I)!=K);
   ++flips;
  }
  REQUIRE(Mask==7);REQUIRE(Role(Seed,H,3)<0);
  REQUIRE(Role(Seed,H,2)!=Role(Seed,H+1,0));
 }
 for(int L:{1,4,8,12,13,16,301,1919,INT_MAX-3}){
  int First=L-Room(L);
  if(First>INT_MAX-3)continue;
  for(int T:{1,2})for(int A:{0,1,2})for(int S=0;S<8;++S)for(int K=0;K<16;++K)for(int Loss=0;Loss<16;++Loss){
   Visit V;
   if(T==2&&Hall(First)<4&&Hall(First)>1){V.Wins=1;V.Paid=Hall(First)-1;}
   if(T==2&&First==1){REQUIRE(!Begin(V,First,true,T,A));continue;}
   REQUIRE(!Begin(V,First,false,T,A));REQUIRE(!Begin(V,First+1,true,T,A));
   REQUIRE(Begin(V,First,true,T,A));REQUIRE(!Begin(V,First,true,T,A));
   int Model=0,Before=V.Wins;
   for(int I=0;I<4;I++){
    const int W=First+I;
    const bool Stamp=I<3?bool(S&(1<<I)):S==7,Countered=bool(K&(1<<I)),Fail=bool(Loss&(1<<I));
    REQUIRE(Live(V,W));Visit Bad=V;Bad.Cleared|=1<<I;Repair(Bad,W,true);REQUIRE(!Live(Bad,W));
    REQUIRE(Bank(V,W,Stamp,Countered,false,I==3)==-1);
    REQUIRE(Bank(V,W,Stamp,Countered,true,I!=3)==-1);
    if(Fail){Fall(V,W);Fall(V,W);}
    Visit Reloaded=V;Repair(Reloaded,W,true);REQUIRE(V==Reloaded);
    Model+=100+50*(T-1)+25*int(!Fail)+50*int(Countered)+25*int(Stamp);
    const auto Result=Bank(V,W,Stamp,Countered,true,I==3);
    REQUIRE(Result==Model);
    REQUIRE(Bank(V,W,true,true,true,I==3)==-1);++rooms;
    if(I>=1)REQUIRE(Bank(V,W-1,true,true,true,false)==-1);
   }
   REQUIRE(V.Wins==Before+1);REQUIRE(V.Paid==Hall(First));
   REQUIRE(V.Crowns==int(Model==1000));
   REQUIRE((T==1?V.Best:V.Peak)==Model);
   Repair(V,First+3,true);REQUIRE(!Begin(V,First,true,T,A));
   REQUIRE(!Live(V,First+3));++runs;
  }
 }
 for(int Hz=15;Hz<=300;Hz++)for(int T=1;T<3;++T)for(int K=0;K<3;++K){
  FPlate P;P.Start(T);
  const float Dt=1.f/Hz;
  int Rings=0;
  for(int I=0;I<Hz*18;++I){
   const bool Sight=I>=3*Hz;
   if(P.Step(Dt,T,Sight)){++Rings;REQUIRE(I>=Hz*7);}
   ++attempts;
  }
  REQUIRE(Rings==2);
  REQUIRE(!P.Strike(false));REQUIRE(P.Scale(T)>.60f&&P.Scale(T)<1);
  REQUIRE(P.Strike(Counter(K,K==1,999.f,K==2)));REQUIRE(!P.Strike(true));
  REQUIRE(P.Scale(T)>1.40f);
  int Open=0;
  for(int I=0;I<Hz*20;++I){
   Open+=int(P.Remain>0);
   REQUIRE(!P.Step(Dt,T,true));++attempts;
  }
  REQUIRE(P.Scale(T)==1.f);REQUIRE(std::abs(float(Open)/Hz-3.6f)<Dt*1.1f);++damage;
 }
 for(int LV=1;LV<=1010;++LV){
  int Last=0;
  for(int ScoreValue=400;ScoreValue<=1000;++ScoreValue){
   int Grade=MinGrade(LV,ScoreValue);REQUIRE(Grade>=Last);REQUIRE(Grade<=11&&Grade>=3);
   if(LV<700)REQUIRE(Grade<=9);
   Last=Grade;++tricks;
  }
 }
 std::printf("Vigil PASS runs=%lld rooms=%lld rolechanges=%lld attackframes=%lld guardtests=%lld rewardscales=%lld\n",
   runs,rooms,flips,attempts,damage,tricks);
}