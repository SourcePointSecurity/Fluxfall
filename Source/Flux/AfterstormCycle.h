#pragma once
#include "AfterstormBook.h"
#include <cmath>

// Pure controller, shot-pattern and animation math. This file also drives
// Blender and the frame-rate probes. Distances are receiver-space cm.
namespace AfterstormFrame
{
using namespace AfterstormBook;
constexpr float Unit(float V){return V>1.f?1.f:V<0.f?0.f:V;}
constexpr float Magnitude(float V){return V>=0.f?V:-V;}
constexpr float Blend(float A,float B,float T){return A+(B-A)*T;}
constexpr float Ramp(float A,float B,float V)
{
 const float T=Unit((V-A)/(B-A));
 return T*T*(3.f-2.f*T);
}
constexpr int Audio(int M,int Part){return 886+(M-Mainspring)*3+Part;}
constexpr float Range(int M){return M==Palisade?5200.f:M==Mainspring?7300.f:M==Turnstile?9300.f:16000.f;}
constexpr float Falloff(int TuneId,int Depth)
{
 return Depth<=0?1.f:Depth==1?(TuneId==0?.84f:.67f):(TuneId==0?.63f:.46f);
}
constexpr float Barrel[]={53.8f,35.6f,90.6f,68.2f};
struct FVolley
{
 float Damage=1,Delay=1,Cone=1,Angle=0,Impulse=0;
 int Rays=1,Passes=1;
 bool Boost=false;
};
struct FPattern
{
 float Right=0,Up=0,Noise=0;
};
inline FPattern Pattern(int Id,const FVolley& V,int J)
{
 if(J==0)return {0,0,V.Rays==1?V.Cone:.045f*V.Cone};
 // Nine distinct pellets. A true center ray, two close pairs and a pair
 // straddling each outside bore. The barrel cluster rolls with the spread.
 const float T=(J&1)?-1.f:1.f;
 const int K=(J-1)/2;
 const float Radius[]={.21f,.49f,.87f,.93f};
 const float Offset[]={.105f,-.105f,.14f,-.14f};
 const float D=Radius[K]*T*(Tune(Id)==0&&K<2?.53f:1.f);
 const float H=Offset[K]*(J<=4?T:1.f);
 const float A=V.Angle*.017453292519943295f;
 const float C=std::cos(A),S=std::sin(A);
 return {V.Cone*(D*C+H*S),V.Cone*(H*C-D*S),V.Cone*.036f};
}
struct FFireState
{
 float Energy=0,Grace=0,Post=0,Angle=0,Window=0;
 int Orientation=0;
 bool Held=false,Fence=false,Charged=false;
 void Cancel()
 {
  *this=FFireState{};
  Fence=true;
 }
 void Sample(float Depth)
 {
  if(Depth<=.12f){Held=false;Fence=false;}
  else if(!Fence&&Depth>.22f)Held=true;
 }
 void Reload()
 {
  // Held automatic fire can resume after a reload. Do not drop a modal fence.
  Energy=Grace=Post=Window=0;
  Charged=false;
 }
 static bool Gold(int Count,int Capacity){return Count>0&&Capacity>=Count&&(Capacity-Count)%6==5;}
 bool Advance(int Id,float Seconds,float ADS,float Lateral,int Count,int Capacity)
 {
  const int M=ModelFor(Id),K=Tune(Id);
  const float Dt=.05f*Unit(Seconds*20.f);
  if(!Handles(M)||Count<=0)return false;
  const bool Prev=Charged;
  Post=Post>Dt?Post-Dt:0.f;
  Window=Window>Dt?Window-Dt:0.f;
  if(M==Mainspring)
  {
   const float Ratio=Ramp(55.f,212.f,Magnitude(Lateral));
   if(Ratio>.06f)
   {
    Energy=Unit(Energy+Dt*Ratio*(K==2?5.7f:3.1f));
    Grace=K==0?.63f:.23f;
   }
   else if(Grace>0)Grace=Grace>Dt?Grace-Dt:0.f;
   else Energy=Unit(Energy-2.1f*Dt);
   Charged=Energy>=(Charged?.60f:.94f);
  }
  else if(M==Turnstile)
  {
   Charged=Gold(Count,Capacity)||(K==3&&Count==1);
   Energy=float((Capacity>=Count?Capacity-Count:0)%6)/5.f;
  }
  else if(M==Crosstie)
  {
   Energy=Ramp(.2f,.95f,ADS);
   Charged=K==2?Count==Capacity:ADS>.92f;
  }
  else
  {
   Angle=90.f*Ramp(.13f,.87f,ADS);
   const int Pole=ADS>.89f?1:ADS<.11f?-1:0;
   if(Pole&&Pole!=Orientation)
   {
    if(Orientation)Window=K==3?1.35f:.33f;
    Orientation=Pole;
   }
   Energy=Angle/90.f;
   Charged=K==3?Window>0:ADS>.89f;
  }
  return !Prev&&Charged;
 }
 FVolley Plan(int Id,float ADS,int Count,int Capacity)const
 {
  const int M=ModelFor(Id),K=Tune(Id);
  FVolley V;
  ADS=Unit(ADS);
  V.Cone=1.f-.77f*ADS;
  if(M==Mainspring)
  {
   V.Impulse=.272f;
   V.Cone*=1.f-Energy*(K==3?.65f:.32f);
   V.Boost=Charged;
   if(V.Boost)
   {
    V.Damage=1.135f;
    V.Delay=K==1?.88f:.97f;
   }
  }
  else if(M==Turnstile)
  {
   // Hip rate wins up close. Cocking through the sight pays for precision.
   const float Aim=Ramp(.21f,.83f,ADS);
   V.Cone=Blend(1.46f,.092f,Aim);
   V.Impulse=Blend(.46f,.64f,Aim);
   V.Delay=Blend(K==1?.64f:.74f,1.19f,Aim);
   V.Damage=Blend(.793f,K==2?1.39f:1.29f,Aim);
   V.Boost=Gold(Count,Capacity)||(K==3&&Count==1);
   if(V.Boost)V.Damage*=K==0?1.51f:(K==3&&Count==1)?1.66f:1.36f;
  }
  else if(M==Crosstie)
  {
   V.Impulse=.74f;
   V.Passes=3;
   if(K==1)V.Delay=.918f;
   if(K==2&&Count==Capacity){V.Damage=1.24f;V.Boost=true;}
   if(K==3&&ADS>.95f)V.Cone=0;
  }
  else if(M==Palisade)
  {
   V.Rays=9;
   V.Impulse=.813f;
   V.Cone=Blend(K==2?1.19f:1.f,K==1?.42f:.61f,Angle/90.f);
   V.Angle=Angle;
   if(K==2&&ADS<.22f)V.Damage=1.135f;
   V.Boost=K==3&&Window>0;
   if(V.Boost)V.Damage=1.228f;
  }
  return V;
 }
 void Consume(int Id)
 {
  if(ModelFor(Id)==Mainspring)Energy=Unit(Energy-.045f);
  if(ModelFor(Id)==Palisade)Window=0;
  Post=.14f;
 }
};
struct FPose
{
 float X=0,Y=0,Z=0;
 float Pitch=0,Yaw=0,Roll=0;
 float PX=0,PY=0,PZ=0;
};
struct FParts
{
 FPose Slide,Body[5];
 float Pulse=0;
};
constexpr FPose Trigger(float Finger){return {0,0,0,-12*Unit(Finger),0,0,2.5f,0,.5f};}
struct FPath{float Roll,Pitch,Yaw,Lift;};
constexpr FPath ReloadPaths[]={{63,-6,-16,7.7f},{68,-5,-14,9},{68,-5,-14,7.6f},{65,-7,-14,7.6f}};
struct FDrive
{
 float Age=1.f,Period=.14f;
 bool Spark=false,Reported=false;
 void Fire(int Model,float Delay,bool Bright)
 {
  constexpr float MaxPeriod[]={.13f,.22f,.48f,.31f};
  const float Limit=MaxPeriod[Model-Mainspring];
  Period=Delay>.046f?(Delay<Limit?Delay:Limit):.046f;
  Age=0;Spark=Bright;Reported=true;
 }
 void Advance(float Dt)
 {
  // Preserve an impact sample even when the frame spans the short stroke.
  Age=Reported?.18f*Period:Unit(Age+Dt);
  Reported=false;
 }
 FParts Solve(int Model,const FFireState& Cycle,float T,int Count,int Capacity)const
 {
  FParts P;
  const float Time=Age/Period;
  const float Strike=Ramp(0,.18f,Time)*(1-Ramp(.26f,1,Time));
  const float Return=Ramp(.63f,.78f,T)*(1-Ramp(.80f,.97f,T));
  const float Pull=Return>Strike?Return:Strike;
  P.Pulse=1.f-Ramp(.023f,.155f,Age);
  auto& D=P.Body;
  if(Model==Mainspring)
  {
   P.Slide.X=-3.04f*Pull;
   const float Rack=1.67f*Pull;
   D[0]={0,0,0,Rack*32.74f,0,0,18.42f,-3.979f,2.5f};
   D[1].X=Rack;D[2].X=-Rack;
   D[4]={0,0,0,0,0,257.f*Cycle.Energy,-15.27f,0,2.85f};
  }
  else if(Model==Turnstile)
  {
   // One physical cylinder and a remote witness behind the breech.
   // The magazine underneath supplies fresh rounds as each chamber clears.
   const float Step=float((Capacity>=Count?Capacity-Count:0)%6)-1.f+Ramp(.09f,.87f,Time);
   const float Phase=Step*60.f*(1-Ramp(.37f,.69f,T));
   P.Slide.X=-1.4f*Pull;
   D[0]={0,0,0,0,0,Phase,12.36f,0,.78f};
   D[1]={0,0,0,0,0,Phase,-10.78f,0,3.24f};
   D[2]={0,0,0,23.f*Pull,0,0,-10.22f,0,-.29f};
   D[4].X=1.27f*Pull;
  }
  else if(Model==Crosstie)
  {
   const float Sweep=Ramp(.02f,.22f,Time)*(1-Ramp(.54f,.96f,Time));
   const float Fast=Return>Sweep?Return:Sweep;
   const float Slow=Return>0?Return:Ramp(.12f,.33f,Time)*(1-Ramp(.56f,1.f,Time));
   P.Slide.X=-5.05f*Fast;
   D[0]={0,0,0,0,0,120.f*Fast,-23.08f,0,2.75f};
   D[1].X=-4.82f*Fast;
   D[2].X=-4.82f*Slow;
   D[4]={0,0,0,-32.f*Fast,0,0,20.32f,-3.51f,.07f};
  }
  else if(Model==Palisade)
  {
   P.Slide.X=-4.09f*Pull;
   D[0]={0,0,0,0,0,Cycle.Angle,48.17f,0,2.5f};
   D[4]={0,0,0,0,0,Cycle.Angle,-18.234f,0,2.5f};
   const float Shutters=19.f*Pull;
   D[1]={0,0,0,0,-Shutters,0,-15.82f,-3.78f,3.14f};
   D[2]={0,0,0,0,Shutters,0,-15.82f,3.78f,3.14f};
  }
  return P;
 }
};
}
