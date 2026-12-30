#pragma once
// World-independent summon poses, in centimetres and degrees. Links point
// along +X. Every child follows an earlier joint so transforms are one pass.
#include <cmath>
namespace CallingKinematics
{
 constexpr int Variants=8,Capacity=17;
 constexpr int Count(int Id){return Id<0||Id>=Variants?0:Id<3?7:Id==3?5:Id==4?17:Id==5?8:9;}
 struct V { float X=0,Y=0,Z=0; };
 struct Joint {
  int Parent=-1;
  V At;
  float Pitch=0,Yaw=0,Roll=0;
 };
 struct Frame {
  Joint Links[Capacity];
  int Size=0,Socket=0;
  V Tip;
 };
 constexpr float Pi=3.14159265359f,Deg=180.f/Pi;
 inline float Bound(float Value,float A,float B){return Value<A?A:Value>B?B:Value;}
 inline Frame Sample(int Id,float Seconds,float Pitch,float Pace,float Fire,bool Reduced)
 {
  Frame Pose{};
  if(!Count(Id)||!std::isfinite(Seconds)||!std::isfinite(Pitch)||!std::isfinite(Pace)||!std::isfinite(Fire))return Pose;
  Pose.Size=Count(Id);
  auto* J=Pose.Links;
  const float T=Bound(Seconds,0.f,36000.f);
  const float Speed=Bound(Pace,0.f,1.f);
  const float Shot=Bound(Fire,0.f,1.f);
  const float Kick=Shot*(Reduced?.34f:1.f);
  const float Aim=Bound(Pitch,-41.f,54.f);
  const float Idle=Reduced?0.f:1.f;
  if(Id<3){
   const float Cycle=T*(2.71f+.18f*Id)+2.1f*Id;
   const float Breathe=std::sin(Cycle)*Idle;
   const float Sway=std::cos(Cycle*.83f)*Idle;
   J[0]={-1,{-1.21f*Kick,0,47.f+1.68f*Breathe},-3.1f*Speed+1.4f*Kick,0,1.9f*Sway};
   J[1]={0,{0,0,18.f+.24f*Breathe},Aim*.38f+2.1f*Kick,Sway*5.4f,0};
   J[2]={0,{10.f-3.15f*Kick,5.f,-.21f*Kick},Aim-J[0].Pitch+3.9f*Kick,0,Id==2?24.f*Kick:0.f};
   for(int I=0;I<2;++I){
    const float Side=I?1.f:-1.f;
    J[3+I]={0,{0,Side*12.f,7.f},Aim*.28f+7.1f*Kick+1.3f*Breathe,Side*2.2f*Sway,Side*1.7f*Breathe};
   }
   J[5]={0,{0,0,-12},-18.f*Speed+7.f*Sway,0,4.4f*Breathe};
   J[6]={1,{-5,0,4},0,0,std::fmod(T*Idle*(Id==1?-31.f:33.f),360.f)};
   Pose.Socket=2;Pose.Tip={Id==0?32.15f:Id==1?41.15f:35.15f,0,0};
   return Pose;
  }
  if(Id==3){
   J[0]={-1,{0,0,0}};
   J[1]={0,{0,0,28.f-.64f*Kick}};
   J[2]={1,{-.85f*Kick,0,26},Aim+1.6f*Kick};
   J[3]={2,{15.f-3.87f*Kick,0,-1.f},0,0,42.f*Kick+std::fmod(T*Idle*24.f,360.f)};
   J[4]={2,{-5,0,12},-Aim*.63f,31.f*std::sin(T*2.74f)*Idle};
   Pose.Socket=3;Pose.Tip={25.1f,0,0};
   return Pose;
  }
  if(Id==5||Id==7){
   const bool Hawk=Id==7;
   // Constant wing phase avoids a discontinuity when movement changes.
   // Outer flight feathers flex on a delay at the wrist. Mirrored roll
   // keeps a bank in the body independent of the wing-beat.
   const float Phase=T*2.f*Pi*(Hawk?2.32f:1.36f);
   const float Cycle=Idle*std::sin(Phase);
   const float Drift=Idle*std::sin(T*2.81f);
   const float Beat=Cycle*((Hawk?22.f:16.f)+Speed*6.f);
   const float Wrist=Idle*std::sin(Phase-.83f)*(Hawk?13.f:10.f);
   const float Altitude=(Hawk?53.f:46.f)+Idle*2.73f*std::sin(Phase-1.08f)+Drift-2.5f*Kick;
   J[0]={-1,{-1.36f*Kick,0,Altitude},-5.f*Speed-3.4f*Kick,0,3.75f*Drift};
   if(Hawk)J[1]={0,{14.6f+1.8f*Kick,0,6.4f},Aim*.65f+3.4f*Speed,-6.f*Drift,-2.5f*Drift};
   else J[1]={0,{2,0,18},Aim*.42f+2.f*Kick,4.f*Drift,-2.f*Drift};
   for(int N=0;N<2;++N){
    const float Side=N?1.f:-1.f;
    const int A=2+2*N;
    J[A]={0,{5,9.f*Side,4},0,Side*(Speed*8.f+2.2f*Cycle),-Side*((Hawk?14.f:33.f)+Beat+Kick*7.f)};
    J[A+1]={A,{1,20.f*Side,2},0,Side*(Speed*5.f+Kick*7.f),Side*((Hawk?19.f:11.f)-Wrist)};
   }
   if(Hawk){
    J[6]={0,{-16,0,.75f},-8.f-4.f*Cycle,13.f*Drift};
    for(int N=0;N<2;++N)J[7+N]={0,{-2.21f,N?5.77f:-5.77f,-8.3f},-10.f-Speed*33.f+Kick*46.f};
    Pose.Socket=1;Pose.Tip={18,0,-3.2f};
   }else{
    J[6]={1,{0,0,12.6f},-J[1].Pitch*.45f,std::fmod(T*Idle*38.f,360.f)};
    J[7]={0,{0,0,-15.5f},-12.f*Speed,std::fmod(-T*Idle*67.f,360.f)};
    Pose.Socket=0;Pose.Tip={14.24f,0,0};
   }
   return Pose;
  }
  if(Id==6){
   // The suspended gloves are children of their silver cords, so straps
   // remain taut as the hands rise. Counter-rotate the cuffs to aim.
   const float Tilt=Idle*std::sin(T*2.72f);
   const float Step=Idle*std::sin(T*6.44f);
   J[0]={-1,{0,0,84.f+1.91f*Tilt},0,2.35f*Step,2.21f*Tilt};
   J[1]={0,{0,0,-37},-3.6f*Step-2.2f*Speed,0,-5.7f*Tilt};
   J[2]={1,{1,0,19.87f},.34f*Aim+3.2f*Step,-13.f*Tilt,4.9f*Tilt};
   for(int N=0;N<2;++N){
    const float Side=N?1.f:-1.f;
    const float Sweep=12.f+Side*Step*(6.f+6.f*Speed)+(N?11.f:25.f)*Kick;
    J[3+N]={0,{0,Side*23.3f,-1.4f},Sweep,0,Side*3.8f*Tilt};
    J[5+N]={3+N,{0,0,-36},Aim-Sweep,Side*4.f*Tilt,-Side*8.f*Step};
    J[7+N]={1,{0,Side*5.51f,-10.7f},Side*Step*(11.f+14.f*Speed)-4.f*Speed,-Side*6.f};
   }
   Pose.Socket=5;Pose.Tip={9.68f,0,0};
   return Pose;
  }
  // Digitigrade diagonal trot. Solve each equal-length chain to its paw and
  // remove ankle pitch in the final joint, even when the spine crouches.
  const float Cycle=T*2.f*Pi*2.25f;
  const float Breath=std::sin(T*2.83f)*Idle;
  const float Lift=Speed*1.22f*std::sin(Cycle*2.f);
  const float Height=35.f+Lift+.58f*Breath-3.3f*Kick;
  J[0]={-1,{0,0,Height}};
  J[1]={0,{21.f+3.4f*Kick,0,12.f+1.5f*Kick},.44f*Aim+6.f*Kick,5.8f*Breath,1.5f*Breath};
  J[2]={1,{7,0,-2.8f},-22.f*Kick-1.7f*(1.f+Breath)};
  J[3]={0,{-20,0,5},-21.f-12.f*Speed+6.f*Breath,24.f*std::sin(T*2.45f)*Idle};
  J[4]={3,{-11.7f,0,1.2f},-16.f+6.f*Breath,17.f*std::sin(T*2.45f-.62f)*Idle};
  for(int N=0;N<4;++N){
   const bool Front=N<2;
   const float Direction=(N==0||N==3)?1.f:-1.f;
   const float Sine=Direction*std::sin(Cycle),Cosine=Direction*std::cos(Cycle);
   const float X=Speed*10.8f*Sine+(Front?4.1f*Kick:0.f);
   const float Z=5.f-Height+6.1f*Speed*(Cosine>0?Cosine:0.f)+(Front?2.2f*Kick:0.f);
   const float Dist=std::sqrt(X*X+Z*Z);
   const float A=Deg*std::atan2(Z,X);
   const float Bend=(Front?-1.f:1.f)*Deg*std::acos(Bound(Dist/37.f,.02f,.999f));
   const int I=5+N*3;
   J[I]={0,{Front?14.1f:-15.f,(N%2?1.f:-1.f)*8.8f,0},A+Bend};
   J[I+1]={I,{18.5f,0,0},-2.f*Bend};
   J[I+2]={I+1,{18.5f,0,0},Bend-A};
  }
  Pose.Socket=1;Pose.Tip={18,0,1.4f};
  return Pose;
 }
}

