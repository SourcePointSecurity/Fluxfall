// Standalone gameplay budget audit. Compile C++20 with Source/Flux on the include path.
#include "AetherBudget.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <limits>
#include <array>
#include <algorithm>
#include <cstdint>

using namespace AetherFX;
namespace {
struct FCloud {float Life;int Cost;};
struct Audit
{
 int Frames=0,Requests=0,Spawned=0,Discarded=0,MaxStarts=0,MaxBusy=0,MaxLive=0,PriorityStarts=0;
 uint32_t Set=0;
 void Wave(int hz,int loss,int count)
 {
  FBudget b;
  std::array<FCloud,MaxSlots> clouds{};
  int n=0,total=0;
  uint32_t seq=37u+unsigned(hz*loss+count);
  for(int i=0;i<hz*120;++i)
  {
   ++Frames;
   float dt=1.f/hz;
   if(i%181==0 && loss)dt=loss==1?.18f:.55f;
   b.Next(dt);
   for(int j=n-1;j>=0;--j)if((clouds[j].Life-=dt)<=0)
   {
    total-=clouds[j].Cost;
    --n;clouds[j]=clouds[n];
   }
   int slots=0;
   for(int j=0;j<count;++j)
   {
    seq=1664525u*seq+1013904223u;
    const ECue c=ECue((seq>>15)%Count);
    ++Requests;
    if(!b.Allow(c,n,total)){++Discarded;continue;}
    assert(slots<4&&total<=TotalParticles-Price(c)&&n<MaxSlots);
    if(!Priority(c))assert(n<MaxSlots-2&&total<=TotalParticles-44-Price(c)&&slots<3);
    if(Ordinary(c))assert(n<7&&total<89&&slots<2);
    b.Spend(c);
    assert(b.Reserve>=0.f&&b.Reserve<=96.f);
    ++slots;
    assert(b.Starts==slots&&!b.Allow(c,n,total));
    ++Spawned; if(Priority(c))++PriorityStarts;
    Set|=uint32_t(1)<<unsigned(c);
    const float span=loss==2?1.45f:.07f+((seq>>11)%928)*.001f;
    clouds[n++]={span,Price(c)};
    total+=Price(c);
    MaxStarts=std::max(slots,MaxStarts);
    MaxBusy=std::max(n,MaxBusy);
    MaxLive=std::max(total,MaxLive);
   }
  }
 }
};
}
int main()
{
 FBudget b;
 assert(Price(ECue(255))==0&&!b.Allow(ECue(255),0,0));
 assert(!b.Allow(ECue::Total,0,0));
 assert(!b.Allow(ECue::Ice,-1,0)&&!b.Allow(ECue::Ice,1,-2));
 assert(!Visible(1,1)&&Visible(175.*175.,1)&&Visible(6600.*6600.,1));
 assert(!Visible(7000.*7000.,1)&&!Visible(500.*500.,-.01));
 assert(!Visible(std::numeric_limits<double>::quiet_NaN(),1));
 assert(b.Allow(ECue::Skip,0,0));
 b.Spend(ECue::Skip); b.Next(.111f);assert(!b.Allow(ECue::Skip,0,0));
 b.Next(.002f);assert(b.Allow(ECue::Skip,0,0));
 b.Reserve=0.f;assert(!b.Allow(ECue::Skip,0,0)&&b.Allow(ECue::Anvil,12,180));
 b.Next(std::numeric_limits<float>::quiet_NaN());assert(b.Reserve==0.f);
 Audit a;
 for(int hz:{24,30,45,60,90,120,144,165,240,360})
  for(int loss:{0,1,2})for(int count:{1,5,21,45})a.Wave(hz,loss,count);
 assert(a.Set==(1u<<Count)-1u&&a.Spawned+a.Discarded==a.Requests);
 assert(a.MaxStarts==4&&a.MaxLive<=TotalParticles&&a.MaxBusy<=MaxSlots);
 std::printf("Aether PASS frames=%d requests=%d admitted=%d highPriority=%d capped=%d peak=%d systems / %d particles / %d starts\n",
 a.Frames,a.Requests,a.Spawned,a.PriorityStarts,a.Discarded,a.MaxBusy,a.MaxLive,a.MaxStarts);
}