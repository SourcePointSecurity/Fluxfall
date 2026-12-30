#pragma once
#include "CrownfallRules.h"
#include <cmath>

// World-independent joints in centimeters. +X faces the player. The same
// transforms drive the source armatures, in-game meshes and heart samples.
namespace Crownfall::Art
{
 constexpr int Bones=20,Heart=1;
 constexpr double Circle=6.2831853071795864769,Rad=Circle/360.;
 constexpr const char* Lord[Colossi]={"regent","furnace","toll"};
 constexpr const char* Bone[Bones]={
  "hull","heart","diadem","ring","tail","aft","rivet","sail","shoulder_l","shoulder_r",
  "wrist_l","wrist_r","wing_l","wing_r","spar_l","spar_r","horn_l","horn_r","sash_l","sash_r"};
 constexpr const char* Site[Zones]={"prism","shoal","coal","ember","garden","lantern"};
 constexpr const char* Glyph[Stations]={"salvo","arc","lance"};
 constexpr int Assets=Colossi*Bones+2*Zones+Stations;
 struct FJoint
 {
  double X=0,Y=0,Z=0,P=0,A=0,R=0;
  FJoint Child(double U,double V,double W,double Pitch=0.,double Yaw=0.,double Roll=0.)const{
   const double C=std::cos(R*Rad),S=std::sin(R*Rad),H=C*W-S*V;
   const double D=std::cos(P*Rad),T=std::sin(P*Rad),X1=D*U-T*H,Y1=C*V+S*W;
   const double M=std::cos(A*Rad),N=std::sin(A*Rad);
   return {X+M*X1-N*Y1,Y+N*X1+M*Y1,Z+T*U+D*H,Pitch,Yaw,Roll};
  }
 };
 struct FModel {FJoint Part[Bones]{};};
 struct FMotion {
  int Type=0;
  double Time=0.,Pressure=0.,Recover=0.,Finale=0.,Flinch=0.;
  bool Calm=false;
 };
 constexpr double Unit(double V){return V>1.?1.:V<0.?0.:V;}
 constexpr double Ease(double V){V=Unit(V);return V*V*(3.-2.*V);}
 inline FModel Pose(const FMotion& S){
  FModel Result;
  if(S.Type<0||S.Type>=Colossi)return Result;
  auto& J=Result.Part;
  const double T=S.Time*(Circle/6.),Power=S.Calm?.19:1.;
  const double A=std::sin(T*2.)*Power,D=std::cos(T*2.)*Power;
  const double Load=Ease(S.Pressure),Push=Ease(S.Recover)*Power,F=Unit(S.Finale),Hit=S.Flinch*Power;
  const double Open=Load*(S.Calm?.45:1.);
  const double Twist=S.Calm?5.*A:std::fmod(S.Time*60.,360.);
  const double Wheel=S.Calm?18.*A:std::fmod(S.Time*120.,360.);
  const double Reaction=4.*Push+3.*Hit;
  J[0]={-Reaction,0,0,2.*A-1.8*Open+Push,1.5*D,1.8*A};
  // No bobbing on an exposed weak point. Only the framing dial rotates.
  J[1]={119.,0.,-15.,0.,0.,0.};
  J[3]={115.,0.,-15.,0.,0.,Twist+28.*Open-13.*Push};
  if(S.Type==0){
   J[2]=J[0].Child(36.,0.,32.,-6.*A-17.*Open+7.*F,0.,-2.*D);
   J[4]=J[0].Child(-122.,0.,10.,-10.+10.*A-19.*Open,15.*D+7.*F,3.*A);
   J[5]=J[4].Child(-126.,0.,0.,19.*D-8.*Open,-12.*A+16.*D,32.*D);
   J[6]=J[0].Child(78.,0.,-46.,-7.*D-20.*Open,0.,1.4*A);
   J[7]=J[0].Child(-22.,0.,33.,2.*D,0.,8.*D+13.*Open);
   for(int I=0;I<2;++I){
    const double Side=2.*I-1.,Cycle=3.*T+.2*Side,Reach=Open*(16.+6.*F);
    auto Wave=[&](double Offset){return Power*std::sin(Cycle-Offset);};
    J[8+I]=J[0].Child(0.,54.*Side,0.,3.*A,Side*(2.*D+6.*Push),Side*(13.*Wave(0.)-Reach+9.*Push));
    J[10+I]=J[8+I].Child(-25.,126.*Side,0.,6.*D,Side*(6.*A+7.*Push),Side*(22.*Wave(.64)-Reach+16.*Push));
    J[12+I]=J[10+I].Child(-52.,102.*Side,0.,5.*A,Side*(6.*A-9.*Open),Side*(28.*Wave(1.13)-Reach+16.*Push));
    J[14+I]=J[0].Child(68.,50.*Side,5.,7.*A-12.*Open,Side*(9.*D+9.*Open),Side*(-8.+6.*D));
    J[16+I]=J[14+I].Child(34.,87.*Side,6.,12.*D-17.*Open,Side*(6.*D+11.*Open),Side*6.*A);
    J[18+I]=J[8+I].Child(-70.,86.*Side,-3.,5.+17.*D-6.*F,Side*(8.*A-5.*Open),Side*8.*D);
   }
  }else if(S.Type==1){
   J[0]={-4.*Push-2.*Hit,0.,std::sin(12.*T)*1.4*Power,0.,0.,0.};
   J[2]=J[0].Child(5.,0.,74.+16.*Open-6.*Push,0.,2.*D,0.);
   J[4]=J[0].Child(-174.,0.,7.,2.*A+6.*Open,7.*D+8.*F,2.*A);
   J[5]=J[4].Child(-114.,0.,3.,3.*D,9.*D+8.*F,2.*A);
   J[6]=J[0].Child(85.-3.*Push,0.,-55.-10.*Open,3.*D-7.*Open,0.,0.);
   J[7]=J[0].Child(-98.,0.,71.,4.*D,0.,7.*A);
   for(int I=0;I<2;++I){
    const double Side=2.*I-1.,Phi=Wheel+90.*I;
    constexpr double Axle=26.;
    for(int K=0;K<3;++K)J[8+I+2*K]=J[0].Child(32.-95.*K,67.*Side,-42.,Phi,0.,0.);
    J[14+I]=J[8+I].Child(Axle,Side*18.,0.);
    J[16+I]=J[0].Child(74.,64.*Side,14.,7.*A-14.*Open,Side*(6.*D+11.*Open),Side*(5.*D+7.*F));
    J[18+I]=J[0].Child(-35.,66.*Side,33.,7.*A,Side*(10.*D+9.*F),Side*(-20.*Open+6.*Push));
   }
  }else{
   const double Pulse=std::sin(3.*T)*Power;
   J[2]=J[0].Child(-8.,0.,77.+7.*Pulse+13.*Open,3.*A,Twist+14.*Open,4.*D);
   J[4]=J[0].Child(-75.,0.,-38.,-13.+13.*A-16.*Open,7.*D,10.*D);
   J[5]=J[4].Child(-15.,0.,-89.,-22.+14.*D,10.*D,-16.*A);
   J[6]=J[0].Child(37.,0.,-68.,9.*A,8.*D,-8.*A);
   J[7]=J[0].Child(-9.,0.,-25.,2.*D,-Twist+7.*F,5.*A);
   for(int I=0;I<2;++I){
    const double Side=2.*I-1.,Cycle=2.*T+.45*Side;
    auto Wave=[&](double Offset){return Power*std::sin(Cycle-Offset);};
    J[8+I]=J[0].Child(-12.,85.*Side,-7.,-13.*A,Side*8.*D,-Side*(24.+12.*Wave(0.)+17.*Open));
    J[10+I]=J[8+I].Child(0.,0.,-87.,20.*D,Side*9.*D,-Side*(15.+18.*Wave(.6)+12.*Open));
    J[12+I]=J[10+I].Child(0.,0.,-81.,16.*A,Side*9.*A,Side*(22.*Wave(1.1)-13.*Push));
    J[14+I]=J[0].Child(35.,64.*Side,38.,11.*A,Side*(4.*D+6.*F),Side*(16.*D-21.*Open));
    J[16+I]=J[14+I].Child(-31.,86.*Side,17.,9.*A,Side*7.*D,Side*(17.*A-12.*Open));
    J[18+I]=J[0].Child(66.,49.*Side,-36.,8.+11.*D,Side*4.*A,-Side*(10.+18.*D+22.*Open));
   }
  }
  return Result;
 }
}
