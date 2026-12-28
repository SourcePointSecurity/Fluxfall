// MSVC / GCC, no Unreal dependencies. The actual runtime math writes the
// action and grip transforms used by the Blender master.
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#define TCHAR char
#define TEXT(x) x
#include "AfterstormCycle.h"
#include "Gunplay.h"
#include "SustainRate.h"
#include "RivetCycle.h"
using namespace AfterstormFrame;
struct FGun
{
 const char* Name;
 int M;
 float Power,Interval,Spread,Reload;
 int Mag,Pellets,Unlock;
};
static constexpr FGun Guns[]={
#include "AfterstormCatalog.inl"
};
static_assert(sizeof(Guns)/sizeof(*Guns)==End-First);
static int Visits=0,Rays=0;
static void Inspect(const FPose& P)
{
 for(float N:{P.X,P.Y,P.Z,P.PX,P.PY,P.PZ,P.Pitch,P.Yaw,P.Roll})
  assert(std::isfinite(N)&&std::abs(N)<361.f);
}
static void Catalog()
{
 assert(!Gun(-1)&&!Gun(First-1)&&!Gun(End)&&!Handles(Mainspring-1)&&!Handles(Palisade+1));
 assert(!*Style(-1)&&!*Effect(End)&&!*FamilyName(0));
 for(int i=0;i<End-First;++i)
 {
  const auto& G=Guns[i];const int Id=i+First;
  assert(*G.Name&&std::strlen(G.Name)<=19&&G.M==ModelFor(Id)&&Family(Id)==i/8&&Variant(Id)==i%8);
  assert(Handles(G.M)&&Tune(Id)==i%4&&*Style(Id)&&*Effect(Id)&&*FamilyName(G.M));
  assert(G.Interval>0&&G.Power>0&&G.Spread>0&&G.Mag>0&&G.Unlock>0&&G.Reload>0);
  assert(Gunplay::Detachable(G.M)&&Rivet::Valid(G.M)&&G.Pellets==(G.M==Palisade?9:1));
  if(i%8)assert(G.Unlock>Guns[i-1].Unlock);
  for(int k=0;k<i;++k)assert(std::strcmp(Guns[k].Name,G.Name));
  const float Dps=G.Power*G.Pellets/G.Interval;
  assert(Dps>250&&Dps<565);
  FFireState State{};
  State.Sample(.219f);assert(!State.Held);
  State.Sample(.24f);assert(State.Held);
  State.Sample(.14f);assert(State.Held);
  State.Sample(.119f);assert(!State.Held);
  State.Cancel();State.Sample(1);assert(!State.Held);
  State.Sample(0);State.Sample(1);assert(State.Held);
  State.Reload();assert(State.Held);
  for(int j=0;j<72;++j)State.Advance(Id,1/60.f,0,0,G.Mag,G.Mag);
  const auto Idle=State.Plan(Id,0,G.Mag,G.Mag);
  for(int j=0;j<72;++j)State.Advance(Id,1/60.f,1,-220,G.Mag,G.Mag);
  const auto ADS=State.Plan(Id,1,G.Mag,G.Mag);
  if(G.M==Mainspring)
  {
   assert(!Idle.Boost&&ADS.Boost);
   for(int j=0;j<28;++j)State.Advance(Id,1/60.f,1,0,G.Mag,G.Mag);
   assert(State.Charged==(Tune(Id)==0));
   for(int j=0;j<64;++j)State.Advance(Id,1/60.f,1,0,G.Mag,G.Mag);
   assert(!State.Charged);
  }
  if(G.M==Turnstile)
  {
   assert(Idle.Delay<1&&ADS.Delay>1&&Idle.Cone>1&&ADS.Cone<.10);
   for(int j=0;j<24;++j)
   {
    const auto V=State.Plan(Id,1,24-j,24);
    assert(V.Boost==(j%6==5));
    if(V.Boost)assert(V.Damage>ADS.Damage*1.32f);
   }
   assert(State.Plan(Id,1,1,8).Boost==(Tune(Id)==3));
  }
  if(G.M==Crosstie)
  {
   assert(ADS.Passes==3);
   assert(ADS.Boost==(Tune(Id)==2));
   assert((ADS.Cone==0)==(Tune(Id)==3));
   assert(Falloff(Tune(Id),2)<Falloff(Tune(Id),1));
  }
  if(G.M==Palisade)
  {
   assert(ADS.Angle==90&&Idle.Angle==0);
   assert(ADS.Boost==(Tune(Id)==3));
   State.Consume(Id);
   assert(!State.Plan(Id,1,G.Mag-1,G.Mag).Boost);
   assert(std::abs(Pattern(Id,Idle,7).Right)>.82f&&std::abs(Pattern(Id,ADS,7).Up)>.35f);
  }
  std::fprintf(stderr,"%3d %-16s L%3d %4.0f base  %4.0f hip  %4.0f sight  %4.0f sustained\n",
        Id,G.Name,G.Unlock,Dps,Dps*Idle.Damage/Idle.Delay,Dps*ADS.Damage/ADS.Delay,
        G.Power*G.Mag*G.Pellets/(G.Interval*G.Mag+G.Reload));
 }
}
static void Stress()
{
 int Shots=0;
 for(const int Hz:{17,24,30,47,59,60,120,144,240})
 for(const float Modifier:{.24f,.52f,1.f,1.81f})
 for(int Id=First;Id<End;++Id)
 {
  const auto& G=Guns[Id-First];
  FDrive D;FFireState S;
  const float Dt=1.f/float(Hz);
  const int Capacity=G.Mag+9;
  int Count=Capacity;
  float Fire=0;
  bool Sustained=false;
  for(int k=0;k<1440;++k)
  {
   const float ADS=Unit(.5f+std::sin(float(k)*.0194f));
   const float T=k%400>329?float(k%400-330)/69.f:0.f;
   const bool Valid=T==0&&k>40&&Count>0;
   if(!Valid){Count=Capacity;S.Reload();}
   Fire-=Dt;
   const float Pull=(k%77<60)?1.f:0.f;
   S.Sample(Pull);
   S.Advance(Id,Dt,ADS,float(((k/150)%3)-1)*480.f,Count,Capacity);
   const int Before=Count;
   const int Done=SustainRate::Step(Fire,Dt,Sustained,
    [&](){return SustainRate::CanFire(S.Held,Valid,true,Count,0,T);},
    [&]()
    {
     const auto V=S.Plan(Id,ADS,Count,Capacity);
     assert(V.Damage>.72f&&V.Damage<2.4f&&V.Rays==G.Pellets);
     assert(V.Cone>=0&&V.Cone<1.6f&&V.Passes>=1&&V.Passes<=3);
     assert(V.Delay>.56f&&V.Delay<1.21f);
     for(int j=0;j<V.Rays;++j)
     {
      const auto P=Pattern(Id,V,j);
      assert(P.Noise>=0&&P.Noise<2&&std::abs(P.Right)<1.4&&std::abs(P.Up)<1.4);
      if(j==0)assert(P.Right==0&&P.Up==0);
      ++Rays;
     }
     Fire=std::max(.011f,G.Interval*Modifier*V.Delay);--Count;
     D.Fire(G.M,Fire,V.Boost);S.Consume(Id);++Shots;
    });
   assert(Done==Before-Count&&Done<=SustainRate::MaxShots&&Count>=0);
   D.Advance(Dt);
   const auto Pose=D.Solve(G.M,S,T,Count,Capacity);
   assert(Pose.Slide.X<=0&&Pose.Slide.X>=-5.051f);
   assert(S.Energy>=0&&S.Energy<=1&&S.Angle>=0&&S.Angle<=90);
   if(Done)assert(Pose.Slide.X<-.8f&&Pose.Pulse>.2f);
   for(auto& P:Pose.Body)Inspect(P);
   Inspect(Trigger(Pull));Inspect(Pose.Slide);++Visits;
   Sustained=Valid&&S.Held;
  }
 }
 std::fprintf(stderr,"Pass %d poses, %d shots, %d rays at 9 rates, 4 upgrades, 32 IDs\n",Visits,Shots,Rays);
}
static void Sample(int M)
{
 const int Id=First+(M-Mainspring)*Variants;
 const int Mag=Guns[Id-First].Mag;
 FDrive D;FFireState S;
 int Left=Mag;
 for(int J=1;J<=180;++J)
 {
  const float F=float(J),Step=1.f/30;
  const float ADS=Ramp(29,47,F)*(1-Ramp(78,99,F));
  const float T=Unit((F-100)/63.f);
  if(J==100)S.Reload();
  if(J<100||J>=164)S.Advance(Id,Step,ADS,J<43?400.f:0.f,Left,Mag);
  if(J==12||J==65||(M==Mainspring&&((J>12&&J<25)||(J>65&&J<78))&&(J-12)%3==0)||
     (M==Turnstile&&(J==19||J==26||J==48||J==75)))
  {
   D.Fire(M,Guns[Id-First].Interval,S.Charged);
   --Left;S.Consume(Id);
  }
  if(J==163)Left=Mag;
  D.Advance(Step);
  const auto R=D.Solve(M,S,T,Left,Mag);
  const float Pull=1-Ramp(.026f,.141f,D.Age);
  const auto H=Gunplay::Feed(M,Ramp(.16f,.4f,T)*(1-Ramp(.46f,.7f,T)),T<.43f);
  const auto P=ReloadPaths[M-Mainspring];
  std::printf("%d %d",M,J);
  for(float x:{ADS,T,Pull,S.Energy,R.Pulse,S.Angle,P.Roll,P.Pitch,-P.Yaw,P.Lift})
     std::printf(" %.9g",x);
  for(double x:{H.SocketX,H.SocketZ,H.X,H.Y,H.Z,H.Pitch,H.Yaw,H.Roll})std::printf(" %.12g",x);
  const auto Part=[&](const FPose& L){
   for(float x:{L.X,L.Y,L.Z,L.Pitch,L.Yaw,L.Roll,L.PX,L.PY,L.PZ})std::printf(" %.9g",x);};
  Part(R.Slide);
  for(int k=0;k<5;++k)Part(k==3?Trigger(Pull):R.Body[k]);
  std::printf("\n");
 }
}
int main()
{
 Catalog();Stress();
 for(int M=Mainspring;M<=Palisade;++M)Sample(M);
}
