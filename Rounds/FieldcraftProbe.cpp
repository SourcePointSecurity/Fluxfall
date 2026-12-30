#include "FieldcraftCore.h"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <limits>
namespace S=FluxFieldcraft;
static int Checks=0;
static void Assert(bool Result,int Line){
 ++Checks;
 if(!Result){std::fprintf(stderr,"Fieldcraft fail at line %d\n",Line);std::exit(1);}
}
#define TRY(x) Assert((x),__LINE__)
int main(){
 using namespace FluxFieldcraft;
 int Routes=0,Clocks=0,Marks=0,Forms=0;
 for(int CodeId=-3;CodeId<=139;++CodeId){
  const bool ValidCode=CodeId==0||(CodeId>=1&&CodeId<128&&CodeId%4);
  TRY(Shape(CodeId)==ValidCode);
  if(!ValidCode||CodeId==0)continue;
  TRY(Code(PageOf(CodeId),BitsOf(CodeId))==CodeId);
  for(int XP=-1;XP<=Cap+1;++XP){
   const int R=Tier(XP);
   TRY(Reachable(CodeId,XP)==(BitsOf(CodeId)<1<<R));
   if(!Reachable(CodeId,XP))continue;
   ++Routes;
   for(int N=0;N<10;++N){
    const int B=Change(BitsOf(CodeId),N,XP);
    TRY(Reachable(Code(PageOf(CodeId),B),XP));
    if(N/2>=R)TRY(B==BitsOf(CodeId));
    else TRY(Pick(B,N/2)==(N&1));
   }
  }
 }
 for(int I=0;I<Schools;++I)for(int L=1;L<=Depth;++L)for(int B=0;B<=Mask(L);++B){
  const FPattern Test{I,B,L};
  ++Forms;
  TRY(Test.ValidRoute()&&Test.Count()==1+int(L>2)+int(L>4));
  TRY(!Test.Hits(Test.Count(),0,0,880));
  TRY(Test.Hits(0,0,0,880));
  for(int K=0;K<Test.Count();++K){
   int Points=0;
   for(int A=-16;A<=16;++A)for(int C=-16;C<=16;++C){
    const auto X=A*80.f,Y=C*80.f;
    const bool Hit=Test.Hits(K,X,Y,880);
    Points+=Hit;
    if(std::abs(X)>1000&&std::abs(Y)>1000)TRY(!Hit);
   }
   TRY(Points>9&&Points<560);
   TRY(Test.Slots(K)>0&&Test.Slots(K)<=3&&Test.Ratio(K)>0&&Test.Ratio(K)<=1);
  }
 }
 for(const int FPS:{15,20,24,30,36,48,60,90,120,144,165,240})
 for(const float Seconds:{.36f,.49f,.67f,.83f,1.11f,1.57f,1.84f,2.55f,3.1f,4.75f})
 for(int Assist:{0,1})for(int Target=0;Target<=100;++Target){
  ++Clocks;
  FClock C;
  TRY(C.Begin(Seconds,Assist!=0));
  TRY(!C.Input(.1f,true,true));
  TRY(!C.Input(.2f,true,false));
  TRY(!C.Input(.2f,false,false));
  const float Time=std::clamp(float(std::round(Target*.01f*Seconds*FPS)/(Seconds*FPS)),0.f,1.f);
  TRY(C.Input(Time,true,true));
  const int Score=C.Band.Score(Time);
  TRY((Score>0)==(C.Stage==Tuned));
  TRY(!C.Input(.55f,true,true)&&C.Score==Score);
  TRY(C.Finish(true)==(Score!=0));
  TRY(!C.Finish(true));
  TRY(!C.Use(0)&&!C.Use(C.Serial+1));
  if(!Score)continue;
  ++Marks;
  TRY(!C.Begin(Seconds,false));
  C.Tick(0);
  TRY(C.Life==float(Longest));
  FClock Expire=C;Expire.Tick(Longest+.1f);TRY(!Expire.Use(Expire.Serial));
  TRY(C.Use(C.Serial)==Score&&!C.Use(C.Serial)&&!C.Begin(Seconds,true));
  C.Tick(RestTime+.02f);
  TRY(C.Begin(Seconds,true));
  TRY(!C.Input(.1f,false,false)&&C.Input(.5f,true,true)&&!C.Finish(false));
  TRY(!C.Use(C.Serial));
 }
 FClock Broken;
 TRY(!Broken.Begin(std::numeric_limits<float>::quiet_NaN(),false));
 Broken.Serial=~0u;
 TRY(Broken.Begin(.8f,false));
 Broken.Input(.1f,false,false);Broken.Input(.54f,true,true);TRY(Broken.Finish(true)&&Broken.Serial==1);
 TRY(!Reachable(-1,72)&&!Reachable(128,72)&&Gain(71,2)==72&&Gain(-1,3)==0&&Gain(72,-30)==72);
 std::printf("Fieldcraft PASS checks=%d routes=%d builds=%d clocks=%d timed=%d\n",Checks,Routes,Forms,Clocks,Marks);
}
