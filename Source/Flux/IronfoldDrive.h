#pragma once
#include "IronfoldCatalog.h"
#include <cmath>

// Portable pose evaluation. All distances are cm above ground in actor space.
// No world reads or state changes. The same transforms drive the Blender action,
// the live rig and the independent transform sweep.
namespace Ironfold::Drive {
constexpr double Radian=.017453292519943295769;
inline double Limit(double V,double Lo=0,double Hi=1){return V<Lo?Lo:V>Hi?Hi:V;}
inline double Mix(double From,double To,double T){return From+(To-From)*T;}
inline double Ramp(double Phase,double Start,double End){
 const double T=Limit((Phase-Start)/(End-Start));
 return T*T*(3.-2.*T);
}
struct FPoint {
 double X=0,Y=0,Z=0;
 FPoint operator+(FPoint B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
 FPoint operator-(FPoint B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
 FPoint operator*(double S)const{return {X*S,Y*S,Z*S};}
 double Length()const{return std::sqrt(X*X+Y*Y+Z*Z);}
};
struct FJoint {
 FPoint P{};
 double Pitch=0,Yaw=0,Roll=0,Extension=1;
 FPoint Map(double X,double Y=0,double Z=0)const{
  const double A=Radian*Pitch,B=Radian*Yaw,C=Radian*Roll;
  X*=Extension;
  const double V=Y*std::cos(C)+Z*std::sin(C),W=-Y*std::sin(C)+Z*std::cos(C);
  const double U=X*std::cos(A)-W*std::sin(A);
  return P+FPoint{U*std::cos(B)-V*std::sin(B),U*std::sin(B)+V*std::cos(B),X*std::sin(A)+W*std::cos(A)};
 }
};
struct FAssembly {
 FJoint Joint[Slots]{};
 FPoint Shot{};
 void Link(int I,FPoint A,FPoint B,double Length){
  const auto D=B-A;
  Joint[I]={A,std::atan2(D.Z,std::sqrt(D.X*D.X+D.Y*D.Y))/Radian,std::atan2(D.Y,D.X)/Radian,0,D.Length()/Length};
 }
 // A telescoping two-link piston. The knee pole sweeps in the sagittal plane.
 // The clamped radical allows a leg to reach beyond nominal travel on a step.
 void Leg(int Side,FPoint Hip,FPoint Heel,double Thigh,double Shin,double Extend){
  const FPoint Delta=Heel-Hip;
  const double Dist=Limit(Delta.Length(),.01,1000.);
  const double Upper=Thigh*Extend,Lower=Shin*Extend;
  const double Centre=(Upper*Upper-Lower*Lower+Dist*Dist)/(2.*Dist);
  const double Bend=std::sqrt(Limit(Upper*Upper-Centre*Centre,0,Upper*Upper));
  const FPoint Pole{-Delta.Z,0,Delta.X};
  const auto Knee=Hip+Delta*(Centre/Dist)+Pole*(Bend/Limit(Pole.Length(),.01,1000.));
  Link(8+Side,Hip,Knee,Thigh);Link(10+Side,Knee,Heel,Shin);
 }
};
struct FAdjust {
 double Travel=0; // signed wheel angle in degrees, held during the split
 double Ground[2]={}; // left and right height above pilot floor
};
template<class T>
FAssembly Crawler(const T& F,const FAdjust& A){
 FAssembly Result;
 auto& P=Result.Joint;
 const double Fold=Limit(F.Fold),Rise=Ramp(Fold,.11,.91),Split=Ramp(Fold,0,.43);
 const double Guard=Limit(F.Guard),Hit=Limit(F.Hit),Daze=Limit(F.Stun);
 const double Wind=Limit(F.Wind),Shot=Limit(F.Shot),Land=Limit(F.Land);
 const double Active=F.Still?0.:1.,Motion=Active*Limit(F.Speed/185.);
 const double Step=Ramp(Fold,.76,1)*Motion,Stride=Step*std::sin(F.Phase);
 const double Idle=Active*std::sin(F.Age*2.4),Bank=Limit(F.Lean,-1.,1.);
 const double Lift=Step*std::sin(2*F.Phase)*3+Idle*.85;
 const double Load=Wind*6+Hit*5+Land*7+Daze*7+Guard*4;
 const double Kick=Shot*11+Hit*6;
 const double X=Mix(-4,0,Rise)-Kick*.44-6*Daze;
 const double Y=4.3*Stride+3*Bank;
 const double Body=Mix(84,229,Rise)+Lift-Load;
 const double Sight=Limit(F.Pitch,-16,24);
 const double Belly=Mix(51,172,Rise)+Lift*.58-Load*.48;
 const double Traverse=Mix(.26,1.,Rise)*Bank;
 const double Pitch=Shot*5+Idle*.8-8*Daze-3*Guard;
 const double Roll=-4*Traverse-3*Stride;
 P[0]={{X,Y,Body},Pitch,2.2*Traverse,Roll};
 P[1]={{X+Mix(49,41,Rise)+4*Wind,Y,Body+Mix(12,21,Rise)-Hit*4},Sight*.72-8*Daze,4*Traverse,Roll};
 P[2]={{X+24-Kick,Y,Body+Mix(36,46,Rise)-Guard*4},Sight+Shot*5+Rise*4,3.1*Traverse,Roll};
 P[3]={{X-9,Y*.7,Belly},Pitch*.4,0,Roll*.68};
 Result.Shot=P[2].Map(99);
 const double Raise=Ramp(Fold,.04,.82),Arm=Ramp(Fold,.28,.85);
 const double Hatches=Ramp(Fold,.55,.97),Exhaust=Ramp(Fold,.45,1);
 const double Drive=Motion*(1.-Rise)*std::sin(A.Travel*Radian*5.);
 for(int J=0;J<2;++J){
  const double S=J?1.:-1.;
  const double Foot=Limit(S*std::cos(F.Phase))*Step;
  const double Ground=Limit(A.Ground[J],-17,17);
  const double Wag=Stride*S;
  const double ToeX=Mix(54,11,Split)+Wag*31;
  const double ToeY=S*Mix(61,44,Split);
  const double Toe=29+Ground+Foot*21;
  P[4+J]={{ToeX,ToeY,Toe},-Wag*Foot*9+Drive*.3,S*6*Rise,0};
  // Back half of each tread folds up behind the turret as a blast shield.
  P[6+J]={{Mix(-54,-62,Raise)-std::sin(Raise*3.14159265)*20,
            S*Mix(61,41,Raise)+Y, Mix(29+Ground,Body+6,Raise)},
            83*Raise+Drive*.28,S*Raise*4,S*Raise*-5};
  const FPoint Hip{X-13,Y*.7+S*33,Belly-3};
  Result.Leg(J,Hip,{ToeX-1,ToeY,Toe+4},78,81,Mix(.62,1.,Rise));
  const double Rack=Body+Mix(6,46,Arm)+3.3*Idle*Arm+S*2*Stride-3*Shot;
  const double Cant=Mix(0,4,Arm)+Sight*Arm*.48+Shot*4.6;
  P[12+J]={{X+Mix(-21,-5,Arm)-Kick*.78,Y+S*Mix(56,79,Split),Rack},Cant,S*4*Arm,S*Guard*11};
  const auto Hinge=P[12+J].Map(42,0,23);
  P[14+J]={Hinge,Cant-112*Hatches-10*Wind,S*4*Arm,S*Guard*11};
  Result.Link(16+J,{X-14,Y+S*33,Body-7},P[12+J].Map(-8,0,-4),61);
  P[18+J]={{X+Mix(-82,-54,Exhaust),Y+S*24,Body+Mix(4,31,Exhaust)},-11-76*Exhaust,S*8,S*12*Exhaust};
  // Sprockets spin around their axle as a pair until the rear bogies lock
  // against the back plate. Neither disc drifts when the tread pitches.
  for(int Pair=0;Pair<2;++Pair){
   const auto& Belt=P[4+J+2*Pair];
   P[20+J+2*Pair]={Belt.Map(Pair?-27.:27.),Belt.Pitch+A.Travel,Belt.Yaw,Belt.Roll};
  }
 }
 return Result;
}
template<class T>
FAssembly Roller(const T& F,const FAdjust& A){
 FAssembly Result;
 auto& P=Result.Joint;
 const double Fold=Limit(F.Fold),Rise=Ramp(Fold,.09,.87),Split=Ramp(Fold,.03,.42);
 const double Wind=Limit(F.Wind),Shot=Limit(F.Shot),Daze=Limit(F.Stun),Guard=Limit(F.Guard);
 const double Impact=Limit(F.Hit),Land=Limit(F.Land),Load=Limit(F.Launch);
 const double Active=F.Still?0.:1.,Move=Active*Limit(F.Speed/315.);
 const double Idle=Active*std::sin(F.Age*4.5);
 const double Pace=Ramp(Fold,.72,1)*Move;
 const double Stride=std::sin(F.Phase)*Pace,Air=std::sin(Limit(F.Air)*3.14159265);
 const double Lean=Limit(F.Lean,-1.,1.),Bank=Lean*7+Stride*5;
 const double Crouch=(Wind*8+Load*15+Land*15+Daze*10+9*Guard)*Rise;
 const double Hit=Impact*6,Strike=Shot*23*Rise;
 const double X=Mix(-3,1,Rise)+Strike*.54-Hit;
 const double Y=Stride*3+Lean*3;
 const double Body=Mix(73,149,Rise)+Idle+3.5*Pace*std::sin(2*F.Phase)-Crouch-Impact*3;
 const double Aim=Limit(F.Pitch,-22,30);
 const double Turn=Lean*6+Stride*4;
 const double Seat=Mix(62,108,Rise)-Crouch*.62+2.3*Pace*std::sin(2*F.Phase);
 const double Point=-5*Daze-Strike*.37+Wind*8;
 P[0]={{X,Y,Body},Point,Turn,Bank};
 P[1]={{X+Mix(41,29,Rise)+Wind*6,Y,Body+Mix(8,14,Rise)-Impact*6},Aim*.8-7*Daze,Turn,Bank*.46};
 P[2]={{X-32,Y,Body+Mix(6,20,Rise)},-4-32*Rise,Turn,F.Still?0.:F.Age*196+360*Wind};
 P[3]={{X-7,Y*.5,Seat},Point*.46,-Turn*.41,Bank*.5};
 Result.Shot=P[1].Map(25);
 // Straighten to the nearest split along the wheel rim before it separates.
 const double Brake=Ramp(Fold,0,.32);
 const double Wheel=std::remainder(A.Travel,360.)*(1.-Brake);
 const double Deploy=Ramp(Fold,.30,.94);
 // Plant the claws before the two half-wheels take their weight off the
 // ground. Reversing the same curve mounts the wheel before pulling them up.
 const double Plant=Ramp(Fold,.09,.45);
 const double Blade=Ramp(Fold,.34,.9);
 for(int J=0;J<2;++J){
  const double S=J?1.:-1.,Ground=Limit(A.Ground[J],-13.,13.);
  const double Up=Limit(S*std::cos(F.Phase))*Pace;
  const double Kick=S*Stride;
  const double Foot=Mix(39,12,Plant)+Up*26+Air*16+Plant*Ground;
  const double HeelX=Mix(14,12,Deploy)+Kick*39-S*Air*14;
  const double HeelY=S*Mix(15,32,Deploy);
  P[12+J]={{HeelX,HeelY,Foot},-Kick*Up*14-Air*15,S*Deploy*9,0};
  Result.Leg(J,{X-8,Y*.5+S*17,Seat-3},{HeelX,HeelY,Foot+2},58,61,Mix(.53,1.,Rise));
  const double Offset=Mix(47,59,Split);
  const double Base=72+Ground;
  const double Tilt=Deploy*(6*Idle+4*Kick-18*Guard);
  const double Fan=Mix(Base,Body-22,Deploy);
  const double EdgeX=Mix(0,X-15,Deploy);
  const double Drift=4*std::sin(Deploy*3.14159265);
  P[4+J]={{EdgeX,Y*Deploy+S*(Offset+Drift),Fan},Wheel+Deploy*102+Tilt,-S*Deploy*8,-S*Deploy*16};
  P[6+J]={{Mix(0,X-8,Deploy),Y*Deploy+S*(Offset-9*Deploy),Mix(Base,Seat-2,Deploy)},
            Wheel+180+Deploy*13-Tilt,S*Deploy*9,S*Deploy*18};
  P[18+J]={{EdgeX,Y*Deploy+S*(Offset+12),Fan},Wheel+Deploy*(48+32*Wind),0,0};
  const double Reach=Blade*(Wind*13+Shot*26+Guard*4);
  const double Elbow=Mix(96,Body-21,Blade)+Blade*(Wind*18+4*Kick+Guard*14);
  const FPoint Wrist{X+Mix(33,24,Blade)+Reach,Y+S*Mix(21,63+8*Wind,Blade),Elbow};
  Result.Link(14+J,{X-1,Y+S*19,Body+2},Wrist,59);
  const double Edge=Mix(-111,-34+Wind*62-Shot*13+S*Strike*.59+Kick*10+Air*32+Guard*23,Blade);
  const double Swing=S*Blade*(14+Wind*23-Shot*38-Guard*38);
  P[16+J]={Wrist,Edge,Swing,S*Blade*(11+Wind*21)};
  // The wrist opens a second hooked jaw before attacking. The exposed
  // actuator connects the moving pin to a fixed pivot on the first blade.
  const auto& Sword=P[16+J];
  const double Gap=Mix(9,16+36*Wind-11*Shot+6*Guard+Idle*2,Blade);
  P[20+J]={Sword.Map(17,0,-7),Edge-Gap,Swing,Sword.Roll};
  Result.Link(22+J,Sword.Map(1,5*S,-9),P[20+J].Map(14,5*S,-6),26);
 }
 return Result;
}
} // namespace Ironfold::Drive
