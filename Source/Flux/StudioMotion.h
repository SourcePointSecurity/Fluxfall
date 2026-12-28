#pragma once
#include <cmath>

namespace StudioMotion
{
bool Legacy();
inline float Limit(float X,float Min,float Max){return X<Min?Min:X>Max?Max:X;}

// Render-only. Preserve weapon and camera state. Recoil is measured from the
// shot's own frame so even the slowest supported frame presents the impulse.
struct FStock
{
 float Value=0,Time=0;
 void Clear(){Value=Time=0;}
 float Difference(float Previous,float Current,float Aim,float Dt,bool Allowed,float& Pitch)
 {
  Pitch=0;
  if(!Allowed||Current<0||Dt<0){Clear();return 0;}
  if(Current>0&&Current!=Previous){Value=Current;Time=0;}
  else Time+=Dt;
  if(Value<=0)return 0;
  // Original 60 Hz receiver peak (0.75), with the same 0.75 retention over
  // every subsequent 1/60 s. Fade residual legacy motion away by 0.50 s.
  const float Show=.75f*Value*std::exp(-17.26092435f*Time);
  const float U=Limit((Aim-.35f)*2.f,0.f,1.f);
  const float Mix=Limit((.50f-Time)*10.f,0.f,1.f);
  Pitch=(Show*(4.f-2.4f*U*U*(3-2*U))-Previous*(Aim>.6f?1.6f:4.f))*Mix;
  const float Offset=-5.f*(Show-Previous)*Mix;
  if(Time>=.50f)Clear();
  return Offset;
 }
};

// Incoming displacement is in actor-local cm, after the navigation step.
// All samples are presentation data. Never feed this phase into tactical timers.
struct FStride
{
 float X=0,Y=0,Phase=0,Blend=0,Stance=.42f;
 void Step(float Dx,float Dy,float Dt,bool Walking)
 {
  if(!(Dt>0))return;
  const float Speed=std::sqrt(Dx*Dx+Dy*Dy)/Dt;
  if(Speed>1000.f){X=Y=Blend=0;return;}
  const float Travel=Walking&&Speed>2.f?Speed:0.f;
  // Cross-step faster and give the planted foot a shorter support window
  // so a narrow sideways gait can keep up without the boots passing through.
  const float Cross=Travel>0?std::abs(Dy)/(Speed*Dt):0.f;
  const float Cycle=Limit(Travel*(.425f-.065f*Cross*Cross),24.f,112.f);
  const float StepRate=Limit(Travel/Cycle,0.f,2.82f);
  Phase+=StepRate*Dt;Phase-=std::floor(Phase);
  const float A=1.f-std::exp(-20.f*Dt);
  const float Duty=Limit(24.f/(Cycle*Cross+.0001f),.30f,.42f);
  Stance+=(Duty-Stance)*A;
  const float Gain=Travel>0?Duty*.5f*Cycle/(Speed*Dt):0.f;
  X+=(Dx*Gain-X)*A;
  Y+=(Dy*Gain-Y)*A;
  Blend+=(Limit(Travel/160.f,0.f,1.f)-Blend)*A;
 }
 void Endpoint(float Side,bool Heavy,float& Dx,float& Dy,float& Rise,float& Lift,float& Toe) const
 {
  float P=Phase+(Side>0?.5f:0.f);if(P>=1)P-=1;
  const float U=Limit((P-Stance)/(1-Stance),0.f,1.f);
  // Ground speed equals -actor speed through stance. At toe-off continue
  // backward before swinging through, arriving with the same velocity.
  const float Tangent=1-2*U;
  const float Sweep=U*(1-U)*Tangent*Tangent*Tangent*Tangent*Tangent;
  const float Reach=P<Stance?1-2*P/Stance:
     -1+2*U*U*(3-2*U)-2*(1-Stance)/Stance*Sweep;
  const float Lateral=Limit(Y,-12.1f,12.1f);
  // Shift the stance outwards rather than crossing the solver's boots.
  const float Widen=Limit(1.12f*std::abs(Lateral)-(Heavy?1.f:2.4f),0.f,13.f);
  Dx=X*Reach;
  Dy=Lateral*Reach+Side*Widen;
  const float D=Dx*Dx+Dy*Dy;
  if(D>841.f){const float K=29.f/std::sqrt(D);Dx*=K;Dy*=K;}
  Rise=std::sin(U*3.14159265f);
  Lift=Rise*Rise*Blend*(Heavy?10.f:15.f);
  Toe=5*Rise*Rise*Blend;
 }
};
}
