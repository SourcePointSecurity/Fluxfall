#include "GlassGarden.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
using namespace GlassGarden;
static void check(bool ok,int line){if(!ok){printf("FAIL %d\n",line);std::exit(1);}}
#define NEED(x) check(x,__LINE__)
int main(){
 long long frames=0,events=0,interrupted=0,pods=0;
 float worst=0;
 for(int hz:{20,24,30,45,60,72,90,120,144,165,240,360}){
  const float dt=1.f/hz;
  for(int focus=0;focus<2;++focus)for(int rank=0;rank<3;++rank)for(int count=2;count<=4;++count){
   const float full=1.16f*(focus?.63f:1.f)*(1.f-.12f*rank);
   FShutter hold;hold.Begin(count,8.5f);
   int shots=0;
   for(int i=1;i<10*hz;++i){
    FFlash f=hold.Step(dt,full,true,true,true);++frames;
    if(f.Strength>0){
     ++shots;
     float error=std::abs(dt*i-(shots*full+(shots-1)*Cool));
     worst=error>worst?error:worst;
     NEED(f.Strength==1.f&&error<dt+.00002f);
    }
   }
   NEED(shots==count&&!hold.Alive());
   for(int tap=0;tap<hz*2;tap++){
    FShutter trigger;trigger.Begin(count,8.5f);
    for(int j=0;j<tap;++j){NEED(trigger.Step(dt,full,false,true,true).Strength==0);++frames;}
    auto soft=trigger;
    const float u=dt*tap/full;
    auto emit=soft.Step(dt,full,false,false,true);
    NEED(!soft.Held&&soft.Shots==count-int(emit.Strength>0));
    if(u<Trigger-.0001f)NEED(emit.Strength==0);
    if(u>Trigger+.0001f)NEED(std::abs(emit.Strength-DamageScale(u))<.0001f);
    if(emit.Strength>0)++events;
    for(int j=0;j<10;++j){NEED(soft.Step(dt,full,false,false,true).Strength==0);++frames;}
    auto prev=trigger;
    NEED(trigger.Step(0,full,false,false,false).Strength==0&&prev.Held==trigger.Held);
    NEED(trigger.Step(dt,full,false,false,false).Strength==0);
    NEED(trigger.Step(dt,full,false,false,true).Strength==0&&trigger.Shots==count);
    ++interrupted;
   }
  }
 }
 for(int n:{1,2,3,4,5})for(int i=0;i<n;i++){
  NEED(Spread(n,i)==-Spread(n,n-1-i));
  NEED(Opening(i,n)>=Arm&&Opening(i,n)<.31f);
 }
 for(int ward=0;ward<2;++ward)for(int len=10;len<=800;len+=10){
  double r=Canopy(ward!=0);
  for(int x=-200;x<1000;x+=4)for(int y=0;y<220;y+=4){
   int k=x<0?0:x>len?len:x;
   bool hit=(x-k)*(x-k)+y*y<=r*r;
   double v=Cross(x,y*y,len,r,false);++pods;
   NEED(hit==(v>=0));
   if(hit){
    NEED(v<=len&&std::abs((v-x)*(v-x)+y*y)<=r*r+.001);
    NEED((Cross(x,y*y,len,r,true)>=0)==(v+.005<len));
   }
  }
 }
 printf("PASS %lld charge frames, %lld deliberate release beams, %lld cancelled, worst quantization %.5fs, %lld cover clips\n",frames,events,interrupted,worst,pods);
}